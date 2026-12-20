#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
static void snap(juce::AudioProcessorEditor& ed, const juce::String& path)
{
    juce::MessageManager::getInstance()->runDispatchLoopUntil(600);
    auto img = ed.createComponentSnapshot(ed.getLocalBounds(), true, 1.0f);
    juce::File f(path); juce::FileOutputStream o(f); o.setPosition(0); o.truncate();
    juce::PNGImageFormat().writeImageToStream(img, o);
}
int main(int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    HybridProcessor p;
    if (auto* zt = std::getenv("HPS_ZIPTEST"))   // install-from-zip check
    {
        p.installSoundsZip(juce::File(zt));
        while (p.installProgress.load() >= 0.f || p.installResult.load() < 0) juce::Thread::sleep(20);
        std::printf("ziptest: wrote=%d dest=%s b.wav=%d Keys/a.wav=%d User/x=%d script=%d\n", p.installResult.load(), hps::SampleBank::factoryInstallDir().getFullPathName().toRawUTF8(),
                    (int) hps::SampleBank::factoryInstallDir().getChildFile("b.wav").existsAsFile(), (int) hps::SampleBank::factoryInstallDir().getChildFile("Keys/a.wav").existsAsFile(),
                    (int) hps::SampleBank::factoryInstallDir().getChildFile("User/x.wav").existsAsFile(), (int) hps::SampleBank::factoryInstallDir().getChildFile("install_sounds.sh").existsAsFile());
    }
    std::unique_ptr<juce::AudioProcessorEditor> ed(p.createEditor());
    ed->setSize(1480, 1076);
    {   // workflow checks: search by sound name, 8 variants, MIDI learn
        int bad = 0;
        p.filter = {}; p.filter.search = "wegoneflipit"; const int hits = (int) p.visiblePresets().size(); p.filter = {};
        p.makeVariants(8, 0.16f); int vars = 0; for (auto& q : p.lib.presets) if (q.user && q.hasTag("Variant")) ++vars;
        p.prepareToPlay(48000.0, 256);
        p.startLearn("f_cut");
        juce::AudioBuffer<float> buf(2, 256); juce::MidiBuffer mb; mb.addEvent(juce::MidiMessage::controllerEvent(1, 74, 100), 0);
        p.processBlock(buf, mb); juce::MessageManager::getInstance()->runDispatchLoopUntil(300);
        const int cc = p.ccFor("f_cut");
        juce::MidiBuffer mb2; mb2.addEvent(juce::MidiMessage::controllerEvent(1, 74, 127), 0); buf.clear(); p.processBlock(buf, mb2);
        const float cut = p.apvts.getRawParameterValue("f_cut")->load();
        std::printf("workflow: soundSearchHits=%d variants=%d learnedCC=%d cutAfterCC=%.2f\n", hits, vars, cc, cut);
        if (hits < 1 || vars != 8 || cc != 74 || cut < 0.99f) bad = 1;
        if (bad) { std::printf("WORKFLOW FAIL\n"); return 1; }
        p.clearLearn("f_cut"); if (p.ccFor("f_cut") != -1) return 1;
        for (int i = (int) p.lib.presets.size() - 1; i >= 0; --i) if (p.lib.presets[(size_t) i].user && p.lib.presets[(size_t) i].hasTag("Variant")) p.lib.removeUser(i);
    }
    juce::String dir(argc > 1 ? argv[1] : "/tmp");
    p.keyboardState.noteOn(1, 52, 0.8f); p.keyboardState.noteOn(1, 59, 0.8f); p.keyboardState.noteOn(1, 64, 0.8f);
    juce::MessageManager::getInstance()->runDispatchLoopUntil(500);
    snap(*ed, dir + "/shot0.png");
    if (auto* h0 = dynamic_cast<HybridEditor*>(ed.get())) h0->setTab(1);
    p.keyboardState.allNotesOff(1);
    {   // looper: listen, grab three layers, then age it (needs a sound: generate a short pluck-like WAV and load it)
        juce::File sd = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("hps_ui_sounds"); sd.deleteRecursively(); sd.createDirectory();
        {
            juce::WavAudioFormat wf; juce::AudioBuffer<float> b(1, 48000 * 3);
            for (int i = 0; i < b.getNumSamples(); ++i) { const float e = std::exp(-(float) i / 14000.f); b.setSample(0, i, e * (0.5f * std::sin(i * 0.0575f) + 0.25f * std::sin(i * 0.17f) + 0.1f * std::sin(i * 0.41f))); }
            std::unique_ptr<juce::OutputStream> os(sd.getChildFile("ui_A3.wav").createOutputStream());
            if (os) { std::unique_ptr<juce::AudioFormatWriter> w(wf.createWriterFor(os.release(), 48000.0, 1, 16, {}, 0)); w->writeFromAudioSampleBuffer(b, 0, b.getNumSamples()); }
        }
        p.loadSounds(sd);
        for (int i = 0; i < 100 && p.loadingSounds.load(); ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil(100);
        juce::MessageManager::getInstance()->runDispatchLoopUntil(300);
        auto setp = [&](const char* id, float v) { auto* q = p.apvts.getParameter(id); q->setValueNotifyingHost(q->convertTo0to1(v)); };
        juce::AudioBuffer<float> buf(2, 256); juce::MidiBuffer mb;
        auto run = [&](int blocks) { for (int i = 0; i < blocks; ++i) { buf.clear(); mb.clear(); p.processBlock(buf, mb); } };
        setp("p1_on", 1.f); setp("p1_k6", 0.8f);
        const int chords[3][3] = { { 48, 55, 64 }, { 53, 60, 69 }, { 57, 64, 72 } };
        setp("p1_k3", 0.2f);                                          // take limit about 6 s
        juce::MessageManager::getInstance()->runDispatchLoopUntil(300); snap(*ed, dir + "/looper_listen.png");
        for (int g = 0; g < 3; ++g)
        {
            setp("p1_fz", 1.f); run(2);                                // GRAB on: take starts (take 1 = loop, 2 and 3 = overdub)
            const int steps = g == 0 ? 3 : 1;
            for (int st = 0; st < steps; ++st)
            {
                p.keyboardState.allNotesOff(1);
                for (int n : chords[(g + st) % 3]) p.keyboardState.noteOn(1, n, 0.8f);
                for (int rep = 0; rep < 8; ++rep) { for (int n : chords[(g + st) % 3]) p.keyboardState.noteOn(1, n + rep % 2 * 2, 0.8f); run(60); for (int n = 0; n < 128; ++n) p.keyboardState.noteOff(1, n, 0.f); }
                if (g == 0 && st == 1) { juce::MessageManager::getInstance()->runDispatchLoopUntil(400); snap(*ed, dir + "/looper_rec.png"); }
                if (g == 1) { run(100); juce::MessageManager::getInstance()->runDispatchLoopUntil(400); snap(*ed, dir + "/looper_overdub.png"); }
            }
            setp("p1_fz", 0.f); run(4);                                // GRAB off: take ends
        }
        p.keyboardState.allNotesOff(1); run(60);
        snap(*ed, dir + "/looper0.png");
        setp("p1_k2", 0.1f); setp("p1_k5", 0.9f); setp("p1_k4", 0.5f); run(20);
        snap(*ed, dir + "/looper1.png");
        setp("p1_k2", 0.7f); setp("p1_k5", 0.3f); setp("p1_k4", 0.2f);
    }
    if (auto* h = dynamic_cast<HybridEditor*>(ed.get()))
    {
        h->setTab(0);
        const int sets[3][5] = { { 13, 4, 11, 12, 9 }, { 7, 8, 5, 6, 3 }, { 0, 10, 1, 16, 13 } };
        for (int v = 0; v < 3; ++v)
        {
            for (int i = 0; i < 5; ++i) { auto* q = p.apvts.getParameter("x" + juce::String(i + 1) + "_type"); q->setValueNotifyingHost(q->convertTo0to1((float) sets[v][i])); }
            h->testStep();
            snap(*ed, dir + "/pedals" + juce::String(v) + ".png");
        }
    }
    if (auto* h = dynamic_cast<HybridEditor*>(ed.get())) {
        h->testFxMenu(1); juce::Desktop::getInstance().getAnimator().cancelAllAnimations(true); snap(*ed, dir + "/menu_fx.png"); h->testClosePicker();
        h->testPoolMenu(); juce::Desktop::getInstance().getAnimator().cancelAllAnimations(true); snap(*ed, dir + "/menu_pool.png"); h->testClosePicker();
        h->setTab(0);
        h->showBrowser(true); juce::Desktop::getInstance().getAnimator().cancelAllAnimations(true); snap(*ed, dir + "/shot1.png");
        h->showBrowser(false); juce::Desktop::getInstance().getAnimator().cancelAllAnimations(true);
        h->testPalette("warm"); juce::Desktop::getInstance().getAnimator().cancelAllAnimations(true); snap(*ed, dir + "/shot2.png");
        h->testClosePalette();
    }
    ed.reset();
    return 0;
}
