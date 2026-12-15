// Captura la interfaz del plugin a PNG (para revisar el diseño sin DAW).
// Uso: VocalDarkSideUISnap <dir salida> [ancho para la captura sin scroll]
// Antes de cada captura pasa una voz sintética por el plugin para que la cabecera muestre la forma de onda.
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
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

template <typename T>
static T* findChild (juce::Component& c)
{
    if (auto* t = dynamic_cast<T*> (&c)) return t;
    for (auto* ch : c.getChildren())
        if (auto* t = findChild<T> (*ch)) return t;
    return nullptr;
}

// Arrastra sobre el visor estéreo del doubler y comprueba que mueve la Separación
static bool testSpreadDrag (VocalDarkSideAudioProcessor& proc)
{
    proc.setCurrentProgram (0);
    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
    ed->setVisible (true);
    auto* view = findChild<StereoSpreadView> (*ed);
    if (view == nullptr) { std::printf ("visor estéreo no encontrado\n"); return false; }

    auto src = juce::Desktop::getInstance().getMainMouseSource();
    const auto now = juce::Time::getCurrentTime();
    auto ev = [&] (float x, int clicks = 1)
    {
        const juce::Point<float> pos (x, (float) view->getHeight() * 0.5f);
        return juce::MouseEvent (src, pos, juce::ModifierKeys::leftButtonModifier, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                 view, view, now, pos, now, clicks, false);
    };
    auto sep = [&] { return proc.apvts.getRawParameterValue (ParamID::dblSep)->load(); };

    // La pista va de x+26 a w-26 (6 de margen + 20); centro en w/2
    const float w = (float) view->getWidth(), mid = w * 0.5f, half = (w - 52.0f) * 0.5f;
    view->mouseDown (ev (mid + half * 0.1f));
    view->mouseDrag (ev (mid + half * 0.5f));
    view->mouseUp (ev (mid + half * 0.5f));
    juce::MessageManager::getInstance()->runDispatchLoopUntil (50);
    const float a = sep();
    view->mouseDown (ev (mid - half * 1.3f));   // fuera de la pista a la izquierda: tope en 100
    view->mouseUp (ev (mid - half * 1.3f));
    const float b = sep();
    view->mouseDoubleClick (ev (mid, 2));
    const float c = sep();
    const float def = proc.apvts.getParameter (ParamID::dblSep)->convertFrom0to1 (proc.apvts.getParameter (ParamID::dblSep)->getDefaultValue());
    const bool ok = std::abs (a - 50.0f) < 1.5f && std::abs (b - 100.0f) < 0.01f && std::abs (c - def) < 0.01f;
    std::printf ("Arrastre en el visor estéreo: 50%% -> %.1f, borde -> %.1f, doble clic -> %.1f (defecto %.1f): %s\n",
                 a, b, c, def, ok ? "OK" : "FALLA");
    return ok;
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
    return testSpreadDrag (proc) ? 0 : 1;
}
