#!/usr/bin/env bash
# Build Petal Grains (VST3 + Standalone) on Linux.
set -euo pipefail
cd "$(dirname "$0")"

cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"

echo
echo "Build finished:"
echo "  build/PetalGrains_artefacts/Release/VST3/Petal Grains.vst3"
echo "  build/PetalGrains_artefacts/Release/Standalone/Petal Grains"
