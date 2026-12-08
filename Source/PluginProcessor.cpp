#include "PluginProcessor.h"
#include "PluginEditor.h"

HybridProcessor::HybridProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "STATE", hps::createLayout())
{
#define X(n) ptr.n = apvts.getRawParameterValue(#n);
    HPS_PARAM_LIST(X)
#undef X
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

void HybridProcessor::prepareToPlay(double sr, int)
{
    sampleRate = sr;
    engine.prepare(sr);
    arp.reset();
    fx.prepare(sr);
    reverb.setSampleRate(sr);
    reverb.reset();
}

void HybridProcessor::handleAsyncUpdate() { tryApplyPending(); }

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
        if ((juce::String(d.id) == "s_a" || juce::String(d.id) == "s_b") && bank() != nullptr)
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
        if (s->dur > 20.0 && s->cat == "Drone") continue;           // endless drones make poor random picks
        if (lib.rndPool.startsWith("cat:") && s->cat != lib.rndPool.substring(4)) continue;
        if (lib.rndPool.startsWith("fam:") && s->fam != lib.rndPool.substring(4)) continue;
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
    const auto snap = snapshot();
    float* L = buffer.getWritePointer(0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : L;

    int pos = 0;
    auto renderTo = [&](int end)
    {
        if (end > pos) { engine.render(L + pos, R + pos, end - pos, snap, pitchWheel.load(), modWheel.load()); pos = end; }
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
    fx.process(L, R, n, snap);
    const float space = juce::jlimit(0.f, 1.f, snap.fx_space * (1.f + 0.8f * fx.spaceMod));
    if (space > 0.01f && buffer.getNumChannels() > 1)
    {
        juce::Reverb::Parameters rp;
        rp.roomSize = 0.82f; rp.damping = 0.45f; rp.width = 1.f; rp.freezeMode = 0.f;
        rp.wetLevel = space * 0.28f; rp.dryLevel = 0.5f;
        reverb.setParameters(rp);
        reverb.processStereo(L, R, n);
    }
    if (buffer.getNumChannels() < 2) return;
}

void HybridProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary(*xml, dest);
}

void HybridProcessor::setStateInformation(const void* data, int size)
{
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(apvts.state.getType()))
        {
            pendingSpec = {};                    // the host's state wins over the startup preset
            apvts.replaceState(juce::ValueTree::fromXml(*xml));
            currentPreset = apvts.state.getProperty("preset").toString();
            if (auto* b = bank())
                for (auto id : { "s_a", "s_b" }) b->request((int) std::round(apvts.getRawParameterValue(id)->load() * hps::kSampleDiv));
            ++presetVersion;
        }
}

juce::AudioProcessorEditor* HybridProcessor::createEditor() { return new HybridEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HybridProcessor(); }
