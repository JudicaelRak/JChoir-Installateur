; JChoir - installateur Windows (Inno Setup 6)
; Variables d'environnement lues : JCHOIR_VERSION, JCHOIR_EDITION (Full ou Demo), JCHOIR_BUILD (dossier contenant JChoir.vst3)
; Resultat : installer\Output\JChoir-<version>-Windows-<edition>-Setup.exe

#define AppVersion GetEnv("JCHOIR_VERSION")
#define Edition    GetEnv("JCHOIR_EDITION")
#define BuildDir   GetEnv("JCHOIR_BUILD")
#if AppVersion == ""
  #define AppVersion "1.0.0"
#endif
#if Edition == ""
  #define Edition "Full"
#endif
#if BuildDir == ""
  #define BuildDir "..\..\b\JChoir_artefacts\Release\VST3"
#endif
#if Edition == "Demo"
  #define EditionLabel " (Demo 14 jours)"
#else
  #define EditionLabel ""
#endif

[Setup]
; meme identifiant pour les deux editions : installer la version normale par-dessus la demo la remplace proprement
AppId={{B5C2D7A4-6F1E-4B58-9E0A-3C7D2A91F4E6}
AppName=JChoir
AppVersion={#AppVersion}
AppVerName=JChoir {#AppVersion}{#EditionLabel}
AppPublisher=J'Cael Rk
DefaultDirName={autopf}\JChoir
DisableDirPage=yes
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir=..\Output
OutputBaseFilename=JChoir-{#AppVersion}-Windows-{#Edition}-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
LicenseFile=..\EULA.txt
UninstallDisplayName=JChoir

[Languages]
Name: "french";  MessagesFile: "compiler:Languages\French.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
; le plugin VST3 va dans le dossier standard des plugins VST3
Source: "{#BuildDir}\JChoir.vst3\*"; DestDir: "{commoncf64}\VST3\JChoir.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs

[Dirs]
; dossier commun ou le plugin garde son etat d'essai : modifiable par tous les utilisateurs
Name: "{commonappdata}\JChoir"; Permissions: users-modify

; NB : on ne supprime volontairement PAS ce dossier a la desinstallation (sinon desinstaller / reinstaller relancerait l'essai).
