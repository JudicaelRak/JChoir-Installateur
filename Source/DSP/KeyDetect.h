// JChoir - detection de tonalite (profils de Krumhansl-Schmuckler) a partir d'un histogramme des 12 notes
#pragma once
#include "Common.h"

namespace jchoir
{
struct KeyResult { int key = 0; int minor = 0; float confidence = 0.0f; float total = 0.0f; };

inline KeyResult detectKey (const std::array<float, 12>& hist)
{
    static constexpr float majorProfile[12] = { 6.35f, 2.23f, 3.48f, 2.33f, 4.38f, 4.09f, 2.52f, 5.19f, 2.39f, 3.66f, 2.29f, 2.88f };
    static constexpr float minorProfile[12] = { 6.33f, 2.68f, 3.52f, 5.38f, 2.60f, 3.53f, 2.54f, 4.75f, 3.98f, 2.69f, 3.34f, 3.17f };
    KeyResult r;
    for (float v : hist) r.total += v;
    if (r.total < 1e-6f) return r;

    float mh = r.total / 12.0f, best = -2.0f, second = -2.0f;
    for (int mode = 0; mode < 2; ++mode)
    {
        const float* p = mode == 0 ? majorProfile : minorProfile;
        float mp = 0.0f; for (int i = 0; i < 12; ++i) mp += p[i]; mp /= 12.0f;
        for (int t = 0; t < 12; ++t)
        {
            float sxy = 0.0f, sxx = 0.0f, syy = 0.0f;
            for (int i = 0; i < 12; ++i)
            {
                const float x = hist[(size_t) ((i + t) % 12)] - mh, y = p[i] - mp;
                sxy += x * y; sxx += x * x; syy += y * y;
            }
            const float c = sxy / std::sqrt (sxx * syy + 1e-12f);
            if (c > best) { second = best; best = c; r.key = t; r.minor = mode; }
            else if (c > second) second = c;
        }
    }
    r.confidence = std::clamp ((best - second) * 4.0f + 0.5f * std::max (0.0f, best), 0.0f, 1.0f);
    return r;
}
} // namespace jchoir
