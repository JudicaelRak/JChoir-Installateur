// JChoir - par J'Cael Rk : outils communs (sans JUCE)
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace jchoir
{
constexpr float kPi    = 3.14159265358979323846f;
constexpr float kTwoPi = 2.0f * kPi;

inline float hzToMidi (float f)          { return 69.0f + 12.0f * std::log2 (f / 440.0f); }
inline float midiToHz (float m)          { return 440.0f * std::exp2 ((m - 69.0f) / 12.0f); }
inline int   posMod (int a, int b)       { const int m = a % b; return m < 0 ? m + b : m; }
inline int   floorDiv (int a, int b)     { int q = a / b; if ((a % b != 0) && ((a < 0) != (b < 0))) --q; return q; }
inline float smoothstep01 (float x)      { x = std::clamp (x, 0.0f, 1.0f); return x * x * (3.0f - 2.0f * x); }
inline int   nextPow2 (int v)            { int s = 1; while (s < v) s <<= 1; return s; }

// petit generateur pseudo-aleatoire (xorshift) : rapide, sans allocation
struct Rng
{
    uint32_t s = 1;
    explicit Rng (uint32_t seed = 1) { s = seed * 2654435761u + 0x9e3779b9u; if (s == 0) s = 1; }
    uint32_t nextU()  { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float next01()    { return (float) (nextU() >> 8) * (1.0f / 16777216.0f); }
    float nextBi()    { return next01() * 2.0f - 1.0f; }
    float gauss()     { return (next01() + next01() + next01() + next01() - 2.0f) * 1.7320508f; }   // ~N(0,1)
};

inline float hash01 (uint32_t a, uint32_t b)
{
    uint32_t h = a * 0x9e3779b1u ^ (b + 0x7f4a7c15u) * 0x85ebca6bu;
    h ^= h >> 15; h *= 0x2c1b3c6du; h ^= h >> 12; h *= 0x297a2d39u; h ^= h >> 15;
    return (float) (h >> 8) * (1.0f / 16777216.0f);
}

// demi-fenetre de Hann : 0.5 + 0.5*cos(pi*u), u dans [0,1]
class HannTable
{
public:
    static inline float at (float u)
    {
        if (u >= 1.0f) return 0.0f;
        const float f = u * 1024.0f; const int i = (int) f; const float fr = f - (float) i;
        return kTable[(size_t) i] + fr * (kTable[(size_t) i + 1] - kTable[(size_t) i]);
    }
private:
    static std::array<float, 1026> make()
    {
        std::array<float, 1026> t {};
        for (int i = 0; i < 1026; ++i) t[(size_t) i] = 0.5f + 0.5f * std::cos (kPi * (float) i / 1024.0f);
        return t;
    }
    static inline const std::array<float, 1026> kTable = make();
};

//==============================================================================
// Gamme (majeure / mineure naturelle) et intervalles diatoniques
class Scale
{
public:
    void set (int rootPitchClass, int type) { root = posMod (rootPitchClass, 12); minor = (type == 1); }

    int degreeOf (int note) const
    {
        const int rel = posMod (note - root, 12);
        const int* p = pattern();
        for (int i = 0; i < 7; ++i) if (p[i] == rel) return i;
        return -1;
    }
    int nearestScaleNote (float midi) const
    {
        const int base = (int) std::floor (midi);
        int best = base; float bestDist = 1e9f;
        for (int n = base - 6; n <= base + 7; ++n)
        {
            if (degreeOf (n) < 0) continue;
            const float d = std::fabs ((float) n - midi);
            if (d < bestDist) { bestDist = d; best = n; }
        }
        return best;
    }
    // steps = +2 (tierce au-dessus), -2, +4 (quinte), -4 ...
    int diatonicInterval (int note, int steps) const
    {
        const int deg = std::max (0, degreeOf (note));
        const int target = deg + steps;
        const int oct = floorDiv (target, 7);
        const int idx = target - oct * 7;
        return 12 * oct + pattern()[idx] - pattern()[deg];
    }
private:
    static constexpr int kMajor[7] = { 0, 2, 4, 5, 7, 9, 11 };
    static constexpr int kMinor[7] = { 0, 2, 3, 5, 7, 8, 10 };
    const int* pattern() const { return minor ? kMinor : kMajor; }
    int root = 0; bool minor = false;
};
} // namespace jchoir
