"""Helpers for the comparisons at equal settings: test materials, the offline VST3 host, measures.

Every product (ZYGOTE STEREO included) is loaded by the same host (Tools/BenchHost), at 48 kHz, block 512,
and its output is aligned for the latency it reports. Product definitions with names live in
benchmarks/private/products.json (not published); results with names in benchmarks/private/.
"""
from __future__ import annotations

import json
import subprocess
import tempfile
from pathlib import Path

import numpy as np
from scipy import signal
from scipy.io import wavfile

ROOT = Path(__file__).resolve().parents[1]
HOST = ROOT / "build" / "release" / "Tools" / "zystereo_bench_host.exe"
GEN = ROOT / "benchmarks" / "generated"
FS = 48000


def write(path: Path, x: np.ndarray) -> Path:
    path.parent.mkdir(parents=True, exist_ok=True)
    wavfile.write(path, FS, np.asarray(x, dtype=np.float32).T)
    return path


def read(path: Path) -> np.ndarray:
    _, y = wavfile.read(path)
    return y.T.astype(np.float64)


def run_jobs(plugin: str, name: str, jobs: list[dict], timeout: float = 900.0) -> dict:
    """jobs: [{"in": path, "out": path, "set": {param: normalised}, "text": {param: text}}]. Returns the host report."""
    with tempfile.TemporaryDirectory(prefix="zbench_") as tmp:
        spec = Path(tmp) / "jobs.json"
        report = Path(tmp) / "report.json"
        spec.write_text(json.dumps({"sampleRate": FS, "block": 512, "warmup": 0.5,
                                    "jobs": [{k: (str(v) if isinstance(v, Path) else v) for k, v in j.items()} for j in jobs]}), encoding="utf-8")
        args = [str(HOST), "--plugin", plugin, "--jobs", str(spec), "--report", str(report)]
        if name:
            args[3:3] = ["--name", name]
        done = subprocess.run(args, capture_output=True, text=True, timeout=timeout)
        if not report.exists():
            raise RuntimeError(f"host failed for {plugin}: {done.stderr[-2000:]}")
        return json.loads(report.read_text(encoding="utf-8"))


# ------------------------------------------------------------------------------------------------ materials
def pink(n: int, seed: int) -> np.ndarray:
    rng = np.random.default_rng(seed)
    w = rng.normal(size=n)
    b, a = [0.049922035, -0.095993537, 0.050612699, -0.004408786], [1, -2.494956002, 2.017265875, -0.522189400]
    return signal.lfilter(b, a, w)


def norm(x: np.ndarray, peak: float = 0.5) -> np.ndarray:
    return x / np.max(np.abs(x)) * peak


def mono_noise(seconds: float = 10.0) -> np.ndarray:
    x = norm(pink(int(seconds * FS), 11), 0.4)
    return np.vstack([x, x])


def mono_clicks(seconds: float = 10.0) -> np.ndarray:
    n = int(seconds * FS)
    x = np.zeros(n)
    x[::FS // 4] = 0.5
    x += 0.002 * pink(n, 12)     # a faint bed so adaptive processors see signal
    return np.vstack([x, x])


def stereo_mix(seconds: float = 10.0) -> np.ndarray:
    import sys
    sys.path.insert(0, str(ROOT / "validation"))
    import validate_presets as vp  # noqa: E402
    m = vp.material_mix()
    n = int(seconds * FS)
    return m[:, :n] if m.shape[1] >= n else np.pad(m, ((0, 0), (0, n - m.shape[1])))


def wide_bass_mix(seconds: float = 10.0) -> np.ndarray:
    import sys
    sys.path.insert(0, str(ROOT / "validation"))
    import validate_presets as vp  # noqa: E402
    m = vp.material_wide()
    n = int(seconds * FS)
    return m[:, :n]


# ------------------------------------------------------------------------------------------------ measures
def ms(x):
    return (x[0] + x[1]) / np.sqrt(2), (x[0] - x[1]) / np.sqrt(2)


def width_db(x) -> float:
    m, s = ms(x)
    return float(10 * np.log10((np.mean(s ** 2) + 1e-20) / (np.mean(m ** 2) + 1e-20)))


def corr(x) -> float:
    return float(np.sum(x[0] * x[1]) / np.sqrt(np.sum(x[0] ** 2) * np.sum(x[1] ** 2) + 1e-30))


def band_levels(v, fraction: int = 3, lo: float = 50.0, hi: float = 16000.0):
    f, p = signal.welch(v, FS, nperseg=16384)
    centres = 1000.0 * 2.0 ** (np.arange(-60, 61) / fraction)
    out = []
    for c in centres:
        if lo <= c <= hi:
            sel = (f >= c / 2 ** (0.5 / fraction)) & (f < c * 2 ** (0.5 / fraction))
            if np.any(sel):
                out.append(10 * np.log10(np.sum(p[sel]) + 1e-30))
    return np.array(out)


def spectral_deviation(ref, out, fraction: int = 3) -> float:
    """Largest |dB| deviation of out from ref over 1/fraction-octave bands, after removing the overall gain."""
    d = band_levels(out, fraction) - band_levels(ref, fraction)
    return float(np.max(np.abs(d - np.median(d))))


def null_db(ref, out) -> float:
    e = out - ref
    return float(10 * np.log10((np.mean(e ** 2) + 1e-30) / (np.mean(ref ** 2) + 1e-30)))


def smear_ratio_db(y, period: int, window_ms: float = 30.0) -> float:
    """Clicks every `period` samples: energy of the side in the window_ms after each click, relative to the
    energy of the mid in the same window (dB). How much decorrelated "tail" an attack gets, whatever its
    shape: lower is better."""
    m, s = ms(y)
    w = int(window_ms * 1.0e-3 * FS)
    es, em = 0.0, 0.0
    for start in range(period * 4, s.size - period, period):
        k = start + int(np.argmax(np.abs(m[start:start + period // 4])))
        es += float(np.sum(s[k:k + w] ** 2))
        em += float(np.sum(m[k:k + w] ** 2))
    return float(10 * np.log10((es + 1e-30) / (em + 1e-30)))


def side_decay_ms(y, period: int, threshold_db: float = -30.0) -> float:
    """Clicks every `period` samples: mean time for the side energy after a click to fall below
    threshold_db relative to its peak (1 ms windows)."""
    _, s = ms(y)
    w = int(0.001 * FS)
    times = []
    for start in range(period * 4, s.size - period, period):
        seg = s[start:start + period]
        e = np.array([np.sum(seg[i:i + w] ** 2) for i in range(0, period - w, w)])
        if e.max() <= 1e-12:
            continue
        rel = 10 * np.log10(e / e.max() + 1e-30)
        k = int(np.argmax(e))
        after = np.where(rel[k:] < threshold_db)[0]
        times.append((after[0] if after.size else rel.size - k) * 1.0)
    return float(np.mean(times)) if times else 0.0


def side_after_attack_ms(y, period: int, threshold_db: float = -30.0) -> float:
    """Clicks every `period` samples: how long after a click the side is still within threshold_db of the click itself
    (energy in 1 ms windows, against the mid's energy in the 2 ms of the click). 0: the attack never gets a side that loud.
    side_decay_ms() measures the shape of the tail against its own peak; this one says when it is out of the way."""
    m, s = ms(y)
    w = int(0.001 * FS)
    times = []
    for start in range(period * 4, s.size - period, period):
        k = start + int(np.argmax(np.abs(m[start:start + period // 4])))
        click = float(np.sum(m[max(0, k - w):k + w] ** 2))
        e = np.array([np.sum(s[k + i * w:k + (i + 1) * w] ** 2) for i in range(60)])
        loud = np.where(10 * np.log10(e / (click + 1e-30) + 1e-30) > threshold_db)[0]
        times.append(float(loud[-1] + 1) if loud.size else 0.0)
    return float(np.mean(times)) if times else 0.0


def ear_colour_db(src, y, lo: float = 200.0, hi: float = 10000.0) -> tuple[float, float]:
    """Colour as the ear resolves it: level of a channel against its source through filters one ERB wide, a quarter of an
    octave apart, overall gain removed; RMS over the bands of both channels, over the whole range and above 1 kHz (dB)."""
    f = lo * 2.0 ** np.arange(0, np.log2(hi / lo), 0.25)
    nf = np.fft.rfftfreq(src.size, 1.0 / FS)
    S = np.abs(np.fft.rfft(src)) ** 2
    out = []
    for c in np.atleast_2d(y):
        Y = np.abs(np.fft.rfft(c)) ** 2
        d = []
        for c0 in f:
            erb = 24.7 * (4.37e-3 * c0 + 1.0)
            w = (1.0 + (1.019 ** -1 * (nf - c0) / erb) ** 2) ** -4   # fourth-order gammatone
            d.append(10 * np.log10(np.sum(w * Y) / np.sum(w * S)))
        d = np.array(d)
        out.append(d - np.median(d))
    out = np.array(out)
    return float(np.sqrt(np.mean(out ** 2))), float(np.sqrt(np.mean(out[:, f > 1000.0] ** 2)))
