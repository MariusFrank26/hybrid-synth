#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Params.h"
#include "Dsp.h"
#include "Library.h"
#include "Arp.h"
#include <thread>
#include <mutex>

class HybridProcessor : public juce::AudioProcessor,
                        private juce::AsyncUpdater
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
    const juce::String getName() const override { return "Rodeo"; }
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

    // preset library (factory + user presets, tags, favourites)
    hps::Library lib;
    hps::LibFilter filter;
    juce::String currentPreset;
    std::atomic<int> presetVersion { 0 };
    void loadPreset(int index);
    void stepPreset(int dir);                       // within the filtered list
    std::vector<int> visiblePresets() const;
    int currentIndex() const { return lib.find(currentPreset); }
    void saveUserPreset(const juce::String& name, const juce::String& type, const juce::String& tags);
    void mutate(float amount);                      // nudges filter/env/morph/FX knobs of the current sound
    void makeVariants(int n, float amount);         // saves n mutated copies of the current preset as user presets
    // MIDI learn: right-click a knob -> move a CC. mappings are saved with the plugin state
    void startLearn(const juce::String& paramId) { learnId = paramId; learnArmed = true; }
    void clearLearn(const juce::String& paramId);
    int ccFor(const juce::String& paramId) const;
    juce::String learningId() const { return learnArmed.load() ? learnId : juce::String(); }
    std::atomic<int> learnVersion { 0 };
    void randomiseSamples(int which);               // 0 = A, 1 = B, 2 = both
    std::atomic<bool> a440 { false };

    // resampling: the last seconds of the final output are always kept; bounceTo() turns them into sample slot A or B
    void bounceTo(int which, float seconds);                   // message thread. which: 0 = A, 1 = B
    const hps::Sample* bounceSample(int which) const { return bncPtr[which & 1].load(); }

    // sample bank (loaded on a background thread; old banks stay alive so the audio thread never dangles)
    const hps::SampleBank* bank() const { return bankPtr.load(); }
    // user sounds: copy files into the user library (AppData/Newgen Circuits/Rodeo/User Sounds), rescan, select the first new one in sample A. returns the number added
    int importSounds(const juce::Array<juce::File>& files, const juce::String& kit = {});
    int importFolder(const juce::File& dir);
    // install the factory sounds from a zip (runs on a thread; installProgress is -1 when idle)
    void installSoundsZip(const juce::File& zip);
    std::atomic<float> installProgress { -1.f };
    std::atomic<int> installResult { -1 };          // files written by the last install, -1 = none yet
    std::atomic<bool> reloadAfterInstall { false };
    std::thread installer;                  // copies a folder of one-shots into the user library as a kit
    // called now and then by the editor: a changed number of audio files in the folder (copy / paste) triggers a rescan
    void checkSoundsFolder();
    void loadSounds(const juce::File& folder);
    std::atomic<int> bankVersion { 0 };
    std::atomic<bool> loadingSounds { false };

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;
    hps::Arp arp;
    std::atomic<float> pitchWheel { 0.f }, modWheel { 0.f };

private:
    juce::String learnId; std::atomic<bool> learnArmed { false }; std::atomic<int> learnPending { -1 };
    std::atomic<int> ccMap[128];
    std::vector<juce::RangedAudioParameter*> ccParam;        // index -> parameter
    void rebuildCcMap();
    void handleAsyncUpdate() override;
    void tryApplyPending();
    juce::String pendingSpec, selectAfterLoad;
    hps::Snap snapshot() const;

    struct Ptrs
    {
#define X(n) std::atomic<float>* n = nullptr;
        HPS_PARAM_LIST(X)
#undef X
    } ptr;

    std::atomic<const hps::SampleBank*> bankPtr { nullptr };
    std::vector<std::shared_ptr<hps::SampleBank>> banks;
    std::mutex bankMx;
    std::thread loader;
    hps::Engine engine;
    hps::PedalChain fx;
public:
    hps::LooperFx::Viz& looperViz() { return fx.slot[0].looper.viz; }     // read-only picture for the editor
    float tempo() const { return fx.bpm; }
private:
    std::vector<float> tapAL, tapAR, tapBL, tapBR;             // sample A / B alone, for the pedal input selectors
    std::vector<float> capL, capR; std::atomic<int> capW { 0 };   // always-on capture of the output (10 s)
    std::unique_ptr<hps::Sample> bnc[2][3]; int bGen[2] = { 0, 0 };
    std::atomic<const hps::Sample*> bncPtr[2] = { nullptr, nullptr };
    void installBounce(int which, std::vector<float>&& l, std::vector<float>&& r, float sr);
    bool sustain = false;
    double sampleRate = 44100.0, tonePhase = 0.0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HybridProcessor)
};
