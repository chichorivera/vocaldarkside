#pragma once
#include <juce_core/juce_core.h>
#include <array>
#include <cmath>

namespace mv
{
    // Reduce la señal a 60 puntos por segundo (el pico con signo de cada tramo) y los deja en una
    // FIFO sin bloqueos. El hilo de audio escribe; la interfaz lee para dibujar la forma de onda.
    class ScopeTap
    {
    public:
        static constexpr int capacity = 4096;
        static constexpr double pointsPerSecond = 60.0;

        void prepare (double sampleRate)
        {
            decimation = juce::jmax (1, (int) std::round (sampleRate / pointsPerSecond));
            counter = 0;
            held = 0.0f;
            fifo.reset();
        }

        void push (const float* L, const float* R, int n) noexcept
        {
            for (int i = 0; i < n; ++i)
            {
                const float s = 0.5f * (L[i] + R[i]);
                if (std::abs (s) > std::abs (held))
                    held = s;

                if (++counter >= decimation)
                {
                    write (held);
                    held = 0.0f;
                    counter = 0;
                }
            }
        }

        // Copia hasta maxPoints puntos nuevos en dest (del más antiguo al más nuevo). Devuelve cuántos.
        int pull (float* dest, int maxPoints) noexcept
        {
            int s1, n1, s2, n2;
            fifo.prepareToRead (maxPoints, s1, n1, s2, n2);
            std::copy_n (data.begin() + s1, n1, dest);
            std::copy_n (data.begin() + s2, n2, dest + n1);
            fifo.finishedRead (n1 + n2);
            return n1 + n2;
        }

    private:
        void write (float v) noexcept
        {
            int s1, n1, s2, n2;
            fifo.prepareToWrite (1, s1, n1, s2, n2);
            if (n1 > 0)      data[(size_t) s1] = v;
            else if (n2 > 0) data[(size_t) s2] = v;
            fifo.finishedWrite (n1 + n2);   // si la interfaz no lee, la FIFO se llena y se descartan puntos
        }

        juce::AbstractFifo fifo { capacity };
        std::array<float, capacity> data {};
        int decimation = 800, counter = 0;
        float held = 0.0f;
    };
}
