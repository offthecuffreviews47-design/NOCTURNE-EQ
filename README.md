# NOCTURNE EQ

A native JUCE-based parametric equalizer project, initially targeting Intel macOS.

## Current foundation

- 24 independently enabled parametric bell bands.
- Per-band frequency (20 Hz–20 kHz), gain (±24 dB), and Q controls.
- Mono and stereo processing.
- AU, VST3, and standalone targets.
- Parameter state serialization for host sessions and presets.
- GitHub Actions Intel macOS build pipeline.

The current editor is JUCE's generic parameter editor. The custom NOCTURNE interface, interactive frequency graph, additional filter shapes, dynamic EQ, analyzer, phase modes, Mid/Side, and advanced workflow features are planned milestones—not yet implemented.

## Build requirements

- CMake 3.22+
- Xcode command-line tools
- macOS 13.0 deployment target
- JUCE 8.0.4 (fetched by CMake)

## Local build

```sh
cmake -S . -B build -G Xcode -DCMAKE_OSX_ARCHITECTURES=x86_64 -DCMAKE_OSX_DEPLOYMENT_TARGET=13.0
cmake --build build --config Release --parallel 3
```

## Architecture notes

The audio callback uses pre-cached parameter atomics, fixed-size band/state arrays, and no per-block heap allocation or mutex acquisition. Coefficients are refreshed only when a band's controls change. This is an initial functional DSP baseline; parameter smoothing, advanced filter topologies, automated response tests, and CPU profiling remain required before production use.

## Licensing

JUCE is fetched at build time under its upstream licensing terms. Review JUCE's current licensing options before distributing commercial binaries.
