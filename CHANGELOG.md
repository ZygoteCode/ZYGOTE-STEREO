# Changelog

All notable changes to ZYGOTE STEREO. Versions follow [Semantic Versioning](https://semver.org/).

## [0.1.0] - unreleased

First release. VST3 only (Windows x64), zero latency in every mode.

### ZSIA - ZYGOTE Spatial Intelligence Architecture
- **SPAE** analysis: 6-band Linkwitz-Riley filterbank, per-band second-order statistics on 0.3 s and 3 s windows
  (correlation, balance, side-to-mid width, mono ratio), covariance eigen-structure (principal axis, spread) and a
  mid transient detector, for the input and for the output.
- **SDDE** detections with confidence and hysteresis: off-centre image, side energy in the bass, negative correlation,
  inverted polarity, side louder than mid, mono fold-down loss caused by the processing (per band), moving image,
  artificial width. Detections are reported, never corrected automatically.
- **SIE / MIG** Mono Integrity Guardian: phase-coherent bass mono and a correlation floor that limits only the side
  (the mono fold-down is never changed by the guard).
- **ASCE (assisted)**: suggestions that name the measurement behind them, applied only with APPLY (one undo step).
- **SIR** Spatial Integrity Report: width, correlation, mono ratio, balance and level, input against output, plus what
  the guard and the repair stages are doing. No synthetic quality score.

### Modules
- **Imager**: width with four strategies (Classic side gain; Decorrelate and Spectral, which widen mono sources while
  keeping the mono fold-down identical to the input; Haas), mid and side gains, balance, rotation, 1-8 band M/S
  imaging with phase-compensated Linkwitz-Riley crossovers (bands sum flat within 0.02 dB), attack-centred and
  tail-widened dynamic width.
- **Repair**: per-band re-centring of the coherent image, centre recovery (side content coherent with the mid moved
  back to the centre, ambience kept), side ceiling, manual or automatic polarity, interchannel delay alignment up to
  5 ms (GCC-PHAT).
- **Shaper**: centre focus, side tilt, depth (an early decorrelated pattern in the side only) and position.
- **Doubler (ZVDA)**: 1-8 voices with their own delay, pan, level and static detune; seeded random drift of timing,
  micro-pitch and level; splicing delay-line micro-pitch that prefers pauses for its splices; transient preservation
  (the original leads every attack); deterministic per seed.
- **Voice Doubler (ZVPI)**: 15 style profiles; causal vocal analysis (voiced, consonant, breath, pause, phrase);
  new timing, pitch, level and timbre variation per phrase, changed during the pauses; pitch movement only on voiced
  sound; doubled consonants tamed and breaths kept out of the doubles.
- **Motion**: auto-pan, width LFO, rotation and stereo tremolo, free-running or synced to the host tempo and position.
- **Monitoring**: stereo, mono, mid, side, left, right, delta and mono delta, with 20 ms crossfades.
- **Routing**: four topologies (doubles after the imaging, before it, first, or in parallel from the dry input).

### Interface
- Same visual identity as ZYGOTE COMP: vectorscope with input ghost and freeze, correlation and balance meters,
  L/R/M/S levels, width and correlation by frequency with the mono fold-down change, correlation and width
  history, integrity report and assisted suggestions, module pages, undo/redo, A/B compare with copy, presets.
- 204 factory presets in 10 categories, each with its intended source, goal, intensity, limits and gain-matching
  notes, to be checked by `validation/validate_presets.py` before the release.

### Known limitations
- No listening tests and no measured comparison with other products yet.
- No lookahead, no linear-phase crossovers, no free routing graph, no automatic (adaptive) ASCE modes, no L/R and
  M/S spectrum views, no machine learning.
