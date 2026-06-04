#!/usr/bin/env sh
set -eu

cc=${CC:-clang}
mkdir -p build/tests
"$cc" -std=c11 -Wall -Wextra -O2 tests/hw_audio_test.c -o build/tests/hw_audio_test -lm
echo "Built build/tests/hw_audio_test"
