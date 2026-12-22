"""Renders every factory preset on three test programmes and checks it against its stated intent.

Materials (synthetic, deterministic, 48 kHz, 6 s):
  voice  mono vocal-like line: harmonic tone with vibrato and a syllabic envelope, noise consonants, pauses
  mix    stereo mix-like programme: centred voice-like tone, instruments panned left and right,
         decorrelated ambience, centred bass
  drums  stereo transients: centred kick, panned hats, decorrelated room

Measured per preset and material (seconds 2-6, after the adaptive stages settle):
  width change      S/M (dB) out - in
  correlation       output broadband correlation
  mono deviation    largest |difference| of the mono fold-down between output and input over 1/3-octave
                    bands from 50 Hz to 16 kHz (dB), and the fold-down level change
  level change      stereo power out - in (dB); peak; finite samples

Checks (from the preset file's "validation" block):
  wider = +1   width grows by >= 0.5 dB on the voice or the mix
  wider = -1   width shrinks by >= 0.5 dB on the mix or the drums
  monoSafe     fold-down level change within 1 dB and band deviation within 1.5 dB on every material
  always       finite output, peak <= 0 dBFS (inputs peak near -6 dBFS)

Usage:  python validation/validate_presets.py [--render path/to/zystereo_render.exe]
Writes docs/validation/PRESETS.md and validation/generated/presets.json.
"""
from __future__ import annotations

import json
import os
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from scipy.io import wavfile
from scipy import signal

ROOT = Path(__file__).resolve().parents[1]
RENDER = Path(sys.argv[sys.argv.index("--render") + 1]) if "--render" in sys.argv else ROOT / "build" / "release" / "Tools" / "zystereo_render.exe"
FS = 48000
N = 6 * FS

WIDTH_MODES = ["Classic", "Decorrelate", "Spectral", "Haas"]
ROUTINGS = ["Repair > Image > Shape > Double", "Repair > Double > Image > Shape", "Double > Repair > Image > Shape", "Parallel Doubles"]
POLARITY = ["Off", "Auto", "Invert Left", "Invert Right"]
MOTION_MODES = ["Auto-Pan", "Width LFO", "Rotation", "Tremolo"]
SHAPES = ["Sine", "Triangle", "Saw", "Square", "Smooth Random", "Sample & Hold"]
DIVISIONS = {"4 bars": 16.0, "2 bars": 8.0, "1 bar": 4.0, "1/2": 2.0, "1/4": 1.0, "1/8": 0.5, "1/16": 0.25, "1/4 T": 2.0 / 3.0,
             "1/8 T": 1.0 / 3.0, "1/4 D": 1.5, "1/8 D": 0.75}
STYLES = ["Tight Double", "Natural Double", "Wide Double", "Intimate Double", "Soft Backing Vocal", "Pop Double", "Rock Double",
          "Thick Vocal", "Choir-Like", "Subtle Ensemble", "Aggressive Ensemble", "Cinematic Vocal", "Stereo Vocal Layer",
          "Artificial Double Tracking", "Creative Pitch Double"]


def to_render_settings(params: dict) -> list[str]:
    out = []
    for k, v in params.items():
        if k == "widthMode":
            v = WIDTH_MODES.index(v)
        elif k == "routing":
            v = ROUTINGS.index(v)
        elif k == "polarity":
            v = POLARITY.index(v)
        elif k == "motionMode":
            v = MOTION_MODES.index(v)
        elif k == "motionShape":
            v = SHAPES.index(v)
        elif k == "motionDivision":
            k, v = "motionBeats", DIVISIONS[v]
        elif k == "vocalStyle":
            v = STYLES.index(v)
        elif k == "monoMode":
            v = ["Cut", "Fold"].index(v)
        elif k == "asceMode":
            v = ["Assist", "Auto"].index(v)
        elif k in ("inputMode", "outputMode"):
            v = ["L/R", "M/S"].index(v)
        elif k == "bands":
            v = int(v)
        elif isinstance(v, bool):
            v = 1 if v else 0
        out += ["--set", f"{k}={v}"]
    return out


# ------------------------------------------------------------------------------------------------ materials
def env_syllables(n, rate, seed, duty=0.75):
    rng = np.random.default_rng(seed)
    t = np.arange(n) / FS
    e = np.zeros(n)
    pos = 0.2
    while pos < n / FS - 0.3:
        d = rng.uniform(0.12, 0.35)
        a = int(pos * FS)
        b = min(n, int((pos + d) * FS))
        w = np.hanning(max(2, b - a))
        e[a:b] = np.maximum(e[a:b], w[: b - a] ** 0.6)
        pos += d / duty + (rng.uniform(0.4, 0.8) if rng.uniform() < 0.15 else 0.0)
    return e


def material_voice():
    t = np.arange(N) / FS
    f0 = 180.0 * (1.0 + 0.008 * np.sin(2 * np.pi * 5.5 * t))
    ph = 2 * np.pi * np.cumsum(f0) / FS
    v = sum(np.sin(k * ph) / k ** 1.2 for k in range(1, 15))
    v = signal.lfilter(*signal.butter(2, [300, 3500], "band", fs=FS), v) + 0.3 * v
    e = env_syllables(N, 5.0, 1)
    rng = np.random.default_rng(2)
    cons = signal.lfilter(*signal.butter(2, 4000, "high", fs=FS), rng.normal(size=N)) * (np.roll(e, 1200) > 0.5) * (rng.uniform(size=N) < 1.0)
    cons *= np.convolve((np.diff(np.r_[0, (e > 0.3).astype(float)]) > 0).astype(float), np.ones(2400), "same") > 0
    x = v * e + 0.15 * cons
    x = x / np.max(np.abs(x)) * 0.5
    return np.vstack([x, x])


def material_mix():
    t = np.arange(N) / FS
    rng = np.random.default_rng(3)
    voice = material_voice()[0] * 0.7
    chord = sum(np.sin(2 * np.pi * f * t) for f in (220.0, 277.2, 329.6)) * 0.08
    lead = np.sin(2 * np.pi * 523.3 * t + 2 * np.sin(2 * np.pi * 3 * t)) * 0.08
    amb_l = signal.lfilter(*signal.butter(2, [200, 8000], "band", fs=FS), rng.normal(size=N)) * 0.03
    amb_r = signal.lfilter(*signal.butter(2, [200, 8000], "band", fs=FS), rng.normal(size=N)) * 0.03
    bass = np.sin(2 * np.pi * 55.0 * t) * 0.18 * (0.6 + 0.4 * np.sin(2 * np.pi * 0.5 * t))
    l = voice + bass + 0.85 * chord + 0.35 * lead + amb_l
    r = voice + bass + 0.35 * chord + 0.85 * lead + amb_r
    k = 0.5 / max(np.max(np.abs(l)), np.max(np.abs(r)))
    return np.vstack([l, r]) * k


def material_drums():
    rng = np.random.default_rng(4)
    l = np.zeros(N)
    r = np.zeros(N)
    beat = int(0.5 * FS)
    for i in range(0, N - beat, beat):
        tt = np.arange(int(0.25 * FS)) / FS
        kick = np.sin(2 * np.pi * (50 + 80 * np.exp(-tt * 30)) * tt) * np.exp(-tt * 12)
        l[i:i + kick.size] += 0.6 * kick
        r[i:i + kick.size] += 0.6 * kick
        for h in (0, beat // 2):
            hat = signal.lfilter(*signal.butter(2, 7000, "high", fs=FS), rng.normal(size=2400)) * np.exp(-np.arange(2400) / 300)
            a = i + h
            l[a:a + 2400] += 0.25 * hat
            r[a:a + 2400] += 0.08 * hat
    room_l = signal.lfilter([1], [1, -0.9995], rng.normal(size=N)) * 0.0004
    room_r = signal.lfilter([1], [1, -0.9995], rng.normal(size=N)) * 0.0004
    l += signal.lfilter(*signal.butter(2, [150, 6000], "band", fs=FS), room_l)
    r += signal.lfilter(*signal.butter(2, [150, 6000], "band", fs=FS), room_r)
    k = 0.5 / max(np.max(np.abs(l)), np.max(np.abs(r)))
    return np.vstack([l, r]) * k


MATERIALS = {"voice": material_voice(), "mix": material_mix(), "drums": material_drums()}


# ------------------------------------------------------------------------------------------------ measures
def width_db(x):
    m, s = (x[0] + x[1]) / np.sqrt(2), (x[0] - x[1]) / np.sqrt(2)
    return 10 * np.log10((np.mean(s ** 2) + 1e-20) / (np.mean(m ** 2) + 1e-20))


def corr(x):
    return float(np.sum(x[0] * x[1]) / np.sqrt(np.sum(x[0] ** 2) * np.sum(x[1] ** 2) + 1e-30))


def third_octave_levels(m):
    f, p = signal.welch(m, FS, nperseg=8192)
    centres = 1000.0 * 2.0 ** (np.arange(-14, 13) / 3.0)
    out = []
    for c in centres:
        if c < 50 or c > 16000:
            continue
        sel = (f >= c / 2 ** (1 / 6)) & (f < c * 2 ** (1 / 6))
        out.append(10 * np.log10(np.sum(p[sel]) + 1e-30))
    return np.array(out)


def measure(x, y):
    a, b = slice(2 * FS, N), slice(2 * FS, N)
    xi, yo = x[:, a], y[:, b]
    mi, mo = 0.5 * (xi[0] + xi[1]), 0.5 * (yo[0] + yo[1])
    li, lo = third_octave_levels(mi), third_octave_levels(mo)
    active = li > li.max() - 50
    mono_change = 10 * np.log10(np.mean(mo ** 2) + 1e-20) - 10 * np.log10(np.mean(mi ** 2) + 1e-20)
    dev = (lo - li)[active] - mono_change
    return {"width_in": width_db(xi), "width_out": width_db(yo), "corr_out": corr(yo),
            "mono_change": float(mono_change), "mono_dev": float(np.max(np.abs(dev))) if dev.size else 0.0,
            "level_change": float(10 * np.log10(np.mean(yo ** 2) + 1e-20) - 10 * np.log10(np.mean(xi ** 2) + 1e-20)),
            "peak_db": float(20 * np.log10(np.max(np.abs(y)) + 1e-12)), "finite": bool(np.all(np.isfinite(y)))}


def render(material: str, settings: list[str]):
    x = MATERIALS[material]
    with tempfile.TemporaryDirectory(prefix="zst_") as tmp:
        src, dst = Path(tmp) / "in.wav", Path(tmp) / "out.wav"
        wavfile.write(src, FS, x.T.astype(np.float32))
        done = subprocess.run([str(RENDER), "--in", str(src), "--out", str(dst)] + settings, capture_output=True, text=True)
        if done.returncode != 0:
            raise RuntimeError(done.stderr)
        _, y = wavfile.read(dst)
    return measure(x, y.T.astype(np.float64))


def check(preset: dict, res: dict) -> list[str]:
    v = preset.get("validation", {})
    fails = []
    for mat, r in res.items():
        if not r["finite"]:
            fails.append(f"{mat}: non-finite output")
        if r["peak_db"] > 0.0:
            fails.append(f"{mat}: peak {r['peak_db']:+.1f} dBFS")
    dw = {m: res[m]["width_out"] - res[m]["width_in"] for m in res}
    if v.get("wider", 0) > 0 and max(dw["voice"], dw["mix"]) < 0.5:
        fails.append(f"not wider (voice {dw['voice']:+.1f}, mix {dw['mix']:+.1f} dB)")
    if v.get("wider", 0) < 0 and min(dw["mix"], dw["drums"]) > -0.5:
        fails.append(f"not narrower (mix {dw['mix']:+.1f}, drums {dw['drums']:+.1f} dB)")
    if v.get("monoSafe", True):
        for mat, r in res.items():
            if abs(r["mono_change"]) > 1.0 or r["mono_dev"] > 1.5:
                fails.append(f"{mat}: mono fold-down {r['mono_change']:+.2f} dB, band deviation {r['mono_dev']:.2f} dB")
    return fails


def main():
    files = sorted((ROOT / "presets" / "factory").rglob("*.json"))
    presets = [json.loads(f.read_text(encoding="utf-8")) for f in files]

    def job(p):
        settings = to_render_settings(p["parameters"])
        res = {m: render(m, settings) for m in MATERIALS}
        return p, res, check(p, res)

    with ThreadPoolExecutor(max(2, (os.cpu_count() or 4) // 2)) as ex:
        results = list(ex.map(job, presets))
    out_dir = ROOT / "validation" / "generated"
    out_dir.mkdir(parents=True, exist_ok=True)
    (out_dir / "presets.json").write_text(json.dumps([{"name": p["name"], "category": p["category"], "results": r, "fails": f}
                                                      for p, r, f in results], indent=1), encoding="utf-8")
    passed = sum(1 for _, _, f in results if not f)
    lines = ["# Validazione dei preset di fabbrica", "",
             f"Generato da `validation/validate_presets.py`: {len(results)} preset, **{passed} conformi** all'intento dichiarato, "
             f"{len(results) - passed} da rivedere. Materiale sintetico deterministico (voce mono, mix stereo, batteria stereo), "
             "48 kHz, misure sui secondi 2-6. Le soglie sono nel docstring dello script. Questa è una verifica oggettiva "
             "dell'intento (più largo, più stretto, fold-down mono intatto, nessun clip): **non sostituisce l'ascolto**.", "",
             "| Preset | Categoria | Intensità | ΔS/M voce | ΔS/M mix | ΔS/M batteria | corr. mix | fold-down mono mix (livello / dev. bande) | Δlivello mix | Esito |",
             "|---|---|---|---|---|---|---|---|---|---|"]
    for p, r, f in results:
        dv, dm, dd = (r[k]["width_out"] - r[k]["width_in"] for k in ("voice", "mix", "drums"))
        lines.append(f"| {p['name']} | {p['category']} | {p.get('intensity', '')} | {dv:+.1f} | {dm:+.1f} | {dd:+.1f} | {r['mix']['corr_out']:+.2f} | "
                     f"{r['mix']['mono_change']:+.2f} / {r['mix']['mono_dev']:.2f} | {r['mix']['level_change']:+.1f} | "
                     + ("ok" if not f else "**" + "; ".join(f) + "**") + " |")
    (ROOT / "docs" / "validation").mkdir(parents=True, exist_ok=True)
    (ROOT / "docs" / "validation" / "PRESETS.md").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"{passed}/{len(results)} presets conform")
    for p, _, f in results:
        if f:
            print(f"  {p['name']}: {'; '.join(f)}")


if __name__ == "__main__":
    main()
