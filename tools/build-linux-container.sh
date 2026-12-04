#!/usr/bin/env bash
# Baut das Plugin in einem Ubuntu-24.04-Container, damit es auf vielen Distributionen laeuft
# (braucht nur Qt >= 6.4 und glibc >= 2.34 statt der Versionen des eigenen Rechners).
# Voraussetzung: Docker (oder kompatibel) und eine installierte OBS-33-Entwicklungsumgebung auf dem Host,
# aus der die Header und Bibliotheken (libobs, obs-frontend-api) uebernommen werden.
# Ergebnis: dist/camera-fps-meter.so (ohne Debug-Info)
# Nutzung: tools/build-linux-container.sh
# SPDX-License-Identifier: GPL-2.0-or-later
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
work="$(mktemp -d)"; trap 'rm -rf "$work"' EXIT
mkdir -p "$work/obsdev/include" "$work/obsdev/lib/cmake" dist
cp -r /usr/include/obs "$work/obsdev/include/"
cp -a /usr/lib/x86_64-linux-gnu/libobs.so* /usr/lib/x86_64-linux-gnu/libobs-frontend-api.so* "$work/obsdev/lib/"
cp -r /usr/lib/x86_64-linux-gnu/cmake/libobs /usr/lib/x86_64-linux-gnu/cmake/obs-frontend-api "$work/obsdev/lib/cmake/"
cat > "$work/build.sh" <<'IN'
#!/bin/bash
set -e
export DEBIAN_FRONTEND=noninteractive
apt-get update -qq
apt-get install -y -qq build-essential cmake ninja-build pkg-config qt6-base-dev libgl1-mesa-dev libsimde-dev binutils >/dev/null
cp -r /obsdev/include/obs /usr/include/
cp -a /obsdev/lib/libobs* /usr/lib/x86_64-linux-gnu/
cp -r /obsdev/lib/cmake/* /usr/lib/x86_64-linux-gnu/cmake/
cp -r /src /build-src && cd /build-src && rm -rf build_*
cmake --preset ubuntu-x86_64 -B /out/build -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS="-ffile-prefix-map=/build-src=." -DCMAKE_CXX_FLAGS="-ffile-prefix-map=/build-src=." >/dev/null
cmake --build /out/build
/out/build/tests/cfm_tests | tail -2
strip --strip-unneeded -o /out/camera-fps-meter.so /out/build/camera-fps-meter.so
IN
chmod +x "$work/build.sh"
mkdir -p "$work/out"
docker run --rm -v "$root":/src:ro -v "$work/build.sh":/build.sh:ro -v "$work/obsdev":/obsdev:ro -v "$work/out":/out ubuntu:24.04 /build.sh
cp "$work/out/camera-fps-meter.so" dist/camera-fps-meter.so
echo "Fertig: dist/camera-fps-meter.so"
