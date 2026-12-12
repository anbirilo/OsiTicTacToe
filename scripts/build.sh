#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${BUILD_DIR:-$ROOT/build}"
BUILD_TYPE="${CMAKE_BUILD_TYPE:-Release}"

if command -v qt-cmake >/dev/null 2>&1; then
    CMAKE_CMD=(qt-cmake)
else
    CMAKE_CMD=(cmake)
fi

"${CMAKE_CMD[@]}" -S "$ROOT" -B "$BUILD_DIR" -G Ninja \
    -DCMAKE_BUILD_TYPE="$BUILD_TYPE"

cmake --build "$BUILD_DIR"
ctest --test-dir "$BUILD_DIR" --output-on-failure

echo "Done. Executables: $BUILD_DIR/bin"
