# JChoir 1.2

Effet de chœur **gratuit, open source, sans clé d'activation** — par **J'Cael Rk**.

Chantez ou jouez une mélodie : JChoir détecte la hauteur, la cale sur la tonalité choisie, puis ajoute
jusqu'à 7 parties de chœur (unisson, octaves, tierces, quintes), chacune chantée par 1 à 4 voix.

## Nouveautés de la 1.2

- **Fenêtre vraiment redimensionnable** : tirez le coin en bas à droite, ou choisissez 75 → 175 % / « Ajuster à
  l'écran » dans le menu RÉGLAGES. Toute l'interface suit d'un bloc, proportions verrouillées. La taille est mémorisée.
- **Timbre de voix** : OFF / FEMME / HOMME / MIXTE + intensité + décalage libre des voyelles (FORMANT).
  La hauteur ne change pas, seulement la couleur de la voix (taille du conduit vocal). **MIXTE** attribue
  les voix graves à des hommes et les aiguës à des femmes, comme dans un vrai chœur. Astuce « changeur de
  voix » : Original à -inf, partie UNISSON seule, Follow à 100 %, timbre FEMME ou HOMME.
- **Imageur stéréo** (dans l'esprit du S1 Imager) : largeur 0-200 %, rotation, basses en mono (filtre 24 dB/oct),
  appliqué au chœur seul ou à tout. Vectorscope animé + corrélation de phase.
- **Design repensé** : panneaux en verre, potentiomètres à halo, faders gradués, une couleur par partie du chœur,
  vumètres à segments par partie, **affichage du chœur en direct** (ce que chante chaque partie, avec les notes
  de la tonalité en fond), accordeur animé.
- **Outils** : SOLO par partie, **TONALITÉ AUTO** (écoute ce que vous chantez et règle Key/Scale),
  **NOUVEAU TIRAGE** (nouveau groupe de chanteurs), limiteur de sécurité en sortie, 10 préréglages.

## Ce qui rend le son naturel (sans IA à entraîner)

- Les voix sont fabriquées en découpant votre propre voix en « grains » recollés à la nouvelle hauteur
  (méthode PSOLA) : les voyelles ne bougent pas comme la hauteur (pas d'effet « chipmunk »).
- Vibrato propre à chaque voix (vitesse, profondeur, délai de démarrage, variations), non recopié de votre voix
  (réglable avec **Follow**). Humanisation : entrées décalées, petits glissandos d'attaque, micro-dérives, souffle.
- Consonnes (s, t, k, souffle) préservées. Voyelle de couleur (Ah / Oh / Oo / Eh / Ee), brillance, coupe-bas, réverbération.

## Le mixeur

8 tranches : **Original** (votre voix) + les 7 parties du chœur. Chaque partie : interrupteur, **solo**, **fader de
volume**, **panoramique**, vumètre. Le fader Original règle votre voix : à -inf, vous n'entendez que le chœur.

## Modes de voix : Auto / Soprano / Alto / Ténor / Basse

Choisissez la tessiture de la voix que vous chantez : détection de hauteur resserrée (plus de justesse, moins
d'erreurs d'octave), caractère du vibrato et des voyelles. **Auto** couvre toutes les tessitures.

## Réglages (bouton SETTINGS / RÉGLAGES / FANDRINDRANA)

Langue (English, Français, Malagasy), taille de l'interface, infobulles (survolez un réglage pour une explication).

> Les textes en malagasy sont une traduction de bonne foi : corrigez-les dans `Source/UI/Strings.h`
> (une ligne par texte, avec les trois langues côte à côte).

## Installateurs Windows et Mac, version normale et démo de 14 jours

La compilation automatique produit 4 installateurs (Windows et Mac, version normale et démo de 14 jours) : voir
`installer/README_INSTALLATEURS.md`. Avant de vendre, remplacez l'adresse d'achat dans `Source/Edition.h`.

## Obtenir le fichier .vst3 (sans rien installer) — GitHub Actions

1. Envoyez ce dossier sur votre dépôt GitHub (les fichiers de même nom sont remplacés).
2. Onglet **Actions** : la compilation démarre toute seule (≈ 10 min). Ne cliquez pas sur « Re-run » : cela rejoue l'ancienne version.
3. Ouvrez la dernière exécution, téléchargez **JChoir-Windows-Full** : c'est l'installateur (`…Setup.exe`). Lancez-le, puis relancez le scan de votre DAW.

## Conseils

1. Réglez **Key / Scale** (ou chantez 10 secondes puis TONALITÉ AUTO) et **Voice Type**.
2. Activez 2 ou 3 parties et réglez leurs faders et panoramiques. SOLO pour isoler une partie.
3. Entrée **monophonique** de préférence (une voix, une mélodie à la fois).
4. Si une harmonie démarre sur un souffle, montez **Gate**.
5. Latence : environ 36 ms, déclarée à l'hôte ; la voix d'origine est retardée de la même valeur pour rester alignée.

## Tests du moteur (sans JUCE)

```
g++ -std=c++17 -O2 tests/engine_test.cpp -o engine_test && ./engine_test
g++ -std=c++17 -O2 tests/features_test.cpp -o features_test && ./features_test
g++ -std=c++17 -O2 tests/trial_test.cpp -o trial_test && ./trial_test
g++ -std=c++17 -O1 -g -fsanitize=address,undefined tests/fuzz_test.cpp -o fuzz_test && ./fuzz_test
```
Justesse (< 4 cents), voyelles conservées, vibrato indépendant, voix bruitée réaliste, tessitures Soprano → Basse,
timbre femme/homme/mixte (voyelles ±15 %), imageur stéréo (largeur 0 = mono exact, basses en mono -23 dB),
détection de tonalité, niveaux par partie, coût CPU (≈ 6 % d'un cœur pour 28 voix), robustesse mémoire à 44,1 / 48 / 96 / 192 kHz.

## Licence

**GNU AGPL-3.0** (compatible avec la licence libre de JUCE). Voir `LICENSE`. Copyright © J'Cael Rk.
