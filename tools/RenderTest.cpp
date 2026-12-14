// Prueba offline: carga el VST3 compilado, pasa una "voz" sintética por cada preset,
// revisa NaN/Inf, niveles y cola, mide CPU, prueba guardado/carga de estado y saca captura de la UI.
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>
#include <random>

static juce::AudioBuffer<float> makeVoice (double fs, double seconds, double tailSeconds)
{
    const int n = (int) (fs * (seconds + tailSeconds));
    juce::AudioBuffer<float> b (1, n);
    b.clear();
    auto* d = b.getWritePointer (0);
    std::mt19937 rng (7);
    std::uniform_real_distribution<float> uni (-1.0f, 1.0f);

    double phase = 0.0;
    // Tres formantes de una "a" abierta
    struct BP { double f, q; double z1 = 0, z2 = 0; } fm[3] = { { 750, 6 }, { 1200, 8 }, { 2600, 10 } };
    const int voiced = (int) (fs * seconds);
    for (int i = 0; i < voiced; ++i)
    {
        const double t = i / fs;
        const double phrase = std::fmod (t, 1.6);
        const double env = phrase < 1.1 ? std::sin (juce::MathConstants<double>::pi * phrase / 1.1) : 0.0;
        const double f0 = 150.0 + 60.0 * std::sin (t * 1.3) + 4.0 * std::sin (t * 2 * 3.14159 * 5.5);
        phase += f0 / fs; phase -= std::floor (phase);
        double src = 2.0 * phase - 1.0;
        double y = 0.0;
        for (auto& f : fm)
        {
            const double w = 2 * 3.14159265 * f.f / fs, a = std::sin (w) / (2 * f.q), c = std::cos (w), a0 = 1 + a;
            const double out = (a / a0) * src + f.z1;
            f.z1 = 0.0 * src - (-2 * c / a0) * out + f.z2;
            f.z2 = (-a / a0) * src - ((1 - a) / a0) * out;
            y += out;
        }
        // "s" al final de cada frase
        const double sib = (phrase > 1.0 && phrase < 1.12) ? 0.08 * uni (rng) : 0.0;
        d[i] = (float) (0.5 * env * y + sib);
    }
    return b;
}

int main (int argc, char** argv)
{
    if (argc < 3) { std::printf ("uso: VocalDarkSideTest <VocalDarkSide.vst3> <dir salida> [voz.wav]\n"); return 1; }
    juce::ScopedJuceInitialiser_GUI gui;

    const juce::File outDir (argv[2]);
    outDir.createDirectory();

    juce::VST3PluginFormat fmt;
    juce::OwnedArray<juce::PluginDescription> types;
    fmt.findAllTypesForFile (types, argv[1]);
    if (types.isEmpty()) { std::printf ("No se encontró el plugin\n"); return 1; }

    const double fs = 48000.0;
    const int block = 256;
    juce::String err;
    auto plugin = fmt.createInstanceFromDescription (*types[0], fs, block, err);
    if (plugin == nullptr) { std::printf ("Error: %s\n", err.toRawUTF8()); return 1; }
    std::printf ("Cargado: %s  (%d parámetros, %d programas)\n", plugin->getName().toRawUTF8(),
                 plugin->getParameters().size(), plugin->getNumPrograms());

    // Layouts
    {
        juce::AudioProcessor::BusesLayout monoStereo;
        monoStereo.inputBuses.add (juce::AudioChannelSet::mono());
        monoStereo.outputBuses.add (juce::AudioChannelSet::stereo());
        std::printf ("Layout mono->estéreo soportado: %s\n", plugin->checkBusesLayoutSupported (monoStereo) ? "sí" : "no");
    }

    plugin->prepareToPlay (fs, block);
    auto voice = makeVoice (fs, 6.4, 5.0);
    int voicedEnd = (int) (fs * 6.4);

    // Opcional: usar una voz real (se suma a mono; debe estar a 48 kHz) y agregar 5 s de cola
    const bool externalVoice = argc >= 4;
    if (externalVoice)
    {
        juce::AudioFormatManager fm;
        fm.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (juce::File (argv[3])));
        if (reader == nullptr || std::abs (reader->sampleRate - fs) > 1.0) { std::printf ("No se pudo leer la voz (¿48 kHz?)\n"); return 1; }
        voicedEnd = (int) reader->lengthInSamples;
        juce::AudioBuffer<float> tmp ((int) reader->numChannels, voicedEnd);
        reader->read (&tmp, 0, voicedEnd, 0, true, true);
        voice.setSize (1, voicedEnd + (int) (fs * 5.0));
        voice.clear();
        for (int c = 0; c < tmp.getNumChannels(); ++c)
            voice.addFrom (0, 0, tmp, c, 0, voicedEnd, 1.0f / (float) tmp.getNumChannels());
    }
    const int total = voice.getNumSamples();

    juce::WavAudioFormat wav;
    bool allOk = true;

    std::printf ("\n%-42s %8s %8s %9s %9s %7s\n", "preset", "pico dB", "rms dB", "cola dB", "ancho", "CPU x");
    for (int prog = 0; prog < plugin->getNumPrograms(); ++prog)
    {
        plugin->setCurrentProgram (prog);
        plugin->reset();
        // Dejar que el host aplique los parámetros
        juce::MessageManager::getInstance()->runDispatchLoopUntil (20);

        juce::AudioBuffer<float> out (2, total);
        juce::MidiBuffer midi;
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        for (int pos = 0; pos < total; pos += block)
        {
            const int n = std::min (block, total - pos);
            juce::AudioBuffer<float> io (2, n);
            io.copyFrom (0, 0, voice, 0, pos, n);
            io.copyFrom (1, 0, voice, 0, pos, n);
            plugin->processBlock (io, midi);
            out.copyFrom (0, pos, io, 0, 0, n);
            out.copyFrom (1, pos, io, 1, 0, n);
        }
        const double elapsed = (juce::Time::getMillisecondCounterHiRes() - t0) / 1000.0;

        bool finite = true;
        double peak = 0, sum = 0, tail = 0, side = 0, mid = 0;
        for (int i = 0; i < total; ++i)
        {
            const float l = out.getSample (0, i), r = out.getSample (1, i);
            if (! std::isfinite (l) || ! std::isfinite (r)) { finite = false; break; }
            peak = std::max (peak, (double) std::max (std::abs (l), std::abs (r)));
            if (i < voicedEnd) { sum += 0.5 * (l * l + r * r); side += (l - r) * (l - r); mid += (l + r) * (l + r); }
            if (i > total - (int) fs) tail = std::max (tail, (double) std::abs (l));
        }
        const double rms = std::sqrt (sum / voicedEnd);
        const double width = std::sqrt (side / std::max (mid, 1e-12));
        const double cpu = (total / fs) / std::max (elapsed, 1e-9);
        const bool ok = finite && peak < 4.0;
        allOk &= ok;

        std::printf ("%-42s %8.1f %8.1f %9.1f %9.2f %7.0f %s\n",
                     plugin->getProgramName (prog).substring (0, 42).toRawUTF8(),
                     juce::Decibels::gainToDecibels (peak, -120.0), juce::Decibels::gainToDecibels (rms, -120.0),
                     juce::Decibels::gainToDecibels (tail, -120.0), width, cpu, ok ? "" : "  <-- FALLA");

        auto name = juce::File::createLegalFileName (plugin->getProgramName (prog)).replaceCharacter (' ', '_');
        auto f = outDir.getChildFile (juce::String (prog).paddedLeft ('0', 2) + "_" + name + ".wav");
        f.deleteFile();
        if (auto os = f.createOutputStream())
            if (auto w = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (os.get(), fs, 2, 24, {}, 0)))
            {
                os.release();
                w->writeFromAudioSampleBuffer (out, 0, total);
            }
    }

    // Entrada seca de referencia
    {
        auto f = outDir.getChildFile ("00_DRY_input.wav");
        f.deleteFile();
        if (auto os = f.createOutputStream())
            if (auto w = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (os.get(), fs, 1, 24, {}, 0)))
            {
                os.release();
                w->writeFromAudioSampleBuffer (voice, 0, total);
            }
    }

    // Estado: guardar en un preset, cambiar a otro, restaurar y comparar parámetros
    {
        plugin->setCurrentProgram (4);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
        juce::MemoryBlock state;
        plugin->getStateInformation (state);
        juce::Array<float> before;
        for (auto* p : plugin->getParameters()) before.add (p->getValue());
        plugin->setCurrentProgram (11);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
        plugin->setStateInformation (state.getData(), (int) state.getSize());
        juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
        int diffs = 0;
        for (int i = 0; i < plugin->getParameters().size(); ++i)
            if (std::abs (plugin->getParameters()[i]->getValue() - before[i]) > 1.0e-4f) ++diffs;
        std::printf ("\nGuardar/restaurar estado: %s (%d diferencias)\n", diffs == 0 ? "OK" : "FALLA", diffs);
        allOk &= diffs == 0;
    }

    // Captura de la interfaz (solo con la voz sintética)
    for (int prog : externalVoice ? std::initializer_list<int> {} : std::initializer_list<int> { 1, 9 })
    {
        plugin->setCurrentProgram (prog);
        if (auto* ed = plugin->createEditorIfNeeded())
        {
            juce::MessageManager::getInstance()->runDispatchLoopUntil (300);
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
            juce::PNGImageFormat png;
            auto f = outDir.getChildFile ("ui_" + juce::String (prog) + ".png");
            f.deleteFile();
            if (auto os = f.createOutputStream()) png.writeImageToStream (img, *os);
            std::printf ("Captura UI: %s (%dx%d)\n", f.getFullPathName().toRawUTF8(), ed->getWidth(), ed->getHeight());
            delete ed;
        }
    }

    plugin->releaseResources();
    plugin.reset();
    std::printf ("\nResultado: %s\n", allOk ? "TODO OK" : "HAY FALLAS");
    return allOk ? 0 : 2;
}
