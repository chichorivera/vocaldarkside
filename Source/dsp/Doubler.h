#pragma once
#include <juce_core/juce_core.h>
#include <vector>
#include <cmath>

namespace mv
{
// Doubler: suma dos "tomas" extra de la voz, como si se hubiera cantado dos veces más encima.
//  - Voz A: unos cents más grave y un poco retrasada. Voz B: los mismos cents más aguda y algo más
//    retrasada. Cada una deriva lentamente en tiempo para que no suene a eco fijo.
//  - El cambio de tono es un pitch shifter por línea de retardo: dos lecturas que se cruzan con
//    ventanas seno/coseno para ocultar el salto. La voz original pasa intacta y sin latencia.
//  - Separación: 0 = no dobla nada; al subir aparecen las dos voces al centro y se van abriendo;
//    al máximo, la voz A queda sola a la izquierda y la B sola a la derecha.
class Doubler
{
public:
    void prepare (double sampleRate)
    {
        fs = sampleRate;
        int size = 1;
        while (size < (int) (0.15 * sampleRate) + 8) size <<= 1;   // retardo máximo + ventana + deriva
        buffer.assign ((size_t) size, 0.0f);
        mask = size - 1;
        window = 0.020 * sampleRate;                                // 20 ms de ventana del pitch shifter
        reset();
    }

    void reset()
    {
        std::fill (buffer.begin(), buffer.end(), 0.0f);
        writePos = 0;
        voices[0].phase = 0.0;  voices[0].lfo = 0.0;
        voices[1].phase = 0.5;  voices[1].lfo = 1.7;
        current = {};           // las ganancias arrancan en 0 y suben con la rampa del primer bloque
    }

    void set (float separationPercent, float levelDb, float detuneCents, float delayMs)
    {
        separation = juce::jlimit (0.0f, 1.0f, separationPercent / 100.0f);
        level = std::pow (10.0f, levelDb / 20.0f);
        cents = juce::jlimit (0.0f, 50.0f, detuneCents);
        delay = juce::jlimit (5.0f, 60.0f, delayMs);
    }

    void process (float* L, float* R, int n) noexcept
    {
        if (n <= 0) return;

        // Ganancias de destino de este bloque; se llega a ellas con una rampa lineal (sin clics)
        const Gains target = gainsFor (separation, level);
        const float step = 1.0f / (float) n;

        // Parámetros de cada voz: A más grave a la izquierda, B más aguda a la derecha
        const double ratioA = std::pow (2.0, -cents / 1200.0), ratioB = std::pow (2.0, cents / 1200.0);
        voices[0].phaseInc = (1.0 - ratioA) / window;
        voices[1].phaseInc = (1.0 - ratioB) / window;
        voices[0].centre = delay * 0.001 * fs;
        voices[1].centre = delay * 1.35 * 0.001 * fs;
        voices[0].lfoInc = juce::MathConstants<double>::twoPi * 0.23 / fs;
        voices[1].lfoInc = juce::MathConstants<double>::twoPi * 0.31 / fs;
        const double drift = 0.0008 * fs;   // ±0,8 ms de deriva

        for (int i = 0; i < n; ++i)
        {
            buffer[(size_t) writePos] = 0.5f * (L[i] + R[i]);

            const float a = voices[0].next (*this, drift);
            const float b = voices[1].next (*this, drift);

            const float t = (float) (i + 1) * step;
            const float aL = current.aL + t * (target.aL - current.aL);
            const float aR = current.aR + t * (target.aR - current.aR);
            const float bL = current.bL + t * (target.bL - current.bL);
            const float bR = current.bR + t * (target.bR - current.bR);

            L[i] += a * aL + b * bL;
            R[i] += a * aR + b * bR;

            writePos = (writePos + 1) & mask;
        }

        current = target;
    }

private:
    struct Gains { float aL = 0, aR = 0, bL = 0, bR = 0; };

    static Gains gainsFor (float sep, float lvl)
    {
        // Las voces entran en el primer cuarto del recorrido y se abren a lo largo de todo el knob
        const float x = juce::jmin (1.0f, sep / 0.25f);
        const float amount = x * x * (3.0f - 2.0f * x);
        const float g = lvl * amount;

        // Paneo de potencia constante: posición -1 (izquierda) a +1 (derecha)
        auto pan = [] (float pos, float& l, float& r)
        {
            const float angle = (pos + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
            l = std::cos (angle);
            r = std::sin (angle);
        };

        Gains out;
        pan (-sep, out.aL, out.aR);
        pan (sep, out.bL, out.bR);
        out.aL *= g; out.aR *= g; out.bL *= g; out.bR *= g;
        return out;
    }

    float readAt (double delaySamples) const noexcept   // interpolación cúbica (Hermite)
    {
        const double pos = (double) writePos - delaySamples;
        const double fl = std::floor (pos);
        const float f = (float) (pos - fl);
        const int i = (int) fl;
        const float y0 = buffer[(size_t) ((i - 1) & mask)], y1 = buffer[(size_t) (i & mask)];
        const float y2 = buffer[(size_t) ((i + 1) & mask)], y3 = buffer[(size_t) ((i + 2) & mask)];
        const float c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * f + c2) * f + c1) * f + y1;
    }

    struct Voice
    {
        double phase = 0.0, phaseInc = 0.0, centre = 0.0, lfo = 0.0, lfoInc = 0.0;

        float next (const Doubler& d, double drift) noexcept
        {
            // Dos lecturas separadas media ventana; cada una se apaga justo cuando salta. El cruce es de
            // potencia constante (seno/coseno): las dos lecturas están poco correlacionadas en una voz.
            const double base = juce::jmax (2.0, centre - 0.5 * d.window + drift * std::sin (lfo));
            const double pB = phase + 0.5 < 1.0 ? phase + 0.5 : phase - 0.5;
            const float gA = (float) std::sin (juce::MathConstants<double>::pi * phase);
            const float gB = (float) std::sin (juce::MathConstants<double>::pi * pB);
            const float out = gA * d.readAt (base + phase * d.window)
                            + gB * d.readAt (base + pB * d.window);

            phase += phaseInc;
            if (phase >= 1.0) phase -= 1.0;
            if (phase < 0.0)  phase += 1.0;
            lfo += lfoInc;
            if (lfo > juce::MathConstants<double>::twoPi) lfo -= juce::MathConstants<double>::twoPi;
            return out;
        }
    };

    double fs = 44100.0, window = 882.0;
    std::vector<float> buffer;
    int mask = 0, writePos = 0;
    Voice voices[2];
    Gains current;
    float separation = 0.7f, level = 0.7f, cents = 9.0f, delay = 18.0f;
};
} // namespace mv
