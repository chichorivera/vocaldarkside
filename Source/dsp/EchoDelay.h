#pragma once
#include <juce_dsp/juce_dsp.h>
#include "Biquad.h"

namespace mv
{
// Delay estilo cinta: filtros en la realimentación, saturación suave, wow/flutter y ping-pong.
// Devuelve solo la señal húmeda.
class EchoDelay
{
public:
    void prepare (double sampleRate, int maxBlock)
    {
        fs = sampleRate;
        juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) maxBlock, 2 };
        line.prepare (spec);
        line.setMaximumDelayInSamples ((int) (2.6 * sampleRate));
        delaySmoothed.reset (sampleRate, 0.25);   // cambios de tiempo con efecto de "cinta"
        delaySmoothed.setCurrentAndTargetValue (0.375 * sampleRate);
        reset();
    }

    void reset()
    {
        line.reset();
        hp.reset(); lp.reset();
        fbL = fbR = 0.0f;
        wowPhase = flutterPhase = 0.0;
        firstSet = true;
    }

    void set (float timeMs, float feedbackPercent, float lowCut, float highCut, float modPercent, bool pingPong)
    {
        const double target = std::clamp ((double) timeMs, 1.0, 2500.0) * 0.001 * fs;
        if (firstSet) { delaySmoothed.setCurrentAndTargetValue (target); firstSet = false; }
        else          delaySmoothed.setTargetValue (target);

        feedback = std::clamp (feedbackPercent / 100.0f, 0.0f, 0.95f);
        mod = std::clamp (modPercent / 100.0f, 0.0f, 1.0f);
        pp = pingPong;

        if (lowCut != lastLow || highCut != lastHigh)
        {
            hp.set (bq::highPass (fs, lowCut));
            lp.set (bq::lowPass (fs, highCut));
            lastLow = lowCut; lastHigh = highCut;
        }
    }

    void process (const float* inL, const float* inR, float* outL, float* outR, int n) noexcept
    {
        const double wowInc = 2.0 * juce::MathConstants<double>::pi * 0.55 / fs;
        const double flutInc = 2.0 * juce::MathConstants<double>::pi * 6.3 / fs;
        const double wowDepth = mod * 0.0025 * fs;     // hasta 2.5 ms
        const double flutDepth = mod * 0.00015 * fs;

        for (int i = 0; i < n; ++i)
        {
            const double d = delaySmoothed.getNextValue()
                           + wowDepth * std::sin (wowPhase) + flutDepth * std::sin (flutterPhase);
            wowPhase += wowInc; flutterPhase += flutInc;
            if (wowPhase > 6.283185307) wowPhase -= 6.283185307;
            if (flutterPhase > 6.283185307) flutterPhase -= 6.283185307;

            const float dd = (float) std::max (d, 2.0);
            float rL = line.popSample (0, dd);
            float rR = line.popSample (1, dd);

            // Coloración de cada repetición
            hp.process (rL, rR);
            lp.process (rL, rR);

            float wL, wR;
            if (pp)
            {
                const float mono = 0.5f * (inL[i] + inR[i]);
                wL = mono + feedback * rR;
                wR = feedback * rL;
            }
            else
            {
                wL = inL[i] + feedback * rL;
                wR = inR[i] + feedback * rR;
            }

            // Saturación suave en el lazo: las repeticiones no se disparan
            line.pushSample (0, softClip (wL));
            line.pushSample (1, softClip (wR));

            outL[i] = rL;
            outR[i] = rR;
        }
    }

private:
    static inline float softClip (float x) noexcept
    {
        if (x > 1.5f) return 1.0f;
        if (x < -1.5f) return -1.0f;
        return x - (4.0f / 27.0f) * x * x * x;
    }

    double fs = 44100.0;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> line { 4096 };
    juce::SmoothedValue<double, juce::ValueSmoothingTypes::Linear> delaySmoothed;
    StereoBiquad hp, lp;
    float feedback = 0.3f, mod = 0.0f, fbL = 0.0f, fbR = 0.0f;
    float lastLow = -1.0f, lastHigh = -1.0f;
    bool pp = false, firstSet = true;
    double wowPhase = 0.0, flutterPhase = 0.0;
};
} // namespace mv
