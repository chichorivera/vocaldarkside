#pragma once
#include "Biquad.h"

namespace mv
{
// EQ de voz: pasa-altos (12/24 dB/oct), low shelf, dos bandas paramétricas y high shelf.
class VocalEQ
{
public:
    struct Settings
    {
        float hpfFreq = 80.0f;  bool hpfSteep = false;
        float lowFreq = 150.0f, lowGain = 0.0f;
        float lmFreq = 400.0f,  lmGain = 0.0f, lmQ = 1.0f;
        float hmFreq = 3000.0f, hmGain = 0.0f, hmQ = 1.0f;
        float highFreq = 10000.0f, highGain = 0.0f;
    };

    void prepare (double sampleRate) { fs = sampleRate; reset(); dirty = true; }

    void reset()
    {
        for (auto* f : { &hpf1, &hpf2, &low, &lm, &hm, &high })
            f->reset();
    }

    void set (const Settings& s)
    {
        if (! dirty && same (s, current))
            return;

        current = s;
        dirty = false;

        // Para 24 dB/oct: dos secciones Butterworth de 4º orden (Q 0.541 y 1.307)
        if (s.hpfSteep)
        {
            hpf1.set (bq::highPass (fs, s.hpfFreq, 0.5412));
            hpf2.set (bq::highPass (fs, s.hpfFreq, 1.3066));
        }
        else
        {
            hpf1.set (bq::highPass (fs, s.hpfFreq, 0.7071));
        }

        low.set  (bq::lowShelf  (fs, s.lowFreq,  s.lowGain));
        lm.set   (bq::peak      (fs, s.lmFreq,   s.lmQ, s.lmGain));
        hm.set   (bq::peak      (fs, s.hmFreq,   s.hmQ, s.hmGain));
        high.set (bq::highShelf (fs, s.highFreq, s.highGain));
    }

    void process (float* L, float* R, int n) noexcept
    {
        const bool steep = current.hpfSteep;
        const bool useLow  = std::abs (current.lowGain)  > 0.01f;
        const bool useLm   = std::abs (current.lmGain)   > 0.01f;
        const bool useHm   = std::abs (current.hmGain)   > 0.01f;
        const bool useHigh = std::abs (current.highGain) > 0.01f;

        for (int i = 0; i < n; ++i)
        {
            float a = L[i], b = R[i];
            hpf1.process (a, b);
            if (steep)   hpf2.process (a, b);
            if (useLow)  low.process (a, b);
            if (useLm)   lm.process (a, b);
            if (useHm)   hm.process (a, b);
            if (useHigh) high.process (a, b);
            L[i] = a; R[i] = b;
        }
    }

private:
    static bool same (const Settings& a, const Settings& b)
    {
        return a.hpfFreq == b.hpfFreq && a.hpfSteep == b.hpfSteep
            && a.lowFreq == b.lowFreq && a.lowGain == b.lowGain
            && a.lmFreq == b.lmFreq && a.lmGain == b.lmGain && a.lmQ == b.lmQ
            && a.hmFreq == b.hmFreq && a.hmGain == b.hmGain && a.hmQ == b.hmQ
            && a.highFreq == b.highFreq && a.highGain == b.highGain;
    }

    double fs = 44100.0;
    bool dirty = true;
    Settings current;
    StereoBiquad hpf1, hpf2, low, lm, hm, high;
};
} // namespace mv
