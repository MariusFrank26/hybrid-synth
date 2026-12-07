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
}

HybridProcessor::~HybridProcessor()
{
    cancelPendingUpdate();
    apvts.removeParameterListener("prog_bank", this);
    apvts.removeParameterListener("prog_num", this);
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
    engine.prepare(sr);
    fx.prepare(sr);
}

void HybridProcessor::parameterChanged(const juce::String&, float)
{
    triggerAsyncUpdate();
}

void HybridProcessor::handleAsyncUpdate()
{
    if (juce::Time::getMillisecondCounter() < suppressUntil) return;
    if (ptr.prog_manual->load() > 0.5f) return;
    const int slot = (int) ptr.prog_bank->load() * 8 + (int) ptr.prog_num->load();
    for (auto& kv : hps::factoryValues(slot))
        if (auto* p = apvts.getParameter(kv.first))
            p->setValueNotifyingHost(p->convertTo0to1(kv.second));
}

void HybridProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    buffer.clear();
    keyboardState.processNextMidiBuffer(midi, 0, n, true);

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

    fx.process(L, R, n, snap);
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
