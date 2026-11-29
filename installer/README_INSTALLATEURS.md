# Installateurs JChoir (Windows et Mac)

La compilation automatique (GitHub Actions) produit **4 installateurs** :

| Fichier | Pour qui |
|---|---|
| `JChoir-<version>-Windows-Demo-Setup.exe` | Version d'essai de 14 jours, Windows — à mettre en téléchargement libre |
| `JChoir-<version>-Windows-Full-Setup.exe` | Version normale, sans limitation ni clé, Windows — à donner après paiement |
| `JChoir-<version>-macOS-Demo.pkg` | Version d'essai de 14 jours, Mac (Intel et Apple Silicon) |
| `JChoir-<version>-macOS-Full.pkg` | Version normale, sans limitation ni clé, Mac |

Où les trouver : onglet **Actions** de votre dépôt → dernière exécution → bas de la page, rubrique **Artifacts**
(`JChoir-Windows-Demo`, `JChoir-Windows-Full`, `JChoir-macOS-Demo`, `JChoir-macOS-Full`).
La version (1.2.0…) vient de la ligne `project(JChoir VERSION …)` de `CMakeLists.txt`.

## Ce que fait chaque installateur

- **Windows** : copie `JChoir.vst3` dans `C:\Program Files\Common Files\VST3`. Désinstallation par « Applications installées ».
- **Mac** : installe le VST3 dans `/Library/Audio/Plug-Ins/VST3` et, au choix, l'Audio Unit (pour Logic Pro et GarageBand) dans
  `/Library/Audio/Plug-Ins/Components`. Si l'Audio Unit n'a pas pu être compilé, l'installateur ne propose que le VST3.
- Les deux éditions ont **le même nom de plugin et le même identifiant** : installer la version normale par-dessus la démo la
  remplace, et **les projets déjà faits avec la démo s'ouvrent sans rien changer**.

## Démo de 14 jours : comment ça marche

- Au premier lancement, le plugin note la date dans deux fichiers. Un bouton « DÉMO – 14 jours restants » apparaît en haut de la
  fenêtre ; un clic ouvre votre page d'achat.
- Après 14 jours (ou si l'horloge de l'ordinateur est reculée, ou si les fichiers sont modifiés), le **chœur est coupé** ; la voix
  d'origine continue de passer, donc le projet de l'utilisateur n'est pas cassé.
- Les fichiers d'essai ne sont **pas** supprimés à la désinstallation (sinon désinstaller puis réinstaller relancerait l'essai) :
  Windows `%APPDATA%\JChoir\trial.dat` et `C:\ProgramData\JChoir\license-cache.dat` ;
  Mac `~/Library/Application Support/JChoir/trial.dat` et `/Library/Application Support/JChoir/license-cache.dat`.
- Aucune protection n'est inviolable : celle-ci décourage les usages courants, pas un utilisateur déterminé.

## Après paiement : clé d'activation ou version normale ?

**Aujourd'hui : on envoie l'installateur de la version normale** (lien de téléchargement privé donné par votre site de vente).
C'est simple, sans serveur, et l'utilisateur garde ses projets. Inconvénient : cet installateur peut être partagé.

**Plus tard, si le partage devient un problème : clé d'activation.** On distribue publiquement la seule version Démo, qui se
transforme en version complète quand l'utilisateur saisit sa clé (clé vérifiée hors ligne ou par un service de licences).
L'avantage : il n'y a plus d'installateur « complet » à protéger. Cela demande d'ajouter l'écran de saisie de la clé et la
vérification dans le plugin (à faire quand vous le souhaitez).

## À faire avant de vendre

1. **Adresse d'achat** : ouvrez `Source/Edition.h` et remplacez `https://www.example.com/jchoir` par votre page d'achat.
2. **Licence d'utilisation** : relisez et adaptez `installer/EULA.txt` (c'est un modèle, pas un avis juridique). Elle s'affiche
   dans les installateurs.
3. **Licence JUCE** : vendre un logiciel à code fermé demande une licence JUCE adaptée (voir les conditions sur juce.com), et le
   fichier `LICENSE` du projet (AGPL-3.0) ne doit plus décrire la version vendue. Dépôt GitHub en **privé** pour les versions vendues.
4. **Tester sur des ordinateurs propres** (Windows et Mac sans les outils de développement) : installation, ouverture dans votre
   logiciel de musique, démo, désinstallation. Pour tester la fin de l'essai : avancez l'horloge de 15 jours, relancez le plugin
   (le bouton passe en rouge « DÉMO TERMINÉE – ACHETER » et le chœur se tait), puis remettez l'horloge à l'heure.
   Pour recommencer un essai pendant vos tests : supprimez les deux fichiers d'essai indiqués plus haut.

## Avertissements de sécurité (installateurs non signés)

- **Windows** affiche « Windows a protégé votre ordinateur » (SmartScreen) : *Informations complémentaires → Exécuter quand même*.
  Pour le supprimer il faut signer l'installateur avec un certificat de signature de code (payant ; vérifiez les offres actuelles).
- **Mac** : un installateur non signé est refusé au double-clic. Contournement : clic droit sur le `.pkg` → *Ouvrir*, ou
  *Réglages Système → Confidentialité et sécurité → Ouvrir quand même*. Pour le supprimer : programme développeur Apple (payant),
  signature + notarisation, déjà prévues dans `installer/macos/build_pkg.sh`.

### Activer la signature Mac (facultatif)

Dans GitHub : *Settings → Secrets and variables → Actions → New repository secret*. Créez :
`MACOS_CERT_APP_P12` (certificat « Developer ID Application » exporté en .p12, puis encodé en base64),
`MACOS_CERT_INSTALLER_P12` (idem pour « Developer ID Installer »), `MACOS_CERT_PASSWORD` (mot de passe du .p12),
`APPLE_ID`, `APPLE_TEAM_ID`, `APPLE_APP_PASSWORD` (mot de passe d'application Apple). Sans ces secrets, tout fonctionne mais sans signature.

## Compiler une édition à la main

```
cmake -S . -B b -DCMAKE_BUILD_TYPE=Release -DJCHOIR_EDITION=Demo      (ou Full)
cmake --build b --config Release --target JChoir_VST3
```
