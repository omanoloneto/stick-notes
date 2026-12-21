#!/usr/bin/env bash
# Usage: bash scripts/build-linux.sh [build-directory]
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
build=${1:-"$root/build-linux"}
cmake -S "$root" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build "$build" --parallel "${CMAKE_BUILD_PARALLEL_LEVEL:-2}"
ctest --test-dir "$build" --output-on-failure
desktop-file-validate "$root/desktop/assets/co.akari.StickyNotes.desktop"
(cd "$build" && cpack -G DEB)
