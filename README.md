# ZYGOTE STEREO

**Spatial Intelligence. Beyond Width.** A VST3 plug-in for stereo imaging, stereo repair, stereo-field shaping,
multi-voice doubling and vocal doubling, built around one architecture that measures the stereo field before and
after every change: **ZSIA**, the ZYGOTE Spatial Intelligence Architecture.

> *Do not make audio wider just to make it wider. Understand its spatial structure, preserve what matters,
> reconstruct what can be improved, and generate what the original performance could not provide.*

- **Format:** VST3 only (Windows x64). No AU, AAX, LV2 or standalone.
- **Latency:** zero, in every mode of this version.
- **Licence:** GNU AGPL v3.0. Free and open source.
- **Status:** in development toward v0.1.0 (not released yet). Everything listed here processes audio and is covered by automated tests;
  listening tests and measured comparisons with other products have **not** been done yet, so no superiority over
  any product is claimed.

## What it does

| Module | What it does |
|---|---|
| **Imager** | Width with four strategies: *Classic* (side gain), *Decorrelate* and *Spectral* (add a decorrelated copy of the mid to the side: they widen even a mono source and keep its mono fold-down identical to the input), *Haas* (interchannel delay: the widest, and the only one that changes the mono fold-down). Mid and side gains, balance, rotation. 1-8 band M/S imaging with phase-compensated Linkwitz-Riley crossovers. Dynamic width: attacks kept centred, tails widened. |
| **Repair** | Per-band re-centring of the *coherent* image (a hard-panned, uncorrelated element does not move it), centre recovery (side content that is coherent with the mid goes back to the centre; ambience stays), side ceiling, manual or automatic polarity correction, interchannel delay alignment up to 5 ms (GCC-PHAT). |
| **Shaper** | Centre focus, side tilt, depth impression (an early decorrelated pattern in the side only), position. Conventional stereo-field shaping: no 3D scene is claimed. |
| **Doubler (ZVDA)** | 1-8 voices, each with its own delay, pan, level and static detune; seeded random drift of timing, micro-pitch and level (no periodic LFO by default: it reads as chorus); a splicing delay-line micro-pitch that places its splices in pauses; transient preservation so the original leads every attack. Deterministic per seed. |
| **Voice Doubler (ZVPI)** | Secondary vocal performances: 15 style profiles; causal vocal analysis (voiced, consonant, breath, pause, phrase); new timing, pitch, level and timbre variation per phrase, changed during the pauses; pitch movement only on voiced sound; doubled consonants tamed and breaths kept out of the doubles. |
| **Motion** | Auto-pan, width LFO, rotation, stereo tremolo; free-running or synced to the host. |
| **Integrity (MIG)** | Phase-coherent bass mono and a correlation floor that limits only the side, so the mono fold-down is never changed by the guard. |
| **Scope** | Vectorscope (with an input ghost and freeze), correlation and balance meters, L/R/M/S levels, width and correlation by frequency with the change of mono compatibility, correlation and width history, the Spatial Integrity Report and assisted suggestions. |

Monitoring: stereo, mono, mid, side, left, right, **delta** (what the plug-in adds or removes) and mono delta.
Workflow: undo/redo, A/B compare with copy, 204 factory presets, user presets, auto gain for level-matched comparisons.

## ZSIA in one paragraph

**SPAE** measures the input and the output (6 Linkwitz-Riley bands, correlation, balance, side-to-mid width, mono
ratio, covariance eigen-structure, transients). **SDDE** turns the measurements into detections with a confidence and
hysteresis (off-centre image, bass side energy, negative correlation, inverted polarity, excessive side, mono fold-down
loss caused by the processing, a moving image, artificial width). **SIE/MIG** guards the mono fold-down. **ASCE**
(assisted) proposes corrections that name the measurement behind them and applies nothing without your click.
**SIR** shows input against output for every measure. Details: [`docs/architecture/ZSIA.md`](docs/architecture/ZSIA.md).

## Measured (v0.1.0)

Automated tests (`tests/`), on deterministic test signals:

- Default settings are an **exact identity**: output = input, bit for bit, at 44.1, 48 and 96 kHz.
- The output does not depend on the host's block size (1 to 2048 samples, bit for bit), and `process()` makes **no
  heap allocation** with every module on.
- Linkwitz-Riley band splits recombine flat within **0.02 dB** for 2, 3, 4, 6 and 8 bands.
- *Decorrelate* and *Spectral* widen a mono source (output correlation below 0.85) with a mono fold-down equal to
  the input to within float rounding (error below -100 dB).
- Bass mono removes more than 30 dB of side at 50 Hz and leaves the side at 2 kHz within 0.1 dB.
- The integrity guard holds a correlation floor of 0 on strongly anti-correlated input.
- Repair finds and removes a 24-sample interchannel delay and an inverted channel, and centres a 6 dB lopsided image
  to within 1 dB.
- Micro-pitch voices hit the requested detune within 1 Hz at 500 Hz; doubles are identical for the same seed.

Preset validation (`validation/validate_presets.py`) and CPU measurements (`Tools/PerfTool`): pending, published with v0.1.0.

## Install

1. Download `ZYGOTE-STEREO-v0.1.0-windows-x64-VST3.zip` from the
   [latest release](https://github.com/ZygoteCode/ZYGOTE-STEREO/releases/latest).
2. Copy the `ZYGOTE STEREO.vst3` folder to `C:\Program Files\Common Files\VST3\`.
3. Rescan plug-ins in your host. Layouts: stereo to stereo, mono to stereo, mono to mono.

## Build from source

Requirements: Windows 10/11 x64, Visual Studio 2022 or later with the C++ workload (CMake and Ninja included), Git,
Python 3.11+ with NumPy and SciPy (only for the validation scripts).

```powershell
.\scripts\fetch_dependencies.ps1      # JUCE 9.0.7 and Catch2 v3.16.1 into External/
.\scripts\build.ps1                   # Release build + all tests
.\scripts\package_release.ps1         # dist/ZYGOTE-STEREO-vX.Y.Z-windows-x64-VST3.zip
python scripts\make_presets.py        # regenerate the factory presets
python validation\validate_presets.py # render and check every preset
```

## Repository

| Path | Contents |
|---|---|
| `Source/DSP/` | The JUCE-independent DSP library (all of ZSIA) |
| `Source/` | Plug-in processor, editor, parameters, presets, UI |
| `tests/` | Catch2 tests (DSP and plug-in) |
| `Tools/` | Offline renderer, CPU benchmark, UI snapshot |
| `validation/`, `benchmarks/` | Python validation harness and results |
| `presets/factory/` | Factory presets (JSON) |
| `research/` | Competitor, scientific and user-complaint research (Italian) |
| `docs/` | Architecture, DSP, mathematics, validation, user manual (Italian) |

## Licence

GNU Affero General Public License v3.0 (see [`LICENSE`](LICENSE)). JUCE is used under its AGPLv3 option; see
[`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md). ZYGOTE STEREO is an original design: no code, interface or
algorithm of any other product has been copied, and product names in `research/` are used only to describe them.
