#!/usr/bin/env bash
# Packs the built plugin into an archive for a per-user install (no root needed):
#   camera-fps-meter-<version>-linux-x86_64.tar.xz
#     camera-fps-meter-<version>-linux-x86_64/
#       camera-fps-meter.so  data/locale/*.ini  install.sh  uninstall.sh  ANLEITUNG-LINUX.txt  LICENSE
# install.sh checks prerequisites (Flatpak vs native OBS, OBS >= 33, shared libraries) and copies the
# plugin to $XDG_DATA_HOME/obs-studio/plugins/camera-fps-meter (OBS 33 layout).
# Usage: tools/package-linux-user.sh [build dir] [output dir]   (defaults: build_x86_64 release)
# SPDX-License-Identifier: GPL-2.0-or-later
set -euo pipefail
cd "$(dirname "$0")/.."
build="${1:-build_x86_64}"
out="${2:-release}"
name="camera-fps-meter"
version="$(jq -r .version buildspec.json)"
[ -n "$version" ] && [ "$version" != null ] || { echo "No version found in buildspec.json" >&2; exit 1; }
so="$build/$name.so"
[ -e "$so" ] || { echo "Not found: $so (build first)" >&2; exit 1; }

dirname="$name-$version-linux-x86_64"
stage="$(mktemp -d)"
trap 'rm -rf "$stage"' EXIT
pkg="$stage/$dirname"
mkdir -p "$pkg/data/locale"
cp -L "$so" "$pkg/$name.so"
strip --strip-unneeded "$pkg/$name.so"
cp data/locale/*.ini "$pkg/data/locale/"
cp LICENSE "$pkg/"
cp packaging/linux/ANLEITUNG-LINUX.txt "$pkg/"
cp packaging/linux/install.sh "$pkg/install.sh"
cp packaging/linux/uninstall.sh "$pkg/uninstall.sh"
chmod 755 "$pkg/install.sh" "$pkg/uninstall.sh"

mkdir -p "$out"
archive="$(cd "$out" && pwd)/$dirname.tar.xz"
tar -C "$stage" -cJf "$archive" "$dirname"
echo "Created $archive"
