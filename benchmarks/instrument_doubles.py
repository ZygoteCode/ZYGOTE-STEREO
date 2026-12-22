"""The instrument doubler's splices, engine 0.1 against engine 0.2, on polyphonic material.

A doubler voice is a delayed, slightly detuned copy: away from its splices every short frame of it is a frame of
the source. For each 20 ms frame the best match in the source (normalised correlation over delays of 1-90 ms,
100 Hz - 3 kHz) is therefore close to 1; a splice between waveforms that do not fit lowers it and dents the
level. Reported: share of frames under 0.9, the 1 % worst correlation, and the level against the matched frame.

Usage: python benchmarks/instrument_doubles.py [--render path.exe]
"""
from __future__ import annotations

import subprocess
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import numpy as np
from scipy import signal

sys.path.insert(0, str(Path(__file__).resolve().parent))
import hostlib as h  # noqa: E402

FS = h.FS
EXE = Path(sys.argv[sys.argv.index("--render") + 1]) if "--render" in sys.argv else h.ROOT / "build/release/Tools/zystereo_render.exe"
OUT = h.GEN / "instruments"
SECONDS = 12


def string(freq, n, rng, decay=0.996, bright=0.5):
    """Karplus-Strong plucked string with a fractional period."""
    p = FS / freq
    k = int(p - 0.5)
    c = (1 - (p - 0.5 - k)) / (1 + (p - 0.5 - k))
    ex = signal.lfilter([1 - bright], [1, -bright], rng.uniform(-1, 1, k + 1))
    x = np.zeros(n)
    x[:k + 1] = ex
    b = np.zeros(k + 3)
    b[k], b[k + 1], b[k + 2] = c * 0.5, (1 + c) * 0.5, 0.5   # averaging loop filter times the all-pass numerator
    a = np.zeros(k + 3)
    a[0], a[1] = 1.0, c
    a[k:k + 3] -= decay * b[k:k + 3]
    return signal.lfilter([1.0, c], a, x)


def materials():
    n = SECONDS * FS
    rng = np.random.default_rng(8)
    t = np.arange(n) / FS
    chords = [[82.4, 123.5, 164.8, 207.7, 246.9, 329.6], [110.0, 164.8, 220.0, 277.2, 329.6], [98.0, 146.8, 196.0, 246.9, 392.0], [146.8, 220.0, 293.7, 370.0]]
    guitar = np.zeros(n)
    for i in range(SECONDS):
        for j, f in enumerate(chords[(i // 2) % 4]):
            a = int((i + 0.012 * j) * FS)
            guitar[a:] += string(f, n - a, rng) * 0.5
    ep = np.zeros(n)
    for i in range(0, SECONDS, 2):
        a = i * FS
        tt = t[:n - a]
        for f in chords[(i // 2) % 4][1:]:
            ep[a:] += np.sin(2 * np.pi * f * tt + 1.2 * np.exp(-3 * tt) * np.sin(2 * np.pi * f * tt * 1.003)) * np.exp(-1.1 * tt) * 0.2
    strings = np.zeros(n)
    for f in (196.0, 246.9, 293.7, 392.0):
        for k in range(3):
            vib = 2 ** ((8 * np.sin(2 * np.pi * (5.2 + 0.3 * k) * t + k) + 4 * (k - 1)) / 1200)
            ph = np.cumsum(f * vib) / FS + rng.uniform()
            strings += signal.sosfilt(signal.butter(2, 3500, fs=FS, output="sos"), 2 * (ph % 1) - 1) * 0.08
    out = {"guitar": guitar, "e-piano": ep, "strings": strings}
    for k, x in out.items():
        x = signal.sosfiltfilt(signal.butter(2, 60, "high", fs=FS, output="sos"), x)
        out[k] = x / np.max(np.abs(x)) * 0.5
    v = h.GEN / "doublers" / "voices" / "vd2_es.wav"
    if v.exists():
        out["voice"] = h.read(v)[0]
    return out


def measure(args):
    x, d = args
    sos = signal.butter(4, [100, 3000], "band", fs=FS, output="sos")
    x, d = signal.resample_poly(signal.sosfiltfilt(sos, x), 1, 4), signal.resample_poly(signal.sosfiltfilt(sos, d), 1, 4)
    fs = FS // 4
    w, lo, hi = int(0.020 * fs), int(0.001 * fs), int(0.090 * fs)
    r, g = [], []
    loud = 10 ** -4.5 * np.max(np.convolve(d * d, np.ones(w), "valid"))
    cs = np.r_[0.0, np.cumsum(x * x)]
    for a in range(fs, d.size - w, w // 2):
        s = d[a:a + w]
        e = np.dot(s, s)
        if e < loud:
            continue
        seg = x[a - hi:a - lo + w]
        c = np.correlate(seg, s, "valid")
        en = cs[a - hi + w:a - lo + w + 1] - cs[a - hi:a - lo + 1]
        q = c / np.sqrt(e * en + 1e-20)
        k = int(np.argmax(q))
        r.append(q[k])
        g.append(10 * np.log10(e / (en[k] + 1e-20)))
    r, g = np.array(r), np.array(g)
    g = g - np.median(g)
    return 100 * np.mean(r < 0.9), np.percentile(r, 1), 100 * np.mean(g < -1.5), np.std(g)


def render(job):
    name, engine, detune = job
    o = OUT / f"{name}_{engine}_{detune}.wav"
    st = {"doublerOn": 1, "doublerVoices": 1, "doublerMix": 1, "doublerSpread": 0, "doublerAttack": 0, "doublerHpf": 20, "voiceDetune1": detune,
          "voiceDelay1": 20, "doublingEngine": engine}
    subprocess.run([str(EXE), "--in", str(OUT / f"{name}.wav"), "--out", str(o)] + [a for k, y in st.items() for a in ("--set", f"{k}={y}")],
                   check=True, capture_output=True)
    x = h.read(OUT / f"{name}.wav")[0]
    return measure((x, h.read(o)[0] - x))


def main():
    m = materials()
    for k, x in m.items():
        h.write(OUT / f"{k}.wav", np.vstack([x, x]))
    jobs = [(k, e, c) for k in m for c in (-7, 14) for e in (0, 1)]
    with ProcessPoolExecutor(8) as ex:
        res = dict(zip(jobs, ex.map(render, jobs)))
    print(f"{'source, detune':20s}{'engine 0.1: r<0.9 %   worst 1 %   dips %   level SD':>52s}{'engine 0.2':>42s}")
    for k in m:
        for c in (-7, 14):
            f = lambda z: f"{z[0]:14.2f}{z[1]:12.3f}{z[2]:9.2f}{z[3]:9.2f} dB"
            print(f"{k + f', {c:+d} cents':20s}" + f(res[(k, 0, c)]) + "   " + f(res[(k, 1, c)]))
    a = np.array([res[(k, 0, c)] for k in m for c in (-7, 14)])
    b = np.array([res[(k, 1, c)] for k in m for c in (-7, 14)])
    print("mean                ", np.round(a.mean(axis=0), 3), np.round(b.mean(axis=0), 3))


if __name__ == "__main__":
    main()
