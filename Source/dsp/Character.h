#pragma once
#include <juce_dsp/juce_dsp.h>
#include <cmath>

namespace mv
{
// Sección "carácter":
//  - Saturación tipo cinta (tanh asimétrico, ganancia unitaria en señal baja, bloqueo de DC)
//  - ADT: doblaje artificial con dos copias retrasadas y moduladas lentamente, abiertas en estéreo,
//    a la manera del Artificial Double Tracking de Abbey Road.
class Character
{
public:
    void prepare (double sampleRate, int maxBlock)
    {
        fs = sampleRate;
        juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) maxBlock, 2 };
        adt.prepare (spec);
        adt.setMaximumDelayInSamples ((int) (0.12 * sampleRate));
        reset();
    }

    void reset()
    {
        adt.reset();
        dcInL = dcInR = dcOutL = dcOutR = 0.0f;
        phaseA = 0.0; phaseB = 0.37;
    }

    void set (float drivePercent, float adtMixPercent, float adtTimeMs, float adtDepthPercent, float adtWidthPercent)
    {
        drive    = std::clamp (drivePercent / 100.0f, 0.0f, 1.0f);
        adtMix   = std::clamp (adtMixPercent / 100.0f, 0.0f, 1.0f);
        adtTime  = adtTimeMs;
        adtDepth = std::clamp (adtDepthPercent / 100.0f, 0.0f, 1.0f);
        adtWidth = std::clamp (adtWidthPercent / 100.0f, 0.0f, 1.0f);
    }

    void process (float* L, float* R, int n) noexcept
    {
        if (drive > 0.001f)
            saturate (L, R, n);

        if (adtMix > 0.001f)
            doubleTrack (L, R, n);
    }

private:
    void saturate (float* L, float* R, int n) noexcept
    {
        const float k = 1.0f + drive * 5.0f;               // cuánto empuja la "cinta"
        constexpr float bias = 0.12f;                        // asimetría -> armónicos pares
        const float tb = std::tanh (bias);
        const float norm = 1.0f / (k * (1.0f - tb * tb));    // ganancia unitaria en señal baja
        const float wet = 0.35f + 0.65f * drive;
        const float dcCoeff = 1.0f - (float) (2.0 * juce::MathConstants<double>::pi * 10.0 / fs);

        for (int i = 0; i < n; ++i)
        {
            const float sl = (std::tanh (k * L[i] + bias) - tb) * norm;
            const float sr = (std::tanh (k * R[i] + bias) - tb) * norm;
            float yl = L[i] + wet * (sl - L[i]);
            float yr = R[i] + wet * (sr - R[i]);

            // Bloqueo de DC (la asimetría genera un pequeño offset)
            const float ol = yl - dcInL + dcCoeff * dcOutL; dcInL = yl; dcOutL = ol;
            const float orr = yr - dcInR + dcCoeff * dcOutR; dcInR = yr; dcOutR = orr;
            L[i] = ol; R[i] = orr;
        }
    }

    void doubleTrack (float* L, float* R, int n) noexcept
    {
        const double base = adtTime * 0.001 * fs;
        const double depth = adtDepth * 0.004 * fs;          // hasta ±4 ms de deriva
        const double incA = 2.0 * juce::MathConstants<double>::pi * 0.43 / fs;
        const double incB = 2.0 * juce::MathConstants<double>::pi * 0.61 / fs;
        const double incC = 2.0 * juce::MathConstants<double>::pi * 0.17 / fs;

        // Paneo de las dos copias: con ancho 0 quedan al centro
        const float panA = 0.5f - 0.5f * adtWidth;   // copia A hacia la izquierda
        const float panB = 0.5f + 0.5f * adtWidth;   // copia B hacia la derecha
        const float aL = std::cos (panA * juce::MathConstants<float>::halfPi);
        const float aR = std::sin (panA * juce::MathConstants<float>::halfPi);
        const float bL = std::cos (panB * juce::MathConstants<float>::halfPi);
        const float bR = std::sin (panB * juce::MathConstants<float>::halfPi);
        const float level = adtMix * 0.8f;

        for (int i = 0; i < n; ++i)
        {
            const float mono = 0.5f * (L[i] + R[i]);
            adt.pushSample (0, mono);
            adt.pushSample (1, mono);

            // Dos LFO lentos superpuestos para que la deriva no suene periódica
            const double slow = std::sin (phaseC);
            const double dA = base + depth * (0.7 * std::sin (phaseA) + 0.3 * slow);
            const double dB = base * 1.31 + depth * (0.7 * std::sin (phaseB) - 0.3 * slow);
            phaseA += incA; phaseB += incB; phaseC += incC;
            if (phaseA > 6.283185307) phaseA -= 6.283185307;
            if (phaseB > 6.283185307) phaseB -= 6.283185307;
            if (phaseC > 6.283185307) phaseC -= 6.283185307;

            const float a = adt.popSample (0, (float) std::max (dA, 1.0));
            const float b = adt.popSample (1, (float) std::max (dB, 1.0));

            L[i] += level * (a * aL + b * bL);
            R[i] += level * (a * aR + b * bR);
        }
    }

    double fs = 44100.0;
    float drive = 0.0f, adtMix = 0.0f, adtTime = 20.0f, adtDepth = 0.3f, adtWidth = 0.7f;
    float dcInL = 0, dcInR = 0, dcOutL = 0, dcOutR = 0;
    double phaseA = 0.0, phaseB = 0.37, phaseC = 0.0;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> adt { 8192 };
};
} // namespace mv
