// JChoir - detection de hauteur YIN (plage reglable selon le type de voix)
#pragma once
#include "Common.h"

namespace jchoir
{
class PitchDetector
{
public:
    static constexpr float kAllocMinHz = 70.0f, kAllocMaxHz = 1300.0f;

    void prepare (double sampleRate)
    {
        decim = std::max (1, (int) std::lround (sampleRate / std::clamp (20.0 * (double) kAllocMaxHz, 8000.0, sampleRate)));
        fs = (float) (sampleRate / decim);
        tauMaxAlloc = (int) (fs / kAllocMinHz) + 1;
        W = (int) (1.2f * (float) tauMaxAlloc);
        hop = std::max (16, (int) (fs * 0.004f));              // une estimation toutes les 4 ms
        H = W + tauMaxAlloc + 2;
        ring.assign ((size_t) H, 0.0f);  work.assign ((size_t) H, 0.0f);
        d.assign ((size_t) tauMaxAlloc + 2, 0.0f);  cmnd.assign ((size_t) tauMaxAlloc + 2, 1.0f);
        setRange (75.0f, kAllocMaxHz);
        reset();
    }

    void setRange (float fmin, float fmax)
    {
        fmin = std::max (fmin, kAllocMinHz);  fmax = std::min (fmax, kAllocMaxHz);
        tauMin = std::max (2, (int) (fs / fmax));
        tauMax = std::min (tauMaxAlloc, (int) (fs / fmin) + 1);
    }

    void reset()
    {
        std::fill (ring.begin(), ring.end(), 0.0f);
        wr = 0; acc = 0.0f; accCount = 0; sinceDetect = 0;
        voiced = false; midi = -1.0f; hz = 0.0f; hist = { { -1.0f, -1.0f, -1.0f } };
    }

    void  setThresholdDb (float db) { gateLin = std::pow (10.0f, db / 20.0f); }
    bool  isVoiced() const          { return voiced; }
    float getMidi() const           { return midi; }
    float getHz() const             { return hz; }

    // renvoie true quand une nouvelle estimation vient d'etre calculee
    inline bool push (float x)
    {
        acc += x;
        if (++accCount < decim) return false;
        ring[(size_t) wr] = acc / (float) decim;
        acc = 0.0f; accCount = 0;
        if (++wr >= H) wr = 0;
        if (++sinceDetect >= hop) { sinceDetect = 0; detect(); return true; }
        return false;
    }

private:
    void detect()
    {
        for (int i = 0; i < H; ++i) work[(size_t) i] = ring[(size_t) ((wr + i) % H)];

        float e = 0.0f;
        for (int i = H - W; i < H; ++i) e += work[(size_t) i] * work[(size_t) i];
        if (std::sqrt (e / (float) W) < gateLin) { voiced = false; return; }

        for (int tau = 1; tau <= tauMax; ++tau)
        {
            float s = 0.0f;
            const float* a = work.data() + (H - W);                    // les W echantillons les plus recents...
            const float* b = a - tau;                                  // ...compares a eux-memes decales de tau
            for (int j = 0; j < W; ++j) { const float df = a[j] - b[j]; s += df * df; }
            d[(size_t) tau] = s;
        }
        cmnd[0] = 1.0f;
        float run = 0.0f;
        for (int tau = 1; tau <= tauMax; ++tau)
        {
            run += d[(size_t) tau];
            cmnd[(size_t) tau] = run > 1e-12f ? d[(size_t) tau] * (float) tau / run : 1.0f;
        }

        int best = -1;
        for (int tau = tauMin; tau <= tauMax; ++tau)
            if (cmnd[(size_t) tau] < 0.15f)
            {
                while (tau + 1 <= tauMax && cmnd[(size_t) tau + 1] < cmnd[(size_t) tau]) ++tau;
                best = tau; break;
            }
        if (best < 0)
        {
            float m = 1e9f;
            for (int tau = tauMin; tau <= tauMax; ++tau)
                if (cmnd[(size_t) tau] < m) { m = cmnd[(size_t) tau]; best = tau; }
            if (m > 0.30f) best = -1;
        }
        if (best < 0) { voiced = false; return; }

        // erreur d'octave classique (surtout avec du bruit) : si la moitie ou le tiers de la periode est presque aussi bon, on prend la plus courte
        for (int div = 2; div <= 3; ++div)
        {
            const int t0 = (int) std::lround ((float) best / (float) div);
            int bt = -1; float bc = 1e9f;
            for (int t = std::max (tauMin, t0 - 2); t <= std::min (tauMax, t0 + 2); ++t)
                if (cmnd[(size_t) t] < bc) { bc = cmnd[(size_t) t]; bt = t; }
            if (bt >= 0 && bc < 0.25f && bc < cmnd[(size_t) best] + 0.10f) best = bt;
        }

        float tb = (float) best;
        if (best > 1 && best < tauMax)
        {
            const float a = cmnd[(size_t) best - 1], b = cmnd[(size_t) best], c = cmnd[(size_t) best + 1];
            const float den = a - 2.0f * b + c;
            if (std::fabs (den) > 1e-9f) tb += 0.5f * (a - c) / den;
        }
        hz = fs / tb;
        const float m = hzToMidi (hz);
        hist[0] = hist[1]; hist[1] = hist[2]; hist[2] = m;
        if (hist[0] < 0.0f) midi = m;
        else { auto h = hist; std::sort (h.begin(), h.end()); midi = h[1]; }
        voiced = true;
    }

    int decim = 2, tauMin = 12, tauMax = 171, tauMaxAlloc = 171, W = 200, hop = 96, H = 400;
    float fs = 24000.0f, gateLin = 0.003f, midi = -1.0f, hz = 0.0f;
    std::vector<float> ring, work, d, cmnd;
    int wr = 0, accCount = 0, sinceDetect = 0;
    float acc = 0.0f;
    bool voiced = false;
    std::array<float, 3> hist { { -1.0f, -1.0f, -1.0f } };
};
} // namespace jchoir
