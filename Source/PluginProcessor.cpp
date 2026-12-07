#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

HybridProcessor::HybridProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "STATE", hps::createLayout())
{
#define X(n) ptr.n = apvts.getRawParameterValue(#n);
    HPS_PARAM_LIST(X)
#undef X
    apvts.addParameterListener("prog_bank", this);
    apvts.addParameterListener("prog_num", this);
    apvts.addParameterListener("prog_manual", this);
    loadSounds(hps::SampleBank::findFolder());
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
    });
}

HybridProcessor::~HybridProcessor()
{
    if (loader.joinable()) loader.join();
    cancelPendingUpdate();
    apvts.removeParameterListener("prog_bank", this);
    apvts.removeParameterListener("prog_num", this);
    apvts.removeParameterListener("prog_manual", this);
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
    fx.prepare(sr);
    reverb.setSampleRate(sr);
    reverb.reset();
}

void HybridProcessor::parameterChanged(const juce::String&, float)
{
    triggerAsyncUpdate();
}

void HybridProcessor::handleAsyncUpdate()
{
    if (juce::Time::getMillisecondCounter() < suppressUntil) return;
    if (ptr.prog_manual->load() > 0.5f) return;
    loadProgram((int) ptr.prog_bank->load() * 8 + (int) ptr.prog_num->load());
}

juce::String HybridProcessor::programName(int slot) const
{
    return hasUser(slot) ? juce::String("USER ") + juce::String(slot / 8 + 1) + "-" + juce::String(slot % 8 + 1)
                         : hps::factoryName(slot);
}

void HybridProcessor::loadProgram(int slot)
{
    std::map<juce::String, float> vals;
    if (hasUser(slot))
    {
        for (auto& tok : juce::StringArray::fromTokens(apvts.state.getProperty(userKey(slot)).toString(), ";", ""))
        {
            const int eq = tok.indexOf("=");
            if (eq > 0)
                if (auto* p = apvts.getParameter(tok.substring(0, eq)))
                    p->setValueNotifyingHost(tok.substring(eq + 1).getFloatValue());
        }
        return;
    }
    for (auto& kv : hps::factoryValues(slot))
        if (auto* p = apvts.getParameter(kv.first))
            p->setValueNotifyingHost(p->convertTo0to1(kv.second));
}

void HybridProcessor::selectProgram(int bank, int num)
{
    suppressUntil = juce::Time::getMillisecondCounter() + 200;
    for (auto [id, v] : { std::pair<const char*, int> { "prog_bank", bank }, { "prog_num", num } })
        if (auto* p = apvts.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1((float) v));
    if (ptr.prog_manual->load() < 0.5f) loadProgram(bank * 8 + num);
}

void HybridProcessor::recordProgram(int bank, int num)
{
    juce::String out;
    for (auto& d : hps::paramDefs())
        if (! hps::isGlobalParam(d.id))
            out << d.id << "=" << juce::String(apvts.getParameter(d.id)->getValue(), 5) << ";";
    apvts.state.setProperty(userKey(bank * 8 + num), out, nullptr);
    selectProgram(bank, num);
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
    suppressUntil = juce::Time::getMillisecondCounter() + 400;
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessorEditor* HybridProcessor::createEditor() { return new HybridEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HybridProcessor(); }
