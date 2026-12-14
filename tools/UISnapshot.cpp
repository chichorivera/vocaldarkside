// Captura la interfaz del plugin a PNG (para revisar el diseño sin DAW)
#include "../Source/PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File outDir (argc > 1 ? argv[1] : "/tmp");
    VocalDarkSideAudioProcessor proc;
    for (int prog : { 1, 4, 11 })
    {
        proc.setCurrentProgram (prog);
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        ed->setVisible (true);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (200);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
        auto f = outDir.getChildFile ("ui_" + juce::String (prog) + ".png");
        f.deleteFile();
        juce::PNGImageFormat png;
        if (auto os = f.createOutputStream()) png.writeImageToStream (img, *os);
        std::printf ("%s\n", f.getFullPathName().toRawUTF8());
    }
    return 0;
}
