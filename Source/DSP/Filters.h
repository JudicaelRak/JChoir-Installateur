#pragma once
#include <algorithm>
#include <cmath>

namespace jchoir
{
constexpr double kPiD = 3.14159265358979323846;

// Filtre biquad (formules RBJ), forme transposee II.
class Biquad
{
public:
    void reset() noexcept { z1 = z2 = 0.0f; }

    inline float process (float x) noexcept
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

    void setPeaking (double fs, double f0, double q, double gainDb) noexcept
    {
        f0 = std::min (f0, fs * 0.45);
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w0 = 2.0 * kPiD * f0 / fs, c = std::cos (w0), s = std::sin (w0);
        const double alpha = s / (2.0 * q);
        set (1.0 + alpha * A, -2.0 * c, 1.0 - alpha * A, 1.0 + alpha / A, -2.0 * c, 1.0 - alpha / A);
    }

    void setHighShelf (double fs, double f0, double gainDb) noexcept
    {
        f0 = std::min (f0, fs * 0.45);
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w0 = 2.0 * kPiD * f0 / fs, c = std::cos (w0), s = std::sin (w0);
        const double S = 0.8;
        const double alpha = s / 2.0 * std::sqrt ((A + 1.0 / A) * (1.0 / S - 1.0) + 2.0);
        const double t = 2.0 * std::sqrt (A) * alpha;
        set (A * ((A + 1) + (A - 1) * c + t), -2.0 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - t),
             (A + 1) - (A - 1) * c + t, 2.0 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - t);
    }

    void setLowPass (double fs, double f0, double q) noexcept
    {
        f0 = std::min (f0, fs * 0.45);
        const double w0 = 2.0 * kPiD * f0 / fs, c = std::cos (w0), s = std::sin (w0);
        const double alpha = s / (2.0 * q);
        set ((1.0 - c) / 2.0, 1.0 - c, (1.0 - c) / 2.0, 1.0 + alpha, -2.0 * c, 1.0 - alpha);
    }

    void setHighPass (double fs, double f0, double q) noexcept
    {
        f0 = std::min (f0, fs * 0.45);
        const double w0 = 2.0 * kPiD * f0 / fs, c = std::cos (w0), s = std::sin (w0);
        const double alpha = s / (2.0 * q);
        set ((1.0 + c) / 2.0, -(1.0 + c), (1.0 + c) / 2.0, 1.0 + alpha, -2.0 * c, 1.0 - alpha);
    }

private:
    void set (double nb0, double nb1, double nb2, double na0, double na1, double na2) noexcept
    {
        b0 = (float) (nb0 / na0); b1 = (float) (nb1 / na0); b2 = (float) (nb2 / na0);
        a1 = (float) (na1 / na0); a2 = (float) (na2 / na0);
    }

    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f, z1 = 0.0f, z2 = 0.0f;
};
}
