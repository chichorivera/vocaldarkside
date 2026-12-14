#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include "Biquad.h"
#include <vector>
#include <cmath>

namespace mv
{
// Grabadora de cinta de los 70 (la voz "grabada" y vuelta a reproducir):
//  - Saturación con pre/de-énfasis: los agudos saturan antes que los graves, como en la cinta.
//  - Head bump: realce de graves en una frecuencia que depende de la velocidad, con caída por debajo.
//  - Pérdida de agudos según la velocidad (7.5, 15 o 30 ips).
//  - Wow (lento) y flutter (rápido): pequeñas variaciones de velocidad, iguales en L y R.
// El wow necesita leer de una línea de retardo, así que la máquina retrasa la señal una cantidad fija
// (latencySamples) esté encendida o no: el plugin la informa al host y la latencia nunca cambia.
class TapeMachine
{
public:
    static constexpr double baseDelayMs = 1.5;

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        latency = (int) std::round (baseDelayMs * 0.001 * fs);
        int size = 1;
        while (size < latency * 2 + 8) size <<= 1;
        bufL.assign ((size_t) size, 0.0f);
        bufR.assign ((size_t) size, 0.0f);
        mask = size - 1;
        dirty = true;
        reset();
    }

    int latencySamples() const noexcept { return latency; }

    void reset()
    {
        std::fill (bufL.begin(), bufL.end(), 0.0f);
        std::fill (bufR.begin(), bufR.end(), 0.0f);
        writePos = 0;
        for (auto* f : { &preEmph, &deEmph, &bump, &lowCut, &hfLoss })
            f->reset();
        wowPhase = flutterPhase = flutter2Phase = 0.0;
        driftState = driftTarget = 0.0f;
        driftCounter = 0;
    }

    // speedIndex: 0 = 7.5 ips, 1 = 15 ips, 2 = 30 ips
    void set (int speedIndex, float drivePercent, float bumpPercent, float wowPercent, float flutterPercent)
    {
        drive   = juce::jlimit (0.0f, 1.0f, drivePercent / 100.0f);
        wow     = juce::jlimit (0.0f, 1.0f, wowPercent / 100.0f);
        flutter = juce::jlimit (0.0f, 1.0f, flutterPercent / 100.0f);
        const float b = juce::jlimit (0.0f, 1.0f, bumpPercent / 100.0f);
        speedIndex = juce::jlimit (0, 2, speedIndex);

        if (dirty || speedIndex != speed || b != bumpAmount)
        {
            dirty = false;
            speed = speedIndex;
            bumpAmount = b;
            static constexpr double bumpHz[] { 48.0, 75.0, 110.0 };
            static constexpr double hfHz[]   { 10000.0, 16000.0, 21000.0 };
            static constexpr double emphHz[] { 2500.0, 3500.0, 5000.0 };
            bump.set (bq::peak (fs, bumpHz[speed], 1.0, 3.0 * b));
            lowCut.set (bq::highPass (fs, bumpHz[speed] * 0.4, 0.7));
            hfLoss.set (bq::lowPass (fs, hfHz[speed], 0.6));
            preEmph.set (bq::highShelf (fs, emphHz[speed], 6.0));
            deEmph.set (bq::highShelf (fs, emphHz[speed], -6.0));
        }
    }

    // active = false: solo retrasa la señal (misma latencia que encendida)
    void process (float* L, float* R, int n, bool active) noexcept
    {
        if (! active)
        {
            for (int i = 0; i < n; ++i)
            {
                bufL[(size_t) writePos] = L[i];
                bufR[(size_t) writePos] = R[i];
                L[i] = bufL[(size_t) ((writePos - latency) & mask)];
                R[i] = bufR[(size_t) ((writePos - latency) & mask)];
                writePos = (writePos + 1) & mask;
            }
            return;
        }

        const float k = juce::Decibels::decibelsToGain (drive * 15.0f);
        const float invK = 1.0f / k;
        const double twoPi = juce::MathConstants<double>::twoPi;
        const double wowInc = twoPi * 0.55 / fs, flutInc = twoPi * 6.5 / fs, flut2Inc = twoPi * 11.3 / fs;
        const double wowDepth = wow * 0.0006 * fs;          // hasta ±0,6 ms (~0,2 % de velocidad)
        const double flutDepth = flutter * 0.00004 * fs;    // hasta ±0,04 ms
        juce::Random& rng = random;

        for (int i = 0; i < n; ++i)
        {
            float l = L[i], r = R[i];

            // Grabación: pre-énfasis -> cinta -> de-énfasis
            preEmph.process (l, r);
            l = std::tanh (l * k) * invK;
            r = std::tanh (r * k) * invK;
            deEmph.process (l, r);

            // Reproducción: head bump, caída de graves y pérdida de agudos
            bump.process (l, r);
            lowCut.process (l, r);
            hfLoss.process (l, r);

            bufL[(size_t) writePos] = l;
            bufR[(size_t) writePos] = r;

            // Deriva aleatoria lenta que hace que el wow no suene a LFO perfecto
            if (--driftCounter <= 0)
            {
                driftCounter = (int) (fs * 0.25);
                driftTarget = rng.nextFloat() * 2.0f - 1.0f;
            }
            driftState += (driftTarget - driftState) * 0.00005f;

            const double mod = wowDepth * (0.75 * std::sin (wowPhase) + 0.25 * driftState)
                             + flutDepth * (0.7 * std::sin (flutterPhase) + 0.3 * std::sin (flutter2Phase));
            wowPhase += wowInc;           if (wowPhase > twoPi) wowPhase -= twoPi;
            flutterPhase += flutInc;      if (flutterPhase > twoPi) flutterPhase -= twoPi;
            flutter2Phase += flut2Inc;    if (flutter2Phase > twoPi) flutter2Phase -= twoPi;

            const double d = juce::jlimit (2.0, (double) (mask - 4), (double) latency + mod);
            L[i] = readAt (bufL, d);
            R[i] = readAt (bufR, d);
            writePos = (writePos + 1) & mask;
        }
    }

private:
    float readAt (const std::vector<float>& buf, double delaySamples) const noexcept
    {
        const double pos = (double) writePos - delaySamples;
        const double fl = std::floor (pos);
        const float f = (float) (pos - fl);
        const int i = (int) fl;
        const float y0 = buf[(size_t) ((i - 1) & mask)], y1 = buf[(size_t) (i & mask)];
        const float y2 = buf[(size_t) ((i + 1) & mask)], y3 = buf[(size_t) ((i + 2) & mask)];
        const float c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * f + c2) * f + c1) * f + y1;
    }

    double fs = 44100.0;
    int latency = 66, mask = 0, writePos = 0;
    std::vector<float> bufL, bufR;
    StereoBiquad preEmph, deEmph, bump, lowCut, hfLoss;
    int speed = 1;
    float drive = 0.4f, bumpAmount = -1.0f, wow = 0.15f, flutter = 0.1f;
    bool dirty = true;
    double wowPhase = 0.0, flutterPhase = 0.0, flutter2Phase = 0.0;
    float driftState = 0.0f, driftTarget = 0.0f;
    int driftCounter = 0;
    juce::Random random { 1234 };
};
} // namespace mv
