# NOCTURNE EQ

A native JUCE parametric equalizer for Intel macOS 13+ (x86_64), shipping as AU and VST3 plug-ins.

## Implemented foundation

- 48 independently enabled EQ bands with draggable frequency/gain nodes.
- Bell, low/high cut, low/high shelf, notch, band-pass and all-pass filter shapes.
- Per-band frequency, gain, Q and filter-type controls.
- Mono/stereo processing plus Stereo, Mid, Side, Left and Right channel modes.
- Host automation and session state.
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

1. Analyzer options: pre/post spectrum, external spectrum, adjustable speed/averaging/tilt/resolution, freeze, spectrum grab, collision detection and frequency history.
2. EQ workflow: EQ Sketch, piano-note frequency scale, multi-band selection, undo/redo, MIDI learn and preset management.
3. Dynamic and spectral EQ: per-band threshold, range, attack/release, sidechain detection and adaptive resonance suppression.
4. Channel and phase modes: Stereo, Mid/Side, Left/Right, phase analysis, zero-latency, Natural Phase and linear-phase modes.
5. Intelligent Mix Window: named instances, track groups, masking/collision detection, linked and copied EQ, solo/mute/bypass/compare, and actionable masking suggestions.
6. Creative tools: EQ Match, morphing, transient/sustain shaping, per-band saturation, 2x–16x oversampling, pitch-following and harmonic EQ.
7. Analysis tools: harmonic visualizer, phase map, tonal balance, spectral difference, reference library and adaptive masking.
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
