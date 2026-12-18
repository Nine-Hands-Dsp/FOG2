#!/bin/bash
# Fog Z (NINE HANDS | DSP) : compilation locale macOS (Xcode + CMake 3.22+ + Git)
cd "$(dirname "$0")"
if [ -n "$JUCE_DIR" ]; then cmake -B build -G Xcode -DJUCE_DIR="$JUCE_DIR" || exit 1
else cmake -B build -G Xcode || exit 1; fi
cmake --build build --config Release --parallel -- -quiet || exit 1
mkdir -p ~/Library/Audio/Plug-Ins/VST3
cp -R "build/FogZ_artefacts/Release/VST3/Fog Z.vst3" ~/Library/Audio/Plug-Ins/VST3/
xattr -cr ~/Library/Audio/Plug-Ins/VST3/"Fog Z.vst3"
echo "Done : Fog Z.vst3 installé dans ~/Library/Audio/Plug-Ins/VST3"
