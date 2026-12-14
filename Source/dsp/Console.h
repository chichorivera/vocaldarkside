#pragma once
#include <juce_dsp/juce_dsp.h>
#include "Biquad.h"
#include <cmath>

namespace mv
{
// Preamp y consola de estudio de los 70:
//  - Drive: cuánto se empuja la entrada (0 a +18 dB) contra la saturación. La ganancia se compensa,
//    así que la señal baja sale al mismo nivel y lo que cambia es cuánto "colorean" los picos.
//  - Carácter: de válvula (asimétrica, armónicos pares, suave) a transistor (simétrica, impares,
//    con más mordida), como las consolas de transistores de la época.
//  - Warmth: engorda los graves y los medios bajos y suaviza los agudos.
// La saturación trabaja con sobremuestreo 2x para no generar aliasing en las sibilantes.
class Console
{
public:
    void prepare (double sampleRate, int maxBlock)
    {
        fs = sampleRate;
        chunk = juce::jmax (16, maxBlock);
        oversampling.initProcessing ((size_t) chunk);
        dirty = true;
        reset();
    }

    void reset()
    {
        oversampling.reset();
        for (auto* f : { &lowShelf, &lowMid, &highShelf })
            f->reset();
        dcInL = dcInR = dcOutL = dcOutR = 0.0f;
    }

    void set (float drivePercent, float characterPercent, float warmthPercent)
    {
        drive = juce::jlimit (0.0f, 1.0f, drivePercent / 100.0f);
        character = juce::jlimit (0.0f, 1.0f, characterPercent / 100.0f);
        const float w = juce::jlimit (0.0f, 1.0f, warmthPercent / 100.0f);
        if (dirty || w != warmth)
        {
            warmth = w;
            dirty = false;
            lowShelf.set (bq::lowShelf (fs, 110.0, 2.5 * w));
            lowMid.set (bq::peak (fs, 260.0, 0.8, 1.0 * w));
            highShelf.set (bq::highShelf (fs, 7000.0, -3.5 * w));
        }
    }

    void process (float* L, float* R, int n) noexcept
    {
        for (int start = 0; start < n; start += chunk)
            processChunk (L + start, R + start, juce::jmin (chunk, n - start));
    }

private:
    void processChunk (float* L, float* R, int n) noexcept
    {
        float* channels[] { L, R };
        juce::dsp::AudioBlock<float> block (channels, 2, (size_t) n);
        auto up = oversampling.processSamplesUp (block);

        const float pre = juce::Decibels::decibelsToGain (drive * 18.0f);
        const float post = 1.0f / pre;
        // Válvula tipo triodo: la mitad positiva casi no comprime (techo alto) y la negativa sí (techo
        // bajo). Esa asimetría es la que da armónicos pares. Ambas mitades tienen pendiente 1 en el cero.
        constexpr float posCeil = 3.0f, negCeil = 0.9f;

        for (size_t ch = 0; ch < up.getNumChannels(); ++ch)
        {
            float* x = up.getChannelPointer (ch);
            for (size_t i = 0; i < up.getNumSamples(); ++i)
            {
                const float in = x[i] * pre;
                const float valve = in >= 0.0f ? posCeil * std::tanh (in / posCeil) : negCeil * std::tanh (in / negCeil);
                const float transistor = in / std::pow (1.0f + std::pow (std::abs (in), 2.5f), 0.4f);
                x[i] = (valve + character * (transistor - valve)) * post;
            }
        }

        oversampling.processSamplesDown (block);

        // Bloqueo de DC (la válvula asimétrica genera un pequeño offset) y color de la consola
        const float dcCoeff = 1.0f - (float) (2.0 * juce::MathConstants<double>::pi * 8.0 / fs);
        for (int i = 0; i < n; ++i)
        {
            float l = L[i], r = R[i];
            const float ol = l - dcInL + dcCoeff * dcOutL;  dcInL = l; dcOutL = ol;
            const float orr = r - dcInR + dcCoeff * dcOutR; dcInR = r; dcOutR = orr;
            l = ol; r = orr;
            lowShelf.process (l, r);
            lowMid.process (l, r);
            highShelf.process (l, r);
            L[i] = l; R[i] = r;
        }
    }

    double fs = 44100.0;
    int chunk = 512;
    float drive = 0.35f, character = 0.3f, warmth = -1.0f;
    bool dirty = true;
    float dcInL = 0, dcInR = 0, dcOutL = 0, dcOutR = 0;
    StereoBiquad lowShelf, lowMid, highShelf;
    juce::dsp::Oversampling<float> oversampling { 2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false };
};
} // namespace mv
