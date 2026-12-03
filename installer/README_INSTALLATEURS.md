[README_INSTALLATEURS.md](https://github.com/user-attachments/files/35780165/README_INSTALLATEURS.md)
# Installateurs JChoir (Windows et Mac)

La compilation automatique (GitHub Actions) produit **2 installateurs** :

| Fichier | Pour qui |
|---|---|
| `JChoir-<version>-Windows-Setup.exe` | Windows — essai gratuit de 14 jours + activation hors ligne |
| `JChoir-<version>-macOS.pkg` | Mac Intel et Apple Silicon — essai gratuit de 14 jours + activation hors ligne |

Où les trouver : onglet **Actions** de votre dépôt → dernière exécution → bas de la page, rubrique **Artifacts**
(`JChoir-Windows`, `JChoir-macOS`).
La version (1.2.0…) vient de la ligne `project(JChoir VERSION …)` de `CMakeLists.txt`.

## Ce que fait chaque installateur

- **Windows** : copie `JChoir.vst3` dans `C:\Program Files\Common Files\VST3`. Désinstallation par « Applications installées ».
- **Mac** : installe le VST3 dans `/Library/Audio/Plug-Ins/VST3` et, au choix, l'Audio Unit (pour Logic Pro et GarageBand) dans
  `/Library/Audio/Plug-Ins/Components`. Si l'Audio Unit n'a pas pu être compilé, l'installateur ne propose que le VST3.
- Le même installateur sert à tous les clients : c'est la clé d'activation qui débloque la version complète.

## Essai gratuit de 14 jours et activation hors ligne

- Au premier lancement, le plugin enregistre le Machine ID, le nom de l'utilisateur et la date de première ouverture dans un
  fichier **chiffré avec BlowFish**. Aucun appel réseau n'est effectué.
- Fichiers persistants (ils ne sont **pas** supprimés à la désinstallation, sinon désinstaller puis réinstaller relancerait l'essai) :
  - Windows : `C:\ProgramData\AudioEngineCache\.vst_env_config.dat` et `.vst_license.dat` ;
  - Mac : `/Library/Application Support/AudioEngineCache/.vst_env_config.dat` et `.vst_license.dat`.
- Après 14 jours, si l'horloge de l'ordinateur est reculée ou si le fichier d'essai est modifié, le plugin passe en **bypass** :
  l'audio d'entrée traverse le plugin sans traitement, sans plantage ni projet cassé.
- L'activation est **perpétuelle** et **hors ligne** : elle vérifie une signature RSA liée au Machine ID de la machine.
- Le bouton de statut affiche « Essai : X jours restants ». Quand la licence est active, il disparaît.
- Un clic sur ce bouton (ou l'expiration de l'essai) ouvre le panneau d'activation : message personnalisé, Machine ID avec bouton
  « Copier », champ de clé et bouton « Activer ».

## Après paiement : générer une clé d'activation

1. Compilez l'outil graphique :
   ```
   cmake -S . -B b -DCMAKE_BUILD_TYPE=Release
   cmake --build b --config Release --target KeyGenTool
   ```
   Sous Windows : `b\KeyGenTool_artefacts\Release\KeyGenTool.exe`  
   Sous macOS : `b/KeyGenTool_artefacts/Release/KeyGenTool.app`
2. Demandez au client d'ouvrir JChoir, de cliquer sur le bouton d'essai et de copier son **Machine ID**.
3. Ouvrez **KeyGenTool** et utilisez l'onglet **« Signer une licence »** :
   - collez le **Machine ID** du client ;
   - collez votre **clé privée** ;
   - cliquez sur **« Signer la licence »**, puis sur **« Copier »** (ou **« Enregistrer... »**).
4. Envoyez la clé au client : il la colle dans le panneau d'activation et clique sur **Activer**. La licence est enregistrée
   localement et le plugin reste débloqué à vie sur cette machine.

L'onglet **« Vérifier »** permet de contrôler une clé avant de l'envoyer (Machine ID + clé + clé publique du plugin).

## Générer votre propre paire RSA (recommandé avant la vente)

Le projet contient une paire de **test** (`tools/test_private_key.txt` et la clé publique dans `Source/LicenseManager.cpp`).
Elle est publique : ne l'utilisez pas en production.

Ouvrez **KeyGenTool** → onglet **« Générer une paire »** → **« Générer une nouvelle paire »**, puis :

- copiez la **clé publique** dans la constante `kPublicKey` de `Source/LicenseManager.cpp` et recompilez le plugin ;
- **enregistrez la clé privée** en lieu sûr et ne la livrez jamais.

## À faire avant de vendre

1. **Clé RSA** : générez votre propre paire dans l'onglet « Générer une paire » de KeyGenTool et remplacez `kPublicKey` dans
   `Source/LicenseManager.cpp`. Ne livrez jamais la clé privée.
2. **Licence d'utilisation** : `installer/EULA.txt` contient le contrat trilingue (malagasy / français / anglais), enregistré en
   UTF-8 avec BOM pour que les accents s'affichent correctement dans les installateurs.
3. **Licence JUCE** : vendre un logiciel à code fermé demande une licence JUCE adaptée (voir les conditions sur juce.com), et le
   fichier `LICENSE` du projet (AGPL-3.0) ne doit plus décrire la version vendue. Dépôt GitHub en **privé** pour les versions vendues.
4. **Tester sur des ordinateurs propres** (Windows et Mac sans les outils de développement) : installation, ouverture dans votre
   logiciel de musique, essai, activation, désinstallation. Pour tester la fin de l'essai : avancez l'horloge de 15 jours, relancez
   le plugin (le bouton passe en rouge « Essai terminé - Activer » et le traitement est en bypass), puis remettez l'horloge à l'heure.
   Pour recommencer un essai pendant vos tests : supprimez les deux fichiers indiqués plus haut.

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

## Compiler à la main

```
cmake -S . -B b -DCMAKE_BUILD_TYPE=Release
cmake --build b --config Release --target JChoir_VST3
cmake --build b --config Release --target KeyGenTool
```
