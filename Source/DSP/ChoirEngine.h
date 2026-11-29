// JChoir - moteur de choeur naturel (sans JUCE)
//
//  entree -> detection de hauteur -> reperes de periode -> pour chaque voix du choeur :
//  grains recolles a la hauteur voulue (les voyelles/formants restent a leur place),
//  vibrato propre a chaque voix, glissando d'attaque, micro-derives, souffle, retard de phrase.
#pragma once
#include <atomic>
#include "Common.h"
#include "Filters.h"
#include "PitchDetector.h"
#include "MarkTracker.h"

namespace jchoir
{
class ChoirEngine
{
public:
    static constexpr int kLayers = 7, kMaxVoices = 4, kChunk = 32;
    // couches : 0 unisson, 1 octave-, 2 quinte-, 3 tierce-, 4 tierce+, 5 quinte+, 6 octave+

    struct LayerParams { bool on = false; float gain = 1.0f; float pan = 0.0f; };

    struct Params
    {
        int key = 0, scale = 0;            // tonalite (0 = Do) ; 0 majeur / 1 mineur
        int voiceType = 0;                 // 0 auto, 1 soprano, 2 alto, 3 tenor, 4 basse
        int style = 0;                     // 0 chaud, 1 brillant, 2 puissant
        int voices = 3;                    // voix par couche, 1..4
        std::array<LayerParams, kLayers> layer {};
        float spread = 0.7f;               // largeur stereo des voix d'une meme couche
        float detuneCents = 8.0f;
        float humanize = 0.5f;             // retard de phrase, glissandos d'attaque, micro-derives
        float vibrato = 0.5f;              // quantite de vibrato (0 = aucun)
        float follow = 0.3f;               // part du jeu (vibrato, nuances) de la voix d'origine que les voix reprennent
        float tune = 0.0f;                 // correction de justesse vers la gamme
        float gateDb = -50.0f;
        float air = 0.15f;                 // souffle
        float consonants = 0.6f;           // passage des consonnes (sons non voises)
        float formantTrack = 1.0f;         // les voyelles suivent la hauteur comme chez un vrai choeur
        int   timbre = 0;                  // 0 inchange, 1 voix de femme, 2 voix d'homme, 3 mixte (selon le registre de chaque voix)
        float timbreAmount = 1.0f;         // force du changement de timbre
        float formantShift = 0.0f;         // -1..1 : decalage des voyelles de toutes les voix (+-0,25 octave)
        uint32_t seed = 1;
    };

    void prepare (double sr)
    {
        sampleRate = sr;
        latency = (int) std::lround (0.036 * sr);
        detector.prepare (sr);
        tracker.prepare (sr);
        accSize = nextPow2 ((int) (0.2 * sr));
        // table de bruit de souffle (filtre 1,5 - 7 kHz), lue a des positions differentes par chaque voix
        noiseTable.assign (65536, 0.0f);
        { Rng r (777); Biquad hp, lp; hp.setHighPass (sr, 1500.0, 0.7); lp.setLowPass (sr, std::min (7000.0, sr * 0.45), 0.7);
          float peak = 1e-6f; for (auto& v : noiseTable) { v = lp.process (hp.process (r.nextBi())); peak = std::max (peak, std::fabs (v)); }
          const float g = 0.5f / peak; for (auto& v : noiseTable) v *= g; }

        for (int l = 0; l < kLayers; ++l)
            for (int v = 0; v < kMaxVoices; ++v)
                voices[(size_t) l][(size_t) v].init (l, v, seedBase, accSize);
        resetState();
    }

    void reset() { detector.reset(); tracker.reset(); resetState(); }

    void setParams (const Params& p)
    {
        params = p;
        if (p.seed != seedBase) { seedBase = p.seed; for (int l = 0; l < kLayers; ++l) for (int v = 0; v < kMaxVoices; ++v) voices[(size_t) l][(size_t) v].init (l, v, seedBase, accSize); }
        static constexpr float rangeMin[5] = { 75.0f, 190.0f, 150.0f, 100.0f, 70.0f };
        static constexpr float rangeMax[5] = { 1300.0f, 1300.0f, 900.0f, 650.0f, 420.0f };
        const int t = std::clamp (p.voiceType, 0, 4);
        detector.setRange (rangeMin[t], rangeMax[t]);
        detector.setThresholdDb (p.gateDb);
        scale.set (p.key, p.scale);
    }

    int   getLatencySamples() const { return latency; }
    float getDetectedMidi() const   { return detector.isVoiced() ? detector.getMidi() : -1.0f; }
    float getLayerLevel (int l) const { return pubLevel[(size_t) l].load (std::memory_order_relaxed); }   // niveau de chaque partie (lineaire)
    float getLayerMidi (int l) const  { return pubMidi[(size_t) l].load (std::memory_order_relaxed); }    // note chantee par la partie (MIDI), -1 = silence
    std::array<float, 12> getKeyHistogram() const { std::array<float, 12> h; for (size_t i = 0; i < 12; ++i) h[i] = pubHist[i].load (std::memory_order_relaxed); return h; }

    // mono : entree ; wetL / wetR : sortie du choeur (ecrasee)
    void process (const float* mono, float* wetL, float* wetR, int n)
    {
        for (int pos = 0; pos < n; pos += kChunk)
        {
            const int len = std::min (kChunk, n - pos);
            updateControl();
            for (int i = 0; i < len; ++i)
            {
                const float x = mono[pos + i];
                if (detector.push (x)) tracker.setPitch (detector.getHz(), detector.isVoiced());
                tracker.push (x);
                const int64_t o = tracker.newest() - latency;             // echantillon de sortie a produire
                float l = 0.0f, r = 0.0f;
                if (o >= 0) emit (o, l, r);
                wetL[pos + i] = l; wetR[pos + i] = r;
            }
        }
    }

private:
    enum class GrainResult { Wait, Skip, Ready };

    struct Voice
    {
        int layer = 0, index = 0;
        float panBase = 0, detuneBias = 0, vibRate0 = 5.5f, vibDepth0 = 1, vibDelay = 0.3f, delayFrac = 0, formVar = 0, scoopTau = 0.06f;
        uint32_t id = 0, noisePos = 0;
        Rng rng;
        std::vector<float> acc; int mask = 0;
        double nextEpoch = 0;
        int64_t cursor = 0;
        uint32_t runId = 0xffffffffu;
        float delay = 0, off = 0, vibPhase = 0, n1 = 0, n2 = 0, jit = 0, prevTout = 100.0f, breathEnv = 0, airMul = 1.0f, tfBias = 0.0f, lastTarget = -1.0f;
        bool offInit = false, active = false, needInit = true;
        float gain = 0, targetGain = 0, panL = 0.7071f, panR = 0.7071f;
        struct Pending { bool valid = false; double epoch = 0, srcPos = 0; float Lo = 0, Tout = 0, phi = 1, g = 1; } pend;

        void init (int l, int v, uint32_t seed, int accSize)
        {
            layer = l; index = v; id = (uint32_t) (l * 8 + v);
            rng = Rng (seed * 7919u + id * 104729u + 13u);
            const bool lead = (l == 0 && v == 0);
            detuneBias = lead ? 0.0f : rng.nextBi();
            vibRate0 = 4.9f + 1.5f * rng.next01();
            vibDepth0 = 0.7f + 0.6f * rng.next01();
            vibDelay = 0.18f + 0.35f * rng.next01();
            delayFrac = lead ? 0.0f : rng.next01();
            formVar = (rng.next01() - 0.5f) * 0.06f;
            scoopTau = 0.04f + 0.05f * rng.next01();
            tfBias = rng.nextBi() * 0.2f;
            vibPhase = rng.next01();
            noisePos = (uint32_t) (rng.nextU() & 0xffffu);
            const float k = (float) (l * kMaxVoices + v) * 0.618034f + 0.2f;
            panBase = lead ? 0.0f : (k - std::floor (k)) * 2.0f - 1.0f;
            acc.assign ((size_t) accSize, 0.0f); mask = accSize - 1;
            needInit = true; active = false; gain = 0.0f;
        }
    };

    void resetState()
    {
        for (auto& row : voices) for (auto& v : row) { std::fill (v.acc.begin(), v.acc.end(), 0.0f); v.needInit = true; v.active = false; v.gain = 0.0f; v.pend.valid = false; v.runId = 0xffffffffu; v.offInit = false; }
        voicedGain = 0.0f; consCursor = 0;
        levelEnv.fill (0.0f); hist.fill (0.0f); avgMidi = 55.0f;
        for (auto& a : pubLevel) a.store (0.0f);
        for (auto& a : pubMidi) a.store (-1.0f);
        for (auto& a : pubHist) a.store (0.0f);
    }

    //--------------------------------------------------------------------- controle (toutes les 32 echantillons)
    void updateControl()
    {
        const int nv = std::clamp (params.voices, 1, kMaxVoices);
        for (int l = 0; l < kLayers; ++l)
        {
            const auto& lp = params.layer[(size_t) l];
            for (int v = 0; v < kMaxVoices; ++v)
            {
                Voice& vc = voices[(size_t) l][(size_t) v];
                vc.targetGain = (lp.on && v < nv) ? lp.gain / std::sqrt ((float) nv) : 0.0f;
                const bool wasActive = vc.active;
                vc.active = vc.targetGain > 0.0f || vc.gain > 1e-4f;
                if (vc.active && ! wasActive) activate (vc);
                const float pan = std::clamp (lp.pan + params.spread * vc.panBase * (1.0f - 0.5f * std::fabs (lp.pan)), -1.0f, 1.0f);
                const float ang = (pan + 1.0f) * 0.25f * kPi;
                vc.panL = std::cos (ang); vc.panR = std::sin (ang);
            }
        }

        // --- informations pour l'interface : niveaux, note chantee par chaque partie, histogramme des notes (detection de tonalite)
        const float dt = (float) kChunk / (float) sampleRate;
        for (int l = 0; l < kLayers; ++l)
        {
            float sum = 0.0f; int cnt = 0;
            for (int v = 0; v < kMaxVoices; ++v)
            {
                const Voice& vc = voices[(size_t) l][(size_t) v];
                if (vc.active && vc.gain > 0.01f && vc.lastTarget > 0.0f) { sum += vc.lastTarget; ++cnt; }
            }
            pubMidi[(size_t) l].store (cnt > 0 ? sum / (float) cnt : -1.0f, std::memory_order_relaxed);
            pubLevel[(size_t) l].store (levelEnv[(size_t) l], std::memory_order_relaxed);
        }
        const float decay = std::exp (-dt / 30.0f);
        for (auto& h : hist) h *= decay;
        if (detector.isVoiced())
            if (const Mark* m = tracker.lastMark())
            {
                hist[(size_t) posMod ((int) std::lround (m->slow), 12)] += dt;
                avgMidi += (1.0f - std::exp (-dt / 5.0f)) * (m->slow - avgMidi);
            }
        for (size_t i = 0; i < 12; ++i) pubHist[i].store (hist[i], std::memory_order_relaxed);
    }

    void activate (Voice& v)
    {
        std::fill (v.acc.begin(), v.acc.end(), 0.0f);
        v.pend.valid = false;
        v.nextEpoch = (double) (tracker.newest() - latency) + 1.0;
        v.cursor = tracker.markHead() - 1;
        v.runId = 0xffffffffu; v.offInit = false;
    }

    //--------------------------------------------------------------------- une voix : preparer / placer un grain
    GrainResult prepareGrain (Voice& v)
    {
        const double tIn = v.nextEpoch - (double) v.delay;
        int64_t k = 0; float dist = 0.0f;
        const bool has = tracker.findNearest (tIn, v.cursor, k, dist);
        const Mark* last = tracker.lastMark();
        if (! has || dist > 0.8f * tracker.markAt (k).period)
        {
            if (last != nullptr && tIn > last->pos && tracker.isActive()) return GrainResult::Wait;   // reperes pas encore la
            return GrainResult::Skip;
        }
        const Mark& m = tracker.markAt (k);
        if (m.runId != v.runId)                                      // nouvelle phrase : nouveau petit retard, on repart proprement
        {
            v.runId = m.runId; v.offInit = false;
            v.delay = v.delayFrac * 0.028f * (float) sampleRate * params.humanize;
        }

        // --- hauteur voulue
        static constexpr int steps[kLayers]  = { 0, 0, -4, -2, 2, 4, 0 };
        static constexpr int chrom[kLayers]  = { 0, -12, 0, 0, 0, 0, 12 };
        const float slow = m.slow, raw = m.raw;
        const int q = scale.nearestScaleNote (slow);
        const float tuned = slow + params.tune * ((float) q - slow);
        const int interval = (steps[v.layer] != 0 ? scale.diatonicInterval (q, steps[v.layer]) : 0) + chrom[v.layer];
        const float desired = tuned + (float) interval - slow;
        const float dtPrev = v.prevTout / (float) sampleRate;
        if (! v.offInit) { v.off = desired; v.offInit = true; }
        else v.off += (desired - v.off) * (1.0f - std::exp (-dtPrev / 0.030f));       // petit glissando entre deux intervalles

        // --- timbre : voix de femme / d'homme / mixte (les voyelles bougent, pas la hauteur)
        float tf = 0.5f, timbreOct = 0.0f, airMul = 1.0f, rateMul = 1.0f, depthMul = 1.0f;
        if (params.timbre != 0)
        {
            const float reg = slow + v.off;                                          // registre (MIDI) de cette voix
            if (params.timbre == 1) tf = 1.0f;
            else if (params.timbre == 2) tf = 0.0f;
            else tf = std::clamp (smoothstep01 ((reg - 51.0f) / 8.0f) + 0.5f * v.tfBias, 0.0f, 1.0f);   // mixte : graves = hommes, aigus = femmes
            float inF;                                                               // la voix qui chante est-elle plutot feminine ou masculine ?
            switch (params.voiceType) { case 1: inF = 1.0f; break; case 2: inF = 0.85f; break; case 3: inF = 0.15f; break; case 4: inF = 0.0f; break; default: inF = smoothstep01 ((avgMidi - 49.0f) / 9.0f); }
            auto phiOf = [] (float x) { return 0.915f + 0.17f * x; };               // longueur du conduit vocal : voix d'homme ... voix de femme (x1,19)
            const float a = params.timbreAmount, g = 2.0f * tf - 1.0f;
            timbreOct = a * std::log2 (phiOf (tf) / phiOf (inF));
            airMul = 1.0f + a * (0.75f + 0.75f * tf - 1.0f);                 // voix de femme : plus de souffle ; voix d'homme : un peu moins
            rateMul = 1.0f + a * 0.05f * g;
            depthMul = 1.0f + a * 0.10f * g;
        }
        v.airMul = airMul;

        // --- expression propre a la voix
        static constexpr float typeRate[5]  = { 1.00f, 1.10f, 1.02f, 0.97f, 0.92f };
        static constexpr float typeDepth[5] = { 1.00f, 1.15f, 1.00f, 0.95f, 0.85f };
        static constexpr float typeForm[5]  = { 0.0f, 0.03f, 0.0f, -0.02f, -0.05f };       // octaves
        static constexpr float styleDepth[3] = { 1.0f, 0.8f, 0.5f };
        static constexpr float styleRate[3]  = { 0.95f, 1.12f, 1.0f };
        static constexpr float styleForm[3]  = { -0.04f, 0.05f, 0.0f };
        const int ty = std::clamp (params.voiceType, 0, 4), st = std::clamp (params.style, 0, 2);

        const float aN = 1.0f - std::exp (-dtPrev / 0.4f), nrm = std::sqrt ((2.0f - aN) / aN);
        v.n1 += aN * (v.rng.gauss() - v.n1); v.n2 += aN * (v.rng.gauss() - v.n2);
        const float aJ = 0.4f; v.jit += aJ * (v.rng.gauss() - v.jit);
        const float age = m.noteAge;
        const float env = smoothstep01 ((age - v.vibDelay) / 0.35f);
        const float rate = v.vibRate0 * typeRate[ty] * styleRate[st] * rateMul * (1.0f + 0.06f * v.n1 * nrm);
        v.vibPhase += rate * dtPrev; v.vibPhase -= std::floor (v.vibPhase);
        const float depth = 28.0f * v.vibDepth0 * typeDepth[ty] * styleDepth[st] * depthMul * params.vibrato * 2.0f * env * (1.0f + 0.15f * v.n2 * nrm);
        const float vib = depth * (std::sin (kTwoPi * v.vibPhase) + 0.06f * std::sin (2.0f * kTwoPi * v.vibPhase + 1.3f));
        const float jitter = 2.5f * params.humanize * v.jit * 1.3f;
        const float h = hash01 (m.noteId, v.id);
        const float scoopDepth = (h < 0.6f ? h / 0.6f : 0.0f) * 45.0f * params.humanize;
        const float scoop = -scoopDepth * std::exp (-age / v.scoopTau);
        const float trem = 1.0f + 0.05f * env * params.vibrato * 2.0f * std::sin (kTwoPi * v.vibPhase + 0.6f);

        const float target = slow + v.off + v.detuneBias * params.detuneCents * 0.01f
                           + (vib + jitter + scoop) * 0.01f + params.follow * (raw - slow);
        v.lastTarget = target;
        const float Tout = (float) sampleRate / midiToHz (target);

        // --- voyelles : suivent la hauteur comme dans un vrai choeur (voix plus aigues = conduit vocal plus court)
        const float phiOct = 0.0145f * params.formantTrack * v.off + typeForm[ty] * params.formantTrack + styleForm[st] + v.formVar
                           + timbreOct + 0.25f * params.formantShift;
        const float phi = std::clamp (std::exp2 (phiOct), 0.7f, 1.5f);

        const float Tk = m.period;
        float Lo = std::max (Tk / phi, 0.65f * Tout);
        if (Lo * phi > 1.6f * Tk) Lo = 1.6f * Tk / phi;                  // ne pas lire plus loin que ce qui est deja arrive
        v.pend.valid = true; v.pend.epoch = v.nextEpoch; v.pend.srcPos = m.pos; v.pend.Lo = Lo; v.pend.Tout = Tout; v.pend.phi = phi;
        v.pend.g = (Tout / Lo) * trem;
        return GrainResult::Ready;
    }

    void placeGrain (Voice& v)
    {
        const auto& p = v.pend;
        const int64_t base = (int64_t) std::floor (p.epoch);
        const float frac = (float) (p.epoch - (double) base);
        const int L = (int) std::ceil (p.Lo) + 1;
        const float invLo = 1.0f / p.Lo;
        for (int i = -L; i <= L; ++i)
        {
            const float rel = (float) i - frac;
            const float u = std::fabs (rel) * invLo;
            if (u >= 1.0f) continue;
            const float w = HannTable::at (u);
            v.acc[(size_t) ((base + i) & v.mask)] += p.g * w * tracker.readInterp (p.srcPos + (double) (rel * p.phi));
        }
        v.nextEpoch = p.epoch + (double) p.Tout;
        v.prevTout = p.Tout;
        v.pend.valid = false;
    }

    //--------------------------------------------------------------------- sortie d'un echantillon
    void emit (int64_t o, float& outL, float& outR)
    {
        const float gSlew = 1.0f - std::exp (-1.0f / (float) (sampleRate * 0.015));
        for (int l = 0; l < kLayers; ++l)
            for (int vi = 0; vi < kMaxVoices; ++vi)
            {
                Voice& v = voices[(size_t) l][(size_t) vi];
                if (! v.active) continue;

                for (int guard = 0; guard < 16; ++guard)
                {
                    if (! v.pend.valid)
                    {
                        if (v.nextEpoch > (double) o + 0.040 * sampleRate) break;        // inutile de calculer trop en avance
                        const auto res = prepareGrain (v);
                        if (res == GrainResult::Wait) break;
                        if (res == GrainResult::Skip) { v.nextEpoch += 0.003 * sampleRate; continue; }
                    }
                    if (v.pend.epoch - (double) v.pend.Lo > (double) o) break;           // ce grain ne touche pas encore l'echantillon o
                    placeGrain (v);
                }

                float y = v.acc[(size_t) (o & v.mask)];
                v.acc[(size_t) (o & v.mask)] = 0.0f;
                v.breathEnv += 0.002f * (std::fabs (y) - v.breathEnv);
                y += params.air * v.airMul * 0.5f * v.breathEnv * noiseTable[(size_t) ((v.noisePos++) & 0xffffu)] * 4.0f;
                v.gain += (v.targetGain - v.gain) * gSlew;
                const float g = v.gain * y;
                layerAcc[(size_t) l] += g;
                outL += g * v.panL; outR += g * v.panR;
            }

        for (int l = 0; l < kLayers; ++l)                                           // vumetre de chaque partie (attaque rapide, retombee lente)
        {
            const float x = std::fabs (layerAcc[(size_t) l]) * kMaster; layerAcc[(size_t) l] = 0.0f;
            levelEnv[(size_t) l] += (x > levelEnv[(size_t) l] ? 0.05f : 0.0004f) * (x - levelEnv[(size_t) l]);
        }

        // consonnes : ce qui n'est pas voise (s, t, souffle...) passe tel quel, une seule fois
        int64_t k = 0; float dist = 0.0f;
        const bool has = tracker.findNearest ((double) o, consCursor, k, dist);
        const bool covered = has && dist < 1.2f * tracker.markAt (k).period;
        voicedGain += ((covered ? 1.0f : 0.0f) - voicedGain) * (1.0f - std::exp (-1.0f / (float) (sampleRate * 0.006)));
        const float c = tracker.sample (o) * (1.0f - voicedGain) * params.consonants;
        outL += c * 0.7071f; outR += c * 0.7071f;

        outL *= kMaster; outR *= kMaster;
    }

    static constexpr float kMaster = 0.8f;
    Params params;
    Scale scale;
    PitchDetector detector;
    MarkTracker tracker;
    std::array<std::array<Voice, kMaxVoices>, kLayers> voices;
    std::vector<float> noiseTable;
    double sampleRate = 48000.0;
    int latency = 1728, accSize = 8192;
    uint32_t seedBase = 1;
    float voicedGain = 0.0f, avgMidi = 55.0f;
    int64_t consCursor = 0;
    std::array<float, kLayers> layerAcc {}, levelEnv {};
    std::array<float, 12> hist {};
    std::array<std::atomic<float>, kLayers> pubLevel {}, pubMidi {};
    std::array<std::atomic<float>, 12> pubHist {};
};
} // namespace jchoir
