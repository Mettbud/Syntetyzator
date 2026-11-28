#!/usr/bin/env bash
# Kompiluje silnik + UI na komputerze, uruchamia testy, renderuje demo.wav i zrzuty ekranu.
set -euo pipefail
cd "$(dirname "$0")/.."
OUT=${1:-build-host}
mkdir -p "$OUT"
g++ -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter -ffast-math \
    -Isrc -Isrc/core \
    src/core/synth.cpp src/core/params.cpp src/core/presets.cpp src/core/chords.cpp \
    src/core/ui.cpp src/core/canvas.cpp tests/host_test.cpp \
    -o "$OUT/host_test"
"$OUT/host_test" "$OUT"
