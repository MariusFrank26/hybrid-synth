#include "PluginProcessor.h"
#include "PluginEditor.h"

HybridProcessor::HybridProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "STATE", hps::createLayout())
{
#define X(n) ptr.n = apvts.getRawParameterValue(#n);
    HPS_PARAM_LIST(X)
#undef X
    for (auto& c : ccMap) c = -1;
    for (auto& d : hps::paramDefs()) if (! hps::isGlobalParam(d.id) || juce::String(d.id) == "m_vol") ccParam.push_back(apvts.getParameter(d.id));
    lib.init();
    loadSounds(hps::SampleBank::findFolder());
    const int first = lib.find(hps::kDefaultPreset);
    loadPreset(first >= 0 ? first : 0);
}

void HybridProcessor::loadSounds(const juce::File& folder)
{
    if (! folder.isDirectory() || loadingSounds.exchange(true)) return;
    if (loader.joinable()) loader.join();
    loader = std::thread([this, folder]
    {
        auto b = hps::SampleBank::load(folder);
        { std::lock_guard<std::mutex> lk(bankMx); banks.push_back(b); }
        bankPtr = b.get();
        ++bankVersion;
        loadingSounds = false;
        triggerAsyncUpdate();
    });
}

HybridProcessor::~HybridProcessor()
{
    if (installer.joinable()) installer.join();
    if (loader.joinable()) loader.join();
    cancelPendingUpdate();
}

hps::Snap HybridProcessor::snapshot() const
{
    hps::Snap s;
#define X(n) s.n = ptr.n->load();
    HPS_PARAM_LIST(X)
#undef X
    return s;
}

void HybridProcessor::prepareToPlay(double sr, int samplesPerBlock)
{
    sampleRate = sr;
    engine.prepare(sr);
    arp.reset();
    fx.prepare(sr);
    capL.assign((size_t) (sr * 10.0), 0.f); capR.assign(capL.size(), 0.f); capW = 0;
    for (auto* t : { &tapAL, &tapAR, &tapBL, &tapBR }) t->assign((size_t) std::max(samplesPerBlock, 512), 0.f);
}

static juce::String ccKey(const juce::String& id) { return "cc_" + id; }
void HybridProcessor::handleAsyncUpdate()
{
    if (learnPending >= 0)
    {
        const int cc = learnPending; learnPending = -1;
        for (size_t i = 0; i < ccParam.size(); ++i) if (ccParam[i]->paramID == learnId) { for (auto& q : ccParam) if (ccFor(q->paramID) == cc) apvts.state.removeProperty(ccKey(q->paramID), nullptr); apvts.state.setProperty(ccKey(learnId), cc, nullptr); break; }
        rebuildCcMap();
    }
    if (reloadAfterInstall.exchange(false))
    {
        const auto f = hps::SampleBank::findFolder();
        hps::SampleBank::invalidate(f);
        loadSounds(f);
    }
    tryApplyPending();
    if (selectAfterLoad.isNotEmpty() && bank() != nullptr)
    {
        const int idx = bank()->indexOfFile(selectAfterLoad);
        selectAfterLoad = {};
        if (idx >= 0)
        {
            for (auto [id, v] : { std::pair<const char*, float>{ "s_a", (float) idx / hps::kSampleDiv }, { "s_morph", 0.f }, { "s_start", 0.f } })
                if (auto* p = apvts.getParameter(id)) { p->beginChangeGesture(); p->setValueNotifyingHost(v); p->endChangeGesture(); }
            bank()->request(idx);
            ++presetVersion;
        }
    }
}

int HybridProcessor::importSounds(const juce::Array<juce::File>& files, const juce::String& kit)
{
    auto* cur = bank();
    // always into the user library, never into the factory folder (which may be read-only, e.g. next to the installed plugin)
    auto dest = hps::SampleBank::userDir();
    if (kit.isNotEmpty()) dest = dest.getChildFile(juce::File::createLegalFileName(kit));
    if (! dest.createDirectory().wasOk()) return 0;
    int added = 0; juce::String first;
    for (auto& f : files)
    {
        if (! f.existsAsFile() || ! hps::SampleBank::isAudio(f)) continue;
        auto target = dest.getChildFile(f.getFileName());
        if (target.getFullPathName() == f.getFullPathName()) { ++added; if (first.isEmpty()) first = f.getFileNameWithoutExtension(); continue; }
        for (int k = 2; target.existsAsFile() || (cur != nullptr && cur->indexOfFile(target.getFileNameWithoutExtension()) >= 0); ++k)
            target = dest.getChildFile(f.getFileNameWithoutExtension() + " (" + juce::String(k) + ")" + f.getFileExtension());
        if (f.copyFileTo(target)) { ++added; if (first.isEmpty()) first = target.getFileNameWithoutExtension(); }
    }
    if (added == 0) return 0;
    selectAfterLoad = first;
    const auto folder = cur != nullptr ? cur->folder : hps::SampleBank::findFolder();
    if (! folder.isDirectory()) return added;
    hps::SampleBank::invalidate(folder);
    if (loadingSounds.load()) return added;       // the running scan will not see them: the next folder check picks them up
    loadSounds(folder);
    return added;
}

void HybridProcessor::installSoundsZip(const juce::File& zipFile)
{
    if (installProgress.load() >= 0.f || ! zipFile.existsAsFile()) return;
    if (installer.joinable()) installer.join();
    installProgress = 0.f; installResult = -1;
    installer = std::thread([this, zipFile]
    {
        int wrote = 0;
        {
            juce::ZipFile zip(zipFile);
            const int n = zip.getNumEntries();
            juce::String prefix;                                    // the zip may wrap the sounds in a folder
            for (int i = 0; i < n; ++i)
            {
                auto nm = zip.getEntry(i)->filename.replaceCharacter('\\', '/');
                if (nm == "manifest.json" || nm.endsWith("/manifest.json")) { prefix = nm.dropLastCharacters(13); break; }
            }
            const auto dest = hps::SampleBank::factoryInstallDir();
            dest.createDirectory();
            for (int i = 0; i < n; ++i)
            {
                installProgress = (float) i / (float) juce::jmax(1, n);
                auto nm = zip.getEntry(i)->filename.replaceCharacter('\\', '/');
                if (! nm.startsWith(prefix) || nm.endsWith("/")) continue;
                auto rel = nm.substring(prefix.length());
                if (rel.isEmpty() || rel.contains("..") || rel.startsWith("User/")) continue;
                if (! (rel.endsWithIgnoreCase(".wav") || rel.endsWithIgnoreCase(".aif") || rel.endsWithIgnoreCase(".aiff") || rel.endsWithIgnoreCase(".flac") || rel.endsWithIgnoreCase(".json"))) continue;
                auto target = dest.getChildFile(rel);
                if (! target.isAChildOf(dest)) continue;
                target.getParentDirectory().createDirectory();
                std::unique_ptr<juce::InputStream> in(zip.createStreamForEntry(i));
                if (in == nullptr) continue;
                target.deleteFile();
                if (auto out = target.createOutputStream()) { out->writeFromInputStream(*in, -1); out->flush(); ++wrote; }
            }
        }
        installResult = wrote;
        installProgress = -1.f;
        reloadAfterInstall = true;
        triggerAsyncUpdate();
    });
}

int HybridProcessor::importFolder(const juce::File& dir)
{
    if (! dir.isDirectory()) return 0;
    juce::Array<juce::File> files = dir.findChildFiles(juce::File::findFiles, true, "*.wav;*.aif;*.aiff;*.flac");
    files.sort();
    return importSounds(files, dir.getFileName());
}

void HybridProcessor::checkSoundsFolder()
{
    auto* b = bank();
    if (loadingSounds.load()) return;
    if (b == nullptr) { const auto f = hps::SampleBank::findFolder(); if (f.isDirectory()) loadSounds(f); return; }
    const auto folder = b->folder;
    if (hps::SampleBank::countAll(folder) != b->audioCount)
    {
        hps::SampleBank::invalidate(folder);
        loadSounds(folder);
    }
}

void HybridProcessor::tryApplyPending()
{
    if (pendingSpec.isEmpty()) return;
    if (bank() == nullptr && loadingSounds.load()) return;     // wait for the sounds, then apply
    const auto vals = hps::parseSpec(apvts, pendingSpec, bank());
    pendingSpec = {};
    for (auto& kv : vals)
        if (auto* p = apvts.getParameter(kv.first)) p->setValueNotifyingHost(kv.second);
    if (auto* b = bank())
        for (auto id : { "s_a", "s_b" }) b->request((int) std::round(apvts.getRawParameterValue(id)->load() * hps::kSampleDiv));
    ++presetVersion;
}

void HybridProcessor::loadPreset(int index)
{
    if (index < 0 || index >= (int) lib.presets.size()) return;
    auto& p = lib.presets[(size_t) index];
    currentPreset = p.name;
    apvts.state.setProperty("preset", p.name, nullptr);
    pendingSpec = p.spec;
    tryApplyPending();
    ++presetVersion;
}

std::vector<int> HybridProcessor::visiblePresets() const
{
    std::vector<int> v;
    for (int i = 0; i < (int) lib.presets.size(); ++i) if (filter.matches(lib.presets[(size_t) i], lib)) v.push_back(i);
    return v;
}

void HybridProcessor::stepPreset(int dir)
{
    auto v = visiblePresets();
    if (v.empty()) return;
    const int cur = currentIndex();
    auto it = std::find(v.begin(), v.end(), cur);
    int pos = it == v.end() ? (dir > 0 ? -1 : 0) : (int) (it - v.begin());
    pos = ((pos + dir) % (int) v.size() + (int) v.size()) % (int) v.size();
    loadPreset(v[(size_t) pos]);
}

void HybridProcessor::saveUserPreset(const juce::String& name, const juce::String& type, const juce::String& tags)
{
    juce::String spec;
    for (auto& d : hps::paramDefs())
    {
        if (hps::isGlobalParam(d.id)) continue;
        auto* p = apvts.getParameter(d.id);
        if ((juce::String(d.id) == "s_a" || juce::String(d.id) == "s_b") && bank() != nullptr && (int) std::round(p->getValue() * hps::kSampleDiv) < hps::kBounceA)
        {
            if (auto* s = bank()->meta((int) std::round(p->getValue() * hps::kSampleDiv))) { spec << d.id << "=@" << s->file << ";"; continue; }
        }
        spec << d.id << "=" << juce::String(p->getValue(), 5) << "n;";
    }
    hps::Preset pr { name.trim(), type, tags.trim(), spec, true };
    const int i = lib.upsertUser(pr);
    currentPreset = lib.presets[(size_t) i].name;
    apvts.state.setProperty("preset", currentPreset, nullptr);
    ++presetVersion;
}

void HybridProcessor::randomiseSamples(int which)
{
    auto* b = bank();
    if (b == nullptr || b->size() < 2) return;
    std::vector<int> pool;
    for (int i = 0; i < b->size(); ++i)
    {
        auto* s = b->meta(i);
        if (s->dur > 20.0 && s->cat == "Drone" && ! lib.rndPool.startsWith("dir:")) continue;           // endless drones make poor random picks
        if (lib.rndPool.startsWith("cat:") && s->cat != lib.rndPool.substring(4)) continue;
        if (lib.rndPool.startsWith("fam:") && s->fam != lib.rndPool.substring(4)) continue;
        if (lib.rndPool.startsWith("dir:") && ! (s->user && s->cat == lib.rndPool.substring(4))) continue;   // one of the user's own folders
        pool.push_back(i);
    }
    if (pool.size() < 2) { pool.clear(); for (int i = 0; i < b->size(); ++i) pool.push_back(i); }
    static juce::Random rnd;
    auto cur = [&](const char* id) { return (int) std::round(apvts.getRawParameterValue(id)->load() * hps::kSampleDiv); };
    auto setIdx = [&](const char* id, int idx)
    {
        if (auto* p = apvts.getParameter(id)) { p->beginChangeGesture(); p->setValueNotifyingHost((float) idx / hps::kSampleDiv); p->endChangeGesture(); }
        b->request(idx);
    };
    auto pick = [&](int avoid) { int i; do { i = pool[(size_t) rnd.nextInt((int) pool.size())]; } while (i == avoid && pool.size() > 2); return i; };
    int a = cur("s_a"), bb = cur("s_b");
    if (which == 0 || which == 2) { a = pick(a); setIdx("s_a", a); }
    if (which == 1 || which == 2) { bb = pick(which == 2 ? a : bb); setIdx("s_b", bb); }
    ++presetVersion;
}

void HybridProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    buffer.clear();
    keyboardState.processNextMidiBuffer(midi, 0, n, true);

    engine.setBank(bankPtr.load());
    engine.setBounce(0, bncPtr[0].load()); engine.setBounce(1, bncPtr[1].load());
    const auto snap = snapshot();
    float* L = buffer.getWritePointer(0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : L;

    int pos = 0;
    const bool useTaps = buffer.getNumChannels() > 1 && snap.p1_in > .5f;
    if (useTaps)
    {
        for (auto* t : { &tapAL, &tapAR, &tapBL, &tapBR }) { if ((int) t->size() < n) t->resize((size_t) n); std::fill(t->begin(), t->begin() + n, 0.f); }
    }
    auto renderTo = [&](int end)
    {
        if (end > pos)
        {
            hps::Engine::Taps tp; if (useTaps) { tp.aL = tapAL.data() + pos; tp.aR = tapAR.data() + pos; tp.bL = tapBL.data() + pos; tp.bR = tapBR.data() + pos; }
            engine.render(L + pos, R + pos, end - pos, snap, pitchWheel.load(), modWheel.load(), useTaps ? &tp : nullptr); pos = end;
        }
    };

    {   // arpeggiator: held notes -> timed note stream
        hps::Arp::Settings as;
        as.on = snap.arp_on > .5f; as.hold = snap.arp_hold > .5f;
        as.mode = (int) std::round(snap.arp_mode); as.rate = (int) std::round(snap.arp_rate); as.oct = (int) std::round(snap.arp_oct);
        as.gate = snap.arp_gate; as.swing = snap.arp_swing;
        const float st[8] = { snap.arp_s1, snap.arp_s2, snap.arp_s3, snap.arp_s4, snap.arp_s5, snap.arp_s6, snap.arp_s7, snap.arp_s8 };
        for (int i = 0; i < 8; ++i) as.step[i] = st[i] > .5f;
        double bpm = 120.0, ppq = -1.0;
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
            {
                if (auto b = pos->getBpm()) bpm = *b;
                if (pos->getIsPlaying()) if (auto q = pos->getPpqPosition()) ppq = *q;
            }
        fx.bpm = (float) bpm;
        juce::MidiBuffer arpOut;
        arp.process(midi, arpOut, n, sampleRate, bpm, ppq, as);
        midi.swapWith(arpOut);
    }

    for (const auto meta : midi)
    {
        renderTo(meta.samplePosition);
        const auto m = meta.getMessage();
        if (m.isNoteOn()) engine.noteOn(m.getNoteNumber(), m.getFloatVelocity(), snap);
        else if (m.isNoteOff()) engine.noteOff(m.getNoteNumber(), sustain);
        else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allOff();
        else if (m.isPitchWheel()) pitchWheel = (m.getPitchWheelValue() - 8192) / 8192.f;
        else if (m.isController() && m.getControllerNumber() != 1 && m.getControllerNumber() != 64 && m.getControllerNumber() < 120)
        {
            const int cc = m.getControllerNumber();
            if (learnArmed.load()) { learnPending = cc; learnArmed = false; triggerAsyncUpdate(); }
            else if (ccMap[cc].load() >= 0 && ccMap[cc].load() < (int) ccParam.size()) ccParam[(size_t) ccMap[cc].load()]->setValueNotifyingHost(m.getControllerValue() / 127.f);
        }
        else if (m.isControllerOfType(1)) modWheel = m.getControllerValue() / 127.f;
        else if (m.isControllerOfType(64)) { sustain = m.getControllerValue() >= 64; engine.sustainPedal(sustain); }
    }
    renderTo(n);

    if (a440.load())
        for (int i = 0; i < n; ++i)
        {
            tonePhase += 440.0 / sampleRate; if (tonePhase >= 1.0) tonePhase -= 1.0;
            const float t = 0.15f * (float) std::sin(tonePhase * 6.283185307179586);
            L[i] += t; R[i] += t;
        }
    if (useTaps) fx.process(L, R, n, snap, tapAL.data(), tapAR.data(), tapBL.data(), tapBR.data());
    else fx.process(L, R, n, snap);
    if (! capL.empty())
    {
        int w = capW.load(); const int cn = (int) capL.size();
        for (int i = 0; i < n; ++i) { capL[(size_t) w] = L[i]; capR[(size_t) w] = R[i]; if (++w >= cn) w = 0; }
        capW.store(w);
    }
    if (buffer.getNumChannels() < 2) return;
}

void HybridProcessor::installBounce(int which, std::vector<float>&& l, std::vector<float>&& r, float sr)
{
    which &= 1;
    auto s = std::make_unique<hps::Sample>();
    s->name = which == 0 ? "BOUNCE A" : "BOUNCE B"; s->cat = "Bounce"; s->fam = "Bounce"; s->file = which == 0 ? "bounce_a" : "bounce_b";
    s->sr = sr; s->root = 60.f; s->len = (int) l.size(); s->dur = (double) s->len / sr;
    s->L = std::move(l); s->R = std::move(r);
    s->loop = true; s->loopS = 0.0; s->loopE = (double) s->len - 4.0; s->loopMeta = false;
    s->thumb.assign(160, 0.f);
    for (int i = 0; i < s->len; ++i) { const size_t b = (size_t) ((int64_t) i * 160 / s->len); s->thumb[b] = std::max(s->thumb[b], std::max(std::fabs(s->L[(size_t) i]), std::fabs(s->R[(size_t) i]))); }
    s->thumbMeta = true;
    s->state.store(3, std::memory_order_release);
    const int g = bGen[which]; bGen[which] = (g + 1) % 3;      // three generations stay alive so a playing voice never dangles
    bnc[which][g] = std::move(s);
    bncPtr[which].store(bnc[which][g].get());
}

void HybridProcessor::bounceTo(int which, float seconds)
{
    which &= 1;
    const int cn = (int) capL.size(); if (cn < 1000) return;
    const int N = juce::jlimit(1000, cn - (int) (sampleRate * 1.5), (int) (seconds * sampleRate));
    int w = capW.load();
    std::vector<float> l((size_t) N), r((size_t) N);
    float pk = 0.f;
    for (int i = 0; i < N; ++i)
    {
        int idx = w - N + i; while (idx < 0) idx += cn;
        l[(size_t) i] = capL[(size_t) idx]; r[(size_t) i] = capR[(size_t) idx];
        pk = std::max(pk, std::max(std::fabs(l[(size_t) i]), std::fabs(r[(size_t) i])));
    }
    if (pk < 0.001f) return;                                  // nothing was playing
    const float gn = 0.9f / pk, fade = (float) std::min(N / 4, (int) (sampleRate * 0.01));
    for (int i = 0; i < N; ++i)
    {
        float f = 1.f; if (i < fade) f = (float) i / fade; else if (i > N - fade) f = (float) (N - i) / fade;
        l[(size_t) i] *= gn * f; r[(size_t) i] *= gn * f;
    }
    installBounce(which, std::move(l), std::move(r), (float) sampleRate);
    for (auto id : { which == 0 ? "s_a" : "s_b", "s_loop" })
        if (auto* p = apvts.getParameter(id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost(juce::String(id) == "s_loop" ? 1.f : (float) (which == 0 ? hps::kBounceA : hps::kBounceB) / hps::kSampleDiv);
            p->endChangeGesture();
        }
    ++presetVersion;
}

void HybridProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    auto st = apvts.copyState();
    for (int w = 0; w < 2; ++w)
        if (auto* b = bncPtr[w].load())
        {
            juce::MemoryBlock mb; juce::MemoryOutputStream o(mb, false);
            o.writeInt((int) b->sr); o.writeInt(b->len);
            for (int i = 0; i < b->len; ++i) { o.writeShort((short) juce::jlimit(-32767, 32767, (int) (b->L[(size_t) i] * 32767.f))); o.writeShort((short) juce::jlimit(-32767, 32767, (int) (b->R[(size_t) i] * 32767.f))); }
            st.setProperty(w == 0 ? "bounceA" : "bounceB", juce::Base64::toBase64(mb.getData(), mb.getSize()), nullptr);
        }
    if (auto xml = st.createXml()) copyXmlToBinary(*xml, dest);
}

void HybridProcessor::setStateInformation(const void* data, int size)
{
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(apvts.state.getType()))
        {
            pendingSpec = {};                    // the host's state wins over the startup preset
            apvts.replaceState(juce::ValueTree::fromXml(*xml));
            currentPreset = hps::Library::canon(apvts.state.getProperty("preset").toString());
            rebuildCcMap();
            for (int w = 0; w < 2; ++w)
            {
                const auto str = apvts.state.getProperty(w == 0 ? "bounceA" : "bounceB").toString();
                if (str.isEmpty()) continue;
                juce::MemoryOutputStream dec; if (! juce::Base64::convertFromBase64(dec, str) || dec.getDataSize() < 8) continue;
                juce::MemoryInputStream in(dec.getData(), dec.getDataSize(), false);
                const int sr = in.readInt(), len = in.readInt();
                if (len < 100 || len > 2000000 || (size_t) len * 4 + 8 > dec.getDataSize()) continue;
                std::vector<float> l((size_t) len), r((size_t) len);
                for (int i = 0; i < len; ++i) { l[(size_t) i] = (float) in.readShort() / 32767.f; r[(size_t) i] = (float) in.readShort() / 32767.f; }
                installBounce(w, std::move(l), std::move(r), (float) sr);
            }
            if (auto* b = bank())
                for (auto id : { "s_a", "s_b" }) b->request((int) std::round(apvts.getRawParameterValue(id)->load() * hps::kSampleDiv));
            ++presetVersion;
        }
}

juce::AudioProcessorEditor* HybridProcessor::createEditor() { return new HybridEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HybridProcessor(); }

// ---- MIDI learn
void HybridProcessor::rebuildCcMap()
{
    for (auto& c : ccMap) c = -1;
    for (size_t i = 0; i < ccParam.size(); ++i)
    {
        const auto v = apvts.state.getProperty(ccKey(ccParam[i]->paramID));
        if (! v.isVoid()) { const int cc = (int) v; if (cc >= 0 && cc < 128) ccMap[cc] = (int) i; }
    }
    ++learnVersion;
}
void HybridProcessor::clearLearn(const juce::String& id)
{
    learnArmed = false;
    apvts.state.removeProperty(ccKey(id), nullptr);
    rebuildCcMap();
}
int HybridProcessor::ccFor(const juce::String& id) const
{
    const auto v = apvts.state.getProperty(ccKey(id));
    return v.isVoid() ? -1 : (int) v;
}

// ---- mutate: small random nudges, keeps the character
static bool mutableId(const juce::String& id, juce::AudioProcessorValueTreeState& a)
{
    static const juce::StringArray k { "f_cut", "f_res", "f_env", "f_kbd", "f_a", "f_d", "f_s", "f_r", "a_d", "a_s", "s_morph", "s_start", "m_drift" };
    if (k.contains(id)) return true;
    if (id.length() == 5 && id[0] == 'x' && id[2] == '_' && id[3] == 'k')
    {
        auto* on = a.getRawParameterValue(id.substring(0, 2) + "_on");
        auto* ty = a.getRawParameterValue(id.substring(0, 2) + "_type");
        if (id[4] == '1' && ty != nullptr && (int) ty->load() == 2) return false;       // the Shift pedal's PITCH stays where the preset has it
        return on != nullptr && on->load() > 0.5f;
    }
    return false;
}
void HybridProcessor::mutate(float amount)
{
    static juce::Random rnd;
    for (auto& d : hps::paramDefs())
    {
        const juce::String id(d.id);
        if (! mutableId(id, apvts)) continue;
        auto* p = apvts.getParameter(id);
        float v = p->getValue() + (rnd.nextFloat() * 2.f - 1.f) * amount;
        v = juce::jlimit(0.f, 1.f, v);
        if (id == "f_res") v = std::min(v, 0.4f);
        if (id == "f_cut") v = std::max(v, 0.12f);
        if (id == "a_s") v = std::max(v, 0.15f);
        p->beginChangeGesture(); p->setValueNotifyingHost(v); p->endChangeGesture();
    }
    ++presetVersion;
}
void HybridProcessor::makeVariants(int n, float amount)
{
    const int ci = currentIndex();
    const juce::String baseName = currentPreset, type = ci >= 0 ? lib.presets[(size_t) ci].type : juce::String("Keys");
    juce::String tags = ci >= 0 ? lib.presets[(size_t) ci].tags : juce::String();
    if (! tags.contains("Variant")) tags << " Variant";
    std::vector<std::pair<juce::RangedAudioParameter*, float>> keep;
    for (auto& d : hps::paramDefs()) if (! hps::isGlobalParam(d.id)) { auto* p = apvts.getParameter(d.id); keep.push_back({ p, p->getValue() }); }
    auto restore = [&] { for (auto& kv : keep) { kv.first->beginChangeGesture(); kv.first->setValueNotifyingHost(kv.second); kv.first->endChangeGesture(); } };
    for (int i = 1; i <= n; ++i)
    {
        restore(); mutate(amount);
        saveUserPreset(baseName.upToFirstOccurrenceOf(" v", false, false) + " v" + juce::String(i), type, tags);
    }
    restore();
    currentPreset = baseName; apvts.state.setProperty("preset", currentPreset, nullptr);
    ++presetVersion;
}
