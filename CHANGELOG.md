# Changelog

All notable changes to ZYGOTE STEREO. Versions follow [Semantic Versioning](https://semver.org/).

## [0.1.0] - 2026-12-22

First release. VST3 only (Windows x64), zero latency in every mode, exact identity at rest.

### ZSIA - ZYGOTE Spatial Intelligence Architecture
- **SPAE** analysis of the input and of the output: 6-band filterbank, per-band second-order statistics on 0.3 s and
  3 s windows (correlation, balance, side-to-mid width, mono ratio), covariance eigen-structure (principal axis,
  spread), mid transient detector; BS.1770-4 loudness (momentary, short-term, gated integrated) of the stereo signal
  **and of its mono fold-down**, with the mono gap between them; 4x true peak.
- **SDDE** detections with confidence and hysteresis: off-centre image, side energy in the bass, negative
  correlation, inverted polarity, side louder than mid, mono fold-down loss caused by the processing (per band),
  moving image, artificial width. Phase and polarity must be confirmed above 150 Hz, so an out-of-phase bass is
  diagnosed as side energy in the bass.
- **ASCE**: *Assist* proposes corrections that name the measurement behind them (one-click, one undo step); *Auto*
  applies them while the defect lasts (bass fold, integrity guard, polarity, re-centring, side ceiling), never
  weakening the user's own settings; a moving image is never corrected.
- **SIE / MIG** Mono Integrity Guardian: bass mono *Cut* (mono fold-down unchanged) or *Fold* (the low band folded
  into the centre keeping its energy; an out-of-phase bass comes back in mono instead of being deleted), and a
  correlation floor that limits only the side.
- **SIR** Spatial Integrity Report: input against output for every measure, loudness, mono gap, true peak, and what
  every correcting stage is doing. No synthetic quality score.

### Modules
- **Imager**: Classic, Decorrelate, Spectral and Haas width; Decorrelate and Spectral widen a mono source with an
  exact mono fold-down. Hybrid all-pass decorrelators (sparse below 1 kHz, dense above): half the per-channel
  colouration of a log-spaced design at the same smearing. Transient Guard (decorrelated copy kept off the attacks).
  Mid/side gains, balance, rotation, attack-centred and tail-widened side, 1-8 band M/S imaging with
  phase-compensated Linkwitz-Riley crossovers, per-band width, mid, side, constant-power pan, solo and mute.
- **Repair**: per-band re-centring weighted by the band's coherence, centre recovery, side ceiling, manual or
  automatic polarity (confirmed above 250 Hz), interchannel delay alignment up to 5 ms (GCC-PHAT).
- **Shaper**: centre focus, side tilt, depth, position.
- **Doubler (ZVDA)**: 1-8 voices, seeded random drift of timing, micro-pitch and level, splicing micro-pitch with
  splices in pauses, transient preservation, delays from 10 ms by default.
- **Voice Doubler (ZVPI)**: 15 style profiles; vocal analysis (voiced, consonant, breath, pause, phrase, syllable);
  variation per phrase changed in the pauses, a new pitch offset per sung note, consonants tamed and breaths kept out
  of the doubles; pitch within +-50 cents, delays from 10 ms, the style's own stereo width.
- **Motion**: auto-pan, width LFO, rotation, stereo tremolo, free or tempo-synced.
- **Global**: M/S input decode, M/S output encode, L/R swap, zero-latency safety soft clip, all crossfaded.
- **Monitoring**: stereo, mono, mid, side, left, right, delta, mono delta.

### Interface
- Same visual identity as ZYGOTE COMP: vectorscope with input ghost and freeze, correlation and balance, L/R/M/S
  levels, width by frequency, mid/side and left/right spectra, pan map with mono-risk colouring, history, integrity
  report, assisted or automatic corrections, ten module pages, undo/redo, A/B with copy, presets, resizable window.
- 213 factory presets in 10 categories, each with its intended source, goal, intensity, limits and gain-matching
  notes, all checked by `validation/validate_presets.py` (213/213 conform; the 28 repair presets also checked on the
  defect they correct).

### Performance
- About 0 % CPU at rest with the editor closed (the analysis runs while the editor is open or ASCE is in Auto),
  about 1 % with the analysis running, about 2 % for typical widening at 48 kHz (`docs/benchmarks/CPU.md`).

### Measured against other products
- Against the stereo imagers installed on the development machine, at equal work through the same offline VST3 host
  (`docs/benchmarks/COMPETITIVE.md`, names kept private): bit-transparent at rest, the lowest CPU at rest, less
  per-channel colouration and less decorrelated energy after attacks than the only other product that widens a mono
  source (with an exact mono fold-down for both), and the only one that brings an out-of-phase bass back into mono.

### Known limitations
- No blind listening tests yet; the vocal doublers installed on the development machine have not been compared.
- No lookahead and no linear-phase crossovers (the price of zero latency); four fixed routing topologies, no free
  routing graph; one broadband delay estimate (no per-band delay or phase estimation); no machine learning.
- The meters measure while the editor is open (or ASCE is in Auto).
