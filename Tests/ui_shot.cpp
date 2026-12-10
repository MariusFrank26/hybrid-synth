#include "../Source/PluginProcessor.h"
#define private public
#include "../Source/PluginEditor.h"
#undef private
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
    std::unique_ptr<juce::AudioProcessorEditor> ed(p.createEditor());
    ed->setSize(1480, 1000);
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
    p.keyboardState.allNotesOff(1);
    if (auto* h = dynamic_cast<HybridEditor*>(ed.get()))
    {
        const int sets[3][5] = { { 13, 4, 11, 12, 9 }, { 7, 8, 5, 6, 3 }, { 0, 2, 15, 16, 13 } };
        for (int v = 0; v < 3; ++v)
        {
            for (int i = 0; i < 5; ++i) { auto* q = p.apvts.getParameter("x" + juce::String(i + 1) + "_type"); q->setValueNotifyingHost(q->convertTo0to1((float) sets[v][i])); }
            h->timerCallback();
            snap(*ed, dir + "/pedals" + juce::String(v) + ".png");
        }
    }
    if (auto* h = dynamic_cast<HybridEditor*>(ed.get())) { h->showBrowser(true); snap(*ed, dir + "/shot1.png"); }
    ed.reset();
    return 0;
}
