"""Nothing of the earlier versions changed: every preset of v0.1.0, v0.2.0 and v0.3.0 rendered by the renderer of its version
and by the present one.

The presets are read from the git tags. For the first two versions the present renderer uses engine 0.2 (and doubling engine
0.1 for the presets of v0.1.0 with a doubler), which is what a session or preset saved by them opens with; those of v0.3.0 are
rendered as they are. The two files must be identical, sample for sample. Material: 4 s of voice and of stereo mix
(validate_presets.py).

The frozen renderers are kept out of the repository (benchmarks/private/baseline_<version>); to rebuild one, build target
zystereo_render at the version's tag.

Usage: python validation/regression.py [v0.1.0] [v0.2.0] [v0.3.0] [--new path/to/zystereo_render.exe]     (default: all versions)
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

VERSIONS = ("v0.1.0", "v0.2.0", "v0.3.0")
NEW = Path(sys.argv[sys.argv.index("--new") + 1]).resolve() if "--new" in sys.argv else ROOT / "build" / "release" / "Tools" / "zystereo_render.exe"


def baseline(version: str) -> Path:
    return ROOT / "benchmarks" / "private" / f"baseline_{version}"


def old_presets(version: str = "v0.1.0") -> list[dict]:
    archive = subprocess.run(["git", "-C", str(ROOT), "archive", "--format=tar", version, "presets/factory"], capture_output=True, check=True).stdout
    with tarfile.open(fileobj=io.BytesIO(archive)) as tar:
        return [json.loads(tar.extractfile(m).read().decode("utf-8")) for m in tar.getmembers() if m.name.endswith(".json")]


def doubles(p: dict) -> bool:
    return bool(p["parameters"].get("doublerOn") or p["parameters"].get("vocalOn"))


def main() -> int:
    versions = [v for v in VERSIONS if v in sys.argv] or list(VERSIONS)
    failed = 0
    with tempfile.TemporaryDirectory(prefix="zreg_") as tmp:
        tmp = Path(tmp)
        for m in ("voice", "mix"):
            wavfile.write(tmp / f"{m}.wav", vp.FS, vp.MATERIALS[m][:, : 4 * vp.FS].T.astype(np.float32))

        def compare(job):
            version, k, p, m = job
            settings = vp.to_render_settings(p["parameters"])
            present = (["--set", "engine=0"] if version in ("v0.1.0", "v0.2.0") else []) + (["--set", "doublingEngine=0"] if version == "v0.1.0" and doubles(p) else [])
            out = []
            for tag, exe, extra in (("old", baseline(version) / "zystereo_render.exe", []), ("new", NEW, present)):
                w = tmp / f"{version}_{k}_{m}_{tag}.wav"
                subprocess.run([str(exe), "--in", str(tmp / f"{m}.wav"), "--out", str(w)] + settings + extra, check=True, capture_output=True)
                out.append(wavfile.read(w)[1])
                w.unlink()
            d = np.max(np.abs(out[0].astype(np.float64) - out[1])) if out[0].shape == out[1].shape else np.inf
            return p["name"], m, doubles(p), d

        for version in versions:
            presets = old_presets(version)
            with ThreadPoolExecutor(int(sys.argv[sys.argv.index("--workers") + 1]) if "--workers" in sys.argv else 8) as ex:
                res = list(ex.map(compare, [(version, k, p, m) for k, p in enumerate(presets) for m in ("voice", "mix")]))
            changed = [r for r in res if r[3] != 0.0]
            for name, m, d2, d in changed[:20]:
                print(f"CHANGED  {version} {name} ({m}{', doubler' if d2 else ''}): largest difference {d:.3g} ({20 * np.log10(d):.0f} dBFS)")
            failed += len(changed)
            n = sum(1 for r in res if r[2]) // 2
            print(f"{len(presets)} presets of {version} ({n} with a doubler) on 2 materials: {len(res) - len(changed)} of {len(res)} renders identical, sample for sample", flush=True)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
