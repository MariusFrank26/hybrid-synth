#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
int main(int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    HybridProcessor p;
    std::unique_ptr<juce::AudioProcessorEditor> ed(p.createEditor());
    ed->setSize(1480, 786);
    for (int m = 0; m < 3; ++m)
    {
        auto* par = p.apvts.getParameter("ped_mode");
        par->setValueNotifyingHost(par->convertTo0to1((float) m));
        juce::MessageManager::getInstance()->runDispatchLoopUntil(150);
        auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f);
        juce::File f(juce::String(argc > 1 ? argv[1] : "/tmp") + "/shot" + juce::String(m) + ".png");
        juce::FileOutputStream o(f); o.setPosition(0); o.truncate();
        juce::PNGImageFormat().writeImageToStream(img, o);
    }
    ed.reset();
    return 0;
}
