#!/usr/bin/env bash
# Build Petal Sketch (VST3 + Standalone) on Linux.
set -euo pipefail
cd "$(dirname "$0")"

cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"

echo
echo "Build finished:"
echo "  build/PetalSketch_artefacts/Release/VST3/Petal Sketch.vst3"
echo "  build/PetalSketch_artefacts/Release/Standalone/Petal Sketch"
