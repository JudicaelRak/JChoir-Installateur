// JChoir - logique de l'essai de 14 jours (sans JUCE, donc testable)
// Principe : la date de premier lancement est enregistree dans deux fichiers, avec une somme de controle.
// On garde la plus ancienne date de debut et la plus recente date "vue" : si l'horloge est reculee ou si un fichier est
// modifie, l'essai est considere comme termine. (Aucune protection n'est inviolable : le but est de decourager les usages courants.)
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace jchoir
{
constexpr int kTrialDays = 14;
constexpr int64_t kDaySeconds = 86400;

struct TrialRecord { int64_t first = 0, last = 0; bool valid = false; };

inline uint64_t trialHash (int64_t first, int64_t last)
{
    uint64_t h = 1469598103934665603ull;                                    // FNV-1a 64 bits sur "sel + valeurs"
    char buf[96];
    const int n = std::snprintf (buf, sizeof buf, "JChoir-trial|%lld|%lld|k7", (long long) first, (long long) last);
    for (int i = 0; i < n; ++i) { h ^= (uint8_t) buf[i]; h *= 1099511628211ull; }
    return h;
}

inline std::string formatRecord (int64_t first, int64_t last)
{
    char buf[160];
    std::snprintf (buf, sizeof buf, "JCHOIR1;%lld;%lld;%llu", (long long) first, (long long) last, (unsigned long long) trialHash (first, last));
    return buf;
}

inline TrialRecord parseRecord (const std::string& text)
{
    TrialRecord r;
    long long a = 0, b = 0; unsigned long long h = 0; char tag[16] = {};
    if (std::sscanf (text.c_str(), "%15[^;];%lld;%lld;%llu", tag, &a, &b, &h) != 4) return r;
    if (std::string (tag) != "JCHOIR1") return r;
    if (a <= 0 || b < a || (uint64_t) h != trialHash (a, b)) return r;
    r.first = a; r.last = b; r.valid = true;
    return r;
}

struct TrialStatus
{
    bool expired = false, tampered = false;
    int daysLeft = kTrialDays;
    int64_t first = 0, last = 0;          // a (re)ecrire dans les fichiers si ! tampered
};

// recs : enregistrements lus (valides ou non) ; someFileExisted : au moins un fichier etait present ; now : heure actuelle (secondes)
inline TrialStatus evaluateTrial (const std::vector<TrialRecord>& recs, bool someFileExisted, int64_t now)
{
    TrialStatus s;
    int64_t first = 0, last = 0;
    bool any = false;
    for (const auto& r : recs)
        if (r.valid) { first = any ? std::min (first, r.first) : r.first; last = any ? std::max (last, r.last) : r.last; any = true; }

    if (! any)
    {
        s.first = s.last = now;
        if (someFileExisted) { s.tampered = s.expired = true; s.daysLeft = 0; }      // fichier(s) present(s) mais illisible(s) ou modifie(s)
        return s;                                                                       // sinon : premier lancement
    }

    s.first = first;
    s.last = std::max (now, last);
    if (now + kDaySeconds < last) { s.tampered = s.expired = true; s.daysLeft = 0; return s; }     // horloge reculee de plus d'un jour

    const int64_t remaining = (int64_t) kTrialDays * kDaySeconds - (s.last - first);
    if (remaining <= 0) { s.expired = true; s.daysLeft = 0; }
    else s.daysLeft = (int) ((remaining + kDaySeconds - 1) / kDaySeconds);
    return s;
}
} // namespace jchoir
