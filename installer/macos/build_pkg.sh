#!/bin/bash
# JChoir - construit l'installateur macOS (.pkg), compatible Mac Intel et Apple Silicon.
# Variables : JCHOIR_VERSION (obligatoire), JCHOIR_EDITION (Full ou Demo), JCHOIR_BUILD (dossier de compilation, defaut "b")
# Signature et notarisation (facultatives, voir installer/README_INSTALLATEURS.md) : MACOS_CERT_APP_P12, MACOS_CERT_INSTALLER_P12,
#   MACOS_CERT_PASSWORD (certificats en base64 + mot de passe), APPLE_ID, APPLE_TEAM_ID, APPLE_APP_PASSWORD
set -euo pipefail
cd "$(dirname "$0")/../.."

VERSION="${JCHOIR_VERSION:?JCHOIR_VERSION manquant}"
EDITION="${JCHOIR_EDITION:-Full}"
BUILD="${JCHOIR_BUILD:-b}"
OUT="installer/Output"
WORK="$(mktemp -d)"
mkdir -p "$OUT"

VST3_SRC="$BUILD/JChoir_artefacts/Release/VST3/JChoir.vst3"
AU_SRC="$BUILD/JChoir_artefacts/Release/AU/JChoir.component"
[ -d "$VST3_SRC" ] || { echo "VST3 introuvable : $VST3_SRC"; exit 1; }

# ---------- contenu a installer ----------
mkdir -p "$WORK/root-vst3/Library/Audio/Plug-Ins/VST3"
cp -R "$VST3_SRC" "$WORK/root-vst3/Library/Audio/Plug-Ins/VST3/"
HAVE_AU=0
if [ -d "$AU_SRC" ]; then
    HAVE_AU=1
    mkdir -p "$WORK/root-au/Library/Audio/Plug-Ins/Components"
    cp -R "$AU_SRC" "$WORK/root-au/Library/Audio/Plug-Ins/Components/"
fi

# ---------- signature des plugins ----------
APP_ID="-"              # "-" = signature locale (ad hoc) : suffisante pour que le plugin se charge, mais Gatekeeper avertira
INSTALLER_ID=""
if [ -n "${MACOS_CERT_APP_P12:-}" ] && [ -n "${MACOS_CERT_PASSWORD:-}" ]; then
    KEYCHAIN="$WORK/jchoir.keychain-db"
    KC_PASS="$(uuidgen)"
    security create-keychain -p "$KC_PASS" "$KEYCHAIN"
    security set-keychain-settings -lut 21600 "$KEYCHAIN"
    security unlock-keychain -p "$KC_PASS" "$KEYCHAIN"
    echo "$MACOS_CERT_APP_P12" | base64 --decode > "$WORK/app.p12"
    security import "$WORK/app.p12" -k "$KEYCHAIN" -P "$MACOS_CERT_PASSWORD" -T /usr/bin/codesign -T /usr/bin/productsign
    if [ -n "${MACOS_CERT_INSTALLER_P12:-}" ]; then
        echo "$MACOS_CERT_INSTALLER_P12" | base64 --decode > "$WORK/inst.p12"
        security import "$WORK/inst.p12" -k "$KEYCHAIN" -P "$MACOS_CERT_PASSWORD" -T /usr/bin/productsign -T /usr/bin/productbuild
    fi
    security list-keychains -d user -s "$KEYCHAIN" $(security list-keychains -d user | tr -d '"')
    security set-key-partition-list -S apple-tool:,apple:,codesign: -s -k "$KC_PASS" "$KEYCHAIN" >/dev/null
    APP_ID="$(security find-identity -v -p codesigning "$KEYCHAIN" | grep 'Developer ID Application' | head -1 | sed 's/.*"\(.*\)"/\1/')"
    INSTALLER_ID="$(security find-identity -v "$KEYCHAIN" | grep 'Developer ID Installer' | head -1 | sed 's/.*"\(.*\)"/\1/')"
    echo "Signature avec : $APP_ID"
fi
SIGN_OPTS=(--force --deep --sign "$APP_ID")
[ "$APP_ID" != "-" ] && SIGN_OPTS+=(--options runtime --timestamp)
codesign "${SIGN_OPTS[@]}" "$WORK/root-vst3/Library/Audio/Plug-Ins/VST3/JChoir.vst3"
[ "$HAVE_AU" = "1" ] && codesign "${SIGN_OPTS[@]}" "$WORK/root-au/Library/Audio/Plug-Ins/Components/JChoir.component"

# ---------- script apres installation : dossier commun ouvert a tous (etat de l'essai de la version Demo) ----------
mkdir -p "$WORK/scripts"
cat > "$WORK/scripts/postinstall" <<'SCRIPT'
#!/bin/bash
mkdir -p "/Library/Application Support/JChoir"
chmod 777 "/Library/Application Support/JChoir"
exit 0
SCRIPT
chmod +x "$WORK/scripts/postinstall"

# ---------- paquets ----------
build_component() {   # $1 = nom, $2 = identifiant, $3 = dossier racine, $4 = dossier de scripts (facultatif)
    local plist="$WORK/$1.plist"
    pkgbuild --analyze --root "$3" "$plist" >/dev/null
    /usr/libexec/PlistBuddy -c "Set :0:BundleIsRelocatable false" "$plist" 2>/dev/null || true     # toujours installer a l'emplacement prevu
    local args=(--root "$3" --component-plist "$plist" --identifier "$2" --version "$VERSION" --install-location /)
    [ -n "${4:-}" ] && args+=(--scripts "$4")
    pkgbuild "${args[@]}" "$WORK/$1.pkg"
}
build_component vst3 com.jcaelrk.jchoir.vst3 "$WORK/root-vst3" "$WORK/scripts"
[ "$HAVE_AU" = "1" ] && build_component au com.jcaelrk.jchoir.au "$WORK/root-au"

mkdir -p "$WORK/resources"
cp installer/EULA.txt "$WORK/resources/EULA.txt"
{
  echo '<?xml version="1.0" encoding="utf-8"?>'
  echo '<installer-gui-script minSpecVersion="2">'
  echo '  <title>JChoir</title>'
  echo '  <license file="EULA.txt" mime-type="text/plain"/>'
  echo '  <options customize="allow" require-scripts="false" hostArchitectures="arm64,x86_64"/>'
  echo '  <choices-outline>'
  echo '    <line choice="vst3"/>'
  [ "$HAVE_AU" = "1" ] && echo '    <line choice="au"/>'
  echo '  </choices-outline>'
  echo '  <choice id="vst3" title="JChoir (VST3)" description="Plugin VST3 pour Ableton Live, FL Studio, Cubase, Reaper, Studio One..."><pkg-ref id="com.jcaelrk.jchoir.vst3"/></choice>'
  echo "  <pkg-ref id=\"com.jcaelrk.jchoir.vst3\" version=\"$VERSION\" onConclusion=\"none\">vst3.pkg</pkg-ref>"
  if [ "$HAVE_AU" = "1" ]; then
    echo '  <choice id="au" title="JChoir (Audio Unit)" description="Plugin Audio Unit pour Logic Pro et GarageBand."><pkg-ref id="com.jcaelrk.jchoir.au"/></choice>'
    echo "  <pkg-ref id=\"com.jcaelrk.jchoir.au\" version=\"$VERSION\" onConclusion=\"none\">au.pkg</pkg-ref>"
  fi
  echo '</installer-gui-script>'
} > "$WORK/distribution.xml"

FINAL="$OUT/JChoir-$VERSION-macOS-$EDITION.pkg"
productbuild --distribution "$WORK/distribution.xml" --resources "$WORK/resources" --package-path "$WORK" "$WORK/JChoir-unsigned.pkg"
if [ -n "$INSTALLER_ID" ]; then
    productsign --sign "$INSTALLER_ID" "$WORK/JChoir-unsigned.pkg" "$FINAL"
else
    cp "$WORK/JChoir-unsigned.pkg" "$FINAL"
fi

# ---------- notarisation (facultative) : supprime l'avertissement de securite de macOS ----------
if [ -n "$INSTALLER_ID" ] && [ -n "${APPLE_ID:-}" ] && [ -n "${APPLE_TEAM_ID:-}" ] && [ -n "${APPLE_APP_PASSWORD:-}" ]; then
    xcrun notarytool submit "$FINAL" --apple-id "$APPLE_ID" --team-id "$APPLE_TEAM_ID" --password "$APPLE_APP_PASSWORD" --wait
    xcrun stapler staple "$FINAL"
fi
echo "Installateur cree : $FINAL"
