#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
# Remove Buuz from this Mac. Run it from Terminal, or double-click the
# .command copy. It removes the input method and the Buuz app, from the
# system folders (the .pkg) and from your home folder (macos/install.sh).
#
#   macos/uninstall.sh            keep your settings
#   macos/uninstall.sh --purge    also delete your settings and word list
#
# Remove the Buuz keyboard in System Settings > Keyboard > Input Sources first,
# if it is still listed. macOS then stops using it. Log out and in once after.
set -uo pipefail

purge=false
[ "${1:-}" = "--purge" ] && purge=true

pkill -x BuuzSettings 2>/dev/null || true
pkill -x Buuz 2>/dev/null || true

need_admin=false
remove() { # <path>
  [ -e "$1" ] || return 0
  if rm -rf "$1" 2>/dev/null; then echo "Removed $1"; else need_admin=true; sudo rm -rf "$1" && echo "Removed $1"; fi
}

remove "$HOME/Library/Input Methods/Buuz.app"
remove "$HOME/Applications/Buuz.app"
remove "/Library/Input Methods/Buuz.app"
remove "/Applications/Buuz.app"

# Forget the installed packages, so that a new install starts clean.
for id in com.thetengis.inputmethod.Buuz.pkg com.thetengis.Buuz.pkg; do
  if pkgutil --pkg-info "$id" >/dev/null 2>&1; then sudo pkgutil --forget "$id" >/dev/null && echo "Forgot package $id"; fi
done

if $purge; then
  remove "$HOME/Library/Application Support/Buuz"
  defaults delete com.thetengis.Buuz 2>/dev/null || true
  defaults delete com.thetengis.inputmethod.Buuz 2>/dev/null || true
fi

echo "Buuz is removed. Log out and in once to clear the keyboard list."
$purge || echo "Your settings stay in ~/Library/Application Support/Buuz (use --purge to delete them)."
