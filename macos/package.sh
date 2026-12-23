#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
# Make the macOS installer package from the built apps.
#
#   macos/build.sh && macos/package.sh [version]
#
# Output: macos/build/Buuz-<version>-macos.pkg. The package is not signed or
# notarized yet. It installs:
#   /Library/Input Methods/Buuz.app   the input method
#   /Applications/Buuz.app            the welcome and settings app
# Uninstall with macos/uninstall.sh (it is also copied to build/Buuz-uninstall.command).
set -euo pipefail

cd "$(dirname "$0")"
VERSION=${1:-2.0.0}
OUT=build
[ -d "$OUT/Buuz.app" ] && [ -d "$OUT/Settings.app" ] || { echo "Run macos/build.sh first." >&2; exit 1; }

STAGE=$OUT/pkg
rm -rf "$STAGE"
mkdir -p "$STAGE/ime/Library/Input Methods" "$STAGE/app/Applications" "$STAGE/scripts" "$STAGE/res"
cp -R "$OUT/Buuz.app" "$STAGE/ime/Library/Input Methods/Buuz.app"
cp -R "$OUT/Settings.app" "$STAGE/app/Applications/Buuz.app"

# Quit running copies, so that an update replaces the files cleanly.
cat > "$STAGE/scripts/preinstall" <<'SH'
#!/bin/sh
pkill -x Buuz 2>/dev/null || true
pkill -x BuuzSettings 2>/dev/null || true
exit 0
SH
# Start the new input method, so that selecting Buuz works at once.
cat > "$STAGE/scripts/postinstall" <<'SH'
#!/bin/sh
user=$(stat -f %Su /dev/console 2>/dev/null || true)
if [ -n "$user" ] && [ "$user" != root ]; then
  uid=$(id -u "$user")
  launchctl asuser "$uid" open -g "/Library/Input Methods/Buuz.app" 2>/dev/null || true
fi
exit 0
SH
chmod +x "$STAGE/scripts/preinstall" "$STAGE/scripts/postinstall"

# Make the bundles non-relocatable. Otherwise the installer can update a copy
# of Buuz.app in another folder, and not the one in the right place.
build_component() { # <root> <identifier> <output>
  local plist="$STAGE/$2.plist"
  pkgbuild --analyze --root "$1" "$plist" >/dev/null
  local n
  n=$(/usr/libexec/PlistBuddy -c "Print" "$plist" | grep -c "BundleIsRelocatable" || true)
  for ((i = 0; i < n; i++)); do
    /usr/libexec/PlistBuddy -c "Set :$i:BundleIsRelocatable false" "$plist"
  done
  pkgbuild --root "$1" --component-plist "$plist" --identifier "$2" \
    --version "$VERSION" --install-location / --scripts "$STAGE/scripts" "$3"
}
build_component "$STAGE/ime" com.thetengis.inputmethod.Buuz.pkg "$STAGE/ime.pkg"
build_component "$STAGE/app" com.thetengis.Buuz.pkg "$STAGE/app.pkg"

cat > "$STAGE/distribution.xml" <<XML
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
  <title>Buuz 2.0</title>
  <options customize="never" require-scripts="false" hostArchitectures="arm64,x86_64"/>
  <domains enable_anywhere="false" enable_localSystem="true"/>
  <volume-check><allowed-os-versions><os-version min="12.0"/></allowed-os-versions></volume-check>
  <choices-outline><line choice="default"><line choice="ime"/><line choice="app"/></line></choices-outline>
  <choice id="default"/>
  <choice id="ime" visible="false"><pkg-ref id="com.thetengis.inputmethod.Buuz.pkg"/></choice>
  <choice id="app" visible="false"><pkg-ref id="com.thetengis.Buuz.pkg"/></choice>
  <pkg-ref id="com.thetengis.inputmethod.Buuz.pkg" version="$VERSION">ime.pkg</pkg-ref>
  <pkg-ref id="com.thetengis.Buuz.pkg" version="$VERSION">app.pkg</pkg-ref>
</installer-gui-script>
XML

FINAL="$OUT/Buuz-$VERSION-macos.pkg"
productbuild --distribution "$STAGE/distribution.xml" --package-path "$STAGE" "$FINAL"
cp uninstall.sh "$OUT/Buuz-uninstall.command"
chmod +x "$OUT/Buuz-uninstall.command"
echo "Built $FINAL"
