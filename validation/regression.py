"""Nothing of version 0.1 changed: every preset of v0.1.0 rendered by the v0.1.0 renderer and by the present one.

The presets are read from the git tag v0.1.0. Those without a doubler are rendered as they are; those with a doubler
with doubling engine 0.1, which is what a session or preset saved by v0.1.0 opens with. The two files must be
identical, sample for sample. Material: 4 s of voice and of stereo mix (validate_presets.py).

The frozen renderer is kept out of the repository (benchmarks/private/baseline_v0.1.0); to rebuild it, build
target zystereo_render at tag v0.1.0.

Usage: python validation/regression.py [--old path/to/v0.1.0/zystereo_render.exe] [--new path/to/zystereo_render.exe]
"""
from __future__ import annotations

import io
import json
import subprocess
import sys
import tarfile
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from scipy.io import wavfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import validate_presets as vp  # noqa: E402


def option(name: str, default: Path) -> Path:
    return Path(sys.argv[sys.argv.index(name) + 1]).resolve() if name in sys.argv else default


OLD = option("--old", ROOT / "benchmarks" / "private" / "baseline_v0.1.0" / "zystereo_render.exe")
NEW = option("--new", ROOT / "build" / "release" / "Tools" / "zystereo_render.exe")


def old_presets() -> list[dict]:
    archive = subprocess.run(["git", "-C", str(ROOT), "archive", "--format=tar", "v0.1.0", "presets/factory"], capture_output=True, check=True).stdout
    with tarfile.open(fileobj=io.BytesIO(archive)) as tar:
        return [json.loads(tar.extractfile(m).read().decode("utf-8")) for m in tar.getmembers() if m.name.endswith(".json")]


def main() -> int:
    presets = old_presets()
    with tempfile.TemporaryDirectory(prefix="zreg_") as tmp:
        tmp = Path(tmp)
        for m in ("voice", "mix"):
            wavfile.write(tmp / f"{m}.wav", vp.FS, vp.MATERIALS[m][:, : 4 * vp.FS].T.astype(np.float32))

        def compare(job):
            k, p, m = job
            settings = vp.to_render_settings(p["parameters"])
            doubles = p["parameters"].get("doublerOn") or p["parameters"].get("vocalOn")
            out = []
            for tag, exe, extra in (("old", OLD, []), ("new", NEW, ["--set", "doublingEngine=0"] if doubles else [])):
                w = tmp / f"{k}_{m}_{tag}.wav"
                subprocess.run([str(exe), "--in", str(tmp / f"{m}.wav"), "--out", str(w)] + settings + extra, check=True, capture_output=True)
                out.append(wavfile.read(w)[1])
                w.unlink()
            d = np.max(np.abs(out[0].astype(np.float64) - out[1])) if out[0].shape == out[1].shape else np.inf
            return p["name"], m, bool(doubles), d

        with ThreadPoolExecutor(11) as ex:
            res = list(ex.map(compare, [(k, p, m) for k, p in enumerate(presets) for m in ("voice", "mix")]))
    changed = [r for r in res if r[3] != 0.0]
    for name, m, doubles, d in changed:
        print(f"CHANGED  {name} ({m}{', doubler' if doubles else ''}): largest difference {d:.3g} ({20 * np.log10(d):.0f} dBFS)")
    n = sum(1 for r in res if r[2]) // 2
    print(f"{len(presets)} presets of v0.1.0 ({n} with a doubler, engine 0.1) on 2 materials: {len(res) - len(changed)} of {len(res)} renders identical, sample for sample")
    return 1 if changed else 0


if __name__ == "__main__":
    sys.exit(main())
