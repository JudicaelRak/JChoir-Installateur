// Test de robustesse : signaux aleatoires, reglages qui changent en continu, plusieurs frequences d'echantillonnage.
// g++ -std=c++17 -O1 -g -fsanitize=address,undefined tests/fuzz_test.cpp -o fuzz_test && ./fuzz_test
#include "../Source/DSP/ChoirEngine.h"
#include <cstdio>
using namespace jchoir;

int main()
{
    int bad = 0; long blocks = 0;
    for (double fs : { 44100.0, 48000.0, 96000.0, 192000.0 })
    {
        ChoirEngine e; ChoirEngine::Params p; e.setParams (p); e.prepare (fs); e.setParams (p);
        Rng r ((uint32_t) fs);
        double ph = 0, f = 220; float amp = 0.3f; int mode = 0;
        const int total = (int) (fs * 12);
        std::vector<float> in (4096), L (4096), R (4096);
        for (int done = 0; done < total;)
        {
            const int n = 1 + (int) (r.nextU() % 2000);
            for (int i = 0; i < n; ++i)
            {
                if (r.next01() < 0.00005) mode = (int) (r.nextU() % 4);                         // voix / bruit / silence / voix aigue
                if (r.next01() < 0.0001)  f = 70.0 + r.next01() * 900.0;
                if (r.next01() < 0.0001)  amp = r.next01() * 0.6f;
                float x = 0;
                if (mode == 0 || mode == 3) { ph += 2 * M_PI * (mode == 3 ? f * 2 : f) * (1.0 + 0.01 * std::sin (done * 0.0005)) / fs; for (int k = 1; k < 8; ++k) x += std::sin (k * ph) / k; x *= amp; }
                else if (mode == 1) x = amp * r.nextBi();
                in[(size_t) i] = x;
            }
            if (r.next01() < 0.05)                                                                // reglages aleatoires en cours de route
            {
                p.key = (int) (r.nextU() % 12); p.scale = (int) (r.nextU() % 2); p.voiceType = (int) (r.nextU() % 5); p.style = (int) (r.nextU() % 3);
                p.voices = 1 + (int) (r.nextU() % 4); p.spread = r.next01(); p.detuneCents = r.next01() * 30; p.humanize = r.next01(); p.vibrato = r.next01();
                p.follow = r.next01(); p.tune = r.next01(); p.air = r.next01(); p.consonants = r.next01(); p.gateDb = -80 + r.next01() * 50; p.formantTrack = r.next01();
                p.timbre = (int) (r.nextU() % 4); p.timbreAmount = r.next01(); p.formantShift = r.nextBi();
                for (auto& l : p.layer) { l.on = r.next01() < 0.6f; l.gain = r.next01() * 1.5f; l.pan = r.nextBi(); }
                if (r.next01() < 0.1) p.seed = 1 + r.nextU() % 100;
                e.setParams (p);
            }
            e.process (in.data(), L.data(), R.data(), n); ++blocks;
            for (int i = 0; i < n; ++i) if (! std::isfinite (L[(size_t) i]) || ! std::isfinite (R[(size_t) i]) || std::fabs (L[(size_t) i]) > 20.f || std::fabs (R[(size_t) i]) > 20.f) ++bad;
            done += n;
        }
        std::printf ("  %6.0f Hz : %ld blocs, valeurs invalides ou aberrantes : %d\n", fs, blocks, bad);
    }
    std::printf ("%s\n", bad == 0 ? "ROBUSTE : aucune erreur memoire, aucune valeur invalide" : "PROBLEME");
    return bad == 0 ? 0 : 1;
}
