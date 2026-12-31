# Changelog

All notable changes to ZYGOTE STEREO. Versions follow [Semantic Versioning](https://semver.org/).

## [0.4.0] - 2026-12-31

An assistant that tries before it proposes. The sound engine is that of 0.3.0, sample for sample: sessions and presets of every earlier
version render as before. No new host parameters.

### Added
- **ASSISTANT page.** It listens to 10 to 30 seconds of what comes in (pauses are left out), searches with the **real engine** on that
  recording, and proposes **two settings at the same loudness** as what was there before. Click *Before*, *1* and *2* to compare them while
  the song plays; *Keep* one, or answer *Better: next* and get a new challenger, up to ten rounds.
  - Each card shows what was **measured**, not predicted: width before and after, for every band; what the mono fold-down loses in its worst
    three seconds, next to the limit; colour of the channels and of the fold-down; side in the attacks; true peak; and which controls were turned.
  - Four goals: *Wider* (up to the limits: fold-down, side, correlation per band, attacks, colour, bass), *More solid*, *Only what is wrong*
    (channel upside down, delay or phase between the channels, centre of the image, side in the bass, unstable bands: a correction is
    proposed only if the engine shows that it helps), and *Like another track* (the width of a WAV, AIFF, FLAC, Ogg, MP3 or WMA file, band by
    band; you can drop it on the page).
  - A **map** with both proposals: from *as it was* to *the limits*, and from one character to the other (*clean* or *doubled*, *even* or *airy*,
    *tight* or *roomy*...). Drag a proposal anywhere: every place on the map keeps the limits and the loudness.
  - It **learns your taste** from the pairs you have really listened to: a few numbers in a small file in Documents, that never leaves the
    computer and that a button erases.
  - **Watch**: after *Keep* it goes on comparing the mono fold-down with what was promised while the song plays, also with the window closed,
    and names the point of the song where a part loses more, or is much wider than what it had heard. *Hear this too* adds that part to
    the recording and searches again on both (the recording lasts as long as the plug-in is open: it is not saved with the session). It warns, it does not correct.
  - It turns the plug-in's own controls and nothing else, only when you ask to hear something, and the whole comparison is one step of undo. It
    adds no latency (with *Linear Phase* on, the crossovers it may use are linear-phase ones, as everywhere else). While it listens, searches or watches the sound is bit-identical, and the search uses the cores that are idle, or one thread if none is.
  - No neural network and no training: a search under limits, made short by algebra, and a model of taste with five numbers
    (`docs/dsp/assistant.md`).
- `zystereo_assist`: the same on a file, from the command line.

### Fixed
- The preset name in the header, and the asterisk that marks it as modified, did not follow undo, redo, A/B and changes made by the host.

### Measured
On 138 recordings never used for the design (`docs/validation/ASSISTANT.md`):
- every one of 440 proposals within its limits on the part that was heard; measured again on the audio by an independent script, the loss in
  mono is never more than 0.1 dB over the limit. On parts that were not heard (52 recordings) it is over it in 4 settings of 208, by 0.24 dB at most;
- at least as wide as the widest factory preset that keeps the same limits on 79 recordings of 82 (mixes, voices, guitars, drums), 3 to 5 degrees
  wider on average;
- faults put in on purpose: 17 of 18 upside-down channels, 14 of 14 delays, 6 of 6 off-centre images, 14 of 14 basses out of phase, all corrected;
- what is playing is recognised in 106 of 138; the page says what it took it for, and you can correct it.

657 sessions saved by the released plug-ins (213 of 0.1.0, 215 of 0.2.0, 229 of 0.3.0) open in 0.4.0 and render the same audio, sample for sample.

### Known limitations
- The assistant vouches for what it has heard, not for the rest of the song: that is what *Watch* is for. Let it hear the chorus.
- It judges by measurements. Whether a proposal sounds good is for you to say; no blind listening test has been run yet.
- Not tried in a DAW or with a VST3 validator for this release: the checks run in the project's own offline host. CPU was not measured again
  (the engine has not changed).

## [0.3.0] - 2026-12-23

A second engine beside the first. What changes the sound of an existing control belongs to *Engine 0.3*; sessions and presets
saved by 0.1.0 and 0.2.0 open with the engine they were made with and render identically, sample for sample. Everything new is off
or neutral until you use it. Latency is still zero, unless one of three look-ahead stages is switched on.

### Added
- **LOOKAHEAD page**, with the latency of what is on. The host is told, and the dry signal, the bypassed signal and parallel doubles
  stay aligned.
  - **Linear Phase** crossovers for the bands and for the bass mono: the same bands without any phase rotation (48 ms each).
  - **Center Extract**: what both channels have in common, against everything else, each with its own level (21 ms; 11 ms in Eco and
    Low Latency). Signal to error 6.6 dB on test mixes, against 1.7 dB for the plain mid. With equal levels the output is the input.
  - **Limiter**: true peak held under the ceiling, one gain for both channels (2 ms). Bit-transparent below the ceiling.
- **Vanish**, on both doublers: at 100 % the doubles leave the mono fold-down entirely. In mono only the lead is left, with no comb
  filtering.
- **Phase Align** (REPAIR): the delay, the polarity and up to four all-pass rotations between two microphones, or a DI and its
  amplifier, found by matching pursuit and undone. The spectrum of each channel does not change; unrelated channels are left alone.
- **Guard per Band**: the integrity guard in six bands. A loss of mono in one range narrows that range and nothing else.
- **Bass Mono Slope**: 12, 24 or 48 dB per octave.
- **Phone** and **Club** in the MONITOR list: a small mono loudspeaker without bass, and a system with one subwoofer signal.
- **Matched Bypass**: the bypassed signal plays as loud as the processed one.
- 14 factory presets (229 in all): vanishing doubles, *Lead Lift*, *Lead Tuck*, *Center Removed*, *Two Microphones Aligned*, *Club Low
  End* and others.

### Changed (Engine 0.3)
- **Decorrelate and Spectral** use a new decorrelator, found by numerical search. Its own delay is look-ahead for a gate that shuts
  before an attack gets in: the attack is not smeared at all. Less colour, same width, exact mono fold-down as before.
- **Crossovers slide into place** instead of being crossfaded: switching the multiband on, or moving a crossover, no longer leaves a
  notch. Eight bands cost a fifth of the CPU.
- **Voice Doubler**: each double leaves the lead's own movement (vibrato, jitter, small slides) behind and moves by itself, and it no
  longer drops back on low notes, where its high-pass removes the fundamental.
- **Doubler**: the modulation reaches its depth at any rate (30 cents at 0.01 Hz used to be cut).
- **Shaper**: focus and tilt draw the same curves with no phase shift between mid and side (up to 39 degrees before).
- **Mix**: the dry signal gets the phase of the crossovers in the path. At 50 % the sum had notches of up to 22 dB; now it is flat
  within 0.1 dB.
- **Auto Gain** matches loudness (BS.1770 weighting, both channels) instead of the power of the mono fold-down.
- **Motion**: random shapes with a phase offset, loops and jumps of the song position move the gain without steps; a passage always
  moves the same way.
- **ASCE** and the detections work at fixed times: their result no longer depends on the host's buffer size.

### Fixed (every engine)
- **The audio thread could stop for ever** when the input grew without end, as in a runaway feedback loop (0.2.0).
- Changing Routing, Quality or the engine while audio plays let a step into the delay lines, heard 2 to 90 ms later.
- The label of the selected page was hard to read.

### Performance
- The engine at rest costs a quarter of what it did, with the same samples; eight bands a fifth (Engine 0.3).

### Measured
- 428 sessions saved by the released plug-ins (213 of 0.1.0, 215 of 0.2.0) open in 0.3.0 and render the same audio, sample for sample.
- Against the installed imagers (`docs/benchmarks/COMPETITIVE.md`, names kept private), a mono source widened to the same width:
  the side is out of the way of an attack at once (7 ms for the only other product that can do it; 5 ms in 0.2.0), each channel is
  coloured less (3.5 dB at most, against 6.6; 5.0 in 0.2.0), and it takes less CPU (3.9 ms per second of audio, against 5.6; 6.9 with
  Engine 0.2).
- Against four installed vocal doublers, on 16 singers never used before (`docs/benchmarks/DOUBLERS.md`): the double's vibrato follows
  the lead's less (correlation 0.87 before, 0.70 now; 0.66 to 0.89 for the others with their variation on), with half the level dips
  of 0.2.0 and the steadiest level among the doubles that vary; zero latency and the lowest CPU, as before.

### Known limitations
- No blind listening tests yet. Not tried in a DAW or with a VST3 validator for this release: the checks run in the project's own
  offline host.
- Centre extraction is a partial separation, not a stem separator.
- The look-ahead stages work in bursts. With everything on at 192 kHz use a buffer of 1024 samples or more; up to 96 kHz, 256 is
  enough (`docs/benchmarks/CPU.md`).
- Rough frames of a natural voice double: 0.35 % (0.20 % in 0.2.0), still fewer than the other products with their variation on.
- A preset saved by 0.3.0 is refused by earlier versions.

## [0.2.0] - 2026-12-22

The doublers, compared with the vocal doublers installed on the development machine and with real second takes, and
rebuilt where the comparison showed a weakness. Still zero latency. Sessions and presets saved by 0.1.0 sound exactly
as they did.

### Added
- **Voice Doubler, engine 0.2.** Doubles that perform instead of repeating. A causal pitch tracker follows the voice, and
  each double draws, for every sung note, its own held pitch (limited so that it beats at most a few times a second
  against the lead), an attack that settles in about 100 ms, the time of its next onset and a small level offset; per
  phrase, a timbre and a timing offset. Pairs of voices are drawn against each other, so the tonal centre stays put.
- **Vibrato** control: the lead's vibrato is measured, and each double plays its own depth, phase and rate on top of it.
  0 % copies the lead's vibrato, 50 % is the style's amount.
- **Splices in phase** in both doublers: when a detuned voice has to move back in time it lands where the waveform
  continues (correlation search to the sample, chords included), with a crossfade of constant power for the measured
  correlation. Version 0.1 jumped blind and could leave a dip or a rough spot.
- Consonants are lowered *before* the double reaches them (the double's own delay is the look-ahead), and unvoiced sound
  gets no pitch movement at all.
- **Doubling** choice (GLOBAL page): Engine 0.2 or Engine 0.1. Sessions, presets and bundles made with 0.1.0 open with
  Engine 0.1.
- Two factory presets (215 in all): *Two Singers* and *Same Vibrato Double*. *Phrase-Locked Double* now locks the notes too.

### Changed
- Bass Mono *Cut* and *Fold* crossfade through the dry signal when switched while audio plays, like Routing, Quality and
  Motion mode.

### Fixed
- Clicks while audio plays, all present in 0.1.0: switching a doubler on, moving its Tone or HPF; switching Repair or
  Integrity off; moving Mono Amount; changing Motion mode, Routing or Quality. With Engine 0.2 also moving Delay, Drift,
  Mod Depth, Spread or Seed and changing the number of voices (Engine 0.1 is kept as it was there).
- The style name and *PHRASE AWARE* were cut off on the VOICE DOUBLER page.

### Measured
- 213 sessions saved by the released 0.1.0 plug-in, one per factory preset, open in 0.2.0 and render the same audio, sample
  for sample.
- Against four installed vocal doublers, on singers never used while developing (`docs/benchmarks/DOUBLERS.md`, names kept
  private): zero latency, the lowest CPU, the fewest rough frames with variation on, and the only one that lowers doubled
  consonants. Against 0.1.0: rough frames from 0.60 to 0.01 %, note-to-note pitch variation from 2 to 10 cents.
- Real second takes, for reference: 54 pairs, 1256 notes (`benchmarks/real_doubles.py`).

### Known limitations
- No blind listening tests yet. The doubles are simulated variation, not a second take.
- The voice engine follows one voice at a time, from 65 Hz to 1 kHz; for chords and choirs use the Doubler.
- A preset saved by 0.2.0 is refused by 0.1.0 (it was written by a newer version).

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
