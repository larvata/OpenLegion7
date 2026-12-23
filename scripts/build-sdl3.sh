#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
cmake -S . -B build -DLEGION_SDL3=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
