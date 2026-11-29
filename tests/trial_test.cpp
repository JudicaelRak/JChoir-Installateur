// Test de la logique de l'essai de 14 jours :  g++ -std=c++17 -O2 tests/trial_test.cpp -o trial_test && ./trial_test
#include "../Source/DSP/Trial.h"
#include <cstdio>
using namespace jchoir;
static int failures = 0;
#define CHECK(c, m) do { if (!(c)) { std::printf ("  [ECHEC] %s\n", m); ++failures; } else std::printf ("  [ok]    %s\n", m); } while (0)
static const int64_t T0 = 1800000000, D = kDaySeconds;

static TrialStatus after (int64_t first, int64_t last, int64_t now) { return evaluateTrial ({ parseRecord (formatRecord (first, last)) }, true, now); }

int main()
{
    std::printf ("Essai de 14 jours\n");
    auto s = evaluateTrial ({}, false, T0);
    CHECK (! s.expired && s.daysLeft == 14 && s.first == T0, "premier lancement : 14 jours restants, date de debut enregistree");
    CHECK (after (T0, T0, T0 + 1 * D).daysLeft == 13, "apres 1 jour : 13 jours restants");
    CHECK (after (T0, T0 + 5 * D, T0 + 5 * D + 100).daysLeft == 9, "apres 5 jours : 9 jours restants");
    CHECK (after (T0, T0, T0 + 13 * D + D / 2).daysLeft == 1 && ! after (T0, T0, T0 + 13 * D + D / 2).expired, "apres 13,5 jours : 1 jour restant");
    CHECK (after (T0, T0, T0 + 14 * D).expired && after (T0, T0, T0 + 14 * D).daysLeft == 0, "apres 14 jours : termine");
    CHECK (after (T0, T0, T0 + 40 * D).expired, "apres 40 jours : termine");

    auto back = after (T0, T0 + 10 * D, T0 + 3 * D);
    CHECK (back.expired && back.tampered, "horloge reculee de plusieurs jours : essai termine");
    auto small = after (T0, T0 + 3 * D, T0 + 3 * D - 3600);
    CHECK (! small.expired && small.daysLeft == 11, "horloge reculee d'une heure seulement (changement d'heure) : tolere");

    // fichiers
    const std::string good = formatRecord (T0, T0 + 2 * D);
    CHECK (parseRecord (good).valid && parseRecord (good).first == T0, "enregistrement relu correctement");
    std::string edited = good; edited.replace (edited.find (std::to_string (T0)), 10, std::to_string (T0 + 9 * D));
    CHECK (! parseRecord (edited).valid, "fichier modifie a la main : refuse (somme de controle)");
    CHECK (! parseRecord ("n'importe quoi").valid && ! parseRecord ("").valid, "contenu invalide ou vide : refuse");
    CHECK (parseRecord (good + "\r\n").valid, "retours a la ligne en fin de fichier : acceptes");

    auto tamper = evaluateTrial ({ parseRecord (edited) }, true, T0 + D);
    CHECK (tamper.expired && tamper.tampered, "fichier present mais invalide : essai termine");
    auto oneDeleted = evaluateTrial ({ parseRecord (formatRecord (T0, T0 + 6 * D)), TrialRecord {} }, true, T0 + 6 * D);
    CHECK (! oneDeleted.expired && oneDeleted.daysLeft == 8, "un des deux fichiers supprime : l'autre suffit (8 jours restants)");
    auto older = evaluateTrial ({ parseRecord (formatRecord (T0, T0 + 12 * D)), parseRecord (formatRecord (T0 + 11 * D, T0 + 11 * D)) }, true, T0 + 12 * D);
    CHECK (older.first == T0 && older.daysLeft == 2, "deux dates differentes : on garde la plus ancienne (cas d'une copie restauree)");

    std::printf ("\n%s (%d echec(s))\n", failures == 0 ? "TOUS LES TESTS PASSENT" : "ECHECS", failures);
    return failures == 0 ? 0 : 1;
}
