#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
LOADER_DIR="$ROOT_DIR/external/nam-pedal/nam-binary-loader"
CORE_DIR="$ROOT_DIR/external/nam-pedal/NeuralAmpModelerCore"

cmake -S "$LOADER_DIR" -B "$LOADER_DIR/build" -DNAM_CORE_PATH="$CORE_DIR"
cmake --build "$LOADER_DIR/build" --target nam2namb
