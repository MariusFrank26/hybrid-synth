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
