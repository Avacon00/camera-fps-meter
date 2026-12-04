#!/usr/bin/env bash
# Installiert das gebaute Plugin für den aktuellen Benutzer an den Ort, den OBS 33 unter Linux vorsieht:
#   $XDG_DATA_HOME/obs-studio/plugins/<Name>/<Name>.so und .../<Name>/data/locale
# (Der alte Ort ~/.config/obs-studio/plugins/<Name>/bin/64bit ist Legacy.)
# Nutzung: tools/install-user.sh [Build-Ordner]   (Standard: build_x86_64)
# SPDX-License-Identifier: GPL-2.0-or-later
set -euo pipefail
cd "$(dirname "$0")/.."
build="${1:-build_x86_64}"
name="camera-fps-meter"
dest="${XDG_DATA_HOME:-$HOME/.local/share}/obs-studio/plugins/$name"
so="$build/$name.so"
[ -f "$so" ] || { echo "Nicht gefunden: $so (erst bauen)" >&2; exit 1; }
mkdir -p "$dest/data/locale"
cp "$so" "$dest/$name.so.new" && mv "$dest/$name.so.new" "$dest/$name.so"
cp data/locale/*.ini "$dest/data/locale/"
echo "Installiert nach $dest. OBS neu starten."
