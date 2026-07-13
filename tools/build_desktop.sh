#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cmake -S "$ROOT_DIR/desktop" -B "$ROOT_DIR/desktop/build" -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build "$ROOT_DIR/desktop/build"
ctest --test-dir "$ROOT_DIR/desktop/build" --output-on-failure
