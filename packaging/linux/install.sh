#!/usr/bin/env bash
# Installs Camera FPS Meter for the current user (OBS Studio 33+ layout, no root needed).
# Works on Ubuntu / Pop!_OS / Debian / Mint as well as Arch Linux / CachyOS / Manjaro / Fedora.
# SPDX-License-Identifier: GPL-2.0-or-later
set -euo pipefail
cd "$(dirname "$0")"

name="camera-fps-meter"
dest="${XDG_DATA_HOME:-$HOME/.local/share}/obs-studio/plugins/$name"
legacy_dir="${XDG_CONFIG_HOME:-$HOME/.config}/obs-studio/plugins/$name"

locale_str="${LC_ALL:-${LC_MESSAGES:-${LANG:-}}}"
is_de=0
case "$locale_str" in
  de*|DE*) is_de=1 ;;
esac

say() {
  if [ "$is_de" -eq 1 ]; then
    printf '%s\n' "$1"
  else
    printf '%s\n' "$2"
  fi
}

if [ ! -f "./$name.so" ] || [ ! -d "./data/locale" ]; then
  say "[FEHLER] $name.so oder data/locale nicht gefunden. Bitte entpacke das gesamte Archiv." \
      "[ERROR] $name.so or data/locale not found. Please extract the complete archive first." >&2
  exit 1
fi

arch="$(uname -m)"
if [ "$arch" != "x86_64" ]; then
  say "[ACHTUNG] Dieses vorcompilierte Paket ist fuer x86_64 gebaut (gefunden: $arch)." \
      "[WARNING] This pre-built archive targets x86_64 (detected: $arch)." >&2
fi

# 1. Pruefen: Natives OBS vs. Flatpak-OBS
has_native_obs=0
if command -v obs >/dev/null 2>&1; then
  has_native_obs=1
fi

has_flatpak_obs=0
if command -v flatpak >/dev/null 2>&1; then
  if flatpak info com.obsproject.Studio >/dev/null 2>&1; then
    has_flatpak_obs=1
  fi
fi

if [ "$has_native_obs" -eq 0 ] && [ "$has_flatpak_obs" -eq 1 ]; then
  echo "============================================================================" >&2
  say "[ACHTUNG] Es wurde nur die Flatpak-Version von OBS Studio gefunden!" \
      "[WARNING] Only the Flatpak version of OBS Studio was detected!" >&2
  say "Flatpak-OBS laeuft in einer Sandbox und laedt Plugins aus ~/.local/share NICHT." \
      "Flatpak OBS runs inside a sandbox and does NOT load plugins from ~/.local/share." >&2
  say "Bitte installiere OBS Studio 33 als natives Systempaket:" \
      "Please install OBS Studio 33 as a native system package:" >&2
  say "  - Ubuntu / Pop!_OS: offizielles PPA ppa:obsproject/obs-studio -> sudo apt install obs-studio" \
      "  - Ubuntu / Pop!_OS: official PPA ppa:obsproject/obs-studio -> sudo apt install obs-studio" >&2
  say "  - Arch / CachyOS:   sudo pacman -S obs-studio" \
      "  - Arch / CachyOS:   sudo pacman -S obs-studio" >&2
  echo "============================================================================" >&2
elif [ "$has_native_obs" -eq 0 ]; then
  say "[HINWEIS] 'obs' wurde im Systempfad noch nicht gefunden. Installiere OBS Studio 33+ als natives Paket (nicht Flatpak):" \
      "[NOTE] 'obs' was not found in PATH yet. Make sure OBS Studio 33+ is installed as a native package (not Flatpak):" >&2
  say "  - Ubuntu / Pop!_OS: sudo apt install obs-studio   (ab 26.04 / OBS-PPA)" \
      "  - Ubuntu / Pop!_OS: sudo apt install obs-studio   (26.04+ / OBS PPA)" >&2
  say "  - Arch / CachyOS:   sudo pacman -S obs-studio" \
      "  - Arch / CachyOS:   sudo pacman -S obs-studio" >&2
elif [ "$has_flatpak_obs" -eq 1 ]; then
  say "[HINWEIS] Auf deinem System sind sowohl natives OBS als auch Flatpak-OBS installiert." \
      "[NOTE] Both native OBS and Flatpak OBS are installed on your system."
  say "          Das Plugin funktioniert nur im nativen OBS-Paket." \
      "       This plugin only loads in the native OBS package."
fi

# 2. OBS-Version ohne Fensterstart pruefen (dpkg / pacman), falls verfuegbar
obs_ver=""
if command -v dpkg-query >/dev/null 2>&1; then
  obs_ver="$(dpkg-query -W -f='${Version}\n' obs-studio 2>/dev/null || true)"
elif command -v pacman >/dev/null 2>&1; then
  obs_ver="$(pacman -Q obs-studio 2>/dev/null | awk '{print $2}' || true)"
fi
if [ -n "$obs_ver" ]; then
  obs_no_epoch="${obs_ver#*:}"
  obs_major="${obs_no_epoch%%.*}"
  case "$obs_major" in
    ''|*[!0-9]*) ;;
    *)
      if [ "$obs_major" -lt 33 ]; then
        echo "============================================================================" >&2
        say "[ACHTUNG] Gefundenes OBS-Paket ist Version $obs_ver – benoetigt wird OBS Studio 33 oder neuer!" \
            "[WARNING] Installed OBS package is version $obs_ver – OBS Studio 33 or newer is required!" >&2
        say "OBS 32 und aelter suchen nicht im OBS-33-Plugin-Ordner und laden das Plugin nicht." \
            "OBS 32 and older do not search the OBS 33 plugin folder and will not load the plugin." >&2
        echo "============================================================================" >&2
      fi
      ;;
  esac
fi

# 3. Fehlende Systembibliotheken per ldd pruefen
if command -v ldd >/dev/null 2>&1; then
  missing_libs="$(LC_ALL=C ldd "./$name.so" 2>/dev/null | awk '/not found/ {print $1}' || true)"
  if [ -n "$missing_libs" ]; then
    echo "============================================================================" >&2
    say "[ACHTUNG] Folgende Systembibliotheken fehlen noch auf deinem Rechner:" \
        "[WARNING] The following shared libraries are still missing on your system:" >&2
    printf '  %s\n' "$missing_libs" >&2
    say "So installierst du sie nach:" \
        "Install them via your package manager:" >&2
    say "  - Ubuntu / Pop!_OS / Debian: sudo apt install obs-studio libqt6widgets6 || sudo apt install obs-studio libqt6widgets6t64" \
        "  - Ubuntu / Pop!_OS / Debian: sudo apt install obs-studio libqt6widgets6 || sudo apt install obs-studio libqt6widgets6t64" >&2
    say "  - Arch Linux / CachyOS:      sudo pacman -S obs-studio qt6-base" \
        "  - Arch Linux / CachyOS:      sudo pacman -S obs-studio qt6-base" >&2
    echo "============================================================================" >&2
  fi
fi

# 4. Plugin atomar kopieren
mkdir -p "$dest/data/locale"
cp "./$name.so" "$dest/$name.so.new" && mv "$dest/$name.so.new" "$dest/$name.so"
cp ./data/locale/*.ini "$dest/data/locale/"

if [ -d "$legacy_dir" ]; then
  say "[HINWEIS] Alter Legacy-Ordner gefunden: $legacy_dir" \
      "[NOTE] Found old legacy plugin folder: $legacy_dir"
  say "          Bitte entferne ihn bei Gelegenheit mit: rm -rf \"$legacy_dir\"" \
      "       Consider removing it so OBS does not load an old copy: rm -rf \"$legacy_dir\""
fi

echo ""
say "[FERTIG] Camera FPS Meter installiert nach:" \
    "[DONE] Camera FPS Meter installed to:"
echo "  $dest"
echo ""
say "Naechste Schritte in OBS Studio 33:" \
    "Next steps in OBS Studio 33:"
say "  1. OBS Studio (neu) starten." \
    "  1. Start (or restart) OBS Studio."
say "  2. Rechtsklick auf deine Kameraquelle -> Filter -> Audio-/Videofilter -> + -> Camera FPS Meter." \
    "  2. Right-click your camera source -> Filters -> Audio/Video Filters -> + -> Camera FPS Meter."
say "  3. Oben im Menue 'Docks' -> 'Camera FPS Meter' oeffnen." \
    "  3. Open 'Docks' -> 'Camera FPS Meter' from the top menu."
