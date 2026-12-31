"""Examination of the assistant (docs/validation/ASSISTANT.md) on recordings that were never used to design it.

The rules were written before the assistant was (research/neural/assistente.md, chapter 9):
  1. on the part that was heard every limit holds, always, and the proposals are as loud as what was there. Checked twice: by
     the assistant itself and by the independent measurements of this script (NumPy) on the rendered audio;
  2. on the rest of the recording, which it did not hear, the limits hold or the watch says so;
  3. against the factory presets made for that kind of source: at least as wide without breaking a limit in 8 cases of 10.
Repairs, the goal that follows another recording and the guess at what is playing have their own parts.

Material: excerpts cut from free collections and stems for evaluation only, kept out of the repository
(benchmarks/generated/assistant/exam, described by material.json). Tools: zystereo_assist and zystereo_render, Release build.

Usage: python validation/examine_assistant.py heard|rest|presets|repair|reference|guess [--workers 5] [--kind mix,voice,guitar,drums] [--dev]
(--dev: on the recordings used for the design, to try out this script). Each part takes about a minute and writes benchmarks/generated/assistant/exam_<part>.json.
"""
from __future__ import annotations

import json
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from scipy.io import wavfile
from scipy.signal import lfilter

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import validate_presets as vp  # noqa: E402

DATA = ROOT / "benchmarks" / "generated" / "assistant"
ASSIST = ROOT / "build" / "release" / "Tools" / "zystereo_assist.exe"
RENDER = ROOT / "build" / "release" / "Tools" / "zystereo_render.exe"
PART = "dev" if "--dev" in sys.argv else "exam"
WORKERS = int(sys.argv[sys.argv.index("--workers") + 1]) if "--workers" in sys.argv else 5
SOURCE = {"mix": "mix", "mixture": "mix", "voice": "voice", "vocals": "voice", "guitar": "instrument", "other": "instrument", "bass": "instrument", "drums": "drums"}
LIMITS = {"voice": (1.0, 0.0), "instrument": (1.5, 0.0), "drums": (0.8, 0.1), "mix": (0.7, 0.1)}  # loss in mono (dB), correlation: docs/dsp/assistant.md
PRESETS = {"voice": ("Vocal Imaging", "Voice Doubling"), "instrument": ("Instrument Imaging", "Doubling & Ensemble"), "drums": ("Instrument Imaging",), "mix": ("Mastering",)}


def clips(kinds: tuple[str, ...] | None = None) -> list[dict]:
    rows = json.loads((DATA / "material.json").read_text(encoding="utf-8"))
    return [r for r in rows if r["part"] == PART and (kinds is None or r["kind"] in kinds)]


def path(r: dict) -> Path:
    return DATA / PART / r["file"]


def assist(wav: Path, *args: str) -> dict:
    out = subprocess.run([str(ASSIST), "--in", str(wav), "--threads", "1", *args], capture_output=True, text=True, encoding="utf-8").stdout
    return json.loads(out or '{"ok":false}')


def every(f, items: list) -> list:
    with ThreadPoolExecutor(WORKERS) as ex:
        return list(ex.map(f, items))


# Independent measurements ------------------------------------------------------------------------
def k_weight(x: np.ndarray, fs: float) -> np.ndarray:
    """ITU-R BS.1770 pre-filter and RLB high-pass, bilinear from their analog prototypes."""
    f0, g, q = 1681.974450955533, 3.999843853973347, 0.7071752369554196
    k, vh = np.tan(np.pi * f0 / fs), 10 ** (g / 20)
    vb, a0 = vh ** 0.4996667741545416, 1 + k / q + k * k
    x = lfilter([(vh + vb * k / q + k * k) / a0, 2 * (k * k - vh) / a0, (vh - vb * k / q + k * k) / a0], [1, 2 * (k * k - 1) / a0, (1 - k / q + k * k) / a0], x, axis=0)
    f0, q = 38.13547087602444, 0.5003270373238773
    k = np.tan(np.pi * f0 / fs)
    a0 = 1 + k / q + k * k
    return lfilter([1, -2, 1], [1, 2 * (k * k - 1) / a0, (1 - k / q + k * k) / a0], x, axis=0)


def loudness(power: np.ndarray, step: float = 0.1) -> tuple[float, float]:
    """Integrated loudness from the K-weighted power of 100 ms steps (400 ms blocks, 75 % overlap, both gates); the gate used."""
    b = np.convolve(power, np.ones(4) / 4, "valid")
    b = b[b > 10 ** ((-70 + 0.691) / 10)]
    if not len(b):
        return -120.0, 1.0
    gate = 0.1 * b.mean()
    return float(-0.691 + 10 * np.log10(b[b > gate].mean())), float(gate)


def steps(x: np.ndarray, fs: float) -> tuple[np.ndarray, np.ndarray]:
    """K-weighted power of the stereo signal and of its fold-down in 100 ms steps."""
    k = k_weight(x, fs)
    n = int(round(0.1 * fs))
    m = len(k) // n
    st = (k[: m * n] ** 2).sum(1).reshape(m, n).mean(1)
    mo = (0.5 * k[: m * n].sum(1) ** 2).reshape(m, n).mean(1)
    return st, mo


def fold_loss(a: np.ndarray, b: np.ndarray, fs: float) -> tuple[float, float]:
    """Largest loss of the fold-down against the stereo over 3 s, output b against input a; loudness difference."""
    (sa, ma), (sb, mb) = steps(a, fs), steps(b, fs)
    n = min(30, len(sa) - 3)
    la, gate = loudness(sa)
    lb, _ = loudness(sb)
    slide = lambda v: np.convolve(v[3:], np.ones(n) / n, "valid")  # noqa: E731
    A, MA, B, MB = slide(sa), slide(ma), slide(sb), slide(mb)
    ok = A > gate
    gap = 10 * np.log10((MA + 1e-15) / (A + 1e-15)) - 10 * np.log10((MB + 1e-15) / (B + 1e-15))
    return (float(gap[ok].max()) if ok.any() else 0.0), lb - la


def correlation(x: np.ndarray, y: np.ndarray, fs: float, floor: float) -> tuple[float, float]:
    """Correlation of the bands from 150 Hz up over a second. Share of the time in which one is under the floor and lower than it came in
    (allowed: 0.05), and how far the worst one is under what is allowed at all: 0.4 under the floor, 0.15 under what it was (<= 0: within)."""
    n = int(fs)
    edges = [150, 500, 1500, 4000, 10000, min(20000, 0.49 * fs)]
    worst, low, seconds = -9.0, 0, 0
    w = np.hanning(n)[:, None]
    f = np.fft.rfftfreq(n, 1 / fs)
    power = []
    rows = []
    for s in range(int(0.3 * fs), len(x) - n + 1, n // 4):
        X, Y = np.fft.rfft(x[s:s + n] * w, axis=0), np.fft.rfft(y[s:s + n] * w, axis=0)
        cells = []
        for lo, hi in zip(edges, edges[1:]):
            k = (f >= lo) & (f < hi)
            c = []
            for Z in (X, Y):
                ll, rr, lr = (abs(Z[k, 0]) ** 2).sum(), (abs(Z[k, 1]) ** 2).sum(), (Z[k, 0] * Z[k, 1].conj()).real.sum()
                c.append(lr / np.sqrt(ll * rr) if ll * rr > 2.5e-4 * (ll + rr) ** 2 else 1.0)
            cells.append(((abs(X[k]) ** 2).sum(), *c))
        rows.append(cells)
        power.append(sum(c[0] for c in cells))
    power = np.array(power)
    for cells, p in zip(rows, power):
        if p < 0.1 * power.mean():
            continue
        seconds += 1
        heard = [(before, after) for e, before, after in cells if e > 0.00316 * p]
        low += any(after < min(floor, before - 0.02) - 0.02 for before, after in heard)  # 0.02: the windows are not the same ones
        worst = max([worst] + [min(floor - 0.4, before - 0.15) - after for before, after in heard])
    return low / max(1, seconds), float(worst)


def through(wav: Path, settings: dict, tmp: Path, name: str) -> tuple[float, np.ndarray, np.ndarray]:
    out = tmp / f"{name}.wav"
    args = sum([["--set", f"{k}={v}"] for k, v in settings.items()], [])
    subprocess.run([str(RENDER), "--in", str(wav), "--out", str(out), *args], check=True, capture_output=True)
    fs, y = wavfile.read(out)
    out.unlink()
    _, x = wavfile.read(wav)
    x = x.astype(np.float64) / (32768.0 if x.dtype == np.int16 else 1.0)
    x = np.stack([x, x], 1) if x.ndim == 1 else x
    return fs, x, y.astype(np.float64)


# Parts -------------------------------------------------------------------------------------------
def part_heard() -> None:
    rows = clips()
    with tempfile.TemporaryDirectory(prefix="zexam_") as t:
        tmp = Path(t)

        def go(r: dict) -> dict:
            src = SOURCE[r["kind"]]
            d = assist(path(r), "--source", src, "--point", "0.3,0.2", "--point", "0.7,0.6", "--point", "1,0", "--point", "1,1")
            res = {"file": r["file"], "kind": r["kind"], "ok": d["ok"], "nothing": bool(d.get("nothing")), "proposals": []}
            if not d["ok"]:
                return res
            res["seconds"] = d["seconds"]
            for i, p in enumerate(d["proposals"]):
                fs, x, y = through(path(r), p["settings"], tmp, f"{r['file']}_{i}")
                x, y = x[: int(30 * fs)], y[: int(30 * fs)]  # what it has heard, no more
                loss, level = fold_loss(x, y, fs)
                res["proposals"].append({"point": p["point"], "within": p["within"], "width": [d["input"]["width"], p["reading"]["width"], p["saidWidth"]], "loss": [p["reading"]["loss"], loss],
                                         "level": level, "correlation": correlation(x, y, fs, LIMITS[src][1]), "colour": p["reading"]["colour"], "peak": p["reading"]["peak"] - d["input"]["peak"], "guard": p["guardShare"]})
            return res

        res = every(go, rows)
    save("heard", res)
    done = [r for r in res if r["proposals"]]
    p = [(r, q) for r in done for q in r["proposals"]]
    print(f"{len(res)} recordings; {sum(not r['ok'] for r in res)} too short or silent, {sum(r['nothing'] for r in res)} already at the limits, {len(done)} with proposals ({len(p)} settings)")
    print(f"within every limit according to the assistant: {sum(q['within'] for _, q in p)} of {len(p)}")
    over = [(r["file"], q["point"], round(q["loss"][1], 2)) for r, q in p if q["loss"][1] > LIMITS[SOURCE[r["kind"]]][0] + 0.1]
    print(f"loss in mono, measured again on the audio: beyond the limit by more than 0.1 dB in {len(over)}: {over[:6]}")
    d = np.array([q["loss"][1] - q["loss"][0] for _, q in p])
    print(f"   difference from the assistant's own figure: median {np.median(abs(d)):.3f} dB, largest {abs(d).max():.2f}")
    s = np.array([q["correlation"] for _, q in p])
    print(f"correlation by band, measured again: under the limit for more than 5 % of the time (10 % in recordings of 7 s) in {sum(c > (0.05 if d['kind'] in ('mix', 'voice', 'guitar') else 0.10) for (d, _), c in zip(p, s[:, 0]))}"
          f" (largest share {100 * s[:, 0].max():.0f} %); under the lowest value allowed by more than 0.05 in {(s[:, 1] > 0.05).sum()}, largest {s[:, 1].max():.2f}")
    lv = np.array([q["level"] for _, q in p])
    print(f"loudness against the input: median {np.median(abs(lv)):.3f} LU, largest {abs(lv).max():.2f}")
    e = np.array([q["width"][1] - q["width"][2] for _, q in p])
    print(f"width, measured against worked out on paper: median {np.median(abs(e)):.3f} degrees, largest {abs(e).max():.2f}")
    for i in range(4):
        w = np.array([[r["proposals"][i]["width"][0], r["proposals"][i]["width"][1]] for r in done])
        print(f"   point {done[0]['proposals'][i]['point']}: width {w[:, 0].mean():.1f} -> {w[:, 1].mean():.1f} degrees")
    print(f"search with one thread: median {np.median([r['seconds'] for r in done]):.1f} s for four settings, longest {max(r['seconds'] for r in done):.1f}")


def part_rest() -> None:
    rows = clips(("mix", "voice", "guitar"))

    def beyond(x: dict, r: dict, point: list, d: dict) -> list[str]:
        """Limits of the sound that are exceeded, by enough to matter (how busy the guard is does not count: it is there for this)."""
        colour, fold = {"voice": (1.5, 1.5), "instrument": (2.0, 2.0), "drums": (1.5, 1.0), "mix": (1.0, 0.3)}[SOURCE[r["kind"]]]
        attack = {"voice": -10, "instrument": -7, "drums": -12, "mix": -12}[SOURCE[r["kind"]]]
        checks = {"fold-down": x["loss"] > LIMITS[SOURCE[r["kind"]]][0] + 0.05, "side": x["sideOver"] > 0.5, "correlation": x["lowShare"] > 0.10 or x["corrShort"] > 0.05, "bass": x["bassOver"] > 1.5,
                  "attacks": d["facts"]["narrow"] == 1 and x["attack"] > attack + 1.0, "colour": x["colour"] > colour + 0.2 or x["foldColour"] > fold + 0.2}
        return [k for k, v in checks.items() if v]

    def go(r: dict) -> dict:
        d = assist(path(r), "--source", SOURCE[r["kind"]], "--seconds", "15", "--rest", "--point", "0.3,0.2", "--point", "0.7,0.6", "--point", "1,0", "--point", "1,1")
        return {"file": r["file"], "kind": r["kind"], "proposals": [{"point": p["point"], "over": p["restOver"], "by": p["restBy"], "loss": p["rest"]["loss"], "input": p["restInput"]["widest"], "heard": d["input"]["widest"],
                                                                     "beyond": beyond(p["rest"], r, p["point"], d)} for p in d.get("proposals", [])]}

    res = every(go, rows)
    save("rest", res)
    done = [r for r in res if r["proposals"]]
    for i in range(4):
        q = [(r, r["proposals"][i]) for r in done]
        others = {k: sum(k in p["beyond"] for _, p in q) for k in ("side", "correlation", "bass", "attacks", "colour")}
        limit = lambda r: LIMITS[SOURCE[r["kind"]]][0]  # noqa: E731
        silent = [(r["file"], round(p["loss"], 2)) for r, p in q if limit(r) + 0.05 < p["loss"] <= limit(r) + 0.3]
        said = [(r["file"], round(p["loss"], 2)) for r, p in q if p["loss"] > limit(r) + 0.3]
        print(f"point {q[0][1]['point']}: {len(q)} recordings; in the part not heard, loss in mono beyond the limit in {len(silent) + len(said)}, of which {len(said)} by more than 0.3 dB (the watch speaks)"
              f"; largest loss beyond it {max(p['loss'] - limit(r) for r, p in q):+.2f} dB; every limit kept in {sum(not p['beyond'] for _, p in q)}; the others exceeded: {others}")


def part_presets() -> None:
    presets = [json.loads(p.read_text(encoding="utf-8")) for p in sorted((ROOT / "presets" / "factory").rglob("*.json"))]
    rows = clips(("mix", "voice", "guitar", "drums"))
    jobs = []
    for r in rows:
        src = SOURCE[r["kind"]]
        jobs.append((r, None))
        jobs += [(r, p) for p in presets if p["category"] in PRESETS[src] and p.get("wider", 1) >= 0 and (src != "drums" or any(w in p["name"] + p["intendedSource"] for w in ("Drum", "Overhead", "Percussion", "Tom")))]

    def go(job):
        r, p = job
        if p is None:
            return assist(path(r), "--source", SOURCE[r["kind"]], "--point", "1,0", "--point", "1,0.5", "--point", "1,1")  # the right edge of the map
        s = vp.to_render_settings(p["parameters"])
        return assist(path(r), "--source", SOURCE[r["kind"]], "--goal", "solid", "--facts", *s)  # same limits, nothing to search

    if "--kind" in sys.argv:  # one kind of recording at a time: each takes a minute or two
        kinds = sys.argv[sys.argv.index("--kind") + 1].split(",")
        jobs = [j for j in jobs if j[0]["kind"] in kinds]
    out = every(go, jobs)
    res: dict[str, dict] = {}
    for (r, p), d in zip(jobs, out):
        e = res.setdefault(r["file"], {"kind": r["kind"], "presets": []})
        if not d["ok"]:
            continue
        if p is None:
            e["input"] = d["input"]["width"]
            e["assistant"] = max([q["reading"]["width"] for q in d["proposals"] if q["within"]] + [d["input"]["width"]])
        else:
            b, src = d["before"], SOURCE[r["kind"]]
            ok = b["loss"] <= LIMITS[src][0] + 0.02 and b["sideOver"] <= 0.05 and b["corrShort"] <= 0.02 and b["lowShare"] <= 0.06 and b["bassOver"] <= 1.05
            e["presets"].append([p["name"], b["width"], bool(ok)])
    save("presets_" + "_".join(sorted({r["kind"] for r, _ in jobs})), res)
    for kind in ("mix", "voice", "guitar", "drums"):
        e = [x for x in res.values() if x["kind"] == kind and "assistant" in x]
        if not e:
            continue
        best = [max([w for _, w, ok in x["presets"] if ok] + [x["input"]]) for x in e]
        wins = sum(x["assistant"] >= b - 0.3 for x, b in zip(e, best))
        broken = np.mean([not ok for x in e for *_, ok in x["presets"]])
        print(f"{kind}: {len(e)} recordings, {len(e[0]['presets'])} presets each; the assistant goes at least as far as the widest preset within the limits in {wins} ({100 * wins / len(e):.0f} %); "
              f"mean width {np.mean([x['assistant'] for x in e]):.1f} against {np.mean(best):.1f} degrees; presets that break a limit on these recordings: {100 * broken:.0f} %")


def part_repair() -> None:
    from scipy.signal import butter, sosfilt
    names = ["polarity", "phase", "balance", "bass", "unstable"]
    rows = [r for r in clips(("mix",)) if r["channels"] == 2][:20]
    with tempfile.TemporaryDirectory(prefix="zexam_") as t:
        tmp = Path(t)

        def make(r: dict) -> list:
            fs, x = wavfile.read(path(r))
            x = x.astype(np.float64)
            low = sosfilt(butter(2, 150, "low", fs=fs, output="sos"), x, axis=0)
            y = {"healthy": x, "polarity": x * [1, -1], "balance": x * [1, 10 ** (-4 / 20)], "phase": np.stack([x[:, 0], np.concatenate([np.zeros(round(0.0006 * fs)), x[:, 1]])[: len(x)]], 1), "bass": x - 2 * low * [0, 1]}
            out = []
            for name, v in y.items():
                f = tmp / f"{r['file'][:-4]}_{name}.wav"
                wavfile.write(f, fs, v.astype(np.float32))
                out.append((r["file"], name, f))
            return out

        jobs = [j for js in every(make, rows) for j in js]

        def go(j):
            d = assist(j[2], "--source", "mix", "--goal", "repair", "--point", "0.8,0.5")
            p = d["proposals"][0] if d.get("proposals") else None
            return {"file": j[0], "defect": j[1], "found": [names[f["fault"]] for f in p["faults"]] if p else [], "gap": [d["input"]["gap"], p["reading"]["gap"] if p else d["input"]["gap"]],
                    "centre": [d["input"]["centre"], p["reading"]["centre"] if p else d["input"]["centre"], d["input"]["centreShare"]], "side": [d["input"]["side"][0], p["reading"]["side"][0] if p else d["input"]["side"][0]],
                    "narrow": d["facts"]["narrow"], "bass": d["facts"]["level"][0], "within": p["within"] if p else 1}

        res = every(go, jobs)
    save("repair", res)
    healthy = {r["file"]: r for r in res if r["defect"] == "healthy"}
    print(f"{sum(bool(r['found']) for r in res)} corrections proposed, {sum(bool(r['found']) and not r['within'] for r in res)} of them over a limit")
    print(f"{len(healthy)} mixes as they are: " + ", ".join(f"{n} in {sum(n in r['found'] for r in healthy.values())}" for n in names) + f"; nothing wrong in {sum(not r['found'] for r in healthy.values())}")
    for d in ("polarity", "phase", "balance", "bass"):
        q = [r for r in res if r["defect"] == d and d not in healthy[r["file"]]["found"] and not healthy[r["file"]]["narrow"]]
        if d == "bass":
            q = [r for r in q if healthy[r["file"]]["bass"] > -20 and healthy[r["file"]]["side"][0] < 6]
        if d == "balance":
            q = [r for r in q if healthy[r["file"]]["centre"][2] > 0.15]
        hit = [r for r in q if d in r["found"] or (d in ("polarity", "bass") and "phase" in r["found"])]  # aligning every frequency cures both
        print(f"   {d} spoiled on purpose: found in {len(hit)} of {len(q)}; mono fold-down against stereo {np.mean([r['gap'][0] for r in hit]):.1f} -> {np.mean([r['gap'][1] for r in hit]):.1f} dB"
              + (f"; centre {np.mean([abs(r['centre'][0]) for r in hit]):.1f} -> {np.mean([abs(r['centre'][1]) for r in hit]):.1f} dB" if d == "balance" else "")
              + (f"; missed: {[r['file'] for r in q if r not in hit]}" if len(hit) < len(q) else ""))


def part_reference() -> None:
    rows = [r for r in clips(("mix",)) if r["channels"] == 2]
    pairs = [(rows[i], rows[(i * 7 + 3) % len(rows)]) for i in range(min(30, len(rows))) if i != (i * 7 + 3) % len(rows)]

    def go(p):
        a, b = p
        d = assist(path(a), "--source", "mix", "--goal", "reference", "--reference", str(path(b)), "--point", "1,0", "--point", "1,1")
        t = assist(path(b), "--facts", "--goal", "solid")
        if not d.get("proposals") or d["facts"]["narrow"]:
            return None
        dist = lambda v: float(np.mean(np.abs(np.clip(v[1:], -40, 9) - np.clip(t["input"]["side"][1:], -40, 9))))  # noqa: E731
        return {"from": a["file"], "to": b["file"], "narrower": t["input"]["width"] < d["input"]["width"], "before": dist(np.array(d["input"]["side"])), "after": [dist(np.array(q["reading"]["side"])) for q in d["proposals"]],
                "within": [q["within"] for q in d["proposals"]], "held": [q["heldBy"] for q in d["proposals"]]}

    res = [r for r in every(go, pairs) if r]
    save("reference", res)
    for name, pick in (("towards a narrower recording", True), ("towards a wider one (the limits come first)", False)):
        q = [r for r in res if r["narrower"] == pick]
        print(f"{name}: {len(q)} pairs; mean distance over five bands {np.mean([r['before'] for r in q]):.1f} dB before, {np.mean([r['after'][0] for r in q]):.1f} whole, {np.mean([r['after'][1] for r in q]):.1f} band by band; "
              f"within the limits in {sum(all(r['within']) for r in q)}")


def part_guess() -> None:
    res = every(lambda r: (r["kind"], assist(path(r), "--goal", "solid", "--facts")), clips())
    save("guess", [(k, d["facts"]["guess"] if d["ok"] else None) for k, d in res])
    for kind in dict.fromkeys(k for k, _ in res):
        q = [d["facts"]["guess"] for k, d in res if k == kind and d["ok"]]
        print(f"{kind}: {sum(g == SOURCE[kind] for g in q)} of {len(q)} taken for {SOURCE[kind]}" + "".join(f", {q.count(g)} for {g}" for g in ("voice", "instrument", "drums", "mix") if g != SOURCE[kind] and g in q))


def save(name: str, data) -> None:
    (DATA / f"{PART}_{name}.json").write_text(json.dumps(data, indent=1), encoding="utf-8")


if __name__ == "__main__":
    {"heard": part_heard, "rest": part_rest, "presets": part_presets, "repair": part_repair, "reference": part_reference, "guess": part_guess}[sys.argv[1]]()
