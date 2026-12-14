// Pruebas de los módulos de DSP con señales de prueba: comprueba que cada uno hace lo que promete.
// Uso: VocalDarkSideDSPTest   (devuelve 0 si todo pasa)
#include <juce_dsp/juce_dsp.h>
#include "dsp/Doubler.h"
#include "dsp/Console.h"
#include "dsp/TapeMachine.h"
#include "dsp/Compressor.h"
#include <cstdio>

namespace
{
    constexpr double fs = 48000.0;
    constexpr int block = 256;
    int failures = 0;

    void check (bool ok, const char* what)
    {
        std::printf ("  [%s] %s\n", ok ? " OK " : "FALLA", what);
        if (! ok) ++failures;
    }

    std::vector<float> sine (double hz, float amp, int n)
    {
        std::vector<float> x ((size_t) n);
        for (int i = 0; i < n; ++i) x[(size_t) i] = amp * (float) std::sin (2.0 * juce::MathConstants<double>::pi * hz * i / fs);
        return x;
    }

    // Amplitud de una frecuencia (Goertzel) en x[from..]
    double amplitudeAt (const std::vector<float>& x, double hz, int from)
    {
        const int n = (int) x.size() - from;
        const double w = 2.0 * juce::MathConstants<double>::pi * hz / fs, c = 2.0 * std::cos (w);
        double s1 = 0, s2 = 0;
        for (int i = 0; i < n; ++i)
        {
            const double win = 0.5 - 0.5 * std::cos (2.0 * juce::MathConstants<double>::pi * i / (n - 1));   // Hann
            const double s0 = x[(size_t) (from + i)] * win + c * s1 - s2;
            s2 = s1; s1 = s0;
        }
        return 2.0 * std::sqrt (s1 * s1 + s2 * s2 - c * s1 * s2) / (n * 0.5);
    }

    double db (double v) { return 20.0 * std::log10 (std::max (v, 1e-12)); }

    // Procesa una señal mono (igual en L y R) en bloques y devuelve el canal izquierdo
    template <typename Fn>
    std::vector<float> run (const std::vector<float>& in, Fn&& process, std::vector<float>* right = nullptr)
    {
        std::vector<float> L = in, R = in;
        for (size_t pos = 0; pos < in.size(); pos += block)
        {
            const int n = (int) std::min ((size_t) block, in.size() - pos);
            process (L.data() + pos, R.data() + pos, n);
        }
        if (right != nullptr) *right = R;
        return L;
    }

    // Frecuencia media por cruces por cero ascendentes
    double zeroCrossFreq (const std::vector<float>& x, int from, int to)
    {
        double first = -1, last = -1; int count = 0;
        for (int i = from + 1; i < to; ++i)
            if (x[(size_t) i - 1] < 0.0f && x[(size_t) i] >= 0.0f)
            {
                const double t = i - 1 + (-x[(size_t) i - 1]) / (x[(size_t) i] - x[(size_t) i - 1]);
                if (first < 0) first = t;
                last = t; ++count;
            }
        return count > 1 ? (count - 1) * fs / (last - first) : 0.0;
    }
}

int main()
{
    const int N = (int) fs * 2, settle = (int) fs / 2;

    //======================================================================== Doubler
    std::printf ("\nDOUBLER\n");
    {
        const auto x = sine (440.0, 0.5f, N);
        mv::Doubler d; d.prepare (fs); d.set (0.0f, 0.0f, 10.0f, 18.0f);
        std::vector<float> r;
        const auto l = run (x, [&] (float* a, float* b, int n) { d.process (a, b, n); }, &r);
        double maxDiff = 0;
        for (size_t i = 0; i < x.size(); ++i) maxDiff = std::max (maxDiff, (double) std::max (std::abs (l[i] - x[i]), std::abs (r[i] - x[i])));
        check (maxDiff == 0.0, "separación 0: la señal sale idéntica");

        mv::Doubler d2; d2.prepare (fs); d2.set (100.0f, 0.0f, 30.0f, 18.0f);
        const auto l2 = run (x, [&] (float* a, float* b, int n) { d2.process (a, b, n); }, &r);
        std::vector<float> wl (x.size()), wr (x.size());
        for (size_t i = 0; i < x.size(); ++i) { wl[i] = l2[i] - x[i]; wr[i] = r[i] - x[i]; }
        const double fl = zeroCrossFreq (wl, settle, N), fr = zeroCrossFreq (wr, settle, N);
        std::printf ("    voz izq %.1f Hz, voz der %.1f Hz (440 ± 30 ct = %.1f / %.1f)\n", fl, fr,
                     440.0 * std::pow (2.0, -30 / 1200.0), 440.0 * std::pow (2.0, 30 / 1200.0));
        check (fl < 436.0 && fr > 444.0, "separación 100: izquierda más grave, derecha más aguda");
    }

    //======================================================================== Máquina de cinta
    std::printf ("\nTAPE MACHINE\n");
    {
        mv::TapeMachine t; t.prepare (fs);
        const int lat = t.latencySamples();
        const auto x = sine (1000.0, 0.5f, N);
        const auto y = run (x, [&] (float* a, float* b, int n) { t.process (a, b, n, false); });
        double maxDiff = 0;
        for (int i = lat; i < N; ++i) maxDiff = std::max (maxDiff, (double) std::abs (y[(size_t) i] - x[(size_t) (i - lat)]));
        std::printf ("    latencia fija: %d muestras (%.2f ms)\n", lat, lat * 1000.0 / fs);
        check (maxDiff == 0.0, "apagada: solo retrasa la señal, sin cambiarla");

        // Respuesta en frecuencia en señal baja (sin saturación ni wow)
        auto gainAt = [&] (int speed, double hz)
        {
            mv::TapeMachine m; m.prepare (fs); m.set (speed, 0.0f, 100.0f, 0.0f, 0.0f);
            const auto in = sine (hz, 0.01f, N);
            const auto out = run (in, [&] (float* a, float* b, int n) { m.process (a, b, n, true); });
            return db (amplitudeAt (out, hz, settle) / amplitudeAt (in, hz, settle));
        };
        for (int speed : { 0, 1, 2 })
        {
            static const char* names[] { "7.5", "15", "30" };
            const double g20 = gainAt (speed, 20), g75 = gainAt (speed, speed == 0 ? 48 : speed == 1 ? 75 : 110),
                         g1k = gainAt (speed, 1000), g10k = gainAt (speed, 10000), g16k = gainAt (speed, 16000);
            std::printf ("    %s ips: 20 Hz %+.1f | bump %+.1f | 1 kHz %+.1f | 10 kHz %+.1f | 16 kHz %+.1f dB\n",
                         names[speed], g20, g75, g1k, g10k, g16k);
            check (g75 > g1k + 1.5, "head bump realza los graves");
            check (g20 < g75 - 3.0, "por debajo del bump los graves caen");
        }
        check (gainAt (0, 12000) < gainAt (2, 12000) - 3.0, "a 7.5 ips se pierden más agudos que a 30 ips");

        // Saturación: armónicos con drive alto, casi nada con drive 0 en señal baja
        auto thd = [&] (float drive, float amp)
        {
            mv::TapeMachine m; m.prepare (fs); m.set (1, drive, 0.0f, 0.0f, 0.0f);
            const auto in = sine (200.0, amp, N);
            const auto out = run (in, [&] (float* a, float* b, int n) { m.process (a, b, n, true); });
            return db (amplitudeAt (out, 600.0, settle) / amplitudeAt (out, 200.0, settle));
        };
        const double clean = thd (0.0f, 0.05f), driven = thd (100.0f, 0.5f);
        std::printf ("    3er armónico: drive 0 a -26 dBFS %.1f dB, drive 100 a -6 dBFS %.1f dB\n", clean, driven);
        check (clean < -50.0 && driven > -30.0, "el drive genera armónicos; en señal baja queda limpia");

        // Wow: variación de velocidad
        mv::TapeMachine w; w.prepare (fs); w.set (1, 0.0f, 0.0f, 100.0f, 0.0f);
        const auto in = sine (1000.0, 0.1f, (int) fs * 6);
        const auto out = run (in, [&] (float* a, float* b, int n) { w.process (a, b, n, true); });
        double lo = 1e9, hi = 0;
        for (int start = settle; start + 4800 < (int) out.size(); start += 2400)
        {
            const double f = zeroCrossFreq (out, start, start + 4800);
            lo = std::min (lo, f); hi = std::max (hi, f);
        }
        std::printf ("    wow 100 %%: 1 kHz oscila entre %.2f y %.2f Hz (±%.2f %%)\n", lo, hi, (hi - lo) / 20.0);
        check (hi - lo > 1.0 && hi - lo < 12.0, "el wow mueve la afinación en un rango de cinta real (décimas de %)");
    }

    //======================================================================== Consola
    std::printf ("\nCONSOLE\n");
    {
        auto measure = [&] (float drive, float character, float amp, double& h2, double& h3, double& fund)
        {
            mv::Console c; c.prepare (fs, block); c.set (drive, character, 0.0f);
            const auto in = sine (200.0, amp, N);
            const auto out = run (in, [&] (float* a, float* b, int n) { c.process (a, b, n); });
            fund = amplitudeAt (out, 200.0, settle);
            h2 = db (amplitudeAt (out, 400.0, settle) / fund);
            h3 = db (amplitudeAt (out, 600.0, settle) / fund);
            fund = db (fund / amp);
        };
        double h2, h3, g;
        measure (0.0f, 0.0f, 0.03f, h2, h3, g);
        std::printf ("    drive 0, señal baja: ganancia %+.2f dB, 2º %.1f dB, 3º %.1f dB\n", g, h2, h3);
        check (std::abs (g) < 0.3, "con drive 0 y señal baja mantiene el nivel");

        measure (70.0f, 0.0f, 0.3f, h2, h3, g);
        std::printf ("    válvula, drive 70: 2º %.1f dB, 3º %.1f dB\n", h2, h3);
        check (h2 > h3, "válvula: domina el 2º armónico (par)");
        const double valveH2 = h2;

        measure (70.0f, 100.0f, 0.3f, h2, h3, g);
        std::printf ("    transistor, drive 70: 2º %.1f dB, 3º %.1f dB\n", h2, h3);
        check (h3 > h2 && h2 < valveH2 - 20.0, "transistor: domina el 3º armónico (impar)");
    }

    //======================================================================== Compresor
    std::printf ("\nCOMPRESSOR\n");
    {
        using Style = mv::Compressor::Style;
        // Ganancia (dB) de la salida respecto de la entrada, por pico en una ventana [from, from+len)
        auto gainDb = [] (const std::vector<float>& in, const std::vector<float>& out, int from, int len)
        {
            float pi = 0, po = 0;
            for (int i = from; i < from + len; ++i) { pi = std::max (pi, std::abs (in[(size_t) i])); po = std::max (po, std::abs (out[(size_t) i])); }
            return db (po / std::max (pi, 1e-9f));
        };
        auto make = [] (Style st, mv::Compressor& c) { c.prepare (fs); c.set (-24.0f, 4.0f, 10.0f, 120.0f, 6.0f, 0.0f, 100.0f, st); };

        // 1) Golpe: silencio y luego un seno fuerte. ¿Cuánto se escapa el primer milisegundo?
        const int onset = (int) (fs * 0.1), ms = (int) (fs / 1000);
        std::vector<float> hit ((size_t) N, 0.0f);
        { const auto s = sine (1000.0, 0.5f, N); for (int i = onset; i < N; ++i) hit[(size_t) i] = s[(size_t) i]; }
        double overshoot[3], steady[3];
        for (int st = 0; st < 3; ++st)
        {
            mv::Compressor c; make ((Style) st, c);
            const auto out = run (hit, [&] (float* a, float* b, int n) { c.process (a, b, n); });
            steady[st] = gainDb (hit, out, N - 50 * ms, 20 * ms);
            overshoot[st] = gainDb (hit, out, onset + ms, ms) - steady[st];
        }
        std::printf ("    reducción estable: clean %.1f, opto %.1f, fet %.1f dB\n", steady[0], steady[1], steady[2]);
        std::printf ("    escape en el 2º ms: clean %+.1f, opto %+.1f, fet %+.1f dB\n", overshoot[0], overshoot[1], overshoot[2]);
        check (overshoot[2] < 1.5 && overshoot[0] > 3.0, "FET: ataque mucho más rápido que Clean");
        check (std::abs (steady[1] - steady[0]) < 3.0 && std::abs (steady[2] - steady[0]) < 3.0,
               "los tres estilos comprimen parecido en régimen estable");

        // 2) Release: un golpe (corto o largo) y después señal baja. ¿Cuánto tarda en volver a 0 dB?
        auto recovery = [&] (Style st, double burstSec)
        {
            const int burst = (int) (fs * burstSec), total = burst + (int) (fs * 6.0);
            std::vector<float> x = sine (1000.0, 0.5f, total);
            for (int i = burst; i < total; ++i) x[(size_t) i] *= 0.004f;   // -54 dBFS, bajo el umbral
            mv::Compressor c; make (st, c);
            const auto out = run (x, [&] (float* a, float* b, int n) { c.process (a, b, n); });
            for (int w = burst; w + 5 * ms < total; w += 5 * ms)
                if (gainDb (x, out, w, 5 * ms) > -1.0) return (w - burst) / fs * 1000.0;
            return 6000.0;
        };
        const double relClean = recovery (Style::clean, 2.0), relOptoShort = recovery (Style::opto, 0.15),
                     relOptoLong = recovery (Style::opto, 3.0);
        std::printf ("    vuelta a -1 dB: clean %.0f ms, opto tras golpe corto %.0f ms, opto tras 3 s %.0f ms\n",
                     relClean, relOptoShort, relOptoLong);
        check (relOptoLong > 2.0 * relClean, "Opto: release más lento y suave que Clean");
        check (relOptoLong > 1.5 * relOptoShort, "Opto: release que depende del programa (más largo tras comprimir mucho)");

        // 3) Color: armónicos con un seno de 200 Hz comprimido
        auto thd = [&] (Style st)
        {
            mv::Compressor c; c.prepare (fs); c.set (-24.0f, 4.0f, 30.0f, 300.0f, 6.0f, 0.0f, 100.0f, st);
            const auto in = sine (200.0, 0.5f, N);
            const auto out = run (in, [&] (float* a, float* b, int n) { c.process (a, b, n); });
            const double f = amplitudeAt (out, 200.0, settle);
            return db (std::hypot (amplitudeAt (out, 400.0, settle), amplitudeAt (out, 600.0, settle)) / f);
        };
        const double thdClean = thd (Style::clean), thdFet = thd (Style::fet);
        std::printf ("    armónicos 2º+3º: clean %.1f dB, fet %.1f dB\n", thdClean, thdFet);
        check (thdFet > thdClean + 10.0 && thdFet < -20.0, "FET: agrega armónicos (mordida) sin romper el sonido");
    }

    std::printf ("\n%s (%d fallas)\n", failures == 0 ? "TODO OK" : "HAY FALLAS", failures);
    return failures == 0 ? 0 : 1;
}
