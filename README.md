# ZYGOTE STEREO

**Spatial Intelligence. Beyond Width.** A VST3 plug-in for stereo imaging, stereo repair, stereo-field shaping,
multi-voice doubling and vocal doubling, built around one architecture that measures the stereo field before and
after every change: **ZSIA**, the ZYGOTE Spatial Intelligence Architecture.

> *Do not make audio wider just to make it wider. Understand its spatial structure, preserve what matters,
> reconstruct what can be improved, and generate what the original performance could not provide.*

![ZYGOTE STEREO](docs/images/zygote-stereo.png)

- **Format:** VST3 only (Windows x64). No AU, AAX, LV2 or standalone.
- **Latency:** zero, unless you switch on one of three look-ahead stages (linear-phase crossovers 48 ms, centre
  extraction 21 ms, true-peak limiter 2 ms); the host is told, and dry, bypassed and parallel signals stay aligned.
- **Neutral is neutral:** with the controls at rest the output is the input, bit for bit.
- **Licence:** GNU AGPL v3.0. Free and open source.
- **Status:** v0.4.0. Every feature below processes audio and is covered by automated tests; comparisons with other
  products are objective measurements, and no blind listening test has been run yet.

## What it does

| Module | What it does |
|---|---|
| **Assistant** | Listens to 10 to 30 seconds of your sound, tries settings on it **with the real engine**, and proposes **two at the same loudness**, each with what was measured: width per band, what the mono fold-down loses in its worst three seconds, colour, side in the attacks, peaks. Nothing it proposes goes past its limits on what it heard. Four goals: *Wider*, *More solid*, *Only what is wrong* (upside-down channel, phase, off-centre image, wide bass, unstable bands), *Like another track* (the width of a file of yours, band by band). It learns which of the two you prefer, and after KEEP it goes on checking the mono fold-down while the song plays, also with the window closed: *"At 1:12 a part loses 2.4 dB in mono"*. It turns the plug-in's own controls, in one undo step, and only when you ask to hear something. No neural network, no training, nothing leaves the computer. |
| **Imager** | Width with four strategies: *Classic* (side gain), *Decorrelate* and *Spectral* (a decorrelated copy of the mid added to the side: they widen even a mono source and keep its mono fold-down identical to the input, and the copy shuts just before every attack), *Haas* (the widest, the only one that changes the mono fold-down). Mid and side gains, balance, rotation. 1-8 band M/S imaging with phase-compensated Linkwitz-Riley crossovers, or **linear-phase** ones, per-band width, mid, side, **constant-power pan** (frequency-dependent placement), solo and mute. Dynamic width: attacks centred, tails widened. |
| **Repair** | Per-band re-centring of the coherent image (off where a band is not coherent), centre recovery, side ceiling, manual or automatic polarity (an out-of-phase bass alone never flips the channel), interchannel delay alignment up to 5 ms (GCC-PHAT), and **phase alignment**: the delay, the polarity and up to four all-pass rotations between two microphones, or a DI and its amplifier, found and undone without touching either spectrum. |
| **Integrity (MIG)** | Bass mono, **Cut** (mono fold-down unchanged) or **Fold** (the low band folded into the centre with its energy: an out-of-phase bass, which a cut deletes, comes back in mono), with 12, 24 or 48 dB per octave, and a correlation floor that limits only the side, over the whole band or **in each of six bands**. |
| **Shaper** | Centre focus and side tilt with no phase shift between mid and side, depth impression, position. Conventional stereo-field shaping: no 3D scene is claimed. |
| **Doubler (ZVDA)** | 1-8 voices with their own delay, pan, level and detune; seeded random drift of timing, micro-pitch and level (no periodic LFO by default: it reads as chorus); a micro-pitch whose splices land where the waveform continues, chords included; transient preservation. Delays of 10 ms and more by default. **Vanish**: the doubles leave the mono fold-down, with no comb filtering. |
| **Voice Doubler (ZVPI)** | Secondary vocal *performances*, not delayed copies. The plug-in tracks the pitch of the voice, and each double misses every sung note in its own way: held pitch, attack, timing, level, and a movement of its own (vibrato depth, phase and rate, jitter). 15 style profiles. **Vanish** as above. Doubled consonants are lowered before the double reaches them, breaths are kept out, unvoiced sound is never detuned. Zero latency: a double is late by nature, and that delay is the look-ahead. |
| **Motion** | Auto-pan, width LFO, rotation, stereo tremolo; free-running or synced to the host. |
| **Look-ahead** | **Centre extraction** (what both channels share, against everything else, each with its own level: lift, tuck or remove the lead of a finished mix), linear-phase crossovers, **true-peak limiter**. The only stages with latency, and only while they are on. |
| **Global** | M/S input decoding and M/S output encoding (M/S microphones and buses), L/R swap, a zero-latency safety soft clip with ceiling, ASCE mode. |
| **ASCE** | *Assist*: suggestions that name the measurement behind them, applied with one click (one undo step). *Auto*: the detected defects are corrected by themselves while they last (bass fold, integrity guard, polarity, re-centring, side ceiling), on top of your settings and never weaker than them. |
| **Analysis** | Vectorscope with input ghost, correlation and balance, L/R/M/S levels, width by frequency, **mid/side and left/right spectra**, a **pan map** (where each frequency sits, how decorrelated it is, and red where the mono fold-down loses it), history, and the Spatial Integrity Report: input against output for width, correlation, mono ratio, balance, level, **BS.1770-4 loudness of the stereo signal and of its mono fold-down** (the "mono gap" BS.1770 alone does not see), true peak, and what every correcting stage is doing. |

Monitoring: stereo, mono, mid, side, left, right, **delta** (what the plug-in adds or removes), mono delta, and two simulated
speakers, **phone** and **club**. Workflow: undo/redo, A/B compare with copy, 229 factory presets, user presets and bundles,
auto gain and bypass at equal loudness (LUFS weighting).

**Sessions and presets of every earlier version sound the same.** Version 0.4 uses the engine of 0.3; those of 0.1 and 0.2 open with the engine they were made with (GLOBAL
page, *Engine*) and render identically, sample for sample. New instances and the factory presets use *Engine 0.3*; switch an old
session to it when you want its sound.

![Assistant](docs/images/assistant.png)

![Voice Doubler](docs/images/voice-doubler.png)

![Pan map](docs/images/pan-map.png)

![Look-ahead stages](docs/images/lookahead.png)

## Measured

**Automated tests** (`tests/`, 89 DSP and 22 plug-in test cases, all passing), on deterministic signals:

- Defaults are an exact identity at 44.1, 48 and 96 kHz; the output does not depend on the host block size (1 to
  2048 samples, bit for bit, ASCE Auto included); `process()` makes no heap allocation with every module on.
- Every look-ahead stage is exactly as late as the host is told: at rest, bypassed or at Mix 0 % the output is the input,
  delayed. Linear-phase bands add up to a pure delay within 1e-12.
- Band splits recombine flat within 0.02 dB for 2, 3, 4, 6 and 8 bands.
- *Decorrelate* and *Spectral* widen a mono source with a mono fold-down equal to the input (error below -100 dB).
- Bass mono: more than 30 dB less side at 50 Hz, the side at 2 kHz within 0.1 dB; *Fold* keeps an out-of-phase bass
  within 1 dB and in phase, where *Cut* removes it. The guard per band holds the correlation floor within 0.05 in the band that
  needs it and leaves the others alone, with an unchanged mono fold-down.
- Mix at 50 % with crossovers in the path: flat within 0.4 dB per third of an octave (notches of up to 22 dB in 0.2).
- Phase alignment brings channels separated by delays, polarity and all-pass filters from a correlation of -0.25 ... 0.62 back to
  more than 0.98, and leaves unrelated channels untouched, bit for bit.
- True-peak limiter: within 0.1 dB of the ceiling, measured at 16x; the input bit for bit below it.
- Doubles with *Vanish* at 100 %: the mono fold-down is the lead alone within 1e-6.
- Repair finds and removes a 24-sample delay and an inverted channel, centres a lopsided image to within 1 dB, and
  leaves alone a mix whose only problem is an out-of-phase bass.
- K-weighting at 48 kHz matches the BS.1770-4 coefficient tables to 1e-6; a 0 dBFS 997 Hz sine reads 0.0 LUFS at
  44.1, 48 and 96 kHz; the true-peak meter finds a +3 dB inter-sample peak.
- M/S in and out, swap, safety clip, per-band pan, Transient Guard and ASCE Auto each have their own test.
- Pitch tracking of a voice with vibrato: median error under 5 cents from 90 to 880 Hz at 44.1 to 192 kHz; splices on a
  held note leave its level within 0.8 dB.
- Switching any module, or throwing a control from one end to the other while audio plays, does not click (83 cases, with engine
  0.2 and 0.3); switches thrown at random leave nothing behind.

**The assistant**, on 138 recordings never used for its design ([`docs/validation/ASSISTANT.md`](docs/validation/ASSISTANT.md), Italian):

- 440 proposals of 440 within every limit on the part it had heard; measured again on the audio by an independent script, the loss in mono
  is never more than 0.1 dB over the limit. On the parts it had not heard (52 recordings) it is over the limit in 4 settings of 208, by
  0.24 dB at most.
- As wide as the widest factory preset that keeps the same limits, or wider, on 79 recordings of 82 (37 of 40 mixes, all the voices, guitars
  and drums); 3 to 5 degrees wider on average.
- Faults put in on purpose are found and corrected: 17 of 18 upside-down channels, 14 of 14 delays, 6 of 6 off-centre images, 14 of 14 basses out of
  phase. On 20 mixes as they came it finds nothing wrong in 13.
- It recognises what is playing in 106 cases of 138; the page says what it took it for, and you can correct it.
- These figures say that the limits are kept, not that a proposal sounds good: that is for you to judge.

**Compatibility:** 657 sessions saved by the released plug-ins, one per factory preset of 0.1.0 (213), 0.2.0 (215) and 0.3.0 (229),
open in 0.4.0 and render the same audio, sample for sample (`validation/session_compat.py`, `validation/regression.py`).

**Factory presets:** 229 of 229 conform to their stated intent (wider or narrower, no band of the mono fold-down lost,
no clipping), and the 32 repair presets also correct the defect they are for (inverted channel, 1 ms delay, a 6 dB
lower channel, over-wide sides, an out-of-phase bass): [`docs/validation/PRESETS.md`](docs/validation/PRESETS.md).

**CPU** (one core, 48 kHz, CPU time of the processing thread; [`docs/benchmarks/CPU.md`](docs/benchmarks/CPU.md)):
about 0 % at rest with the editor closed, about 1 % with the analysis running, about 2 % for typical widening with the
integrity guard, 13-20 % with every module on (8-band imager, repair, 8+8 doubles). These figures are version 0.1.0's. For 0.3.0
only what changed was measured: eight bands cost a fifth of what they did, the engine at rest a quarter.

**Against the stereo imagers installed on the development machine**, at equal work, through the same offline VST3
host ([`docs/benchmarks/COMPETITIVE.md`](docs/benchmarks/COMPETITIVE.md); product names are kept private):

- bit-transparent at rest (one of the three others is too), and the lowest CPU at rest of the four (0.9 ms per
  second of audio, against 5.9, 8.9 and 44);
- a mono source widened to the same width (S/M -6 dB), against the only other product that can: both keep the mono
  fold-down exact. After an attack the side is out of the way at once, where the other keeps it within 30 dB of the attack for
  7 ms (-32.7 against -6.0 dB side/mid in the following 30 ms); each channel is coloured less (3.5 against 6.6 dB at
  most, 1/6 octave; through filters as wide as the ear's both are at 0.1 dB RMS or less above 1 kHz); less CPU (3.9 against 5.6 ms/s). With
  the Transient Guard at 0 % the tail is the longer one: 10 against 7 ms;
- an out-of-phase bass: only *Fold* brings it back into the mono fold-down (+30 dB below 150 Hz).

**Against the vocal doublers installed on the development machine** (four products), one isolated double on sixteen real
singers never used before ([`docs/benchmarks/DOUBLERS.md`](docs/benchmarks/DOUBLERS.md); product names are kept private):

- zero latency (one of the others too; the rest delay the track by 1 to 67 ms) and the lowest CPU: 9 to 10 ms per second
  of audio, against 19 to 70 (thread CPU time on a busy machine: compare the figures with each other);
- every note is a performance of its own: 14 cents of pitch change from note to note, 22 cents of own attack, 6 ms of own
  timing, and a vibrato that follows the lead's with a correlation of 0.70 (0.87 in version 0.2; 0.66 to 0.89 for the others with
  their variation on);
- the steadiest level among the doubles that vary (0.25 dB of deviation, against 0.37 to 0.67), with the fewest dips (0.18 % of
  the time, against 0.32 to 1.49);
- few rough frames, 0.35 % (0.20 % in version 0.2; 0.5 to 1.1 % for the others with their variation on);
- the only one that lowers doubled consonants (-6 dB against the vowels; the others 0 to +1 dB);
- where others do better: one product at its default, almost a plain copy, has a steadier level and no dips; the same product with
  its variation on moves the vibrato slightly further from the lead's.

These are measurements, not listening tests.

## Install

1. Download `ZYGOTE-STEREO-v0.4.0-windows-x64-VST3.zip` from the
   [latest release](https://github.com/ZygoteCode/ZYGOTE-STEREO/releases/latest).
2. Copy the `ZYGOTE STEREO.vst3` folder to `C:\Program Files\Common Files\VST3\`.
3. Rescan plug-ins in your host. Layouts: stereo to stereo, mono to stereo, mono to mono.

The user manual (Italian) is in [`docs/user_manual/README.md`](docs/user_manual/README.md).

## Build from source

Requirements: Windows 10/11 x64, Visual Studio 2022 or later with the C++ workload (CMake and Ninja included), Git,
Python 3.11+ with NumPy and SciPy (only for the validation and benchmark scripts).

```powershell
.\scripts\fetch_dependencies.ps1      # JUCE 9.0.7 and Catch2 v3.16.1 into External/
.\scripts\build.ps1                   # Release build + all tests
.\scripts\package_release.ps1         # dist/ZYGOTE-STEREO-vX.Y.Z-windows-x64-VST3.zip
python scripts\make_presets.py        # regenerate the factory presets
python validation\validate_presets.py # render and check every preset
python validation\regression.py       # every preset of the earlier versions against the renderer of its version, sample for sample
```

## Repository

| Path | Contents |
|---|---|
| `Source/DSP/` | The JUCE-independent DSP library (all of ZSIA) |
| `Source/` | Plug-in processor, editor, parameters, presets, UI |
| `tests/` | Catch2 tests (DSP and plug-in) |
| `Tools/` | Offline renderer, the assistant on a file (`zystereo_assist`), CPU benchmark, UI snapshot, offline VST3 benchmark host |
| `validation/`, `benchmarks/` | Python validation and comparison scripts |
| `presets/factory/` | Factory presets (JSON) |
| `research/` | Competitor, scientific and user-complaint research, bibliography, and a study of where machine learning would and would not help, from which the assistant comes ([`research/neural/`](research/neural/README.md)) (Italian) |
| `docs/` | Architecture, DSP, mathematics, psychoacoustics, validation, benchmarks, user manual (Italian) |

## Licence

GNU Affero General Public License v3.0 (see [`LICENSE`](LICENSE)). JUCE is used under its AGPLv3 option; see
[`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md). ZYGOTE STEREO is an original design: no code, interface or
algorithm of any other product has been copied, and product names in `research/` are used only to describe them.
