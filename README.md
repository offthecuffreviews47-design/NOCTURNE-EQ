# NOCTURNE EQ

A native JUCE parametric equalizer for Intel macOS 13+ (x86_64), shipping as AU and VST3 plug-ins.

## Implemented foundation

- 24 independently enabled EQ bands with draggable frequency/gain nodes.
- Bell, low/high cut, low/high shelf, notch, band-pass and all-pass filter shapes.
- Per-band frequency, gain, Q and filter-type controls.
- Mono and stereo processing, host automation and session state.
- 4096-sample FFT analysis with 75% overlap and 2048 published bins.
- Interpolated frequency-bin reads, decibel display mapping and attack/release smoothing.
- Continuously refreshed spectrum view with smoothed curve rendering and a peak trace.
- Live input/output peak meters.
- A/B state snapshots, global bypass and output gain.
- Mix View v1: process-local multi-instance spectrum overlay for up to 16 instances.
- NOCTURNE FX identity using the existing logo and rotary-control image assets.

## Current interface

The editor uses a large interactive frequency graph, a compact header, selected-band controls directly beneath the graph, a bottom utility bar and right-edge input/output meters. It follows the broad workflow arrangement of a modern professional parametric EQ while retaining original NOCTURNE FX graphics, colors and controls.

## Mix View limitations

Mix View currently visualizes the live spectra of other NOCTURNE EQ instances loaded in the same plug-in process. It is not yet a DAW-wide track manager. Instance labels, grouping, masking analysis, linked EQ control and cross-process transport remain planned. Hosts that isolate plug-ins in separate processes will not share this process-local view.

The audio callback uses fixed-size buffers and atomic spectrum publication; no UI calls or dynamic allocation are performed by the analyzer path.

## Roadmap

1. Analyzer options: pre/post spectrum, adjustable speed/averaging/tilt/resolution, freeze and spectrum grab.
2. EQ workflow: EQ Sketch, piano-note frequency scale, multi-band selection, undo/redo and preset management.
3. Dynamic EQ: per-band threshold, range, attack/release and optional sidechain detection.
4. Channel modes: stereo, Mid/Side and independent Left/Right processing.
5. Intelligent Mix Window: named instances, groups, masking/collision estimates and linked edits.
6. Spectral tools: resonance tracking, spectral difference, frequency history and tonal-balance references.
7. Creative tools: EQ Match, morphing, per-band saturation, transient/sustain shaping and selectable oversampling.
8. Validation: DSP response tests, latency measurement, CPU profiling and AU/VST3 host testing.

Features in the roadmap are planned until implemented, built and exercised.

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

## Architecture and release gates

- Minimum-phase EQ is the low-latency default.
- No locks, filesystem access, UI calls or heap allocation in the audio callback.
- Profile CPU at 44.1/48/96 kHz and representative buffer sizes.
- Test frequency response, filter stability, state restore, latency and multi-instance lifecycle.
- Test in at least two AU/VST3 hosts before calling the plugin production-ready.

## Licensing

JUCE is fetched at build time under its upstream licensing terms. Review JUCE's current licensing options before distributing commercial binaries.
