#!/usr/bin/env bash
# Removes the per-user installation of Camera FPS Meter.
# SPDX-License-Identifier: GPL-2.0-or-later
set -euo pipefail

name="camera-fps-meter"
dest="${XDG_DATA_HOME:-$HOME/.local/share}/obs-studio/plugins/$name"

locale_str="${LC_ALL:-${LC_MESSAGES:-${LANG:-}}}"
is_de=0
case "$locale_str" in
  de*|DE*) is_de=1 ;;
esac

if [ -d "$dest" ]; then
  rm -rf "$dest"
  if [ "$is_de" -eq 1 ]; then
    echo "[FERTIG] Entfernt: $dest (OBS neu starten, falls es noch laeuft)."
  else
    echo "[DONE] Removed: $dest (restart OBS if it is currently running)."
  fi
else
  if [ "$is_de" -eq 1 ]; then
    echo "Nicht installiert unter: $dest"
  else
    echo "Not installed at: $dest"
  fi
fi
