// Captura la interfaz del plugin a PNG (para revisar el diseño sin DAW).
// Uso: VocalDarkSideUISnap <dir salida> [ancho para la captura sin scroll]
// Antes de cada captura pasa una voz sintética por el plugin para que la cabecera muestre la forma de onda.
#include "../Source/PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>

static void feedSyntheticVoice (VocalDarkSideAudioProcessor& proc, double seconds)
{
    constexpr double sr = 48000.0;
    constexpr int block = 512;
    proc.setPlayConfigDetails (2, 2, sr, block);
    proc.prepareToPlay (sr, block);

    juce::AudioBuffer<float> buf (2, block);
    juce::MidiBuffer midi;
    double t = 0.0;
    for (int done = 0; done < (int) (seconds * sr); done += block)
    {
        for (int i = 0; i < block; ++i, t += 1.0 / sr)
        {
            // Vocal "a" a ~180 Hz con vibrato y sílabas de 3 Hz
            const double f0 = 180.0 * (1.0 + 0.01 * std::sin (2.0 * juce::MathConstants<double>::pi * 5.5 * t));
            const double ph = 2.0 * juce::MathConstants<double>::pi * f0 * t;
            double v = 0.0;
            for (int h = 1; h <= 12; ++h)
                v += std::sin (ph * h) / (h * (h < 5 ? 1.0 : 2.0));
            const double syll = std::pow (std::sin (juce::MathConstants<double>::pi * 3.0 * t), 2.0);
            const float s = (float) (0.35 * v * syll);
            buf.setSample (0, i, s);
            buf.setSample (1, i, s);
        }
        proc.processBlock (buf, midi);
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File outDir (argc > 1 ? argv[1] : "/tmp");
    VocalDarkSideAudioProcessor proc;
    for (int prog : { 1, 12, 16, 17 })
    {
        proc.setCurrentProgram (prog);
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        ed->setVisible (true);
        feedSyntheticVoice (proc, 1.6);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (60);   // pocos cuadros: así la onda no se vacía antes de la captura
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
        auto f = outDir.getChildFile ("ui_" + juce::String (prog) + ".png");
        f.deleteFile();
        juce::PNGImageFormat png;
        if (auto os = f.createOutputStream()) png.writeImageToStream (img, *os);
        std::printf ("%s\n", f.getFullPathName().toRawUTF8());

        // Versión ancha, con todos los módulos a la vista (sin scroll), para el README
        if (argc > 2)
        {
            ed->setSize (argv[2] == nullptr ? ed->getWidth() : juce::String (argv[2]).getIntValue(), ed->getHeight());
            auto wide = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
            auto fw = outDir.getChildFile ("ui_" + juce::String (prog) + "_wide.png");
            fw.deleteFile();
            if (auto os = fw.createOutputStream()) png.writeImageToStream (wide, *os);
            std::printf ("%s\n", fw.getFullPathName().toRawUTF8());
        }
    }
    return 0;
}
