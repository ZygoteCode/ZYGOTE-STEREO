"""Comparison of vocal doublers on real voices: the double alone, then in the mix.

Every product (ZYGOTE STEREO included) runs in the same offline VST3 host (Tools/BenchHost). The lead is muted
in the product, or subtracted when its dry path is exact (ZYGOTE STEREO: out - in), so the double itself is
measured against the lead; then both are mixed at the same level for every product. Definitions of the
measures and their reasons: docs/benchmarks/DOUBLERS.md. Product definitions and results with names stay in
benchmarks/private/ (not published). The singing (VocalSet, vocadito: CC BY 4.0) is read from a local copy.

Usage: python benchmarks/doublers.py [--set dev|dev2|held|held3] [--only key,key] [--ours label=path.vst3 ...] [--no-render]
"""
from __future__ import annotations

import argparse
import json
import sys
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor
from pathlib import Path

import numpy as np
from scipy import signal

sys.path.insert(0, str(Path(__file__).resolve().parent))
import hostlib as h  # noqa: E402
import voicelib as v  # noqa: E402

DATA = h.ROOT.parent / "ZYGOTE-TUNE" / "Research" / "Datasets"
VS = DATA / "VocalSet" / "extracted" / "FULL"
VD = DATA / "vocadito" / "extracted" / "Audio"
PRIVATE = h.ROOT / "benchmarks" / "private"
OUT = h.GEN / "doublers"
SECONDS = 12.0
NEAR = 4   # frames of 5 ms on either side in which the lead is looked at (levels, periodicity)

# No singer appears in two sets. "dev" was used while working. "dev2" was the first confirmation set: its results led
# to one more fix (breath control on the tails of notes), so it counts as development too. "held" confirmed version
# 0.2.0, "held3" version 0.3.0: each used once, after the work was done.
VOICES = {
    "dev": {"f1_row_s": (VS / "female1/excerpts/straight/f1_row_straight.wav", 0.5), "f4_caro_v": (VS / "female4/excerpts/vibrato/f4_caro_vibrato.wav", 1.0),
            "m2_row_v": (VS / "male2/excerpts/vibrato/m2_row_vibrato.wav", 0.5), "m5_dona_s": (VS / "male5/excerpts/straight/m5_dona_straight.wav", 1.0),
            "vd2_es": (VD / "vocadito_2.wav", 1.0), "vd6_en": (VD / "vocadito_6.wav", 1.0), "vd20_en": (VD / "vocadito_20.wav", 1.0),
            "vd35_zh": (VD / "vocadito_35.wav", 1.0)},
    "dev2": {"f6_row_v": (VS / "female6/excerpts/vibrato/f6_row_vibrato.wav", 0.5), "f8_dona_v": (VS / "female8/excerpts/vibrato/f8_dona_vibrato.wav", 1.0),
             "m7_row_s": (VS / "male7/excerpts/straight/m7_row_straight.wav", 0.5), "m10_caro_v": (VS / "male10/excerpts/vibrato/caro_vibrato.wav", 1.0),
             "vd10_en": (VD / "vocadito_10.wav", 1.0), "vd14_en": (VD / "vocadito_14.wav", 1.0), "vd26_fr": (VD / "vocadito_26.wav", 1.0),
             "vd37_haw": (VD / "vocadito_37.wav", 1.0)},
    "held": {"f2_caro_v": (VS / "female2/excerpts/vibrato/f2_caro_vibrato.wav", 1.0), "f7_row_s": (VS / "female7/excerpts/straight/f7_row_straight.wav", 0.5),
             "m1_dona_v": (VS / "male1/excerpts/vibrato/m1_dona_vibrato.wav", 1.0), "m9_row_v": (VS / "male9/excerpts/vibrato/m9_row_vibrato.wav", 0.5),
             "vd4_ca": (VD / "vocadito_4.wav", 1.0), "vd12_en": (VD / "vocadito_12.wav", 1.0), "vd23_fr": (VD / "vocadito_23.wav", 1.0),
             "vd33_en": (VD / "vocadito_33.wav", 1.0)},
    "held3": {"f3_caro_v": (VS / "female3/excerpts/vibrato/f3_caro_vibrato.wav", 1.0), "f5_row_s": (VS / "female5/excerpts/straight/f5_row_straight.wav", 0.5),
              "f9_dona_v": (VS / "female9/excerpts/vibrato/f9_dona_vibrato.wav", 1.0), "m3_row_v": (VS / "male3/excerpts/vibrato/m3_row_vibrato.wav", 0.5),
              "m4_caro_s": (VS / "male4/excerpts/straight/m4_caro_straight.wav", 1.0), "m6_dona_v": (VS / "male6/excerpts/vibrato/m6_dona_vibrato.wav", 1.0),
              "m8_row_v": (VS / "male8/excerpts/vibrato/m8_row_vibrato.wav", 0.5), "m11_caro_v": (VS / "male11/excerpts/vibrato/m11_caro_vibrato.wav", 1.0),
              "vd1_tl": (VD / "vocadito_1.wav", 1.0), "vd5_ca": (VD / "vocadito_5.wav", 1.0), "vd7_tl": (VD / "vocadito_7.wav", 1.0),
              "vd13_fr": (VD / "vocadito_13.wav", 1.0), "vd18_en": (VD / "vocadito_18.wav", 1.0), "vd21_en": (VD / "vocadito_21.wav", 1.0),
              "vd24_fr": (VD / "vocadito_24.wav", 1.0), "vd34_en": (VD / "vocadito_34.wav", 1.0)},
}

OURS = {"Voice Doubler On": 1.0, "Voice Doubler Voices": 0.0, "Voice Doubler Mix": 1.0, "Voice Doubler Spread": 0.0}
OUR_STYLES = {"natural": "Natural Double", "tight": "Tight Double"}


def prepare(which: str) -> dict[str, Path]:
    out = {}
    for name, (path, start) in VOICES[which].items():
        p = OUT / "voices" / f"{name}.wav"
        if not p.exists():
            x = v.load_mono(path, start, SECONDS)
            h.write(p, np.vstack([x, x]))
        out[name] = p
    return out


def singer_range(path: Path) -> float:
    f = v.yin(h.read(path)[0]).f0
    m = np.nanmedian(f)
    return 0.0 if m > 330 else (1 / 3 if m > 165 else 2 / 3)


def render_ours(prod: dict, files: dict[str, Path]) -> list[dict]:
    """Our engine through zystereo_render (no plug-in build needed while working)."""
    import subprocess
    styles = {"natural": 1, "tight": 0}

    def one(job):
        s, name, path = job
        out = OUT / "wet" / f"{prod['key']}__{s}__{name}.wav"
        out.parent.mkdir(parents=True, exist_ok=True)
        st = {"vocalOn": 1, "vocalVoices": 1, "vocalMix": 1, "vocalSpread": 0, "vocalStyle": styles[s], **prod.get("extra", {})}
        done = subprocess.run([str((h.ROOT / prod["plugin"]).resolve()), "--in", str(path), "--out", str(out)] + [a for k, x in st.items() for a in ("--set", f"{k}={x}")],
                              capture_output=True, text=True)
        return {"key": prod["key"], "setting": s, "voice": name, "wet": str(out), "ok": done.returncode == 0, "error": done.stderr[-300:],
                "latency": 0, "cpu": float("nan")}
    with ThreadPoolExecutor(6) as ex:
        return list(ex.map(one, [(s, n, p) for s in styles for n, p in files.items()]))


def render_product(prod: dict, files: dict[str, Path], ranges: dict[str, float]) -> list[dict]:
    if prod["plugin"].endswith(".exe"):
        return render_ours(prod, files)
    jobs, meta = [], []
    settings = prod.get("settings") or {k: None for k in OUR_STYLES}
    for s, st in settings.items():
        for name, path in files.items():
            tag = f"{prod['key']}__{s.replace(' ', '')}__{name}"
            job = {"in": path, "out": OUT / "wet" / f"{tag}.wav"}
            if prod.get("ours"):
                job["set"] = {**OURS, **prod.get("extra", {})}
                job["text"] = {"Voice Style": OUR_STYLES[s]}
            else:
                job["set"] = {**st, **({prod["range_param"]: ranges[name]} if "range_param" in prod else {})}
            Path(job["out"]).parent.mkdir(parents=True, exist_ok=True)
            jobs.append(job)
            meta.append({"key": prod["key"], "setting": s, "voice": name, "wet": str(job["out"])})
    plugin = prod["plugin"] if ":" in prod["plugin"] else str(h.ROOT / prod["plugin"])
    rep = h.run_jobs(plugin, "", jobs)
    for m, r in zip(meta, rep["jobs"]):
        m.update(ok=r["ok"], error=r["error"], latency=r["latency"], cpu=1000 * r["cpuSeconds"] / max(r["audioSeconds"], 1e-9))
    return meta


# ------------------------------------------------------------------------------------------------ analysis
def shift(d: np.ndarray, ms: float) -> np.ndarray:
    k = int(round(ms * v.FS / 1000))
    return np.r_[d[k:], np.zeros(k)] if k >= 0 else np.r_[np.zeros(-k), d[:k]]


def frame_level(x, hop, win):
    e = np.convolve(x * x, np.ones(win) / win, "same")[::hop]
    return 10 * np.log10(e + 1e-12)


LEADS: dict = {}


def lead(path: str):
    """The lead's features, once per voice and process."""
    if path not in LEADS:
        x = h.read(Path(path))[0]
        px = v.yin(x)
        LEADS[path] = (x, px, v.band_envelopes(x), v.notes(px), v.periodicity_track(x, px))
    return LEADS[path]


def analyse_voice(tasks) -> list[dict]:
    return [analyse(t) for t in tasks]


def analyse(args) -> dict:
    lead_path, wet_path, ours, ensemble = args
    x, px, ex, nts, rx = lead(lead_path)
    w = h.read(Path(wet_path))
    d = (w.mean(axis=0) - x) if ours else w.mean(axis=0)
    d = d[:x.size] if d.size >= x.size else np.r_[d, np.zeros(x.size - d.size)]
    pd = v.yin(d)
    res = {"level": float(10 * np.log10(np.mean(d ** 2) + 1e-20) - 10 * np.log10(np.mean(x ** 2)))}
    if res["level"] < -50:
        return {**res, "silent": True}
    ed = v.band_envelopes(d)

    # Timing of every note onset, then the pitch of the double at the matching instant.
    tau = np.array([v.local_delay(ex, ed, int(1000 * a * v.HOP_S) + 40) for a, _ in nts])
    good = tau[:, 1] > 0.8
    t0 = float(np.nanmedian(tau[good, 0])) if good.any() else 0.0
    res["delay_ms"] = t0
    res["delay_sd_ms"] = float(1.4826 * np.nanmedian(np.abs(tau[good, 0] - t0))) if good.sum() > 3 else float("nan")
    res["delay_step_ms"] = float(np.nanmedian(np.abs(np.diff(tau[good, 0])))) if good.sum() > 3 else float("nan")

    lx, ld = 1200 * np.log2(px.f0), 1200 * np.log2(pd.f0)
    tl = px.t
    rd = v.periodicity_track(d, pd)
    offs, within, vk, vr, attack = [], [], [], [], []
    loss = []
    for (a, b), (tm, ok) in zip(nts, tau):
        T = (tm if ok > 0.8 else t0) / 1000
        tt = tl[a:b] + T
        dd = np.interp(tt, tl, ld, left=np.nan, right=np.nan)
        c = dd - lx[a:b]
        c[np.abs(c) > 180] = np.nan
        s = slice(int(0.25 * c.size), int(0.9 * c.size) + 1)
        if np.isfinite(c[s]).sum() < 10:
            continue
        m = np.nanmedian(c[s])
        offs.append(m)
        within.append(float(1.4826 * np.nanmedian(np.abs(c[s] - m))))
        attack.append(float(np.nanmedian(c[:12]) - m) if np.isfinite(c[:12]).any() else np.nan)
        # Vibrato: detrended contours of lead and double over the note.
        if b - a >= 60:
            la, lb = v._fill(lx[a:b]), v._fill(dd)
            hp = signal.butter(2, 3.0, "high", fs=1 / v.HOP_S, output="sos")
            va, vb = signal.sosfiltfilt(hp, la - la.mean())[10:-10], signal.sosfiltfilt(hp, lb - lb.mean())[10:-10]
            if np.std(va) > 8:
                vk.append(np.std(vb) / np.std(va))
                vr.append(np.corrcoef(va, vb)[0, 1])
        # The double's periodicity against the lowest the lead has within +-20 ms: a double may move inside a note
        # (its own timing), and near a consonant 10 ms change the lead's periodicity more than any engine does.
        rl = np.interp(tt, tl, np.where(np.isfinite(rd), rd, 0.0))
        low = np.lib.stride_tricks.sliding_window_view(np.pad(np.where(np.isfinite(rx), rx, 0.0), NEAR, mode="edge"), 2 * NEAR + 1).min(axis=1)[a:b]
        q = np.isfinite(rx[a:b]) & (rx[a:b] > 0.9) & (tl[a:b] > tl[a] + 0.04) & (tl[a:b] < tl[b - 1] - 0.04)
        loss.append(np.minimum(0.0, v.hnr_db(rl[q]) - v.hnr_db(np.maximum(low[q], 1e-3))))
    offs = np.array(offs)
    res["notes"] = int(offs.size)
    res["pitch_mean"] = float(np.median(offs))
    res["pitch_sd"] = float(1.4826 * np.median(np.abs(offs - np.median(offs))))
    res["pitch_step"] = float(np.median(np.abs(np.diff(offs)))) if offs.size > 2 else float("nan")
    res["within_sd"] = float(np.median(within))
    res["attack_offset"] = float(np.nanmedian(np.abs(attack)))
    res["vibrato_gain"] = float(np.median(vk)) if vk else float("nan")
    res["vibrato_corr"] = float(np.median(vr)) if vr else float("nan")
    loss = np.concatenate(loss)
    res["hnr_loss"] = float(np.median(loss))
    res["hnr_loss_p5"] = float(np.percentile(loss, 5))
    res["rough_pct"] = float(100 * np.mean(loss < -10))

    # Envelope against the lead inside the notes (25 ms level, longer than two periods of a low voice, so that
    # single glottal pulses do not count). A double is allowed its own timing, so its level is compared with
    # the whole range the lead covers within +-20 ms: only what falls below (dip) or above (bump) all of it is
    # made by the engine.
    hop = int(0.005 * v.FS)
    da = shift(d, t0)
    Lx, Ld = frame_level(x, hop, 1200), frame_level(da, hop, 1200)
    k = min(Lx.size, tl.size)
    inside = np.zeros(k, bool)
    fine = frame_level(d, 48, 1200)         # 1 ms grid, read at each note's own delay
    rip = []
    for (a, b), (tm, ok) in zip(nts, tau):
        a2, b2 = a + 8, min(k, b - 8)
        if b2 - a2 < 12:
            continue
        inside[a2:b2] = True
        T = tm if ok > 0.8 else t0
        q = np.clip(np.round(np.arange(a2, b2) * 5 + T).astype(int), 0, fine.size - 1)
        offset = np.median(fine[q] - Lx[a2:b2])
        near = np.lib.stride_tricks.sliding_window_view(np.pad(Lx, NEAR, mode="edge"), 2 * NEAR + 1)[a2:b2] + offset
        lo, hi = near.min(axis=1), near.max(axis=1)
        rip.append(np.where(fine[q] < lo, fine[q] - lo, np.where(fine[q] > hi, fine[q] - hi, 0.0)))
    rip = np.concatenate(rip)
    res["env_sd"] = float(np.std(rip))
    res["dips_pct"] = float(100 * np.mean(rip < -2))

    # Level in voiced frames: common gain for the mix; consonants relative to vowels.
    vx, vd = np.mean(10 ** (Lx[:k][inside] / 10)), np.mean(10 ** (Ld[:k][inside] / 10))
    f, _, X = signal.stft(x, v.FS, nperseg=2048, noverlap=1536, boundary=None)
    _, _, D = signal.stft(da, v.FS, nperseg=2048, noverlap=1536, boundary=None)
    P, Q = np.abs(X) ** 2, np.abs(D) ** 2
    tf = (np.arange(P.shape[1]) * 512 + 1024) / v.FS
    voiced = np.interp(tf, tl, np.isfinite(px.f0).astype(float)) > 0.9
    ex_t = P.sum(axis=0)
    hi, lo = P[f > 3500].sum(axis=0), P[(f > 100) & (f < 2000)].sum(axis=0)
    unv = (np.interp(tf, tl, np.isfinite(px.f0).astype(float)) < 0.1) & (hi > lo) & (ex_t > ex_t.max() * 10 ** -4.5)
    gv = 10 * np.log10(Q[:, voiced].sum() / P[:, voiced].sum())
    res["cons_frames"] = int(unv.sum())
    res["cons_rel_db"] = float(10 * np.log10(Q[:, unv].sum() / P[:, unv].sum() + 1e-9) - gv) if unv.sum() > 8 else float("nan")

    # Timbre: long-term spectrum of the voiced frames, third octaves 200 Hz - 8 kHz (bands where the lead has
    # next to nothing, 45 dB under its strongest, are left out).
    c3 = 1000 * 2.0 ** (np.arange(-7, 10) / 3)
    band = [(f >= c / 2 ** (1 / 6)) & (f < c * 2 ** (1 / 6)) for c in c3]
    tx = np.array([10 * np.log10(P[b][:, voiced].sum() + 1e-15) for b in band])
    td = np.array([10 * np.log10(Q[b][:, voiced].sum() + 1e-15) for b in band])
    full = tx > tx.max() - 45
    dt_ = (td - tx)[full]
    res["timbre_db"] = float(np.sqrt(np.mean((dt_ - np.median(dt_)) ** 2)))

    # In the mix, mono: the double 6 dB under the lead in the voiced frames.
    g = np.sqrt(vx / vd) * 10 ** (-6 / 20)
    Y = np.abs(X + g * stft_of(d, X.shape[1])) ** 2
    rng = np.random.default_rng(5)
    U = np.abs(X + g * np.abs(stft_of(d, X.shape[1])) * np.exp(2j * np.pi * rng.random(X.shape))) ** 2
    e3 = 1000 * 2.0 ** (np.arange(-8, 10) / 3)
    e3b = [(f >= c / 2 ** (1 / 6)) & (f < c * 2 ** (1 / 6)) for c in e3]
    st, dy, du = [], [], []
    fluct = 0.0
    for b in e3b:
        px_, py_, pu_ = P[b].sum(axis=0), Y[b].sum(axis=0), U[b].sum(axis=0)
        q = voiced & (px_ > px_[voiced].max() * 10 ** -3.5)
        if q.sum() < 30:
            continue
        r = 10 * np.log10(py_ / px_)
        st.append(10 * np.log10(py_[q].sum() / px_[q].sum()))
        dy.append(np.std(r[q]))
        du.append(np.std(10 * np.log10(pu_[q] / px_[q])))
    st = np.array(st)
    res["mono_colour_db"] = float(np.max(np.abs(st - np.median(st))))
    res["mono_gain_db"] = float(np.median(st))
    res["beat_sd_db"] = float(np.mean(dy))
    res["beat_sd_indep_db"] = float(np.mean(du))
    return res


def stft_of(d, frames):
    _, _, D = signal.stft(d, v.FS, nperseg=2048, noverlap=1536, boundary=None)
    return D[:, :frames]


COLUMNS = [("latency", "lat"), ("cpu", "cpu"), ("delay_ms", "delay"), ("delay_sd_ms", "dSD"), ("delay_step_ms", "dStep"), ("pitch_mean", "cents"),
           ("pitch_sd", "nSD"), ("pitch_step", "nStep"), ("within_sd", "wSD"), ("attack_offset", "att"), ("vibrato_gain", "vibG"), ("vibrato_corr", "vibR"),
           ("hnr_loss", "HNR"), ("hnr_loss_p5", "HNR5"), ("rough_pct", "rgh%"), ("env_sd", "envSD"), ("dips_pct", "dip%"), ("cons_rel_db", "cons"),
           ("timbre_db", "timb"), ("mono_colour_db", "mCol"), ("beat_sd_db", "beat"), ("beat_sd_indep_db", "bInd")]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--set", default="dev")
    ap.add_argument("--only", default="")
    ap.add_argument("--ours", nargs="*", default=[])
    ap.add_argument("--no-render", action="store_true")
    ap.add_argument("--per-voice", action="store_true")
    ap.add_argument("--extra", default="", help="for --ours: name=value;... normalised parameters")
    a = ap.parse_args()
    cfg = json.loads((PRIVATE / "doublers.json").read_text(encoding="utf-8"))
    products = cfg["products"] + [{"key": o.split("=")[0], "label": o.split("=")[0], "ours": True, "plugin": o.split("=")[1],
                                    "extra": {e.split("=")[0]: float(e.split("=")[1]) for e in a.extra.split(";") if e}} for o in a.ours]
    if a.only:
        products = [p for p in products if p["key"] in a.only.split(",")]
    files = prepare(a.set)
    cache = OUT / f"meta_{a.set}.json"
    old = json.loads(cache.read_text(encoding="utf-8")) if cache.exists() else []
    if a.no_render:
        meta = [m for m in old if m["key"] in [p["key"] for p in products]]
    else:
        with ProcessPoolExecutor(8) as ex:
            ranges = dict(zip(files, ex.map(singer_range, files.values())))
        with ThreadPoolExecutor(5) as ex:
            meta = [m for r in ex.map(lambda p: render_product(p, files, ranges), products) for m in r]
        cache.write_text(json.dumps([m for m in old if m["key"] not in {x["key"] for x in meta}] + meta), encoding="utf-8")
    flags = {p["key"]: (bool(p.get("ours")), bool(p.get("ensemble"))) for p in products}
    bad = [m for m in meta if not m["ok"]]
    for m in bad[:3]:
        print("render failed:", m["key"], m["error"])
    meta = [m for m in meta if m["ok"]]
    by_voice = {n: [m for m in meta if m["voice"] == n] for n in files}
    chunks = [ms[i::2] for ms in by_voice.values() for i in range(2) if ms[i::2]]
    with ProcessPoolExecutor(10) as ex:
        for ms, rs in zip(chunks, ex.map(analyse_voice, [[(str(files[m["voice"]]), m["wet"], *flags[m["key"]]) for m in ms] for ms in chunks])):
            for m, r in zip(ms, rs):
                m.update(r)
    results = PRIVATE / f"doublers_{a.set}.json"
    kept = [m for m in json.loads(results.read_text(encoding="utf-8")) if m["key"] not in {x["key"] for x in meta}] if results.exists() else []
    results.write_text(json.dumps(meta + kept, indent=1), encoding="utf-8")   # the products not run this time stay
    print(f"{'product / setting':24s}" + "".join(f"{c[1]:>7s}" for c in COLUMNS))
    for key in dict.fromkeys(m["key"] for m in meta):
        for s in dict.fromkeys(m["setting"] for m in meta if m["key"] == key):
            rows = [m for m in meta if m["key"] == key and m["setting"] == s]
            if a.per_voice:
                for m in rows:
                    print(f"  {m['voice']:22s}" + "".join(f"{m.get(c[0], float('nan')):7.1f}" for c in COLUMNS))
            sil = sum(1 for m in rows if m.get("silent"))
            line = f"{key + ' ' + s:24s}"
            for c, _ in COLUMNS:
                val = [m[c] for m in rows if c in m and m[c] is not None and np.isfinite(m[c])]
                line += f"{np.mean(val):7.2f}" if val else f"{'-':>7s}"
            print(line + (f"   SILENT on {sil}" if sil else ""))


if __name__ == "__main__":
    main()
