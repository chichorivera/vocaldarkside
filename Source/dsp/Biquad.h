#pragma once
#include <cmath>
#include <algorithm>

// Filtros biquad (fórmulas RBJ "Audio EQ Cookbook"), forma transpuesta directa II.
namespace mv
{
struct BiquadCoeffs
{
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
};

namespace bq
{
    constexpr double pi = 3.14159265358979323846;

    inline double clampFreq (double fs, double f) { return std::clamp (f, 10.0, fs * 0.45); }

    inline BiquadCoeffs normalise (double b0, double b1, double b2, double a0, double a1, double a2)
    {
        return { (float) (b0 / a0), (float) (b1 / a0), (float) (b2 / a0), (float) (a1 / a0), (float) (a2 / a0) };
    }

    inline BiquadCoeffs peak (double fs, double f, double q, double gainDb)
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = 2.0 * pi * clampFreq (fs, f) / fs;
        const double alpha = std::sin (w) / (2.0 * std::max (q, 0.05));
        const double c = std::cos (w);
        return normalise (1 + alpha * A, -2 * c, 1 - alpha * A, 1 + alpha / A, -2 * c, 1 - alpha / A);
    }

    inline BiquadCoeffs lowShelf (double fs, double f, double gainDb)
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = 2.0 * pi * clampFreq (fs, f) / fs;
        const double c = std::cos (w), s = std::sin (w);
        const double alpha = s / 2.0 * std::sqrt (2.0);   // pendiente S = 1
        const double sa = 2.0 * std::sqrt (A) * alpha;
        return normalise (A * ((A + 1) - (A - 1) * c + sa),
                          2 * A * ((A - 1) - (A + 1) * c),
                          A * ((A + 1) - (A - 1) * c - sa),
                          (A + 1) + (A - 1) * c + sa,
                          -2 * ((A - 1) + (A + 1) * c),
                          (A + 1) + (A - 1) * c - sa);
    }

    inline BiquadCoeffs highShelf (double fs, double f, double gainDb)
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = 2.0 * pi * clampFreq (fs, f) / fs;
        const double c = std::cos (w), s = std::sin (w);
        const double alpha = s / 2.0 * std::sqrt (2.0);
        const double sa = 2.0 * std::sqrt (A) * alpha;
        return normalise (A * ((A + 1) + (A - 1) * c + sa),
                          -2 * A * ((A - 1) + (A + 1) * c),
                          A * ((A + 1) + (A - 1) * c - sa),
                          (A + 1) - (A - 1) * c + sa,
                          2 * ((A - 1) - (A + 1) * c),
                          (A + 1) - (A - 1) * c - sa);
    }

    inline BiquadCoeffs highPass (double fs, double f, double q = 0.7071)
    {
        const double w = 2.0 * pi * clampFreq (fs, f) / fs;
        const double c = std::cos (w), alpha = std::sin (w) / (2.0 * q);
        return normalise ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + alpha, -2 * c, 1 - alpha);
    }

    inline BiquadCoeffs lowPass (double fs, double f, double q = 0.7071)
    {
        const double w = 2.0 * pi * clampFreq (fs, f) / fs;
        const double c = std::cos (w), alpha = std::sin (w) / (2.0 * q);
        return normalise ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + alpha, -2 * c, 1 - alpha);
    }
}

struct Biquad
{
    BiquadCoeffs c;
    float z1 = 0.0f, z2 = 0.0f;

    inline float process (float x) noexcept
    {
        const float y = c.b0 * x + z1;
        z1 = c.b1 * x - c.a1 * y + z2;
        z2 = c.b2 * x - c.a2 * y;
        return y;
    }

    void reset() noexcept { z1 = z2 = 0.0f; }
};

// Par estéreo de un mismo filtro
struct StereoBiquad
{
    Biquad l, r;
    void set (const BiquadCoeffs& c) noexcept { l.c = c; r.c = c; }
    void reset() noexcept { l.reset(); r.reset(); }
    inline void process (float& a, float& b) noexcept { a = l.process (a); b = r.process (b); }
};
} // namespace mv
