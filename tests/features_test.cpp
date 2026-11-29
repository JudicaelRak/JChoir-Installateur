// Tests des fonctions ajoutees en 1.2 : timbre femme/homme/mixte, decalage de voyelles, imageur stereo, detection de tonalite, niveaux par partie.
//   g++ -std=c++17 -O2 tests/features_test.cpp -o features_test && ./features_test
#define main main_engine_tests          // on reutilise les outils de synthese/analyse de engine_test.cpp
#include "engine_test.cpp"
#undef main
#include "../Source/DSP/KeyDetect.h"
#include "../Source/DSP/StereoImager.h"

// echelle de voyelle (parmi des candidats) dont l'enveloppe de timbre ressemble le plus au signal
static double nearestFormantScale (const std::vector<float>& out, double f0, std::vector<double> cands, double* bestDist = nullptr)
{
    double best = cands[0], bd = 1e9;
    for (double c : cands) { const double d = envelopeDistance (out, f0, c); if (d < bd) { bd = d; best = c; } }
    if (bestDist) *bestDist = bd; return best;
}

static void test_timbre()
{
    std::printf ("Timbre vocal : voix de femme / d'homme / mixte (voyelles deplacees, hauteur intacte)\n");
    const std::vector<double> cands = { 0.80, 0.85, 0.90, 0.95, 1.0, 1.05, 1.10, 1.15, 1.20, 1.30, 1.40 };
    auto base = [] (int type, int timbre) { auto p = basic (0); p.voiceType = type; p.timbre = timbre; p.timbreAmount = 1.0f; return p; };

    auto inM = voice ([] (double) { return 130.0; }, 3.0);
    const double s0 = nearestFormantScale (run (inM, base (3, 0)), 130.0, cands);
    const double sF = nearestFormantScale (run (inM, base (3, 1)), 130.0, cands);
    std::printf ("         voix d'homme (130 Hz) : OFF -> x%.2f ; FEMME -> x%.2f (attendu ~1.15)\n", s0, sF);
    CHECK (std::fabs (s0 - 1.0) < 0.06, "timbre OFF : les voyelles ne changent pas (x%.2f)", s0);
    CHECK (sF > 1.08 && sF < 1.25, "homme -> FEMME : les voyelles montent d'environ 15 %% (x%.2f)", sF);
    auto outF = run (inM, base (3, 1));
    auto tr = pitchTrack (outF, 80, 300); std::vector<double> mid (tr.begin() + 250, tr.begin() + 500);
    CHECK (std::fabs (cents (median (mid), 130.0)) < 5.0, "la hauteur reste a 130 Hz (%.1f cents)", cents (median (mid), 130.0));

    auto inW = voice ([] (double) { return 250.0; }, 3.0);
    const double sM = nearestFormantScale (run (inW, base (1, 2)), 250.0, cands);
    std::printf ("         voix de femme (250 Hz) : HOMME -> x%.2f (attendu ~0.84)\n", sM);
    CHECK (sM > 0.78 && sM < 0.92, "femme -> HOMME : les voyelles descendent d'environ 16 %% (x%.2f)", sM);

    // voix deja du bon type : peu de changement
    const double sSame = nearestFormantScale (run (inW, base (1, 1)), 250.0, cands);
    CHECK (std::fabs (sSame - 1.0) < 0.08, "femme -> FEMME : presque pas de changement (x%.2f)", sSame);

    // mixte : les voix graves deviennent des hommes, les aigues des femmes
    auto in = voice ([] (double) { return 196.0; }, 3.0);
    auto pm = basic (1); pm.timbre = 3; pm.voiceType = 0;
    auto pu = basic (6); pu.timbre = 3; pu.voiceType = 0;
    const double sLow = nearestFormantScale (run (in, pm), 98.0, cands), sHigh = nearestFormantScale (run (in, pu), 392.0, cands);
    std::printf ("         MIXTE : octave grave -> x%.2f ; octave aigue -> x%.2f\n", sLow, sHigh);
    CHECK (sLow < 0.97 && sHigh >= 0.995 && sHigh > sLow + 0.08, "MIXTE : voix graves plus 'masculines' (x%.2f), voix aigues plus 'feminines' (x%.2f)", sLow, sHigh);

    // decalage libre des voyelles
    auto pf = basic (0); pf.formantShift = 1.0f;
    const double sShift = nearestFormantScale (run (in, pf), 196.0, cands);
    CHECK (sShift > 1.10 && sShift < 1.30, "decalage de voyelles +100 %% : x%.2f (attendu ~1.19)", sShift);
}

static void test_imager()
{
    std::printf ("Imageur stereo\n");
    const int N = 48000; std::vector<float> L (N), R (N);
    auto fill = [&] (double fl, double fr, double ar) { for (int i = 0; i < N; ++i) { L[(size_t) i] = (float) std::sin (2 * M_PI * fl * i / FS); R[(size_t) i] = (float) (ar * std::sin (2 * M_PI * fr * i / FS)); } };
    auto energy = [&] (const std::vector<float>& x, int a = 24000) { double e = 0; for (int i = a; i < N; ++i) e += x[(size_t) i] * x[(size_t) i]; return e; };
    StereoImager im; im.prepare (FS);

    fill (500, 700, 0.8); auto L0 = L, R0 = R; im.setParams (1, 0, 0); im.process (L.data(), R.data(), N);
    double dmax = 0; for (int i = 30000; i < N; ++i) dmax = std::max (dmax, (double) std::fabs (L[(size_t) i] - L0[(size_t) i]) + std::fabs (R[(size_t) i] - R0[(size_t) i]));
    CHECK (dmax < 1e-5 && im.isNeutral(), "largeur 100 %%, rotation 0, basses mono OFF : signal strictement inchange");

    fill (500, 700, 0.8); im.prepare (FS); im.setParams (0, 0, 0); for (int k = 0; k < 3; ++k) im.process (L.data(), R.data(), N);
    double ds = 0; for (int i = 30000; i < N; ++i) ds = std::max (ds, (double) std::fabs (L[(size_t) i] - R[(size_t) i]));
    CHECK (ds < 1e-4, "largeur 0 %% : sortie parfaitement mono (ecart G-D %.1e)", ds);

    fill (500, 500, -1.0); im.prepare (FS); im.setParams (2, 0, 0); im.process (L.data(), R.data(), N);   // pur "cote" : G = -D
    const double eIn = 24000 * 0.5 * 2, eOut = energy (L) + energy (R);
    CHECK (std::fabs (10 * std::log10 (eOut / eIn) - 6.02) < 0.3, "largeur 200 %% : le signal 'cote' double (+%.2f dB)", 10 * std::log10 (eOut / eIn));

    fill (500, 500, 1.0); im.prepare (FS); im.setParams (1, 45, 0); for (int k = 0; k < 2; ++k) im.process (L.data(), R.data(), N);
    fill (500, 500, 1.0); im.prepare (FS); im.setParams (1, 45, 0); im.process (L.data(), R.data(), N);
    const double eL = energy (L), eR = energy (R);
    CHECK (eR < 0.05 * eL || eL < 0.05 * eR, "rotation 45 deg : un son central bascule d'un cote (G %.2f / D %.2f)", eL, eR);
    CHECK (std::fabs (10 * std::log10 ((eL + eR) / (24000.0 * 0.5 * 2)) - 0.0) < 0.3, "la rotation conserve l'energie");

    // basses en mono : un son grave "cote" (G = -D a 80 Hz) disparait, un aigu (1 kHz) reste
    fill (80, 80, -1.0); im.prepare (FS); im.setParams (1, 0, 150); im.process (L.data(), R.data(), N);
    const double lowOut = energy (L) + energy (R);
    fill (1000, 1000, -1.0); im.prepare (FS); im.setParams (1, 0, 150); im.process (L.data(), R.data(), N);
    const double highOut = energy (L) + energy (R);
    CHECK (10 * std::log10 (lowOut / eIn) < -12.0, "basses en mono (150 Hz) : le grave 'cote' est reduit de %.0f dB", -10 * std::log10 (lowOut / eIn));
    CHECK (10 * std::log10 (highOut / eIn) > -0.5, "l'aigu 'cote' reste intact (%.1f dB)", 10 * std::log10 (highOut / eIn));
}

static void test_key_detect()
{
    std::printf ("Detection automatique de la tonalite\n");
    struct K { int key, minor; const char* name; } cases[] = { { 0, 0, "Do majeur" }, { 7, 0, "Sol majeur" }, { 9, 1, "La mineur" }, { 2, 1, "Re mineur" }, { 6, 1, "Fa# mineur" }, { 10, 0, "Sib majeur" } };
    static const float maj[12] = { 6.35f, 2.23f, 3.48f, 2.33f, 4.38f, 4.09f, 2.52f, 5.19f, 2.39f, 3.66f, 2.29f, 2.88f };
    static const float min[12] = { 6.33f, 2.68f, 3.52f, 5.38f, 2.60f, 3.53f, 2.54f, 4.75f, 3.98f, 2.69f, 3.34f, 3.17f };
    Rng r (3);
    for (auto& c : cases)
    {
        std::array<float, 12> h {}; for (int i = 0; i < 12; ++i) h[(size_t) ((i + c.key) % 12)] = (c.minor ? min : maj)[i] * (0.7f + 0.6f * r.next01());
        const auto res = detectKey (h);
        CHECK (res.key == c.key && res.minor == c.minor, "%s retrouve (%s)", c.name, res.key == c.key && res.minor == c.minor ? "ok" : "faux");
    }
    // vraie melodie chantee en Re mineur, lue par le moteur
    std::printf ("         melodie chantee en Re mineur, passee dans le moteur :\n");
    ChoirEngine e; auto p = basic (0); e.setParams (p); e.prepare (FS); e.setParams (p);
    const int notes[] = { 62, 69, 62, 65, 64, 62, 60, 62, 64, 65, 67, 69, 70, 69, 67, 65, 64, 62, 62, 69, 65, 62 };
    std::vector<float> sig;
    for (int n : notes) { auto v = voice ([n] (double) { return 440.0 * std::pow (2.0, (n - 69) / 12.0); }, n == 62 ? 0.7 : 0.45); sig.insert (sig.end(), v.begin(), v.end()); }
    std::vector<float> L (sig.size()), R (sig.size());
    for (size_t pos = 0; pos < sig.size(); pos += 480) { const int n = (int) std::min<size_t> (480, sig.size() - pos); e.process (sig.data() + pos, L.data() + pos, R.data() + pos, n); }
    const auto h = e.getKeyHistogram(); const auto res = detectKey (h);
    std::printf ("         histogramme total %.1f s -> tonalite %d %s (confiance %.2f)\n", res.total, res.key, res.minor ? "mineur" : "majeur", res.confidence);
    CHECK (res.total > 6.0f && res.key == 2 && res.minor == 1, "la melodie en Re mineur est reconnue");
}

static void test_meters()
{
    std::printf ("Niveaux et notes par partie (pour l'affichage)\n");
    auto in = voice ([] (double) { return 220.0; }, 3.0);            // La3 = MIDI 57
    ChoirEngine e; auto p = basic (0); p.layer[4].on = true; p.voices = 2; e.setParams (p); e.prepare (FS); e.setParams (p);
    std::vector<float> L (in.size()), R (in.size());
    for (size_t pos = 0; pos < in.size(); pos += 480) { const int n = (int) std::min<size_t> (480, in.size() - pos); e.process (in.data() + pos, L.data() + pos, R.data() + pos, n); }
    std::printf ("         niveaux : unisson %.3f, tierce+ %.3f, quinte+ %.3f | notes : unisson %.2f, tierce+ %.2f, quinte+ %.2f\n", e.getLayerLevel (0), e.getLayerLevel (4), e.getLayerLevel (5), e.getLayerMidi (0), e.getLayerMidi (4), e.getLayerMidi (5));
    CHECK (e.getLayerLevel (0) > 0.02f && e.getLayerLevel (4) > 0.02f && e.getLayerLevel (5) < 1e-3f, "les parties actives ont un niveau, les parties coupees aucun");
    CHECK (std::fabs (e.getLayerMidi (0) - 57.0f) < 0.5f && std::fabs (e.getLayerMidi (4) - 60.0f) < 0.5f && e.getLayerMidi (5) < 0, "notes affichees : La3 (57), tierce+ = Do4 (60), partie coupee absente");
    CHECK (e.getDetectedMidi() > 56.0f && e.getDetectedMidi() < 58.0f, "note detectee en entree : %.2f", e.getDetectedMidi());
}

int main()
{
    test_timbre(); test_imager(); test_key_detect(); test_meters();
    std::printf ("\n%s (%d echec(s))\n", failures == 0 ? "TOUS LES TESTS PASSENT" : "ECHECS", failures);
    return failures == 0 ? 0 : 1;
}
