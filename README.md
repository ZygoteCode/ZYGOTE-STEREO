# ZYGOTE STEREO

**Spatial Intelligence. Beyond Width.** A VST3 plug-in for stereo imaging, stereo repair, stereo-field shaping,
multi-voice doubling and vocal doubling, built around one architecture that measures the stereo field before and
after every change: **ZSIA**, the ZYGOTE Spatial Intelligence Architecture.

> *Do not make audio wider just to make it wider. Understand its spatial structure, preserve what matters,
> reconstruct what can be improved, and generate what the original performance could not provide.*

![ZYGOTE STEREO](docs/images/zygote-stereo.png)

- **Format:** VST3 only (Windows x64). No AU, AAX, LV2 or standalone.
- **Latency:** zero, in every mode.
- **Neutral is neutral:** with the controls at rest the output is the input, bit for bit.
- **Licence:** GNU AGPL v3.0. Free and open source.
- **Status:** v0.2.0. Every feature below processes audio and is covered by automated tests; comparisons with other
  products are objective measurements, and no blind listening test has been run yet.

## What it does

| Module | What it does |
|---|---|
| **Imager** | Width with four strategies: *Classic* (side gain), *Decorrelate* and *Spectral* (a decorrelated copy of the mid added to the side: they widen even a mono source and keep its mono fold-down identical to the input), *Haas* (the widest, the only one that changes the mono fold-down). Mid and side gains, balance, rotation. 1-8 band M/S imaging with phase-compensated Linkwitz-Riley crossovers, per-band width, mid, side, **constant-power pan** (frequency-dependent placement), solo and mute. Dynamic width: attacks centred, tails widened, and a **Transient Guard** that keeps the decorrelated copy off the attacks. |
| **Repair** | Per-band re-centring of the coherent image (off where a band is not coherent), centre recovery, side ceiling, manual or automatic polarity (an out-of-phase bass alone never flips the channel), interchannel delay alignment up to 5 ms (GCC-PHAT). |
| **Integrity (MIG)** | Bass mono, **Cut** (mono fold-down unchanged) or **Fold** (the low band folded into the centre with its energy: an out-of-phase bass, which a cut deletes, comes back in mono), and a correlation floor that limits only the side. |
| **Shaper** | Centre focus, side tilt, depth impression, position. Conventional stereo-field shaping: no 3D scene is claimed. |
| **Doubler (ZVDA)** | 1-8 voices with their own delay, pan, level and detune; seeded random drift of timing, micro-pitch and level (no periodic LFO by default: it reads as chorus); a micro-pitch whose splices land where the waveform continues, chords included; transient preservation. Delays of 10 ms and more by default. |
| **Voice Doubler (ZVPI)** | Secondary vocal *performances*, not delayed copies. The plug-in tracks the pitch of the voice, and each double misses every sung note in its own way: held pitch, attack, timing, level, and a vibrato with its own depth, phase and rate. 15 style profiles. Doubled consonants are lowered before the double reaches them, breaths are kept out, unvoiced sound is never detuned. Zero latency: a double is late by nature, and that delay is the look-ahead. |
| **Motion** | Auto-pan, width LFO, rotation, stereo tremolo; free-running or synced to the host. |
| **Global** | M/S input decoding and M/S output encoding (M/S microphones and buses), L/R swap, a zero-latency safety soft clip with ceiling, ASCE mode. |
| **ASCE** | *Assist*: suggestions that name the measurement behind them, applied with one click (one undo step). *Auto*: the detected defects are corrected by themselves while they last (bass fold, integrity guard, polarity, re-centring, side ceiling), on top of your settings and never weaker than them. |
| **Analysis** | Vectorscope with input ghost, correlation and balance, L/R/M/S levels, width by frequency, **mid/side and left/right spectra**, a **pan map** (where each frequency sits, how decorrelated it is, and red where the mono fold-down loses it), history, and the Spatial Integrity Report: input against output for width, correlation, mono ratio, balance, level, **BS.1770-4 loudness of the stereo signal and of its mono fold-down** (the "mono gap" BS.1770 alone does not see), true peak, and what every correcting stage is doing. |

Monitoring: stereo, mono, mid, side, left, right, **delta** (what the plug-in adds or removes) and mono delta.
Workflow: undo/redo, A/B compare with copy, 215 factory presets, user presets and bundles, auto gain.

**Sessions and presets made with version 0.1 sound the same.** They open with *Engine 0.1* (GLOBAL page, *Doubling*),
the doubling engine they were made with, and render identically, sample for sample. New instances and the factory
presets use *Engine 0.2*.

![Voice Doubler](docs/images/voice-doubler.png)

![Pan map](docs/images/pan-map.png)

## Measured

**Automated tests** (`tests/`, 44 DSP and 8 plug-in test cases, all passing), on deterministic signals:

- Defaults are an exact identity at 44.1, 48 and 96 kHz; the output does not depend on the host block size (1 to
  2048 samples, bit for bit); `process()` makes no heap allocation with every module on.
- Band splits recombine flat within 0.02 dB for 2, 3, 4, 6 and 8 bands.
- *Decorrelate* and *Spectral* widen a mono source with a mono fold-down equal to the input (error below -100 dB).
- Bass mono: more than 30 dB less side at 50 Hz, the side at 2 kHz within 0.1 dB; *Fold* keeps an out-of-phase bass
  within 1 dB and in phase, where *Cut* removes it.
- Repair finds and removes a 24-sample delay and an inverted channel, centres a lopsided image to within 1 dB, and
  leaves alone a mix whose only problem is an out-of-phase bass.
- K-weighting at 48 kHz matches the BS.1770-4 coefficient tables to 1e-6; a 0 dBFS 997 Hz sine reads 0.0 LUFS at
  44.1, 48 and 96 kHz; the true-peak meter finds a +3 dB inter-sample peak.
- M/S in and out, swap, safety clip, per-band pan, Transient Guard and ASCE Auto each have their own test.
- Pitch tracking of a voice with vibrato: median error under 5 cents from 90 to 880 Hz at 44.1 to 192 kHz; splices on a
  held note leave its level within 0.8 dB.
- Switching any module, or throwing a control from one end to the other while audio plays, does not click.

**Compatibility with 0.1.0:** 213 sessions saved by the released 0.1.0 plug-in, one per factory preset, open in 0.2.0
and render the same audio, sample for sample (`validation/session_compat.py`, `validation/regression.py`).

**Factory presets:** 215 of 215 conform to their stated intent (wider or narrower, no band of the mono fold-down lost,
no clipping), and the 28 repair presets also correct the defect they are for (inverted channel, 1 ms delay, a 6 dB
lower channel, over-wide sides, an out-of-phase bass): [`docs/validation/PRESETS.md`](docs/validation/PRESETS.md).

**CPU** (one core, 48 kHz, CPU time of the processing thread; [`docs/benchmarks/CPU.md`](docs/benchmarks/CPU.md)):
about 0 % at rest with the editor closed, about 1 % with the analysis running, about 2 % for typical widening with the
integrity guard, 13-20 % with every module on (8-band imager, repair, 8+8 doubles). These figures are version 0.1.0's
and have not been measured again for 0.2.0; one voice double costs less than it did (see the comparison below).

**Against the stereo imagers installed on the development machine**, at equal work, through the same offline VST3
host ([`docs/benchmarks/COMPETITIVE.md`](docs/benchmarks/COMPETITIVE.md); product names are kept private):

- bit-transparent at rest (one of the three others is too), and the lowest CPU at rest of the four (1.4 ms per
  second of audio, against 4.7, 8.3 and 39);
- a mono source widened to the same width (S/M -6 dB), against the only other product that can: both keep the mono
  fold-down exact; ZYGOTE STEREO colours each channel less (5.0 against 6.6 dB, 1/6 octave) and puts less
  decorrelated energy after an attack (-9.3 against -6.0 dB side/mid in the 30 ms after a click; -24.1 dB with the
  Transient Guard at 100 %), at slightly higher CPU (6.1 against 5.0 ms/s);
- an out-of-phase bass: only *Fold* brings it back into the mono fold-down (+30 dB below 150 Hz).

**Against the vocal doublers installed on the development machine** (four products), one isolated double on eight real
singers never used while developing ([`docs/benchmarks/DOUBLERS.md`](docs/benchmarks/DOUBLERS.md); product names are
kept private):

- zero latency (one of the others too; the rest delay the track by 1 to 67 ms) and the lowest CPU: 9 to 10 ms per second
  of audio, against 17 to 65 (thread CPU time on a busy machine: compare the figures with each other);
- every note is a performance of its own: 10 cents of pitch change from note to note (2 in version 0.1), 9 cents of own
  attack, 6 ms of own timing, where a delayed copy has none;
- the cleanest double with variation on: 0.01 % of the voiced frames lose more than 10 dB of periodicity (0.60 % in
  version 0.1; 0.2 to 2.3 % for the others with their variation on);
- the only one that lowers doubled consonants (-4 dB against the vowels; the others 0 to +4 dB);
- where others do better: one product at its default, almost a plain copy, has a steadier level, and two separate the
  vibrato further from the lead's.

These are measurements, not listening tests.

## Install

1. Download `ZYGOTE-STEREO-v0.2.0-windows-x64-VST3.zip` from the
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
python validation\regression.py       # every 0.1.0 preset against the 0.1.0 renderer, sample for sample
```

## Repository

| Path | Contents |
|---|---|
| `Source/DSP/` | The JUCE-independent DSP library (all of ZSIA) |
| `Source/` | Plug-in processor, editor, parameters, presets, UI |
| `tests/` | Catch2 tests (DSP and plug-in) |
| `Tools/` | Offline renderer, CPU benchmark, UI snapshot, offline VST3 benchmark host |
| `validation/`, `benchmarks/` | Python validation and comparison scripts |
| `presets/factory/` | Factory presets (JSON) |
| `research/` | Competitor, scientific and user-complaint research, bibliography (Italian) |
| `docs/` | Architecture, DSP, mathematics, psychoacoustics, validation, benchmarks, user manual (Italian) |

## Licence

GNU Affero General Public License v3.0 (see [`LICENSE`](LICENSE)). JUCE is used under its AGPLv3 option; see
[`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md). ZYGOTE STEREO is an original design: no code, interface or
algorithm of any other product has been copied, and product names in `research/` are used only to describe them.
