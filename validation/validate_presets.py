"""Renders every factory preset and checks it against its stated intent.

Materials (synthetic, deterministic, 48 kHz, 10 s; inputs peak at -6 dBFS):
  voice     mono vocal-like line: harmonic tone with vibrato and a syllabic envelope, noise consonants, pauses
  mix       stereo mix-like programme: centred voice-like tone, instruments panned left and right,
            decorrelated ambience, centred bass
  drums     stereo transients: centred kick, panned hats, decorrelated room
  air       bright stereo programme: partially correlated noise above 4 kHz, a vocal-like tone
  wide      over-wide stereo: uncorrelated ambience (S/M about +1 dB) and an out-of-phase bass at 70 Hz
  defect materials, used only by the repair checks: the mix with its right channel inverted ("inverted"),
  delayed by 1 ms ("delayed"), or 6 dB lower ("lopsided")

Measured on seconds 3-10 (5-10 for the repair checks, where the adaptive stages need to settle):
  width change      S/M (dB) out - in;  correlation;  balance (dB)
  mono fold-down    level change (dB) and, per 1/3 octave from 50 Hz to 16 kHz, the deviation of the mono
                    fold-down from the input's after removing the level change
  level             stereo power out - in (dB); peak; finite samples
  low band          side and mono fold-down power below 150 Hz

Checks (the preset file's "validation" block):
  wider = +1    width grows by >= 0.5 dB on voice, mix or air
  wider = -1    width shrinks by >= 0.5 dB on mix, drums or wide
  monoSafe      on every material: the mono fold-down neither loses more than 1 dB overall (nor rises more
                than 3 dB) and no 1/3-octave band of it ends up more than 1.5 dB lower than the input's
                (bands may rise: a centre focus raises the centre, a rotation brings an out-of-phase bass back)
  repairs       polarity: on "inverted", output correlation > 0.5 and mono fold-down >= 6 dB louder
                delay:    on "delayed", correlation up by >= 0.1
                balance:  on "lopsided", |balance| lower by >= 2 dB
                side:     on "wide", S/M lower by >= 1 dB
                bass:     on "wide", side below 150 Hz lower by >= 6 dB
                fold:     on "wide", side below 150 Hz lower by >= 6 dB and the mono fold-down below 150 Hz
                          louder by >= 6 dB (the out-of-phase bass comes back in mono)
  always        finite output, peak <= 0 dBFS

Usage:  python validation/validate_presets.py [--render path/to/zystereo_render.exe]
Writes docs/validation/PRESETS.md and validation/generated/presets.json.
"""
from __future__ import annotations

import json
import os
import subprocess
import sys
import tempfile
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import numpy as np
from scipy import signal
from scipy.io import wavfile

ROOT = Path(__file__).resolve().parents[1]
RENDER = Path(sys.argv[sys.argv.index("--render") + 1]) if "--render" in sys.argv else ROOT / "build" / "release" / "Tools" / "zystereo_render.exe"
FS = 48000
N = 10 * FS
GENERAL = ["voice", "mix", "drums", "air", "wide"]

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
        elif k == "doublingEngine":
            v = ["Engine 0.1", "Engine 0.2"].index(v)
        elif k == "engine":
            v = ["Engine 0.2", "Engine 0.3"].index(v)
        elif k == "monoSlope":
            v = ["12 dB/oct", "24 dB/oct", "48 dB/oct"].index(v)
        elif k in ("inputMode", "outputMode"):
            v = ["L/R", "M/S"].index(v)
        elif k == "bands":
            v = int(v)
        elif isinstance(v, bool):
            v = 1 if v else 0
        out += ["--set", f"{k}={v}"]
    return out


# ------------------------------------------------------------------------------------------------ materials
def band(lo, hi, x, order=2):
    return signal.lfilter(*signal.butter(order, [lo, hi], "band", fs=FS), x)


def env_syllables(n, seed, duty=0.75):
    rng = np.random.default_rng(seed)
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


def normalise(x):
    return x / np.max(np.abs(x)) * 0.5


def material_voice():
    t = np.arange(N) / FS
    f0 = 180.0 * (1.0 + 0.008 * np.sin(2 * np.pi * 5.5 * t))
    ph = 2 * np.pi * np.cumsum(f0) / FS
    v = sum(np.sin(k * ph) / k ** 1.2 for k in range(1, 15))
    v = band(300, 3500, v) + 0.3 * v
    e = env_syllables(N, 1)
    rng = np.random.default_rng(2)
    onsets = np.convolve((np.diff(np.r_[0, (e > 0.3).astype(float)]) > 0).astype(float), np.ones(2400), "same") > 0
    cons = signal.lfilter(*signal.butter(2, 4000, "high", fs=FS), rng.normal(size=N)) * onsets
    x = normalise(v * e + 0.15 * cons)
    return np.vstack([x, x])


def material_mix():
    t = np.arange(N) / FS
    rng = np.random.default_rng(3)
    voice = material_voice()[0] * 0.7
    chord = sum(np.sin(2 * np.pi * f * t) for f in (220.0, 277.2, 329.6)) * 0.08
    lead = np.sin(2 * np.pi * 523.3 * t + 2 * np.sin(2 * np.pi * 3 * t)) * 0.08
    amb_l, amb_r = (band(200, 8000, rng.normal(size=N)) * 0.03 for _ in range(2))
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
    room_l, room_r = (signal.lfilter([1], [1, -0.9995], rng.normal(size=N)) * 0.0004 for _ in range(2))
    l += band(150, 6000, room_l)
    r += band(150, 6000, room_r)
    k = 0.5 / max(np.max(np.abs(l)), np.max(np.abs(r)))
    return np.vstack([l, r]) * k


def material_air():
    rng = np.random.default_rng(5)
    common = rng.normal(size=N)
    hl = signal.lfilter(*signal.butter(2, 4000, "high", fs=FS), 0.7 * common + 0.3 * rng.normal(size=N))
    hr = signal.lfilter(*signal.butter(2, 4000, "high", fs=FS), 0.7 * common + 0.3 * rng.normal(size=N))
    v = material_voice()[0]
    l, r = 0.6 * v + 0.12 * hl, 0.6 * v + 0.12 * hr
    k = 0.5 / max(np.max(np.abs(l)), np.max(np.abs(r)))
    return np.vstack([l, r]) * k


def material_wide():
    t = np.arange(N) / FS
    rng = np.random.default_rng(6)
    amb_l, amb_r = (band(150, 9000, rng.normal(size=N)) for _ in range(2))
    centre = material_voice()[0] * 0.5
    bass = np.sin(2 * np.pi * 70.0 * t) * 0.35
    l = centre + 0.25 * amb_l + bass
    r = centre + 0.25 * amb_r - bass     # out-of-phase bass
    k = 0.5 / max(np.max(np.abs(l)), np.max(np.abs(r)))
    return np.vstack([l, r]) * k


def defect(kind):
    x = material_mix().copy()
    if kind == "inverted":
        x[1] = -x[1]
    elif kind == "delayed":
        x[1] = np.r_[np.zeros(48), x[1][:-48]]
    elif kind == "lopsided":
        x[1] = x[1] * 10 ** (-6 / 20)
    return x


MATERIALS = {"voice": material_voice(), "mix": material_mix(), "drums": material_drums(), "air": material_air(),
             "wide": material_wide(), "inverted": defect("inverted"), "delayed": defect("delayed"), "lopsided": defect("lopsided")}
REPAIR_MATERIAL = {"polarity": "inverted", "delay": "delayed", "balance": "lopsided", "side": "wide", "bass": "wide", "fold": "wide"}


# ------------------------------------------------------------------------------------------------ measures
def width_db(x):
    m, s = (x[0] + x[1]) / np.sqrt(2), (x[0] - x[1]) / np.sqrt(2)
    return 10 * np.log10((np.mean(s ** 2) + 1e-20) / (np.mean(m ** 2) + 1e-20))


def corr(x):
    return float(np.sum(x[0] * x[1]) / np.sqrt(np.sum(x[0] ** 2) * np.sum(x[1] ** 2) + 1e-30))


def balance_db(x):
    return float(10 * np.log10((np.mean(x[0] ** 2) + 1e-20) / (np.mean(x[1] ** 2) + 1e-20)))


def third_octave_levels(m):
    f, p = signal.welch(m, FS, nperseg=8192)
    out = []
    for c in 1000.0 * 2.0 ** (np.arange(-14, 13) / 3.0):
        if 50 <= c <= 16000:
            sel = (f >= c / 2 ** (1 / 6)) & (f < c * 2 ** (1 / 6))
            out.append(10 * np.log10(np.sum(p[sel]) + 1e-30))
    return np.array(out)


LOW = signal.butter(4, 150, "low", fs=FS, output="sos")


def measure(x, y, start):
    sl = slice(int(start * FS), N)
    xi, yo = x[:, sl], y[:, sl]
    mi, mo = 0.5 * (xi[0] + xi[1]), 0.5 * (yo[0] + yo[1])
    li, lo = third_octave_levels(mi), third_octave_levels(mo)
    active = li > li.max() - 50
    mono_change = 10 * np.log10(np.mean(mo ** 2) + 1e-20) - 10 * np.log10(np.mean(mi ** 2) + 1e-20)
    loss = (li - lo)[active]   # positive where the output's mono fold-down is lower than the input's
    low = lambda v: 10 * np.log10(np.mean(signal.sosfilt(LOW, v) ** 2) + 1e-20)
    return {"width_in": width_db(xi), "width_out": width_db(yo), "corr_in": corr(xi), "corr_out": corr(yo),
            "bal_in": balance_db(xi), "bal_out": balance_db(yo),
            "mono_change": float(mono_change), "mono_loss": float(max(0.0, loss.max())) if loss.size else 0.0,
            "level_change": float(10 * np.log10(np.mean(yo ** 2) + 1e-20) - 10 * np.log10(np.mean(xi ** 2) + 1e-20)),
            "low_side_change": low((yo[0] - yo[1]) / np.sqrt(2)) - low((xi[0] - xi[1]) / np.sqrt(2)),
            "low_mono_change": low(mo) - low(mi),
            "peak_db": float(20 * np.log10(np.max(np.abs(y)) + 1e-12)), "finite": bool(np.all(np.isfinite(y)))}


def render(material: str, settings: list[str], start: float):
    x = MATERIALS[material]
    with tempfile.TemporaryDirectory(prefix="zst_") as tmp:
        src, dst = Path(tmp) / "in.wav", Path(tmp) / "out.wav"
        wavfile.write(src, FS, x.T.astype(np.float32))
        done = subprocess.run([str(RENDER), "--in", str(src), "--out", str(dst)] + settings, capture_output=True, text=True)
        if done.returncode != 0:
            raise RuntimeError(done.stderr)
        _, y = wavfile.read(dst)
    return measure(x, y.T.astype(np.float64), start)


def check(preset: dict, res: dict, rep: dict | None) -> list[str]:
    v = preset.get("validation", {})
    fails = []
    for mat, r in list(res.items()) + ([("repair", rep)] if rep else []):
        if not r["finite"]:
            fails.append(f"{mat}: non-finite output")
        if r["peak_db"] > 0.0:
            fails.append(f"{mat}: peak {r['peak_db']:+.1f} dBFS")
    dw = {m: res[m]["width_out"] - res[m]["width_in"] for m in res}
    if v.get("wider", 0) > 0 and max(dw["voice"], dw["mix"], dw["air"]) < 0.5:
        fails.append(f"not wider (voice {dw['voice']:+.1f}, mix {dw['mix']:+.1f}, air {dw['air']:+.1f} dB)")
    if v.get("wider", 0) < 0 and min(dw["mix"], dw["drums"], dw["wide"]) > -0.5:
        fails.append(f"not narrower (mix {dw['mix']:+.1f}, drums {dw['drums']:+.1f}, wide {dw['wide']:+.1f} dB)")
    if v.get("monoSafe", True):
        for mat, r in res.items():
            if r["mono_change"] < -1.0 or r["mono_change"] > 3.0 or r["mono_loss"] > 1.5:
                fails.append(f"{mat}: mono fold-down {r['mono_change']:+.2f} dB, worst band {-r['mono_loss']:.2f} dB")
    kind = v.get("repairs", "")
    if kind and rep:
        if kind == "polarity" and not (rep["corr_out"] > 0.5 and rep["mono_change"] >= 6.0):
            fails.append(f"polarity not repaired (corr {rep['corr_in']:+.2f} > {rep['corr_out']:+.2f}, mono {rep['mono_change']:+.1f} dB)")
        if kind == "delay" and not rep["corr_out"] >= rep["corr_in"] + 0.1:
            fails.append(f"delay not repaired (corr {rep['corr_in']:+.2f} > {rep['corr_out']:+.2f})")
        if kind == "balance" and not abs(rep["bal_out"]) <= abs(rep["bal_in"]) - 2.0:
            fails.append(f"balance not repaired ({rep['bal_in']:+.1f} > {rep['bal_out']:+.1f} dB)")
        if kind == "side" and not rep["width_out"] <= rep["width_in"] - 1.0:
            fails.append(f"side not reduced ({rep['width_in']:+.1f} > {rep['width_out']:+.1f} dB)")
        if kind in ("bass", "fold") and not rep["low_side_change"] <= -6.0:
            fails.append(f"bass side not reduced ({rep['low_side_change']:+.1f} dB)")
        if kind == "fold" and not rep["low_mono_change"] >= 6.0:
            fails.append(f"bass not folded into mono ({rep['low_mono_change']:+.1f} dB)")
    return fails


def job(p):
    settings = to_render_settings(p["parameters"])
    res = {m: render(m, settings, 3.0) for m in GENERAL}
    kind = p.get("validation", {}).get("repairs", "")
    rep = render(REPAIR_MATERIAL[kind], settings, 5.0) if kind else None
    return p, res, rep, check(p, res, rep)


def main():
    files = sorted((ROOT / "presets" / "factory").rglob("*.json"))
    presets = [json.loads(f.read_text(encoding="utf-8")) for f in files]
    with ProcessPoolExecutor(max(2, (os.cpu_count() or 4) - 2)) as ex:   # processes: the measuring is Python work
        results = list(ex.map(job, presets))
    out_dir = ROOT / "validation" / "generated"
    out_dir.mkdir(parents=True, exist_ok=True)
    (out_dir / "presets.json").write_text(json.dumps([{"name": p["name"], "category": p["category"], "results": r, "repair": rp, "fails": f}
                                                      for p, r, rp, f in results], indent=1), encoding="utf-8")
    passed = sum(1 for *_, f in results if not f)
    repairs = sum(1 for _, _, rp, _ in results if rp)
    lines = ["# Validazione dei preset di fabbrica", "",
             f"Generato da `validation/validate_presets.py`: {len(results)} preset, **{passed} conformi** all'intento dichiarato, "
             f"{len(results) - passed} da rivedere. {repairs} preset di riparazione sono verificati anche sul difetto che "
             "correggono (canale invertito, ritardo di 1 ms, canale 6 dB più basso, lati troppo larghi, basso in antifase). "
             "Materiale sintetico deterministico a 48 kHz, 10 s (voce mono, mix stereo, batteria, materiale brillante, "
             "materiale troppo largo); misure dai 3 s (dai 5 s per le riparazioni). Le soglie sono nel docstring dello "
             "script. È una verifica oggettiva dell'intento (più largo o più stretto, nessuna banda persa nel fold-down mono, "
             "difetto corretto, nessun clip): **non sostituisce l'ascolto**.", "",
             "| Preset | Categoria | Intensità | ΔS/M voce | ΔS/M mix | ΔS/M air | ΔS/M wide | corr. mix | mono mix (livello / banda peggiore) | Δlivello mix | Riparazione | Esito |",
             "|---|---|---|---|---|---|---|---|---|---|---|---|"]
    for p, r, rp, f in results:
        dv, dm, da, dwd = (r[k]["width_out"] - r[k]["width_in"] for k in ("voice", "mix", "air", "wide"))
        kind = p.get("validation", {}).get("repairs", "")
        rep_txt = "-"
        if rp:
            rep_txt = {"polarity": f"corr {rp['corr_in']:+.2f} > {rp['corr_out']:+.2f}", "delay": f"corr {rp['corr_in']:+.2f} > {rp['corr_out']:+.2f}",
                       "balance": f"bal {rp['bal_in']:+.1f} > {rp['bal_out']:+.1f} dB", "side": f"S/M {rp['width_in']:+.1f} > {rp['width_out']:+.1f} dB",
                       "bass": f"side <150 Hz {rp['low_side_change']:+.1f} dB",
                       "fold": f"side <150 Hz {rp['low_side_change']:+.1f}, mono <150 Hz {rp['low_mono_change']:+.1f} dB"}[kind]
        lines.append(f"| {p['name']} | {p['category']} | {p.get('intensity', '')} | {dv:+.1f} | {dm:+.1f} | {da:+.1f} | {dwd:+.1f} | "
                     f"{r['mix']['corr_out']:+.2f} | {r['mix']['mono_change']:+.2f} / {-r['mix']['mono_loss']:.2f} | {r['mix']['level_change']:+.1f} | "
                     f"{rep_txt} | " + ("ok" if not f else "**" + "; ".join(f) + "**") + " |")
    (ROOT / "docs" / "validation").mkdir(parents=True, exist_ok=True)
    (ROOT / "docs" / "validation" / "PRESETS.md").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"{passed}/{len(results)} presets conform ({repairs} also checked on their defect)")
    for p, *_, f in results:
        if f:
            print(f"  {p['name']}: {'; '.join(f)}")


if __name__ == "__main__":
    main()
