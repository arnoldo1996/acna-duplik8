#!/usr/bin/env bash
set -euo pipefail

# ACNA DUPLIK8 - macOS build helper.
# Requires Xcode command line tools and CMake 3.22+.
# The vendored JUCE checkout is used automatically.

ROOT="$(cd "$(dirname "$0")" && pwd)"
BUILD="$ROOT/build-macos"

cmake -S "$ROOT" -B "$BUILD" \
      -G Xcode \
      -DDUPLIK8_BUILD_TESTS=ON \
      -DCMAKE_OSX_DEPLOYMENT_TARGET=10.13 \
      -DCMAKE_BUILD_TYPE=Release

cmake --build "$BUILD" --config Release --target DUPLIK8_VST3 DUPLIK8_AU DUPLIK8_Standalone --parallel

echo ""
echo "Build complete."
echo "  VST3:       $BUILD/DUPLIK8_artefacts/Release/VST3/ACNA DUPLIK8.vst3"
echo "  AU:         $BUILD/DUPLIK8_artefacts/Release/AU/ACNA DUPLIK8.component"
echo "  Standalone: $BUILD/DUPLIK8_artefacts/Release/Standalone/ACNA DUPLIK8.app"
