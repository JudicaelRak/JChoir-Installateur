// JChoir - par J'Cael Rk : textes de l'interface (English / Français / Malagasy)
// Les textes en malagasy sont une traduction de bonne foi : corrigez-les ici, ils sont tous dans ce seul fichier.
// Chaque ligne contient : identifiant, texte anglais, texte français, texte malagasy.
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

namespace jchoir::ui
{
enum class Lang { English = 0, French = 1, Malagasy = 2 };

#define JCHOIR_TEXTS(X) \
    X(Subtitle, "by J'Cael Rk", "par J'Cael Rk", "nataon'i J'Cael Rk") \
    X(Settings, "SETTINGS", "RÉGLAGES", "FANDRINDRANA") \
    X(Presets, "Presets", "Préréglages", "Modely") \
    X(SectionHarmony, "HARMONY", "HARMONIE", "HARMONIE") \
    X(SectionMixer, "MIXER", "MIXAGE", "MIXER") \
    X(SectionChoir, "CHOIR", "CHŒUR", "VONDRONA MPIHIRA") \
    X(SectionTone, "TONE & SPACE", "TIMBRE & ESPACE", "TIMBRE & ELANELANA") \
    X(CapKey, "KEY", "TONALITÉ", "TONALITÉ") \
    X(CapScale, "SCALE", "GAMME", "GAMMA") \
    X(CapVoiceType, "VOICE TYPE", "TYPE DE VOIX", "KARAZAN'NY FEO") \
    X(CapStyle, "STYLE", "STYLE", "FOMBA") \
    X(StripOriginal, "ORIGINAL", "ORIGINAL", "ORIGINAL") \
    X(StripUnison, "UNISON", "UNISSON", "MITOVY FEO") \
    X(StripOctDown, "8vb", "8vb", "8vb") \
    X(StripFifthDown, "5th-", "5th-", "5th-") \
    X(StripThirdDown, "3rd-", "3rd-", "3rd-") \
    X(StripThirdUp, "3rd+", "3rd+", "3rd+") \
    X(StripFifthUp, "5th+", "5th+", "5th+") \
    X(StripOctUp, "8va", "8va", "8va") \
    X(KnobVoices, "VOICES", "VOIX", "FEO") \
    X(KnobSpread, "SPREAD", "LARGEUR", "STÉRÉO") \
    X(KnobDetune, "DETUNE", "DÉSACCORD", "DETUNE") \
    X(KnobHumanize, "HUMANIZE", "HUMANISER", "VOAJANAHARY") \
    X(KnobVibrato, "VIBRATO", "VIBRATO", "VIBRATO") \
    X(KnobFollow, "FOLLOW", "SUIVI", "MANARAKA") \
    X(KnobTune, "TUNE", "JUSTESSE", "FANITSIANA") \
    X(KnobGate, "GATE", "SEUIL", "FETRA") \
    X(KnobAir, "AIR", "SOUFFLE", "RIVOTRA") \
    X(KnobConsonants, "CONSONANTS", "CONSONNES", "KONSONANA") \
    X(KnobVowel, "VOWEL", "VOYELLE", "VOKALY") \
    X(KnobBright, "BRIGHT", "BRILLANCE", "HAZAVANA") \
    X(KnobLoCut, "LO-CUT", "LO-CUT", "LO-CUT") \
    X(KnobSize, "SIZE", "TAILLE", "HABE") \
    X(KnobReverb, "REVERB", "RÉVERB", "REVERB") \
    X(KnobOutput, "OUTPUT", "SORTIE", "FAMOAHANA") \
    X(Major, "Major", "Majeur", "Majeur") \
    X(Minor, "Minor", "Mineur", "Mineur") \
    X(VtAuto, "Auto", "Auto", "Auto") \
    X(VtSoprano, "Soprano", "Soprano", "Soprano") \
    X(VtAlto, "Alto", "Alto", "Alto") \
    X(VtTenor, "Tenor", "Ténor", "Ténor") \
    X(VtBass, "Bass", "Basse", "Basse") \
    X(StyleWarm, "Warm", "Chaud", "Mafana") \
    X(StyleBright, "Bright", "Brillant", "Mamirapiratra") \
    X(StylePower, "Power", "Puissant", "Mahery") \
    X(Preset0, "Init", "Initial", "Fototra") \
    X(Preset1, "Gospel Stack", "Gospel", "Gospel") \
    X(Preset2, "Kids Choir", "Chœur d'enfants", "Ankizy mpihira") \
    X(Preset3, "Shout Section", "Section puissante", "Mpihira mahery") \
    X(Preset4, "Angel Pad", "Pad angélique", "Feon'ny anjely") \
    X(Preset5, "Tight Double", "Double serré", "Roa feo") \
    X(Preset6, "Tuned Lead", "Voix corrigée", "Tuned Lead") \
    X(Preset7, "Church Choir", "Chœur d'église", "Hira fiangonana") \
    X(Preset8, "Mixed Choir", "Chœur mixte", "Vondrona mpihira mifangaro") \
    X(Preset9, "Voice Changer", "Changeur de voix", "Mpamadika feo") \
    X(MenuLanguage, "Language", "Langue", "Fiteny") \
    X(MenuSize, "Interface size", "Taille de l'interface", "Habe ny efijery") \
    X(MenuTips, "Show help tooltips", "Afficher les infobulles", "Asehoy ny fanazavana") \
    X(MenuFit, "Smaller screens: choose 75 % or 100 %", "Petit écran : choisissez 75 % ou 100 %", "Efijery kely: fidio ny 75 % na 100 %") \
    X(TipKey, "Key of your song. The harmonies are built inside this key.", "Tonalité de votre morceau. Les harmonies sont construites dans cette tonalité.", "Ny tonalité amin'ny hira. Atao ao anatin'izany ny harmonie.") \
    X(TipScale, "Major or minor scale used to build the harmonies.", "Gamme majeure ou mineure utilisée pour construire les harmonies.", "Gamma major na minor ampiasaina hanaovana ny harmonie.") \
    X(TipVoiceType, "Range of the voice you sing or play (Soprano, Alto, Tenor, Bass). It narrows pitch detection for better accuracy. Auto covers every range.", "Tessiture de la voix que vous chantez ou jouez (Soprano, Alto, Ténor, Basse). Elle resserre la détection de hauteur pour plus de justesse. Auto couvre toutes les tessitures.", "Karazan'ny feo ihirana (Soprano, Alto, Ténor, Basse). Manatsara ny hitsiny ; Auto dia mahafaoka daholo.") \
    X(TipStyle, "Character of the choir: Warm (soft, round), Bright (clear, young), Power (strong, less vibrato).", "Caractère du chœur : Chaud (doux, rond), Brillant (clair, jeune), Puissant (fort, moins de vibrato).", "Toetran'ny vondrona mpihira: Mafana (malefaka), Mamirapiratra (mazava), Mahery (matanjaka).") \
    X(TipOriginal, "Level of your original voice. Lower it to hear only the choir, raise it to keep your voice in front.", "Niveau de votre voix d'origine. Baissez-le pour n'entendre que le chœur, montez-le pour garder votre voix devant.", "Haben'ny feonao tena izy. Ahena raha te hihaino ny vondrona mpihira fotsiny, ampitomboy raha te hiavaka ny feonao.") \
    X(TipOn, "Turns this part of the choir on or off.", "Active ou coupe cette partie du chœur.", "Alefaso na vonoy ity ampahany ity.") \
    X(TipVol, "Volume of this choir part. Double-click to reset.", "Volume de cette partie du chœur. Double-clic pour réinitialiser.", "Haben'ny feon'ity ampahany ity. Tsindrio indroa mba hamerenana.") \
    X(TipPan, "Position of this choir part: left (L), centre (C) or right (R). Double-click to reset.", "Position de cette partie du chœur : gauche (L), centre (C) ou droite (R). Double-clic pour réinitialiser.", "Toeran'ity ampahany ity: ankavia (L), afovoany (C) na ankavanana (R). Tsindrio indroa mba hamerenana.") \
    X(TipVoices, "Number of singers in each part (1 to 4). More singers = a bigger, richer choir.", "Nombre de chanteurs dans chaque partie (1 à 4). Plus il y en a, plus le chœur est grand et riche.", "Isan'ny mpihira isaky ny ampahany (1 ka hatramin'ny 4). Arakaraka ny maro no manankarena ny feo.") \
    X(TipSpread, "Spreads the singers of one part across the stereo field.", "Répartit les chanteurs d'une même partie dans l'espace stéréo.", "Mampielanelana ny mpihira amin'ny ankavia sy ankavanana.") \
    X(TipDetune, "Small natural pitch differences between singers (in cents).", "Petites différences naturelles de hauteur entre les chanteurs (en cents).", "Fahasamihafana kely voajanahary eo amin'ny feon'ny mpihira (cents).") \
    X(TipHumanize, "Natural imperfections: singers enter slightly apart, start notes with a small slide and drift a little in pitch.", "Imperfections naturelles : les chanteurs n'entrent pas exactement ensemble, attaquent les notes par un petit glissando et dérivent légèrement.", "Mampahatsiaro olombelona kokoa: tsy miara-miditra tanteraka ny mpihira ary miovaova kely ny feo.") \
    X(TipVibrato, "Amount of vibrato. Each singer has his own speed and depth, and the vibrato starts after a short delay, like a real voice.", "Quantité de vibrato. Chaque chanteur a sa propre vitesse et profondeur, et le vibrato démarre après un court délai, comme une vraie voix.", "Habetsahan'ny vibrato. Samy manana ny hafainganany sy ny halaliny ny mpihira tsirairay.") \
    X(TipFollow, "How much of your own expression (your vibrato and nuances) the choir copies. 0 % = every singer is independent.", "Part de votre propre expression (votre vibrato, vos nuances) reprise par le chœur. 0 % = chaque chanteur est indépendant.", "Ohatrinona no alain'ny vondrona avy amin'ny fomba fihirananao (vibrato sns.). 0 % = mizaka tena ny mpihira tsirairay.") \
    X(TipTune, "Pulls the choir toward the nearest note of the scale. 0 % = natural, 100 % = perfectly tuned.", "Rapproche le chœur de la note la plus proche de la gamme. 0 % = naturel, 100 % = parfaitement juste.", "Mitaona ny vondrona hankany amin'ny note akaiky indrindra ao amin'ny gamma. 0 % = voajanahary, 100 % = tonga lafatra.") \
    X(TipGate, "Level under which sounds are ignored (breath, noise). Raise it if harmonies start on noises.", "Niveau en dessous duquel les sons sont ignorés (souffle, bruit). Montez-le si des harmonies démarrent sur des bruits.", "Haavon'ny feo ambanin'izay tsy raharahaina (fofonaina, tabataba). Ampitomboy raha misy harmonie manomboka amin'ny tabataba.") \
    X(TipAir, "Adds a natural breathy air to each singer.", "Ajoute un souffle naturel à chaque chanteur.", "Manampy rivotra voajanahary amin'ny feon'ny mpihira tsirairay.") \
    X(TipConsonants, "Lets consonants (s, t, k, breath) pass through so the words stay clear.", "Laisse passer les consonnes (s, t, k, souffle) pour que les paroles restent compréhensibles.", "Avela handalo ny konsonana (s, t, k, fofonaina) mba hazava ny teny.") \
    X(TipVowelAmt, "Colours the choir with a vowel (Ah, Oh, Oo, Eh, Ee). 0 % = your own vowels.", "Colore le chœur avec une voyelle (Ah, Oh, Oo, Eh, Ee). 0 % = vos propres voyelles.", "Manome loko vokaly ny vondrona (Ah, Oh, Oo, Eh, Ee). 0 % = ny vokalinao manokana.") \
    X(TipVowel, "Vowel used to colour the choir.", "Voyelle utilisée pour colorer le chœur.", "Vokaly ampiasaina hanomezana loko ny vondrona.") \
    X(TipBright, "Brightens or softens the high frequencies of the choir.", "Éclaircit ou adoucit les hautes fréquences du chœur.", "Manamafy na manalefaka ny feo ambony amin'ny vondrona.") \
    X(TipLoCut, "Removes the lowest frequencies of the choir.", "Retire les fréquences les plus graves du chœur.", "Manala ny feo ambany indrindra amin'ny vondrona.") \
    X(TipSize, "Size of the room (reverb).", "Taille de la salle (réverbération).", "Habeny ny efitrano (reverb).") \
    X(TipReverb, "Amount of reverb on the choir.", "Quantité de réverbération sur le chœur.", "Habetsahan'ny reverb eo amin'ny vondrona.") \
    X(TipOutput, "Final output volume.", "Volume de sortie final.", "Haben'ny feo farany.") \
    X(TipPreset, "Ready-made sounds. Your key, scale, voice type and levels are kept.", "Sons prêts à l'emploi. Votre tonalité, gamme, type de voix et niveaux sont conservés.", "Feo efa vonona. Tazonina ny tonalité, gamma, karazan'ny feo ary ny haavon'ny feo.") \
    X(TipSettings, "Language, interface size and help.", "Langue, taille de l'interface et aide.", "Fiteny, habe ny efijery ary fanazavana.") \
    X(TipNote, "The note you are singing (tuner).", "La note que vous chantez (accordeur).", "Ny note ihirana (accordeur).") \
    X(TipMeter, "Output level.", "Niveau de sortie.", "Haavon'ny feo famoahana.") \
    X(SectionTimbre, "VOICE TIMBRE", "TIMBRE DE VOIX", "TIMBRE NY FEO") \
    X(SectionImager, "STEREO IMAGER", "IMAGEUR STÉRÉO", "IMAGEUR STÉRÉO") \
    X(SectionRoll, "CHOIR ROLL", "LE CHŒUR EN DIRECT", "ROLL NY VONDRONA") \
    X(SectionOutput, "OUTPUT", "SORTIE", "FAMOAHANA") \
    X(TimbreOff, "OFF", "NON", "OFF") \
    X(TimbreFemale, "FEMALE", "FEMME", "VAVY") \
    X(TimbreMale, "MALE", "HOMME", "LAHY") \
    X(TimbreMixed, "MIXED", "MIXTE", "MIXTE") \
    X(KnobTimbreAmt, "AMOUNT", "INTENSITÉ", "HERY") \
    X(KnobFormant, "FORMANT", "FORMANT", "FORMANT") \
    X(KnobWidth, "WIDTH", "LARGEUR", "LARGEUR") \
    X(KnobRotation, "ROTATION", "ROTATION", "ROTATION") \
    X(KnobBassMono, "BASS MONO", "BASSES MONO", "BASSE MONO") \
    X(CapApplyTo, "APPLY TO", "APPLIQUER À", "AMPIASAO AMIN'NY") \
    X(TargetChoir, "CHOIR", "CHŒUR", "VONDRONA") \
    X(TargetAll, "ALL", "TOUT", "REHETRA") \
    X(BtnAutoKey, "AUTO KEY", "TONALITÉ AUTO", "TONALITÉ AUTO") \
    X(BtnReroll, "NEW SINGERS", "NOUVEAU TIRAGE", "MPIHIRA VAOVAO") \
    X(Limiter, "SAFE LIMITER", "LIMITEUR", "LIMITEUR") \
    X(KeyHint, "Sing a few seconds, then press AUTO KEY.", "Chantez quelques secondes, puis appuyez sur TONALITÉ AUTO.", "Mihira segondra vitsivitsy, avy eo tsindrio ny TONALITÉ AUTO.") \
    X(KeyFound, "Key found:", "Tonalité trouvée :", "Tonalité hita:") \
    X(KeyMore, "Not enough singing yet, keep going.", "Pas assez de chant pour décider, continuez.", "Mbola tsy ampy ny hira, tohizo.") \
    X(MenuFitScreen, "Fit to screen", "Ajuster à l'écran", "Mifanaraka amin'ny efijery") \
    X(TipTimbre, "Changes the vocal character of the choir: Female, Male, or Mixed (low voices sound male, high voices female, like a real choir). The pitch does not change, only the voice colour. OFF keeps your own voice.", "Change le caractère vocal du chœur : Femme, Homme ou Mixte (les voix graves sonnent comme des hommes, les aiguës comme des femmes, comme dans un vrai chœur). La hauteur ne change pas, seulement la couleur de la voix. NON garde votre propre voix.", "Manova ny toetran'ny feon'ny vondrona: Vavy, Lahy na Mixte (ny feo ambany toy ny lahy, ny feo ambony toy ny vavy). Tsy miova ny haavon'ny feo, ny lokon'ny feo ihany. OFF dia mitahiry ny feonao.") \
    X(TipTimbreAmt, "How strongly the timbre is changed.", "Force du changement de timbre.", "Hamafin'ny fiovan'ny timbre.") \
    X(TipFormant, "Shifts the vowel colour (vocal tract size) of every voice without changing pitch. Up = smaller, younger; down = bigger, darker.", "Décale la couleur des voyelles (taille du conduit vocal) de toutes les voix sans changer la hauteur. Haut = plus petit, plus jeune ; bas = plus grand, plus sombre.", "Manova ny lokon'ny vokaly amin'ny feo rehetra tsy mamadika ny haavon'ny feo. Ambony = kely sy tanora kokoa ; ambany = lehibe sy maizina kokoa.") \
    X(TipWidth, "Stereo width. 0 % = mono, 100 % = unchanged, 200 % = very wide.", "Largeur stéréo. 0 % = mono, 100 % = inchangé, 200 % = très large.", "Sakan'ny stéréo. 0 % = mono, 100 % = tsy miova, 200 % = lehibe be.") \
    X(TipRotation, "Rotates the stereo image to the left or right.", "Fait tourner l'image stéréo vers la gauche ou la droite.", "Mamadika ny sary stéréo mankany ankavia na ankavanana.") \
    X(TipBassMono, "Keeps frequencies below this value in mono, so the low end stays solid when you widen. Off = no effect.", "Garde en mono les fréquences sous cette valeur, pour que les graves restent solides quand vous élargissez. Off = aucun effet.", "Mitazona mono ny feo ambanin'io sanda io mba hatanjaka ny feo ambany rehefa mampiakatra ny sakany. Off = tsy misy fiantraikany.") \
    X(TipTarget, "Choose what the imager processes: the choir only, or everything (including your original voice).", "Choisissez ce que traite l'imageur : le chœur seul, ou tout (y compris votre voix d'origine).", "Fidio izay ampiasain'ny imageur: ny vondrona ihany, na ny rehetra (anisan'izany ny feonao tena izy).") \
    X(TipLimiter, "Soft safety limiter on the output: prevents harsh clipping when many voices pile up.", "Limiteur doux de sécurité en sortie : évite l'écrêtage quand beaucoup de voix s'additionnent.", "Mpanaja malefaka eo amin'ny famoahana: misoroka ny fahatapahan'ny feo rehefa maro ny feo mitambatra.") \
    X(TipSolo, "Solo: hear only this part of the choir (with the original voice).", "Solo : n'écouter que cette partie du chœur (avec la voix d'origine).", "Solo: henoy ity ampahany ity fotsiny (miaraka amin'ny feonao tena izy).") \
    X(TipAutoKey, "Listens to what you sang and sets Key and Scale automatically. Sing for a few seconds first.", "Écoute ce que vous avez chanté et règle la tonalité et la gamme automatiquement. Chantez d'abord quelques secondes.", "Mihaino izay nohirainao ary manitsy ny tonalité sy ny gamma. Mihira segondra vitsivitsy aloha.") \
    X(TipReroll, "Picks a new random set of singers (different vibratos, timings and colours).", "Tire un nouveau groupe de chanteurs au hasard (vibratos, décalages et couleurs différents).", "Mifidy vondrona mpihira vaovao kisendrasendra (vibrato, fotoana ary loko samihafa).") \
    X(TipRoll, "What the choir sings: your note (white) and every part of the choir, in the colour of its mixer strip. Light bands show the notes of the key.", "Ce que chante le chœur : votre note (blanc) et chaque partie du chœur, de la couleur de sa tranche. Les bandes claires montrent les notes de la tonalité.", "Izay ihirana ny vondrona: ny note nataonao (fotsy) sy ny ampahany tsirairay amin'ny loko mitovy amin'ny tranchen'ny mixer. Ny teboka mazava dia mampiseho ny note ao amin'ny tonalité.") \
    X(TipScope, "Stereo image of the output (vectorscope). Vertical = mono, wide = stereo. The bar shows phase correlation: +1 mono-compatible, negative = phase problems.", "Image stéréo de la sortie (vectorscope). Vertical = mono, large = stéréo. La barre indique la corrélation de phase : +1 compatible mono, négatif = problème de phase.", "Sary stéréo ny famoahana (vectorscope). Mitsangana = mono, sakany = stéréo. Ny bara dia mampiseho ny fifandraisan'ny phase: +1 mifanaraka amin'ny mono, ambanin'ny aotra = olana phase.") \
    X(TipStripMeter, "Level of this part.", "Niveau de cette partie.", "Haavon'ity ampahany ity.") \
    X(DemoLeft, "DEMO - {} days left", "DÉMO - {} jours restants", "DEMO - {} andro sisa") \
    X(DemoLeft1, "DEMO - 1 day left", "DÉMO - 1 jour restant", "DEMO - 1 andro sisa") \
    X(DemoExpired, "DEMO ENDED - BUY", "DÉMO TERMINÉE - ACHETER", "VITA NY DEMO - HIVIDY") \
    X(TipDemo, "This is the 14-day trial version. Click to open the page where you can buy the full version.", "Ceci est la version d'essai de 14 jours. Cliquez pour ouvrir la page d'achat de la version complète.", "Ity ny version fitsapana 14 andro. Tsindrio mba hanokafana ny pejy hividianana ny version feno.")

enum class Str {
#define X(id, en, fr, mg) id,
    JCHOIR_TEXTS(X)
#undef X
    Count
};

inline const char* const kTexts[(int) Str::Count][3] = {
#define X(id, en, fr, mg) { en, fr, mg },
    JCHOIR_TEXTS(X)
#undef X
};

inline juce::String tr (Str id, Lang lang)
{
    return juce::String::fromUTF8 (kTexts[(int) id][(int) lang]);
}

} // namespace jchoir::ui
