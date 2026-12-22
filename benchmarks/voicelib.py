"""Voice measures for the doubler comparison (numpy / scipy only).

f0 tracking (YIN with FFT difference function), note segmentation, note-by-note alignment, and the
measures of an isolated double against its lead. Definitions and reasons: docs/benchmarks/DOUBLERS.md.
"""
from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path

import numpy as np
from scipy import signal
from scipy.fft import next_fast_len
from scipy.io import wavfile
from scipy.ndimage import median_filter

FS = 48000
HOP_S = 0.005            # f0 and feature hop
F0_FS = 16000            # f0 analysis rate


# ------------------------------------------------------------------------------------------------ files
def load_mono(path: Path, start: float = 0.0, seconds: float | None = None) -> np.ndarray:
    """A mono voice at 48 kHz, float64, peak 0.5."""
    fs, x = wavfile.read(path)
    x = x.astype(np.float64) / (np.iinfo(x.dtype).max if np.issubdtype(x.dtype, np.integer) else 1.0)
    if x.ndim > 1:
        x = x.mean(axis=1)
    if seconds is not None:
        x = x[int(start * fs):int((start + seconds) * fs)]
    if fs != FS:
        g = np.gcd(int(fs), FS)
        x = signal.resample_poly(x, FS // g, int(fs) // g)
    return x / (np.max(np.abs(x)) + 1e-12) * 0.5


# ------------------------------------------------------------------------------------------------ f0
@dataclass
class Pitch:
    t: np.ndarray          # frame centres, s
    f0: np.ndarray         # Hz, nan where unvoiced
    periodicity: np.ndarray  # 1 - YIN minimum (0..1)


def yin(x: np.ndarray, lo: float = 70.0, hi: float = 1000.0, threshold: float = 0.15, window_s: float = 0.032) -> Pitch:
    """YIN (de Cheveigne and Kawahara 2002) at 16 kHz, 5 ms hop, parabolic interpolation of the minimum,
    then an octave check against the local median."""
    y = signal.resample_poly(x, 1, FS // F0_FS)
    w = int(window_s * F0_FS)
    lag_max, lag_min = int(np.ceil(F0_FS / lo)) + 2, max(2, int(np.floor(F0_FS / hi)) - 1)
    hop = int(HOP_S * F0_FS)
    pad = (w + lag_max) // 2
    yp = np.pad(y, (pad, pad + w + lag_max))
    n = y.size // hop
    idx = np.arange(n)[:, None] * hop + np.arange(w + lag_max)[None, :]
    fr = yp[idx]
    nfft = next_fast_len(w + lag_max + w)
    a = np.fft.rfft(fr[:, :w], nfft)
    b = np.fft.rfft(fr, nfft)
    acf = np.fft.irfft(np.conj(a) * b, nfft)[:, :lag_max]
    cs = np.concatenate([np.zeros((n, 1)), np.cumsum(fr ** 2, axis=1)], axis=1)
    e0 = cs[:, w][:, None]
    et = cs[:, w:w + lag_max] - cs[:, :lag_max]
    d = np.maximum(e0 + et - 2 * acf, 0.0)
    cum = np.cumsum(d[:, 1:], axis=1)
    cmnd = np.ones_like(d)
    cmnd[:, 1:] = d[:, 1:] * np.arange(1, lag_max)[None, :] / (cum + 1e-20)
    f0 = np.full(n, np.nan)
    per = np.zeros(n)
    level = 10 * np.log10(e0[:, 0] / w + 1e-12)
    loud = level > np.percentile(level, 95) - 40
    for i in range(n):
        c = cmnd[i]
        below = np.where(c[lag_min:lag_max - 1] < threshold)[0]
        if below.size:
            k = below[0] + lag_min
            while k + 1 < lag_max - 1 and c[k + 1] < c[k]:
                k += 1
        else:
            k = int(np.argmin(c[lag_min:lag_max - 1])) + lag_min
        per[i] = 1.0 - min(1.0, c[k])
        if loud[i] and c[k] < 0.3:
            p, q, r = d[i, k - 1], d[i, k], d[i, k + 1]
            den = p - 2 * q + r
            f0[i] = F0_FS / (k + (0.5 * (p - r) / den if den > 1e-20 else 0.0))
    # Octave slips against a 150 ms running median.
    v = np.where(np.isfinite(f0), np.log2(np.where(np.isfinite(f0), f0, 1.0)), np.nan)
    filled = _fill(v)
    med = median_filter(filled, 31)
    for shift in (1.0, -1.0):
        slip = np.abs(v - med - shift) < 0.2
        v[slip] -= shift
    v[np.abs(v - med) > 0.35] = np.nan
    return Pitch(np.arange(n) * HOP_S, 2.0 ** v, per)


def _fill(v: np.ndarray) -> np.ndarray:
    ok = np.isfinite(v)
    if not ok.any():
        return np.zeros_like(v)
    return np.interp(np.arange(v.size), np.where(ok)[0], v[ok])


def cents(a, b):
    return 1200.0 * np.log2(a / b)


# ------------------------------------------------------------------------------------------------ notes
def notes(p: Pitch, min_s: float = 0.12, split_cents: float = 70.0) -> list[tuple[int, int]]:
    """Voiced segments split at pitch changes: frame ranges [a, b). A note ends at an unvoiced gap of 30 ms or
    when the vibrato-free contour (180 ms median) leaves the note's running median by split_cents."""
    lf = 1200 * np.log2(np.where(np.isfinite(p.f0), p.f0, 1.0))
    ok = np.isfinite(p.f0)
    # close gaps shorter than 30 ms
    gap = signal.convolve(ok.astype(float), np.ones(7), "same") > 0
    voiced = signal.convolve((~gap).astype(float), np.ones(7), "same") < 0.5
    voiced &= gap
    out = []
    i, n = 0, ok.size
    while i < n:
        if not voiced[i]:
            i += 1
            continue
        j = i
        while j < n and voiced[j]:
            j += 1
        seg = _fill(np.where(ok[i:j], lf[i:j], np.nan))
        sm = median_filter(seg, 37, mode="nearest")
        a = 0
        off = 0
        for k in range(1, sm.size):
            ref = np.median(sm[max(a, k - 60):k])
            off = off + 1 if abs(sm[k] - ref) > split_cents else 0
            if off >= 8:
                if (k - 8 - a) * HOP_S >= min_s:
                    out.append((i + a, i + k - 8))
                a = k - 4
                off = 0
        if (sm.size - a) * HOP_S >= min_s:
            out.append((i + a, i + sm.size))
        i = j
    return out


# ------------------------------------------------------------------------------------------------ features
MEL_EDGES = np.array([80, 200, 350, 550, 800, 1150, 1650, 2350, 3300, 4600, 6500, 9500, 15000], float)


def band_envelopes(x: np.ndarray, hop_s: float = 0.001) -> np.ndarray:
    """Log energies (dB) of 12 bands, 1 ms hop, 32 ms Hann window: the features used for timing. The window
    covers more than two periods of the lowest voices: a shorter one follows the single glottal pulses and
    the delay search then slips by whole periods."""
    n, hop = 1536, int(hop_s * FS)
    m = x.size // hop
    y = np.pad(x, (n // 2, n))
    fr = np.lib.stride_tricks.sliding_window_view(y, n)[::hop][:m] * np.hanning(n)
    e = np.abs(np.fft.rfft(fr.astype(np.float32), 1536)) ** 2
    f = np.fft.rfftfreq(1536, 1 / FS)
    out = np.array([e[:, (f >= lo) & (f < hi)].sum(axis=1) for lo, hi in zip(MEL_EDGES[:-1], MEL_EDGES[1:])])
    return 10 * np.log10(out + np.max(out) * 1e-6)


def local_delay(ex: np.ndarray, ed: np.ndarray, centre_ms: int, half_ms: int = 120, lo_ms: int = -60, hi_ms: int = 180):
    """Delay (ms) of the double against the lead around centre_ms from their band envelopes, and the
    correlation at the peak. Positive: the double is late."""
    a, b = centre_ms - half_ms, centre_ms + half_ms
    if a + lo_ms < 0 or b + hi_ms >= ed.shape[1] or b >= ex.shape[1] or a < 0:
        return np.nan, 0.0
    ref = ex[:, a:b]
    ref = ref - ref.mean(axis=1, keepdims=True)
    nr = np.sqrt(np.sum(ref ** 2))
    if nr < 40.0:   # nothing moves here: no timing information
        return np.nan, 0.0
    seg = ed[:, a + lo_ms:b + hi_ms + 1]
    w = b - a
    cs = np.cumsum(np.pad(seg, ((0, 0), (1, 0))), axis=1)
    cq = np.cumsum(np.pad(seg ** 2, ((0, 0), (1, 0))), axis=1)
    m = hi_ms - lo_ms + 1
    var = (cq[:, w:w + m] - cq[:, :m]) - (cs[:, w:w + m] - cs[:, :m]) ** 2 / w
    num = np.zeros(m)
    for r_, s_ in zip(ref, seg):
        num += np.correlate(s_, r_, "valid")[:m]
    c = num / (nr * np.sqrt(np.maximum(var.sum(axis=0), 1e-9)) + 1e-9)
    k = int(np.argmax(c))
    frac = 0.0
    if 0 < k < c.size - 1:
        den = c[k - 1] - 2 * c[k] + c[k + 1]
        frac = 0.5 * (c[k - 1] - c[k + 1]) / den if abs(den) > 1e-12 else 0.0
    return lo_ms + k + frac, float(c[k])


def periodicity_track(x: np.ndarray, p: Pitch, cycles: float = 4.0) -> np.ndarray:
    """Normalised correlation of the signal with itself one period later, over `cycles` periods, per f0 frame
    (nan where unvoiced): 1 = perfectly periodic; splices, jumps and roughness lower it."""
    out = np.full(p.f0.size, np.nan)
    pad = int(0.08 * FS)
    y = np.pad(x, (pad, pad))
    for i in np.where(np.isfinite(p.f0))[0]:
        T = FS / p.f0[i]
        w = int(min(cycles * T, 0.045 * FS))
        a = int(p.t[i] * FS) + pad - (w + int(T)) // 2
        s0 = y[a:a + w]
        n0 = np.dot(s0, s0)
        if n0 < 1e-9:
            continue
        lo = int(T) - 2
        seg = y[a + lo:a + lo + w + 6]
        num = np.correlate(seg, s0, "valid")
        e = np.cumsum(np.r_[0.0, seg * seg])
        out[i] = np.max(num / np.sqrt(n0 * (e[w:w + num.size] - e[:num.size]) + 1e-20))
    return out


def hnr_db(r):
    r = np.clip(r, 1e-3, 0.99999)
    return 10 * np.log10(r / (1 - r))
