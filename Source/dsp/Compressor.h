#pragma once
#include <cmath>
#include <algorithm>
#include <atomic>

namespace mv
{
// Compresor feed-forward, estéreo enlazado, con rodilla suave y mezcla paralela.
class Compressor
{
public:
    void prepare (double sampleRate) { fs = sampleRate; reset(); }
    void reset() { envDb = 0.0f; }

    void set (float thresholdDb, float ratio, float attackMs, float releaseMs,
              float kneeDb, float makeupDb, float mixPercent)
    {
        threshold = thresholdDb;
        slope = 1.0f / std::max (ratio, 1.0f) - 1.0f;
        knee = std::max (kneeDb, 0.0f);
        attackCoeff  = (float) std::exp (-1.0 / (std::max (attackMs,  0.05f) * 0.001 * fs));
        releaseCoeff = (float) std::exp (-1.0 / (std::max (releaseMs, 1.0f)  * 0.001 * fs));
        makeup = std::pow (10.0f, makeupDb / 20.0f);
        mix = std::clamp (mixPercent / 100.0f, 0.0f, 1.0f);
    }

    void process (float* L, float* R, int n) noexcept
    {
        float maxGr = 0.0f;

        for (int i = 0; i < n; ++i)
        {
            const float level = std::max (std::abs (L[i]), std::abs (R[i]));
            const float xDb = 20.0f * std::log10 (level + 1.0e-9f);

            // Curva estática con rodilla suave
            float grTarget = 0.0f;
            const float over = xDb - threshold;
            if (2.0f * over <= -knee)
                grTarget = 0.0f;
            else if (knee > 0.0f && 2.0f * std::abs (over) <= knee)
                grTarget = slope * (over + knee * 0.5f) * (over + knee * 0.5f) / (2.0f * knee);
            else
                grTarget = slope * over;

            // Suavizado en dominio dB: ataque cuando aumenta la reducción
            if (grTarget < envDb)
                envDb = attackCoeff * envDb + (1.0f - attackCoeff) * grTarget;
            else
                envDb = releaseCoeff * envDb + (1.0f - releaseCoeff) * grTarget;

            maxGr = std::min (maxGr, envDb);

            const float g = std::pow (10.0f, envDb / 20.0f) * makeup;
            const float wetGain = mix * g + (1.0f - mix);
            L[i] *= wetGain;
            R[i] *= wetGain;
        }

        // Para el medidor (se lee desde la interfaz)
        const float prev = gainReductionDb.load (std::memory_order_relaxed);
        gainReductionDb.store (std::min (prev, maxGr), std::memory_order_relaxed);
    }

    // La interfaz lee y "consume" el valor para mostrar el pico desde la última lectura
    float readAndResetGainReduction() noexcept { return gainReductionDb.exchange (0.0f); }

private:
    double fs = 44100.0;
    float threshold = -18.0f, slope = -0.66f, knee = 6.0f;
    float attackCoeff = 0.0f, releaseCoeff = 0.0f, makeup = 1.0f, mix = 1.0f;
    float envDb = 0.0f;
    std::atomic<float> gainReductionDb { 0.0f };
};
} // namespace mv
