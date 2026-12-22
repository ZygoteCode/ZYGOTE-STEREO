"""How two real takes of the same singer differ: the reference for the doublers.

VocalSet (Wilkins et al. 2018, CC BY 4.0; local copy, never redistributed) has every singer performing the
same three excerpts twice, "straight" and "vibrato". The two takes are aligned note by note (dynamic time
warping of the vibrato-free pitch contour), the global tuning difference is removed, and per note we take
the pitch offset, its course from the attack to the sustain, and the timing left after a local tempo fit.

Limits, stated with the numbers: the takes were not sung as an overdub (no guide in the headphones), so the
timing scatter is an upper bound of a studio double; one take is deliberately sung with vibrato.

Usage: python benchmarks/real_doubles.py <VocalSet FULL folder>      (about a minute, all cores)
Writes benchmarks/generated/real_doubles.json.
"""
from __future__ import annotations

import json
import sys
import warnings
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import numpy as np
from scipy.ndimage import median_filter

sys.path.insert(0, str(Path(__file__).resolve().parent))
import voicelib as v  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]


def contour(p: v.Pitch) -> np.ndarray:
    lf = 1200 * np.log2(np.where(np.isfinite(p.f0), p.f0, 1.0))
    lf[~np.isfinite(p.f0)] = np.nan
    return median_filter(v._fill(lf), 37, mode="nearest")


def dtw_path(a: np.ndarray, b: np.ndarray, step: int = 4) -> tuple[np.ndarray, np.ndarray]:
    """DTW of two contours (cents), decimated by `step` frames."""
    a, b = a[::step], b[::step]
    d = np.minimum(np.abs(a[:, None] - b[None, :]), 300.0)
    n, m = d.shape
    acc = np.full((n + 1, m + 1), np.inf)
    acc[0, 0] = 0.0
    for i in range(1, n + 1):
        row = d[i - 1]
        prev = acc[i - 1]
        cur = acc[i]
        for j in range(1, m + 1):
            cur[j] = row[j - 1] + min(prev[j] + 6.0, cur[j - 1] + 6.0, prev[j - 1])
    i, j = n, m
    pa, pb = [], []
    while i > 0 and j > 0:
        pa.append(i - 1)
        pb.append(j - 1)
        k = int(np.argmin([acc[i - 1, j - 1], acc[i - 1, j], acc[i, j - 1]]))
        if k == 0:
            i, j = i - 1, j - 1
        elif k == 1:
            i -= 1
        else:
            j -= 1
    return np.array(pa[::-1]) * step, np.array(pb[::-1]) * step


def pair(args):
    warnings.simplefilter("ignore", RuntimeWarning)   # notes with no voiced frame at one end: nan, skipped later
    fa, fb = args
    xa, xb = v.load_mono(fa), v.load_mono(fb)
    pa, pb = v.yin(xa), v.yin(xb)
    ca, cb = contour(pa), contour(pb)
    # The takes may start on different notes of the tuning: remove the median offset before the warping.
    va, vb = ca[np.isfinite(pa.f0)], cb[np.isfinite(pb.f0)]
    if va.size < 200 or vb.size < 200:
        return None
    cb0 = cb - (np.median(vb) - np.median(va))
    ia, ib = dtw_path(ca, cb0)
    rows = []
    for s, e in v.notes(pa):
        sel = (ia >= s) & (ia < e)
        if sel.sum() < 6:
            continue
        jb = ib[sel]
        s2, e2 = int(jb.min()), int(jb.max()) + 1
        la = 1200 * np.log2(pa.f0[s:e])
        lb = 1200 * np.log2(pb.f0[s2:e2])
        if np.isfinite(la).sum() < 20 or np.isfinite(lb).sum() < 20:
            continue
        mid = lambda z: np.nanmedian(z[int(0.25 * z.size):int(0.9 * z.size) + 1])
        head = lambda z: np.nanmedian(z[:max(6, min(14, z.size // 4))])
        # Slow movement inside the note: the vibrato-free contours of both takes on a common note time.
        g = np.linspace(0.05, 0.95, 40)
        za, zb = ca[s:e], cb0[s2:e2]
        diff = np.interp(g, np.linspace(0, 1, zb.size), zb) - np.interp(g, np.linspace(0, 1, za.size), za)
        slow = 1.4826 * np.median(np.abs(diff - np.median(diff)))
        rows.append((s * v.HOP_S, s2 * v.HOP_S, mid(la), mid(lb), head(la) - mid(la), head(lb) - mid(lb), (e - s) * v.HOP_S, slow))
    if len(rows) < 6:
        return None
    r = np.array(rows)
    off = r[:, 3] - r[:, 2]
    off = off - np.median(off)
    good = np.abs(off) < 150          # wrong warps (another note) are not intonation
    r, off = r[good], off[good]
    if off.size < 6:
        return None
    # Timing: onset of B against a local tempo map (straight line over the 5 surrounding notes, the note
    # itself left out).
    res = []
    for k in range(len(r)):
        nb = [q for q in range(max(0, k - 2), min(len(r), k + 3)) if q != k]
        if len(nb) >= 3 and np.ptp(r[nb, 0]) > 0.3:
            c = np.polyfit(r[nb, 0], r[nb, 1], 1)
            res.append(1000 * (r[k, 1] - np.polyval(c, r[k, 0])))
    return {"file": fa.stem, "n": int(off.size), "offset": off.tolist(), "attack_a": r[:, 4].tolist(), "attack_b": r[:, 5].tolist(),
            "timing": res, "duration": r[:, 6].tolist(), "within": r[:, 7].tolist()}


def main():
    root = Path(sys.argv[1])
    jobs = []
    for d in sorted(p for p in root.iterdir() if p.is_dir()):
        for song in ("row", "dona", "caro"):
            a = sorted(d.glob(f"excerpts/straight/*_{song}_straight.wav"))
            b = sorted(d.glob(f"excerpts/vibrato/*_{song}_vibrato.wav"))
            if a and b:
                jobs.append((a[0], b[0]))
    with ProcessPoolExecutor(10) as ex:
        res = [r for r in ex.map(pair, jobs) if r]
    out = ROOT / "benchmarks" / "generated" / "real_doubles.json"
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(res), encoding="utf-8")
    sd = np.array([np.std(r["offset"]) for r in res])
    mad = np.array([1.4826 * np.median(np.abs(np.array(r["offset"]) - np.median(r["offset"]))) for r in res])
    step = np.array([np.median(np.abs(np.diff(r["offset"]))) for r in res])
    tim = np.array([1.4826 * np.median(np.abs(r["timing"])) for r in res if len(r["timing"]) >= 5])
    att = np.concatenate([np.abs(np.array(r["attack_b"]) - np.array(r["attack_a"])) for r in res])
    within = np.concatenate([r["within"] for r in res])
    q = lambda z: " / ".join(f"{np.nanpercentile(z, p):.1f}" for p in (10, 25, 50, 75, 90))
    print(f"{len(res)} pairs of takes, {sum(r['n'] for r in res)} notes  (percentiles 10/25/50/75/90)")
    print(f"pitch offset per note, SD in a pair:        {q(sd)} cents")
    print(f"  the same, robust (MAD):                   {q(mad)} cents")
    print(f"  change of the offset from note to note:   {q(step)} cents (median |step|)")
    print(f"attack against sustain, difference of takes: {q(att)} cents")
    print(f"slow movement inside a note, difference:    {q(within)} cents")
    print(f"timing after a local tempo fit (robust SD): {q(tim)} ms  (free tempo, no guide: not a studio double)")


if __name__ == "__main__":
    main()
