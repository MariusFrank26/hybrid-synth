#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Params.h"
#include "Dsp.h"
#include <thread>
#include <mutex>

class HybridProcessor : public juce::AudioProcessor,
                        private juce::AsyncUpdater,
                        private juce::AudioProcessorValueTreeState::Listener
{
public:
    HybridProcessor();
    ~HybridProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override
    { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Hybrid Poly Synth"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    // programmer
    void selectProgram(int bank, int num);   // bank 0-4, num 0-7
    void recordProgram(int bank, int num);   // store panel into user memory
    juce::String programName(int slot) const;
    bool hasUser(int slot) const { return apvts.state.hasProperty(userKey(slot)); }
    std::atomic<bool> a440 { false };

    // sample bank (loaded on a background thread; old banks stay alive so the audio thread never dangles)
    const hps::SampleBank* bank() const { return bankPtr.load(); }
    void loadSounds(const juce::File& folder);
    std::atomic<int> bankVersion { 0 };
    std::atomic<bool> loadingSounds { false };

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;
    std::atomic<float> pitchWheel { 0.f }, modWheel { 0.f };

private:
    void parameterChanged(const juce::String& id, float) override;
    void handleAsyncUpdate() override;
    void loadProgram(int slot);
    static juce::String userKey(int slot) { return "user" + juce::String(slot); }
    hps::Snap snapshot() const;

    struct Ptrs
    {
#define X(n) std::atomic<float>* n = nullptr;
        HPS_PARAM_LIST(X)
#undef X
    } ptr;

    std::atomic<const hps::SampleBank*> bankPtr { nullptr };
    std::vector<std::shared_ptr<const hps::SampleBank>> banks;
    std::mutex bankMx;
    std::thread loader;
    hps::Engine engine;
    hps::PedalChain fx;
    juce::Reverb reverb;
    bool sustain = false;
    double sampleRate = 44100.0, tonePhase = 0.0;
    juce::uint32 suppressUntil = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HybridProcessor)
};
