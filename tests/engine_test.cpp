// Tests du moteur de choeur (sans JUCE) :  g++ -std=c++17 -O2 tests/engine_test.cpp -o engine_test && ./engine_test
#include "../Source/DSP/ChoirEngine.h"
#include <chrono>
#include <cstdio>
#include <functional>
using namespace jchoir;

static int failures = 0;
#define CHECK(cond, ...) do { char _m[256]; std::snprintf (_m, sizeof _m, __VA_ARGS__); if (!(cond)) { std::printf ("  [ECHEC] %s\n", _m); ++failures; } else std::printf ("  [ok]    %s\n", _m); } while (0)
static const double FS = 48000.0;

// ---- voix synthetique : harmoniques + enveloppe a 3 formants (voyelle "a") ----
struct Formants { double f[3], bw[3], a[3]; };
static const Formants kA = { { 730, 1090, 2440 }, { 90, 110, 170 }, { 1.0, 0.7, 0.35 } };
static double envelope (double f, const Formants& F, double scale = 1.0)
{
    double e = 0.02 / (1.0 + f / 300.0);
    for (int i = 0; i < 3; ++i) { const double x = (f - F.f[i] * scale) / (F.bw[i] * 0.5 * scale); e += F.a[i] / (1.0 + x * x); }
    return e;
}
static std::vector<float> voice (const std::function<double (double)>& f0, double seconds, double level = 0.3, double fscale = 1.0)
{
    const size_t n = (size_t) (FS * seconds); std::vector<float> x (n); double ph = 0;
    for (size_t i = 0; i < n; ++i)
    {
        const double t = (double) i / FS, f = f0 (t); ph += 2.0 * M_PI * f / FS;
        double s = 0; for (int k = 1; k * f < 9000 && k < 80; ++k) s += envelope (k * f, kA, fscale) * std::sin (k * ph);
        x[i] = (float) s;
    }
    float pk = 0; for (float v : x) pk = std::max (pk, std::fabs (v));
    for (auto& v : x) v *= (float) (level / pk);
    return x;
}

// ---- analyse ----
static double yinAt (const std::vector<float>& x, long c, double fLo, double fHi)
{
    const int tmin = (int) (FS / fHi), tmax = (int) (FS / fLo) + 1, W = 3 * tmax / 2;
    if (c - W / 2 - tmax < 0 || c + W / 2 >= (long) x.size()) return 0;
    std::vector<double> cm (tmax + 2, 1.0); double run = 0;
    for (int t = 1; t <= tmax; ++t) { double s = 0; for (int j = 0; j < W; ++j) { const double a = x[c - W / 2 + j], b = x[c - W / 2 + j - t]; s += (a - b) * (a - b); } run += s; cm[t] = run > 1e-12 ? s * t / run : 1; }
    int best = -1; for (int t = tmin; t <= tmax; ++t) if (cm[t] < 0.15) { while (t + 1 <= tmax && cm[t + 1] < cm[t]) ++t; best = t; break; }
    if (best < 0) { double m = 1e9; for (int t = tmin; t <= tmax; ++t) if (cm[t] < m) { m = cm[t]; best = t; } if (m > 0.3) return 0; }
    double tb = best; if (best > 1 && best < tmax) { const double a = cm[best - 1], b = cm[best], cc = cm[best + 1], d = a - 2 * b + cc; if (std::fabs (d) > 1e-12) tb += 0.5 * (a - cc) / d; }
    return FS / tb;
}
static std::vector<double> pitchTrack (const std::vector<float>& x, double fLo, double fHi, double stepMs = 5)
{
    std::vector<double> out; const long step = (long) (FS * stepMs / 1000);
    for (long c = 0; c < (long) x.size(); c += step) out.push_back (yinAt (x, c, fLo, fHi));
    return out;
}
static double cents (double a, double b) { return 1200.0 * std::log2 (a / b); }
static double median (std::vector<double> v) { std::sort (v.begin(), v.end()); return v.empty() ? 0 : v[v.size() / 2]; }

// enveloppe LPC -> frequences des 3 premiers pics (Hz)
static std::vector<double> formantsOf (const std::vector<float>& x, long from, long len)
{
    const int D = 4; const double fs = FS / D; std::vector<double> s;
    for (long i = from; i + D <= from + len; i += D) { double a = 0; for (int j = 0; j < D; ++j) a += x[i + j]; s.push_back (a / D); }
    for (size_t i = s.size() - 1; i > 0; --i) s[i] -= 0.95 * s[i - 1];
    for (size_t i = 0; i < s.size(); ++i) s[i] *= 0.54 - 0.46 * std::cos (2 * M_PI * i / (s.size() - 1));
    const int P = 12; std::vector<double> r (P + 1, 0.0);
    for (int k = 0; k <= P; ++k) for (size_t i = k; i < s.size(); ++i) r[k] += s[i] * s[i - k];
    std::vector<double> a (P + 1, 0.0), tmp (P + 1); a[0] = 1; double e = r[0] * 1.0001;
    for (int i = 1; i <= P; ++i) { double acc = r[i]; for (int j = 1; j < i; ++j) acc += a[j] * r[i - j]; const double k = -acc / e; tmp = a; for (int j = 1; j < i; ++j) a[j] = tmp[j] + k * tmp[i - j]; a[i] = k; e *= (1 - k * k); }
    std::vector<double> env, fr; for (double f = 100; f < 4500; f += 10) { double re = 0, im = 0; for (int j = 0; j <= P; ++j) { re += a[j] * std::cos (2 * M_PI * f / fs * j); im -= a[j] * std::sin (2 * M_PI * f / fs * j); } env.push_back (1.0 / std::sqrt (re * re + im * im)); fr.push_back (f); }
    std::vector<double> peaks; for (size_t i = 1; i + 1 < env.size() && peaks.size() < 3; ++i) if (env[i] > env[i - 1] && env[i] >= env[i + 1]) peaks.push_back (fr[i]);
    return peaks;
}

static ChoirEngine::Params basic (int layer, int voices = 1)
{
    ChoirEngine::Params p; p.voices = voices; p.humanize = 0; p.vibrato = 0; p.follow = 0; p.detuneCents = 0; p.tune = 0; p.air = 0; p.consonants = 0; p.style = 2; p.formantTrack = 0;
    p.layer[(size_t) layer].on = true; return p;
}
static std::vector<float> run (const std::vector<float>& in, const ChoirEngine::Params& p, std::vector<float>* outR = nullptr)
{
    ChoirEngine e; e.setParams (p); e.prepare (FS); e.setParams (p);
    std::vector<float> L (in.size()), R (in.size());
    for (size_t pos = 0; pos < in.size(); pos += 480) { const int n = (int) std::min<size_t> (480, in.size() - pos); e.process (in.data() + pos, L.data() + pos, R.data() + pos, n); }
    if (outR) *outR = R;
    std::vector<float> m (in.size()); for (size_t i = 0; i < m.size(); ++i) m[i] = L[i] + R[i];
    return m;
}

static void test_pitch()
{
    std::printf ("Hauteur exacte des voix (vibrato, derive et detune coupes)\n");
    auto in = voice ([] (double) { return 220.0; }, 3.0);
    struct C { int layer; double semis; const char* name; } cases[] = { { 0, 0, "unisson" }, { 4, 3, "tierce+ (La -> Do : +3)" }, { 5, 7, "quinte+ (La -> Mi : +7)" }, { 3, -4, "tierce- (La -> Fa : -4)" }, { 1, -12, "octave-" }, { 6, 12, "octave+" } };
    for (auto& c : cases)
    {
        auto out = run (in, basic (c.layer));
        auto tr = pitchTrack (out, 80, 1000); std::vector<double> mid (tr.begin() + 300, tr.begin() + 560);
        const double f = median (mid), target = 220.0 * std::pow (2.0, c.semis / 12.0);
        std::printf ("         %s : %.2f Hz (cible %.2f)\n", c.name, f, target);
        CHECK (std::fabs (cents (f, target)) < 4.0, "%s : ecart %.1f cents", c.name, cents (f, target));
    }
}

static double harmAmp (const std::vector<float>& x, long from, long len, double f)
{
    double re = 0, im = 0; for (long i = from; i < from + len; ++i) { const double w = 0.5 - 0.5 * std::cos (2 * M_PI * (i - from) / len); re += w * x[i] * std::cos (2 * M_PI * f * i / FS); im += w * x[i] * std::sin (2 * M_PI * f * i / FS); }
    return std::sqrt (re * re + im * im);
}
// distance (en dB) entre l'enveloppe des harmoniques du signal et celle d'une voyelle de reference a la meme hauteur
static double envelopeDistance (const std::vector<float>& out, double f0, double refScale)
{
    auto ref = voice ([f0] (double) { return f0; }, 2.0, 0.3, refScale);
    const long a = (long) (FS * 1.2), n = (long) (FS * 0.6); std::vector<double> d;
    double mo = 0, mr = 0; std::vector<double> lo, lr;
    for (int k = 1; k <= 60 && k * f0 < 3500; ++k) { lo.push_back (20 * std::log10 (harmAmp (out, a, n, k * f0) + 1e-9)); lr.push_back (20 * std::log10 (harmAmp (ref, a, n, k * f0) + 1e-9)); }
    for (size_t i = 0; i < lo.size(); ++i) { mo += lo[i]; mr += lr[i]; } mo /= (double) lo.size(); mr /= (double) lr.size();
    double s2 = 0; for (size_t i = 0; i < lo.size(); ++i) { const double e = (lo[i] - mo) - (lr[i] - mr); s2 += e * e; }
    return std::sqrt (s2 / (double) lo.size());
}

static void test_formants()
{
    std::printf ("Voyelles : le timbre ne change pas comme la hauteur (quinte+ : hauteur x1.498)\n");
    auto in = voice ([] (double) { return 220.0; }, 3.0);
    const double f0 = 220.0 * std::pow (2.0, 7.0 / 12.0);
    auto fixed = run (in, basic (5));
    const double d10 = envelopeDistance (fixed, f0, 1.0), d107 = envelopeDistance (fixed, f0, 1.073), d15 = envelopeDistance (fixed, f0, 1.498);
    std::printf ("         formants fixes : distance a la voyelle d'origine %.1f dB | a +7 %% %.1f dB | a x1.5 (decalage naif) %.1f dB\n", d10, d107, d15);
    CHECK (d10 < d15 * 0.5, "formants conserves : tres proche de la voyelle d'origine (%.1f dB) et loin d'un decalage naif x1.5 (%.1f dB)", d10, d15);
    auto p = basic (5); p.formantTrack = 1.0f;
    auto tracked = run (in, p);
    const double t10 = envelopeDistance (tracked, f0, 1.0), t107 = envelopeDistance (tracked, f0, 1.073), t12 = envelopeDistance (tracked, f0, 1.2), t15 = envelopeDistance (tracked, f0, 1.498);
    std::printf ("         formants suivis : a x1.0 %.1f | x1.07 %.1f | x1.2 %.1f | x1.5 %.1f dB\n", t10, t107, t12, t15);
    CHECK (std::min (t10, t107) < t12 && std::min (t10, t107) < t15 * 0.6, "avec le suivi, les voyelles bougent legerement (autour de x1.07), jamais comme la hauteur");
}

static std::vector<double> centsTrack (const std::vector<float>& x, double fLo, double fHi, double t0, double t1)
{
    auto tr = pitchTrack (x, fLo, fHi); std::vector<double> c;
    for (double t = t0; t < t1; t += 0.005) { const size_t i = (size_t) (t / 0.005); if (i < tr.size() && tr[i] > 0) c.push_back (1200.0 * std::log2 (tr[i])); }
    double m = 0; for (double v : c) m += v; m /= (double) c.size(); for (auto& v : c) v -= m; return c;
}
static double corr (const std::vector<double>& a, const std::vector<double>& b)
{
    const size_t n = std::min (a.size(), b.size()); double sab = 0, saa = 0, sbb = 0;
    for (size_t i = 0; i < n; ++i) { sab += a[i] * b[i]; saa += a[i] * a[i]; sbb += b[i] * b[i]; }
    return sab / std::sqrt (saa * sbb + 1e-12);
}
static double rms (const std::vector<double>& a) { double s = 0; for (double v : a) s += v * v; return std::sqrt (s / (double) a.size()); }
static double dominantHz (const std::vector<double>& c, double stepS = 0.005)
{
    double best = 0, bp = -1; for (double f = 3.0; f <= 9.0; f += 0.05) { double re = 0, im = 0; for (size_t i = 0; i < c.size(); ++i) { re += c[i] * std::cos (2 * M_PI * f * i * stepS); im += c[i] * std::sin (2 * M_PI * f * i * stepS); } const double p = re * re + im * im; if (p > bp) { bp = p; best = f; } }
    return best;
}

static void test_vibrato()
{
    std::printf ("Vibrato : chaque voix a le sien, independant de la voix d'origine\n");
    auto in = voice ([] (double t) { return 220.0 * std::pow (2.0, 35.0 * std::sin (2 * M_PI * 5.5 * t) / 1200.0); }, 5.0);   // l'original vibre de +/-35 cents a 5,5 Hz
    ChoirEngine::Params p = basic (4); p.vibrato = 0.5f; p.humanize = 0.5f; p.follow = 0.0f; p.formantTrack = 1.0f;
    ChoirEngine::Params p2 = p; p2.seed = 2;
    auto a = run (in, p), b = run (in, p2);
    const double t0 = 1.5, t1 = 4.5;
    auto ca = centsTrack (a, 150, 600, t0, t1), cb = centsTrack (b, 150, 600, t0, t1), ci = centsTrack (in, 150, 600, t0 - 0.036, t1 - 0.036);
    std::printf ("         voix A : vibrato %.1f Hz, %.1f cents eff. | voix B : %.1f Hz, %.1f cents eff. | original : %.1f Hz, %.1f cents eff.\n", dominantHz (ca), rms (ca), dominantHz (cb), rms (cb), dominantHz (ci), rms (ci));
    CHECK (dominantHz (ca) > 4.3 && dominantHz (ca) < 7.3 && rms (ca) > 6.0 && rms (ca) < 45.0, "la voix A a son propre vibrato naturel (%.1f Hz, %.1f cents)", dominantHz (ca), rms (ca));
    CHECK (std::fabs (dominantHz (ca) - dominantHz (cb)) > 0.15 || std::fabs (rms (ca) - rms (cb)) > 1.5, "A et B n'ont pas le meme vibrato (%.2f vs %.2f Hz)", dominantHz (ca), dominantHz (cb));
    CHECK (rms (ca) < 0.8 * rms (ci) + 15, "le vibrato de l'original n'est pas recopie tel quel (%.1f contre %.1f cents)", rms (ca), rms (ci));
    // avec 'follow' = 100 %, les voix reprennent le jeu de l'original
    ChoirEngine::Params pf = p; pf.vibrato = 0.0f; pf.humanize = 0.0f; pf.follow = 1.0f;
    auto f = run (in, pf); auto cf = centsTrack (f, 150, 600, t0, t1);
    CHECK (corr (cf, ci) > 0.8, "follow = 100 %% : la voix reprend le vibrato de l'original (correlation %.2f)", corr (cf, ci));
}

static void test_phrases()
{
    std::printf ("Phrase reelle : notes, silences, consonnes, glissandos\n");
    std::vector<float> in; Rng r (5);
    auto add = [&] (std::vector<float> v) { in.insert (in.end(), v.begin(), v.end()); };
    add (voice ([] (double) { return 196.0; }, 0.7));
    add (std::vector<float> ((size_t) (FS * 0.15), 0.0f));
    { std::vector<float> n ((size_t) (FS * 0.12)); float lp = 0; for (auto& v : n) { lp = 0.6f * lp + 0.4f * r.nextBi(); v = 0.15f * (r.nextBi() - lp); } add (n); }       // "s"
    add (voice ([] (double t) { return 233.0 * std::pow (2.0, 5.0 * t / 12.0 / 0.8); }, 0.8));                                                                                   // glissando
    add (voice ([] (double) { return 294.0; }, 0.8));
    add (std::vector<float> ((size_t) (FS * 0.4), 0.0f));
    auto p = basic (0); p.layer[4].on = true; p.layer[1].on = true; p.voices = 3; p.humanize = 0.7f; p.vibrato = 0.5f; p.consonants = 1.0f; p.air = 0.2f; p.formantTrack = 1;
    auto out = run (in, p);
    bool finite = true; float pk = 0; for (float v : out) { if (! std::isfinite (v)) finite = false; pk = std::max (pk, std::fabs (v)); }
    CHECK (finite && pk < 3.0f && pk > 0.05f, "sortie finie, crete %.2f", pk);
    float maxJump = 0, rmsAll = 0; for (size_t i = 1; i < out.size(); ++i) { maxJump = std::max (maxJump, std::fabs (out[i] - out[i - 1])); rmsAll += out[i] * out[i]; } rmsAll = std::sqrt (rmsAll / (float) out.size());
    CHECK (maxJump < 6.0f * pk * 0.2f + 0.5f, "pas de claquement : saut max %.2f pour une crete de %.2f", maxJump, pk);
    const long L = (long) (0.036 * FS);
    auto seg = [&] (const std::vector<float>& v, double a, double b) { double e = 0; long i0 = (long) (a * FS), i1 = (long) (b * FS); for (long i = i0; i < i1 && i < (long) v.size(); ++i) e += v[i] * v[i]; return e / (double) (i1 - i0); };
    const double eSil = seg (out, 0.7 + 0.06 + 0.036, 0.7 + 0.1 + 0.036 - 0.01), eVoc = seg (out, 0.2 + 0.036, 0.6 + 0.036);
    CHECK (eSil < eVoc * 1e-3, "le silence reste silencieux (%.0f dB sous la voix)", 10 * std::log10 (eVoc / (eSil + 1e-20)));
    const double eCons = seg (out, 0.85 + 0.036 + 0.01, 0.85 + 0.12 + 0.036 - 0.01), eConsIn = seg (in, 0.85 + 0.01, 0.85 + 0.12 - 0.01);
    CHECK (eCons > 0.3 * eConsIn, "la consonne passe (%.0f %% de l'energie d'entree)", 100 * eCons / eConsIn);
    (void) L;
}

static void test_ranges()
{
    std::printf ("Modes de voix : justesse sur toute la tessiture\n");
    struct R { int type; double f; const char* name; } cases[] = { { 4, 90, "Basse 90 Hz" }, { 3, 160, "Tenor 160 Hz" }, { 2, 330, "Alto 330 Hz" }, { 1, 700, "Soprano 700 Hz" }, { 1, 1000, "Soprano 1000 Hz" }, { 0, 110, "Auto 110 Hz" }, { 0, 880, "Auto 880 Hz" } };
    for (auto& c : cases)
    {
        auto in = voice ([&] (double) { return c.f; }, 2.5);
        auto p = basic (0); p.voiceType = c.type;
        auto out = run (in, p);
        auto tr = pitchTrack (out, c.f * 0.6, c.f * 1.6); std::vector<double> mid (tr.begin() + 200, tr.begin() + 440);
        CHECK (std::fabs (cents (median (mid), c.f)) < 5.0, "%s : ecart %.1f cents", c.name, cents (median (mid), c.f));
    }
}

static void test_quality()
{
    std::printf ("Regularite du son (periodicite) selon l'intervalle\n");
    auto in = voice ([] (double) { return 220.0; }, 3.0);
    for (int layer : { 0, 4, 5, 6, 3, 2, 1 })
    {
        auto out = run (in, basic (layer));
        static const double semis[7] = { 0, -12, -7, -4, 3, 7, 12 };
        const double f = 220.0 * std::pow (2.0, semis[layer] / 12.0), T = FS / f;
        double s = 0, e1 = 0, e2 = 0; const long a = (long) (FS * 1.6);
        for (long i = a; i < a + 9600; ++i) { const double u = out[i], v = out[i + (long) std::lround (T)]; s += u * v; e1 += u * u; e2 += v * v; }
        std::printf ("         couche %d (%+.0f demi-tons) : periodicite %.3f\n", layer, semis[layer], s / std::sqrt (e1 * e2));
        CHECK (s / std::sqrt (e1 * e2) > 0.90, "couche %d bien periodique", layer);
    }
}

static std::vector<float> realisticVoice (double f0, double seconds, uint32_t seed, double vibCents, double noiseDb)
{
    // voix plus proche du reel : vibrato + derive lente + jitter + shimmer + souffle (bruit filtre)
    Rng r (seed); const size_t n = (size_t) (FS * seconds); std::vector<float> x (n); double ph = 0, drift = 0, jit = 0, amp = 1;
    float lp = 0;
    for (size_t i = 0; i < n; ++i)
    {
        const double t = (double) i / FS;
        drift += 0.00002 * (r.gauss() - drift * 8.0); jit = 0.7 * jit + 0.3 * r.gauss();
        const double cent = vibCents * std::sin (2 * M_PI * 5.6 * t) + 12.0 * drift * 40 + 3.0 * jit;
        const double f = f0 * std::pow (2.0, cent / 1200.0); ph += 2 * M_PI * f / FS;
        amp += 0.0005 * (1.0 + 0.08 * r.gauss() - amp);
        double s = 0; for (int k = 1; k * f < 9000 && k < 60; ++k) s += envelope (k * f, kA) * std::sin (k * ph + 0.3 * k * jit * 0.02);
        lp = 0.7f * lp + 0.3f * r.nextBi();
        x[i] = (float) (s * amp * (0.85 + 0.15 * std::sin (2 * M_PI * 5.6 * t + 1)));
        x[i] += (float) (lp * std::pow (10.0, noiseDb / 20.0) * 3.0);
    }
    float pk = 0; for (float v : x) pk = std::max (pk, std::fabs (v)); for (auto& v : x) v *= 0.3f / pk;
    return x;
}

static void test_realistic()
{
    std::printf ("Voix realiste : souffle, jitter, shimmer, vibrato fort, derive de hauteur\n");
    struct C { double f; double vib; double noise; const char* name; } cases[] = { { 196, 45, -22, "grave, vibrato 45 cents, souffle -22 dB" }, { 330, 40, -18, "medium, vibrato 40 cents, souffle -18 dB" }, { 587, 30, -20, "aigue, vibrato 30 cents, souffle -20 dB" } };
    for (auto& c : cases)
    {
        auto in = realisticVoice (c.f, 5.0, 11, c.vib, c.noise);
        auto p = basic (0); p.humanize = 0.5f; p.vibrato = 0.5f; p.follow = 0.3f;
        auto out = run (in, p);
        // couverture : la voix de choeur sonne-t-elle pendant toute la phrase ?
        long on = 0, tot = 0; const long a = (long) (FS * 1.0), b = (long) (FS * 4.8), w = (long) (FS * 0.02);
        for (long i = a; i + w < b; i += w) { double e = 0; for (long j = 0; j < w; ++j) e += out[i + j] * out[i + j]; ++tot; if (std::sqrt (e / w) > 0.03) ++on; }
        auto tr = pitchTrack (out, c.f * 0.6, c.f * 1.7); std::vector<double> mid; for (size_t k = 220; k < 940 && k < tr.size(); ++k) if (tr[k] > 0) mid.push_back (tr[k]);
        const double fm = median (mid);
        auto trIn = pitchTrack (in, c.f * 0.6, c.f * 1.7); std::vector<double> midIn; for (size_t k = 180; k < 900 && k < trIn.size(); ++k) if (trIn[k] > 0) midIn.push_back (trIn[k]);
        const double fin = median (midIn);                       // la hauteur REELLE de l'entree (la derive lente peut l'eloigner de la valeur nominale)
        std::printf ("         %s : sonne %ld/%ld fenetres, hauteur mediane %.1f Hz (entree mesuree %.1f Hz)\n", c.name, on, tot, fm, fin);
        CHECK (on >= tot * 95 / 100, "la voix de choeur ne decroche pas (%.0f %% du temps)", 100.0 * on / tot);
        CHECK (std::fabs (cents (fm, fin)) < 15.0, "reste a la bonne hauteur malgre le vibrato (%.1f cents d'ecart avec l'entree)", cents (fm, fin));
    }
}

static void test_air_latency()
{
    std::printf ("Souffle et latence\n");
    auto in = voice ([] (double) { return 220.0; }, 3.0);
    auto p0 = basic (0), p1 = p0; p1.air = 0.15f; auto p2 = p0; p2.air = 1.0f;
    auto o0 = run (in, p0), o1 = run (in, p1), o2 = run (in, p2);
    auto energy = [&] (const std::vector<float>& v) { double e = 0; for (size_t i = (size_t) (FS * 1.5); i < (size_t) (FS * 2.5); ++i) e += v[i] * v[i]; return e; };
    auto diffE = [&] (const std::vector<float>& a, const std::vector<float>& b) { double e = 0; for (size_t i = (size_t) (FS * 1.5); i < (size_t) (FS * 2.5); ++i) e += (a[i] - b[i]) * (a[i] - b[i]); return e; };
    const double r1 = 10 * std::log10 (diffE (o1, o0) / energy (o0)), r2 = 10 * std::log10 (diffE (o2, o0) / energy (o0));
    std::printf ("         souffle a 15 %% : %.1f dB sous la voix ; a 100 %% : %.1f dB\n", r1, r2);
    CHECK (r1 < -22 && r1 > -50 && r2 < -8 && r2 > -30, "le souffle est present mais discret (reglage par defaut) et reste un effet de couleur a 100 %%");
    // latence : debut de la voix en entree / en sortie
    std::vector<float> sil ((size_t) (FS * 0.3), 0.0f), v = voice ([] (double) { return 196.0; }, 1.2);
    std::vector<float> x = sil; x.insert (x.end(), v.begin(), v.end());
    auto o = run (x, basic (0));
    long iIn = 0, iOut = 0; for (size_t i = 0; i < x.size(); ++i) if (std::fabs (x[i]) > 0.05f) { iIn = (long) i; break; }
    for (size_t i = 0; i < o.size(); ++i) if (std::fabs (o[i]) > 0.05f) { iOut = (long) i; break; }
    std::printf ("         attaque de la voix de choeur : %.1f ms apres l'original (latence declaree %.1f ms)\n", 1000.0 * (iOut - iIn) / FS, 36.0);
    CHECK ((iOut - iIn) / FS < 0.090, "la voix de choeur entre moins de 90 ms apres l'original (retard d'attaque naturel de choeur)");
}

static void test_cpu()
{
    std::printf ("Cout CPU, pire cas : 7 couches x 4 voix\n");
    auto in = voice ([] (double t) { return 220.0 * std::pow (2.0, 40.0 * std::sin (2 * M_PI * 5.5 * t) / 1200.0); }, 10.0);
    ChoirEngine::Params p; p.voices = 4; p.humanize = 1; p.vibrato = 1; p.air = 0.3f; for (auto& l : p.layer) l.on = true;
    ChoirEngine e; e.setParams (p); e.prepare (FS); e.setParams (p);
    std::vector<float> L (in.size()), R (in.size());
    auto t0 = std::chrono::steady_clock::now();
    for (size_t pos = 0; pos < in.size(); pos += 512) { const int n = (int) std::min<size_t> (512, in.size() - pos); e.process (in.data() + pos, L.data() + pos, R.data() + pos, n); }
    const double dt = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
    std::printf ("         28 voix : %.1f %% d'un coeur\n", 100 * dt / 10.0);
    CHECK (dt / 10.0 < 0.5, "temps reel largement tenu");
}

int main()
{
    test_pitch(); test_formants(); test_vibrato(); test_phrases(); test_ranges(); test_quality(); test_realistic(); test_air_latency(); test_cpu();
    std::printf ("\n%s (%d echec(s))\n", failures == 0 ? "TOUS LES TESTS PASSENT" : "ECHECS", failures);
    return failures == 0 ? 0 : 1;
}
