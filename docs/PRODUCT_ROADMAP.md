# NOCTURNE EQ — Product and Engineering Specification

This document tracks the complete product vision while distinguishing shipped functionality from planned work.

## Product principles

- Intel x86_64 macOS 13+ first; AU and VST3 only.
- Professional, fast, resizable FabFilter-class interaction with NOCTURNE FX identity.
- Low-latency minimum-phase EQ as the default.
- Optional expensive processing must be opt-in and profiled on the target Intel quad-core i7.
- No audio-thread locks, allocations, filesystem work, UI calls or unbounded operations.
- No feature is marked complete until it is implemented, built and exercised.

## Shipped in this milestone

### Spectrum and interface refresh
- 4096-sample FFT with 75% overlap and 2048 published bins.
- Selectable pre-EQ or post-EQ spectrum analysis; the selected source is a host-automatable, serialized parameter.
- EQ Sketch: draw a response curve on the graph and convert sampled points into editable, host-automatable parametric bands.
- Attack/release smoothing and interpolated bin reads.
- Smooth curve rendering and a separate spectrum fill path.
- 60 Hz editor refresh.
- Large frequency display, compact top header, selected-band strip, bottom utility bar and live input/output meters.
- Existing NOCTURNE logo and knob assets retained.

### Mix View v1
- Process-local registry for up to 16 instances.
- Each instance publishes 2048 fixed-size FFT spectrum bins.
- Lock-free atomic publication and polling.
- Editor overlays spectra from peer instances and reports active instance count.
- No instance audio is routed or summed; this is analysis-only.
- Scope: instances in the same plug-in process. Cross-process and host-wide discovery are not claimed.

## Added in the multichannel workflow milestone

- Per-band channel routing: follow global mode, all channels, left, right, or an individual channel 1–16.
- Selectable 12, 24, 36 and 48 dB/octave Butterworth low-cut/high-cut cascades, with matching response-curve calculation.
- The processor accepts mono, stereo, and 16-channel discrete input/output layouts when exposed by the host.
- Per-band routing is stored as host-automatable parameters and included in normal plug-in state/preset serialization.
- Existing global Stereo, Mid, Side, Left and Right processing remains available.
- This is a multichannel processing foundation, not a Dolby Atmos renderer or certified immersive-audio implementation.

## Planned features (not yet implemented)

- Dynamic EQ and spectral dynamics, with threshold/range/attack/release and external sidechain detection.
- Linear Phase and Natural Phase processing.
- External analyzer/sidechain source selection, EQ Match and Spectrum Grab.
- MIDI learn, full instance list and cross-process workflow, undo/redo.
- Dolby Atmos speaker mapping, channel labels, object metadata and renderer integration.

## Planned features

### Intelligent Mix Window
- Stable user-facing instance names and track groups.
- Per-track spectrum overlays and selection.
- Masking/collision estimates with frequency/time context.
- Suggestions identify which source could yield space; never apply destructive changes without approval.
- Optional linked band edits, copy/paste and group bypass.
- Cross-process transport only after host compatibility, security and lifecycle behavior are validated.

### EQ and dynamics
- Dynamic EQ per band with threshold, range, attack, release and sidechain detector.
- Spectral dynamics and adaptive resonance suppression.
- Spectrum Grab, piano frequency scale, MIDI learn and undo/redo.
- Stereo, Mid/Side and independent Left/Right operation.
- EQ Match, transient/sustain shaping, per-band saturation and 2x–16x oversampling.
- Pitch-following/harmonic EQ, harmonic visualizer, phase map, tonal balance and reference library.
- Intelligent Mix Window with named instances, groups, masking/collision detection, linked/copy EQ, solo/mute/bypass/compare and masking suggestions.
- Mid/Side and independent Left/Right operation.
- Additional filter slopes and topology tests.
- Spectral dynamics and resonance tracking.

### Time and pitch domains
- Transient/sustain decomposition with documented latency and artifact tests.
- MIDI note and audio pitch tracking with smoothing and confidence gating.
- Musical note and harmonic-aware frequency controls.

### Analysis and creative tools
- Phase and stereo correlation visualization.
- Frequency history, spectral difference and tonal balance references.
- Reference capture and EQ matching.
- EQ morphing and preset management.
- Per-band saturation and selectable oversampling.

## Release gates

- AU and VST3 builds pass on the Intel macOS runner.
- DSP unit tests cover frequency response, stability, denormal behavior and state restore.
- Report measured latency at each processing mode and sample rate.
- Profile CPU at 44.1/48/96 kHz and representative buffer sizes.
- Verify multi-instance registration/unregistration and host lifecycle behavior.
- Test in at least two AU/VST3 hosts before calling a feature production-ready.
