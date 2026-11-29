// JChoir - reperes de periode (pitch marks) et trajectoire de hauteur lente
// Les reperes marquent un meme point de l'onde a chaque periode de la voix : ils servent a
// decouper des "grains" que les voix de choeur recollent a un autre rythme (methode PSOLA).
#pragma once
#include "Common.h"

namespace jchoir
{
struct Mark
{
    double   pos = 0;         // position (echantillons, fractionnaire)
    float    period = 0;      // periode locale (echantillons)
    float    raw = 0;         // hauteur mesuree (MIDI)
    float    slow = 0;        // trajectoire "sans vibrato" (MIDI)
    float    noteAge = 0;     // secondes depuis le debut de la note
    uint32_t noteId = 0, runId = 0;
};

class MarkTracker
{
public:
    static constexpr int kMarkRing = 512;

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        size = nextPow2 ((int) (0.6 * sr));  mask = size - 1;
        ring.assign ((size_t) size, 0.0f);
        corr.assign ((size_t) ((int) (0.5 * sr / PitchLimitHz) + 16), 0.0f);
        hang = (int64_t) (0.020 * sr);
        reset();
    }

    void reset()
    {
        std::fill (ring.begin(), ring.end(), 0.0f);
        pos = 0; head = 0; active = false; voicedFlag = false; voicedCount = 0; Tdet = 0; octaveStreak = 0;
        lastVoicedN = 0; runId = 0; noteId = 0; lostCount = 0;
        for (auto& m : marks) m = Mark {};
    }

    // appele a chaque nouvelle estimation du detecteur
    void setPitch (float hz, bool voiced)
    {
        voicedFlag = voiced && hz > 20.0f;
        Tdet = voicedFlag ? (float) (sr / hz) : 0.0f;
        voicedCount = voicedFlag ? voicedCount + 1 : 0;
        // le detecteur annonce-t-il soudain le double ou la moitie de la periode en cours ? (erreur d'octave probable)
        if (active && voicedFlag && lastPeriod > 0.0f)
        {
            const float ratio = Tdet / lastPeriod;
            const bool octave = std::fabs (ratio - 2.0f) < 0.2f || std::fabs (ratio - 0.5f) < 0.1f;
            octaveStreak = octave ? octaveStreak + 1 : 0;
        }
        else octaveStreak = 0;
    }

    inline void push (float x)
    {
        ring[(size_t) (pos & mask)] = x;
        ++pos;
        const int64_t n = pos - 1;
        if (! voicedFlag) { if (active && n - lastVoicedN > hang) endRun(); return; }
        lastVoicedN = n;
        if (Tdet < 6.0f) return;
        if (! active) { if (voicedCount >= 2) startRun (n); return; }
        nextMark (n);
    }

    // --- acces
    int64_t newest() const            { return pos - 1; }
    bool    isActive() const          { return active; }
    int64_t markHead() const          { return head; }
    const Mark& markAt (int64_t k) const { return marks[(size_t) (k % kMarkRing)]; }
    const Mark* lastMark() const      { return head > 0 ? &markAt (head - 1) : nullptr; }
    float   sample (int64_t i) const  { return (i < 0 || i >= pos) ? 0.0f : ring[(size_t) (i & mask)]; }

    inline float readInterp (double idx) const
    {
        const int64_t i0 = (int64_t) std::floor (idx);
        if (i0 < pos - size + 4 || i0 + 2 >= pos) return 0.0f;
        const float t = (float) (idx - (double) i0);
        const float xm1 = ring[(size_t) ((i0 - 1) & mask)], x0 = ring[(size_t) (i0 & mask)];
        const float x1 = ring[(size_t) ((i0 + 1) & mask)],  x2 = ring[(size_t) ((i0 + 2) & mask)];
        const float c1 = 0.5f * (x1 - xm1), c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2, c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * t + c2) * t + c1) * t + x0;
    }

    // repere le plus proche de l'instant t ; `cursor` accelere la recherche d'un appel a l'autre
    bool findNearest (double t, int64_t& cursor, int64_t& k, float& dist) const
    {
        if (head == 0) return false;
        const int64_t first = std::max<int64_t> (0, head - kMarkRing + 1);
        cursor = std::clamp<int64_t> (cursor, first, head - 1);
        while (cursor + 1 < head && std::fabs (markAt (cursor + 1).pos - t) <= std::fabs (markAt (cursor).pos - t)) ++cursor;
        while (cursor - 1 >= first && std::fabs (markAt (cursor - 1).pos - t) < std::fabs (markAt (cursor).pos - t)) --cursor;
        k = cursor;
        dist = (float) std::fabs (markAt (k).pos - t);
        return true;
    }

private:
    static constexpr float PitchLimitHz = 60.0f;

    void endRun() { active = false; lostCount = 0; }

    void startRun (int64_t n)
    {
        const float T = Tdet;
        const int64_t lo = (int64_t) (n - 1.5f * T), hi = (int64_t) (n - 0.5f * T);
        if (lo < 8) return;
        int64_t best = lo; float bv = -1e30f;
        for (int64_t i = lo; i <= hi; ++i) { const float v = ring[(size_t) (i & mask)]; if (v > bv) { bv = v; best = i; } }
        double p = (double) best;
        const float a = sample (best - 1), b = sample (best), c = sample (best + 1);
        const float den = a - 2.0f * b + c;
        if (std::fabs (den) > 1e-9f) p += std::clamp (0.5f * (a - c) / den, -0.5f, 0.5f);

        ++runId; ++noteId; active = true; lostCount = 0;
        lastMarkPos = p; lastPeriod = T; slow = hzToMidi ((float) (sr / (double) T)); noteRef = slow; noteStartPos = p;
        addMark (p, T, slow);
    }

    void nextMark (int64_t n)
    {
        float Texp = lastPeriod;
        if (std::fabs (Tdet - Texp) > 0.12f * Texp) Texp = (octaveStreak > 0 && octaveStreak < 12) ? lastPeriod : Tdet;   // saut d'octave isole = on garde la periode actuelle
        else Texp = 0.7f * lastPeriod + 0.3f * Tdet;
        const int r = std::max (2, (int) (0.2f * Texp)), Hw = std::max (2, (int) (0.5f * Texp));
        const double expected = lastMarkPos + (double) Texp;
        const int64_t pc = (int64_t) std::llround (expected), pLo = pc - r, pHi = pc + r;
        if (n < pHi + Hw + 1) return;                                    // pas encore assez d'echantillons
        const int nc = (int) (pHi - pLo + 1);
        if ((size_t) nc > corr.size()) { endRun(); return; }

        const int64_t c0 = (int64_t) std::llround (lastMarkPos);
        float eRef = 1e-12f;
        for (int i = -Hw; i <= Hw; ++i) { const float v = sample (c0 + i); eRef += v * v; }

        int bestI = 0; float bestC = -2.0f;
        for (int j = 0; j < nc; ++j)
        {
            const int64_t p = pLo + j;
            float s = 0.0f, e = 1e-12f;
            for (int i = -Hw; i <= Hw; ++i) { const float u = ring[(size_t) ((p + i) & mask)], v = sample (c0 + i); s += u * v; e += u * u; }
            const float cc = s / std::sqrt (eRef * e);
            corr[(size_t) j] = cc;
            if (cc > bestC) { bestC = cc; bestI = j; }
        }

        double pf = (double) (pLo + bestI);
        if (bestI > 0 && bestI < nc - 1)
        {
            const float a = corr[(size_t) bestI - 1], b = corr[(size_t) bestI], c = corr[(size_t) bestI + 1];
            const float den = a - 2.0f * b + c;
            if (std::fabs (den) > 1e-9f) pf += std::clamp (0.5f * (a - c) / den, -0.5f, 0.5f);
        }
        const float per = (float) (pf - lastMarkPos);
        if (bestC < 0.35f || per < 0.5f * Texp || per > 1.6f * Texp)
        {
            if (++lostCount >= 3) endRun(); else lastMarkPos = expected;
            return;
        }
        lostCount = 0;
        const float smoothPer = 0.5f * (per + lastPeriod);
        lastMarkPos = pf; lastPeriod = smoothPer;
        addMark (pf, smoothPer, hzToMidi ((float) (sr / (double) smoothPer)));
    }

    void addMark (double p, float period, float raw)
    {
        const float dt = period / (float) sr, dev = raw - slow;
        const float tau = std::fabs (dev) > 0.45f ? 0.02f : 0.10f;      // suit vite les changements de note, lentement le vibrato
        slow += (1.0f - std::exp (-dt / tau)) * dev;
        if (std::fabs (slow - noteRef) > 0.8f) { noteRef = slow; noteStartPos = p; ++noteId; }
        Mark m; m.pos = p; m.period = period; m.raw = raw; m.slow = slow;
        m.noteAge = (float) ((p - noteStartPos) / sr); m.noteId = noteId; m.runId = runId;
        marks[(size_t) (head % kMarkRing)] = m;
        ++head;
    }

    double sr = 48000.0;
    int size = 32768, mask = 32767;
    std::vector<float> ring, corr;
    std::array<Mark, kMarkRing> marks {};
    int64_t pos = 0, head = 0, lastVoicedN = 0, hang = 960;
    bool active = false, voicedFlag = false;
    int voicedCount = 0, lostCount = 0, octaveStreak = 0;
    float Tdet = 0.0f, lastPeriod = 100.0f, slow = 60.0f, noteRef = 60.0f;
    double lastMarkPos = 0, noteStartPos = 0;
    uint32_t runId = 0, noteId = 0;
};
} // namespace jchoir
