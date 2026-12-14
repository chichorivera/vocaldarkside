#pragma once
#include "Biquad.h"
#include <cmath>
#include <algorithm>
#include <atomic>

namespace mv
{
// Compresor estéreo enlazado, con rodilla suave y mezcla paralela, en tres estilos:
//  - Clean: feed-forward de picos, transparente (el comportamiento original del plugin).
//  - Opto: inspirado en los compresores ópticos. Detecta RMS (sin graves), rodilla ancha, ataque
//    más lento y release en dos etapas que depende del programa: cuanto más tiempo lleva
//    comprimiendo, más lenta es la cola, como la celda óptica que se "carga".
//  - FET: inspirado en los compresores de transistor FET. Ataque muy rápido (0,02 a 0,8 ms),
//    rodilla dura y una etapa de salida que agrega armónicos, más cuanto más comprime.
// Los knobs son los mismos en los tres estilos; cada estilo los interpreta a su manera.
class Compressor
{
public:
    enum class Style { clean = 0, opto = 1, fet = 2 };

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        sidechainHp.set (bq::highPass (fs, 90.0, 0.7071));
        rmsCoeff = (float) std::exp (-1.0 / (0.010 * fs));            // RMS con 10 ms
        chargeUp = (float) (1.0 - std::exp (-1.0 / (1.0 * fs)));       // la celda se carga en ~1 s
        chargeDown = (float) (1.0 - std::exp (-1.0 / (3.0 * fs)));     // y se descarga en ~3 s
        reset();
    }

    void reset()
    {
        envDb = 0.0f;
        meanSquare = 0.0f;
        charge = 0.0f;
        sidechainHp.reset();
    }

    void set (float thresholdDb, float ratio, float attackMs, float releaseMs,
              float kneeDb, float makeupDb, float mixPercent, Style newStyle = Style::clean)
    {
        style = newStyle;
        threshold = thresholdDb;
        slope = 1.0f / std::max (ratio, 1.0f) - 1.0f;
        makeup = std::pow (10.0f, makeupDb / 20.0f);
        mix = std::clamp (mixPercent / 100.0f, 0.0f, 1.0f);

        float att = attackMs, rel = releaseMs;
        knee = std::max (kneeDb, 0.0f);
        switch (style)
        {
            case Style::opto:
                att = std::max (attackMs, 5.0f);
                knee = std::max (knee, 10.0f);
                break;
            case Style::fet:
                att = std::clamp (attackMs * 0.008f, 0.02f, 0.8f);   // la perilla recorre 20 µs .. 0,8 ms
                rel = std::clamp (releaseMs, 50.0f, 1100.0f);
                knee = std::min (knee, 3.0f);
                break;
            case Style::clean:
                break;
        }
        attackCoeff  = (float) std::exp (-1.0 / (std::max (att, 0.01f) * 0.001 * fs));
        releaseCoeff = (float) std::exp (-1.0 / (std::max (rel, 1.0f)  * 0.001 * fs));
        releaseSamples = std::max (rel, 1.0f) * 0.001f * (float) fs;
    }

    void process (float* L, float* R, int n) noexcept
    {
        float maxGr = 0.0f;
        switch (style)
        {
            case Style::clean: maxGr = processClean (L, R, n); break;
            case Style::opto:  maxGr = processOpto (L, R, n);  break;
            case Style::fet:   maxGr = processFet (L, R, n);   break;
        }

        // Para el medidor (se lee desde la interfaz)
        const float prev = gainReductionDb.load (std::memory_order_relaxed);
        gainReductionDb.store (std::min (prev, maxGr), std::memory_order_relaxed);
    }

    // La interfaz lee y "consume" el valor para mostrar el pico desde la última lectura
    float readAndResetGainReduction() noexcept { return gainReductionDb.exchange (0.0f); }

private:
    // Curva estática con rodilla suave: reducción en dB para un nivel de entrada en dB
    float staticCurve (float xDb) const noexcept
    {
        const float over = xDb - threshold;
        if (2.0f * over <= -knee)
            return 0.0f;
        if (knee > 0.0f && 2.0f * std::abs (over) <= knee)
            return slope * (over + knee * 0.5f) * (over + knee * 0.5f) / (2.0f * knee);
        return slope * over;
    }

    float processClean (float* L, float* R, int n) noexcept
    {
        float maxGr = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            const float level = std::max (std::abs (L[i]), std::abs (R[i]));
            const float grTarget = staticCurve (20.0f * std::log10 (level + 1.0e-9f));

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
        return maxGr;
    }

    float processOpto (float* L, float* R, int n) noexcept
    {
        float maxGr = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            // Detector RMS sobre la señal sin graves; +3 dB para que un seno marque su pico
            float a = L[i], b = R[i];
            sidechainHp.process (a, b);
            const float sq = std::max (a * a, b * b);
            meanSquare = rmsCoeff * meanSquare + (1.0f - rmsCoeff) * sq;
            const float grTarget = staticCurve (10.0f * std::log10 (meanSquare + 1.0e-12f) + 3.0f + optoOffsetDb);

            if (grTarget < envDb)
            {
                envDb = attackCoeff * envDb + (1.0f - attackCoeff) * grTarget;
            }
            else
            {
                // Release en dos etapas: la parte rápida usa el Release de la perilla y la cola se
                // alarga hasta 7 veces según lo "cargada" que esté la celda
                const float tail = releaseSamples * (1.0f + 6.0f * charge);
                const float c = 1.0f - 1.0f / std::max (tail, 1.0f);
                envDb = c * envDb + (1.0f - c) * grTarget;
            }

            const float target = std::clamp (-envDb / 12.0f, 0.0f, 1.0f);
            charge += (target - charge) * (target > charge ? chargeUp : chargeDown);

            maxGr = std::min (maxGr, envDb);
            const float g = std::pow (10.0f, envDb / 20.0f) * makeup;
            const float wetGain = mix * g + (1.0f - mix);
            L[i] *= wetGain;
            R[i] *= wetGain;
        }
        return maxGr;
    }

    float processFet (float* L, float* R, int n) noexcept
    {
        float maxGr = 0.0f;
        constexpr float bias = 0.08f;
        const float tb = std::tanh (bias);
        const float norm = 1.0f / (1.0f - tb * tb);

        for (int i = 0; i < n; ++i)
        {
            const float level = std::max (std::abs (L[i]), std::abs (R[i]));
            const float grTarget = staticCurve (20.0f * std::log10 (level + 1.0e-9f));

            if (grTarget < envDb)
                envDb = attackCoeff * envDb + (1.0f - attackCoeff) * grTarget;
            else
                envDb = releaseCoeff * envDb + (1.0f - releaseCoeff) * grTarget;

            maxGr = std::min (maxGr, envDb);
            const float g = std::pow (10.0f, envDb / 20.0f) * makeup;

            // Etapa de salida: satura más cuanto más comprime (la "mordida" del FET)
            const float k = 1.0f + 0.15f + 0.035f * std::min (20.0f, -envDb);
            const float invK = 1.0f / k;
            auto colour = [&] (float x) { return (std::tanh (k * x + bias) - tb) * norm * invK; };

            const float wl = colour (L[i] * g), wr = colour (R[i] * g);
            L[i] = mix * wl + (1.0f - mix) * L[i];
            R[i] = mix * wr + (1.0f - mix) * R[i];
        }
        return maxGr;
    }

    double fs = 44100.0;
    Style style = Style::clean;
    float threshold = -18.0f, slope = -0.66f, knee = 6.0f;
    float attackCoeff = 0.0f, releaseCoeff = 0.0f, releaseSamples = 5000.0f, makeup = 1.0f, mix = 1.0f;
    float envDb = 0.0f;

    // Opto
    StereoBiquad sidechainHp;
    float rmsCoeff = 0.999f, meanSquare = 0.0f, charge = 0.0f, chargeUp = 0.0f, chargeDown = 0.0f;
    float optoOffsetDb = 0.0f;

    std::atomic<float> gainReductionDb { 0.0f };
};
} // namespace mv
