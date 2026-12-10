# NOCTURNE EQ

A native JUCE-based parametric equalizer for Intel macOS 13+ (x86_64), shipping as AU and VST3 plug-ins.

## Implemented foundation

- 24 independently enabled EQ bands with draggable frequency/gain nodes.
- Bell, low/high cut, low/high shelf, notch, band-pass and all-pass filter shapes.
- Per-band frequency, gain, Q and filter-type controls.
- Mono and stereo processing, host automation and session state.
- Live FFT spectrum display and combined EQ response curve.
- A/B state snapshots, global bypass and output gain.
- **Mix View v1:** process-local multi-instance spectrum overlay. Up to 16 Nocturne instances publish fixed-size spectrum snapshots through atomic slots; the editor reads and overlays other instances without locks or heap allocation in the audio callback.
- NOCTURNE FX branding via `Assets/logo2.png`.

## Mix View v1 scope and limitations

Mix View currently visualizes the live spectra of other Nocturne EQ instances loaded in the same plug-in process. It is a foundation for the planned Intelligent Mix Window, not yet a cross-process or DAW-wide track manager. Instance labels, user naming, track grouping, masking analysis, linked EQ control and cross-process transport remain future work. Hosts that isolate plug-ins in separate processes will not share this process-local view.

The analyser uses a fixed 2048-sample FFT and atomically publishes 1024 bins per instance. The audio thread performs no registry locking, dynamic allocation or UI calls.

## Planned roadmap

1. **Intelligent Mix Window:** named tracks, groups, masking/collision detection, track selection and linked controls.
2. **Advanced EQ:** dynamic bands with threshold/attack/release, Mid/Side and independent L/R processing.
3. **Transient / sustain EQ:** independently shape attack and sustain components.
4. **Pitch and harmonic tools:** MIDI/audio pitch tracking, note-aware EQ and harmonic visualizer.
5. **Spectral tools:** resonance tracking, spectral difference, frequency history and tonal-balance references.
6. **Creative workflow:** EQ Match improvements, morphing, reference library, per-band saturation and configurable oversampling.
7. **Validation:** automated DSP response tests, latency measurement, CPU profiling and DAW-host compatibility checks.

Features in the roadmap are explicitly planned and are not represented as implemented.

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

The audio callback uses pre-cached parameter atomics, fixed-size band/state arrays, and no per-block heap allocation or mutex acquisition. Cross-instance spectrum publication is fixed-capacity and atomic. JUCE parameter state snapshots are used only outside the audio callback. Minimum-phase EQ is the low-latency default; phase-heavy and lookahead processing will be separately measured before being enabled.

## Licensing

JUCE is fetched at build time under its upstream licensing terms. Review JUCE's current licensing options before distributing commercial binaries.
