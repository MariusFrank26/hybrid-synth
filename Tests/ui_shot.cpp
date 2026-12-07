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
    ed->setSize(1480, 864);
    juce::String dir(argc > 1 ? argv[1] : "/tmp");
    snap(*ed, dir + "/shot0.png");
    if (auto* h = dynamic_cast<HybridEditor*>(ed.get())) { h->showBrowser(true); snap(*ed, dir + "/shot1.png"); }
    ed.reset();
    return 0;
}
