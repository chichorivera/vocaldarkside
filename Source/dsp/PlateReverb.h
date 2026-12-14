#pragma once
#include <vector>
#include <cmath>
#include <algorithm>
#include "Biquad.h"

namespace mv
{
// Reverb de placa basada en la topología de Jon Dattorro ("Effect Design Part 1", JAES 1997).
// Las placas EMT 140 eran la reverb clásica de voces en los estudios de los 70.
// Devuelve solo la señal húmeda.
class PlateReverb
{
public:
    void prepare (double sampleRate)
    {
        fs = sampleRate;
        const double r = fs / 29761.0;   // los tiempos originales están a 29.761 kHz
        auto sc = [r] (double samples) { return std::max (1, (int) std::lround (samples * r)); };

        preDelay.init ((int) (0.3 * fs) + 8);

        const int inLens[4] = { sc (142), sc (107), sc (379), sc (277) };
        for (int k = 0; k < 4; ++k) { inDiff[k].init (inLens[k]); inDiffLens[k] = inLens[k]; }

        excursion = 16.0 * r;
        apModL.init (sc (672) + (int) excursion + 4);  apModLLen = sc (672);
        apModR.init (sc (908) + (int) excursion + 4);  apModRLen = sc (908);
        d1L.init (sc (4453)); d1LLen = sc (4453);
        d1R.init (sc (4217)); d1RLen = sc (4217);
        ap2L.init (sc (1800)); ap2LLen = sc (1800);
        ap2R.init (sc (2656)); ap2RLen = sc (2656);
        d2L.init (sc (3720)); d2LLen = sc (3720);
        d2R.init (sc (3163)); d2RLen = sc (3163);

        const int tapsL[7] = { 266, 2974, 1913, 1996, 1990, 187, 1066 };
        const int tapsR[7] = { 353, 3627, 1228, 2673, 2111, 335, 121 };
        for (int k = 0; k < 7; ++k) { tL[k] = sc (tapsL[k]); tR[k] = sc (tapsR[k]); }

        lfoInc = 2.0 * 3.14159265358979 * 0.9 / fs;
        lastLow = lastHigh = -1.0f;
        reset();
    }

    void reset()
    {
        for (auto* l : { &preDelay, &apModL, &apModR, &d1L, &d1R, &ap2L, &ap2R, &d2L, &d2R })
            l->clear();
        for (auto& l : inDiff) l.clear();
        bwState = dampL = dampR = 0.0f;
        lfoPhase = 0.0;
        lowCut.reset(); highCut.reset();
    }

    void set (float preDelayMs, float decayPercent, float dampingPercent,
              float lowCutHz, float highCutHz, float widthPercent)
    {
        preDelaySamples = std::clamp ((int) (preDelayMs * 0.001 * fs), 0, preDelay.size() - 2);
        decay = 0.20f + 0.78f * std::clamp (decayPercent / 100.0f, 0.0f, 1.0f);
        decayDiff2 = std::clamp (decay + 0.15f, 0.25f, 0.5f);
        damping = 0.0005f + 0.8f * std::clamp (dampingPercent / 100.0f, 0.0f, 1.0f);
        width = std::clamp (widthPercent / 100.0f, 0.0f, 1.0f);

        if (lowCutHz != lastLow || highCutHz != lastHigh)
        {
            lowCut.set (bq::highPass (fs, lowCutHz));
            highCut.set (bq::lowPass (fs, highCutHz));
            lastLow = lowCutHz; lastHigh = highCutHz;
        }
    }

    void process (const float* inL, const float* inR, float* outL, float* outR, int n) noexcept
    {
        constexpr float bandwidth = 0.9995f;
        constexpr float inDiff1 = 0.75f, inDiff2 = 0.625f, decayDiff1 = 0.70f;
        constexpr float outGain = 0.6f;

        for (int i = 0; i < n; ++i)
        {
            // Entrada mono a la placa, con pre-delay
            const float in = 0.5f * (inL[i] + inR[i]);
            float x = preDelaySamples > 0 ? preDelay.read (preDelaySamples) : in;
            preDelay.push (in);

            bwState += bandwidth * (x - bwState);
            x = bwState;

            x = allpass (inDiff[0], x, inDiffLen (0), inDiff1);
            x = allpass (inDiff[1], x, inDiffLen (1), inDiff1);
            x = allpass (inDiff[2], x, inDiffLen (2), inDiff2);
            x = allpass (inDiff[3], x, inDiffLen (3), inDiff2);

            // Tanque: dos mitades cruzadas
            const float tankLOut = d2L.read (d2LLen);
            const float tankROut = d2R.read (d2RLen);

            const double m = excursion * std::sin (lfoPhase);
            const double m2 = excursion * std::cos (lfoPhase);
            lfoPhase += lfoInc;
            if (lfoPhase > 6.283185307) lfoPhase -= 6.283185307;

            // Mitad izquierda
            float l = x + decay * tankROut;
            l = allpassMod (apModL, l, apModLLen + m, -decayDiff1);
            const float v1 = d1L.read (d1LLen);
            d1L.push (l);
            dampL = v1 + damping * (dampL - v1);
            l = allpass (ap2L, dampL * decay, ap2LLen, decayDiff2);
            d2L.push (l);

            // Mitad derecha
            float r = x + decay * tankLOut;
            r = allpassMod (apModR, r, apModRLen + m2, -decayDiff1);
            const float v2 = d1R.read (d1RLen);
            d1R.push (r);
            dampR = v2 + damping * (dampR - v2);
            r = allpass (ap2R, dampR * decay, ap2RLen, decayDiff2);
            d2R.push (r);

            // Salidas tomadas de varios puntos del tanque (decorrelacionadas)
            float yL = d1R.read (tL[0]) + d1R.read (tL[1]) - ap2R.read (tL[2]) + d2R.read (tL[3])
                     - d1L.read (tL[4]) - ap2L.read (tL[5]) - d2L.read (tL[6]);
            float yR = d1L.read (tR[0]) + d1L.read (tR[1]) - ap2L.read (tR[2]) + d2L.read (tR[3])
                     - d1R.read (tR[4]) - ap2R.read (tR[5]) - d2R.read (tR[6]);
            yL *= outGain; yR *= outGain;

            lowCut.process (yL, yR);
            highCut.process (yL, yR);

            // Ancho estéreo (M/S)
            const float mid = 0.5f * (yL + yR);
            const float side = 0.5f * (yL - yR) * width;
            outL[i] = mid + side;
            outR[i] = mid - side;
        }
    }

private:
    struct Line
    {
        std::vector<float> buf;
        int mask = 0, w = 0;

        void init (int maxLen)
        {
            int sz = 1;
            while (sz < maxLen + 8) sz <<= 1;
            buf.assign ((size_t) sz, 0.0f);
            mask = sz - 1; w = 0;
        }
        void clear() { std::fill (buf.begin(), buf.end(), 0.0f); w = 0; }
        int size() const { return mask + 1; }
        inline void push (float x) noexcept { buf[(size_t) w] = x; w = (w + 1) & mask; }
        inline float read (int d) const noexcept { return buf[(size_t) ((w - d) & mask)]; }
        inline float readFrac (double d) const noexcept
        {
            const int i = (int) d;
            const float f = (float) (d - i);
            const float a = read (i), b = read (i + 1);
            return a + f * (b - a);
        }
    };

    static inline float allpass (Line& line, float x, int len, float g) noexcept
    {
        const float d = line.read (len);
        const float w = x + g * d;
        line.push (w);
        return d - g * w;
    }

    static inline float allpassMod (Line& line, float x, double len, float g) noexcept
    {
        const float d = line.readFrac (len);
        const float w = x + g * d;
        line.push (w);
        return d - g * w;
    }

    int inDiffLen (int k) const noexcept { return inDiffLens[k]; }

    double fs = 44100.0, excursion = 16.0, lfoPhase = 0.0, lfoInc = 0.0;
    Line preDelay, apModL, apModR, d1L, d1R, ap2L, ap2R, d2L, d2R;
    Line inDiff[4];
    int inDiffLens[4] { 0, 0, 0, 0 };
    int apModLLen = 0, apModRLen = 0, d1LLen = 0, d1RLen = 0, ap2LLen = 0, ap2RLen = 0, d2LLen = 0, d2RLen = 0;
    int tL[7] {}, tR[7] {};
    int preDelaySamples = 0;
    float decay = 0.5f, decayDiff2 = 0.5f, damping = 0.3f, width = 1.0f;
    float bwState = 0.0f, dampL = 0.0f, dampR = 0.0f;
    float lastLow = -1.0f, lastHigh = -1.0f;
    StereoBiquad lowCut, highCut;
};
} // namespace mv
