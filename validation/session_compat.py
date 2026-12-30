"""Sessions saved by the released plug-ins, 0.1.0, 0.2.0 and 0.3.0, opened by the present one: the audio must be identical.

For every preset of that version with a doubler, and a sample of the others: the released VST3 is set up through its own
parameters in the offline host and saves its state, as a DAW does. Then a fresh instance of the released VST3 and one of
the present VST3 each load that state and render 3 s of the same material. The two files must match sample for sample.
(Not compared: the instance whose controls were just turned. The voice doubler of 0.1 glides to new settings, so even
0.1 itself renders that one differently from the session it saves.)

The released bundles are kept out of the repository (benchmarks/private/baseline_<version>); they can be downloaded from the
release pages.

Usage: python validation/session_compat.py [v0.1.0] [v0.2.0] [v0.3.0] [--all]     (default: all versions)
"""
from __future__ import annotations

import json
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "benchmarks"))
sys.path.insert(0, str(ROOT / "validation"))
import hostlib as h  # noqa: E402
import regression as reg  # noqa: E402
import validate_presets as vp  # noqa: E402

NEW = ROOT / "build" / "release" / "Source" / "ZygoteStereo_artefacts" / "Release" / "VST3" / "ZYGOTE STEREO.vst3"
WORKERS = int(sys.argv[sys.argv.index("--workers") + 1]) if "--workers" in sys.argv else 6


def released(version: str) -> Path:
    return ROOT / "benchmarks" / "private" / f"baseline_{version}" / "ZYGOTE STEREO.vst3"


def parameter_names(version: str) -> dict[str, dict]:
    """Preset id -> the parameter as the host sees it. The VST3 gives names, the preset files ids: both lists are in
    the order of the layout, which the source defines."""
    out = subprocess.run([str(h.HOST), "--plugin", str(released(version)), "--params"], capture_output=True, text=True, encoding="utf-8").stdout
    return {p["name"]: p for p in json.loads(out)["parameters"]}


def names_by_id(version: str) -> dict[str, str]:
    import re
    src = subprocess.run(["git", "-C", str(ROOT), "show", f"{version}:Source/Parameters/ParameterLayout.cpp"], capture_output=True, text=True, encoding="utf-8").stdout
    ids = dict(re.findall(r'add(?:Float|Bool|Choice|Int) \(layout, id::(\w+), "([^"]+)"', src))
    for k in range(1, 9):
        ids.update({f"crossover{k}": f"Crossover {k}", f"bandWidth{k}": f"Band {k} Width", f"bandMid{k}": f"Band {k} Mid", f"bandSide{k}": f"Band {k} Side",
                    f"bandPan{k}": f"Band {k} Pan", f"bandSolo{k}": f"Band {k} Solo", f"bandMute{k}": f"Band {k} Mute", f"voiceLevel{k}": f"Voice {k} Level",
                    f"voicePan{k}": f"Voice {k} Pan", f"voiceDelay{k}": f"Voice {k} Delay", f"voiceDetune{k}": f"Voice {k} Detune"})
    return ids


def job_settings(params: dict, ids: dict[str, str], shown: dict[str, dict]) -> tuple[dict, dict]:
    values, texts = {}, {}
    for k, v in params.items():
        name = ids[k]
        if isinstance(v, bool):
            values[name] = 1.0 if v else 0.0
        elif isinstance(v, str):
            texts[name] = v
        else:
            percent = shown[name]["label"] == "%" or name in ("Balance", "Position") or name.endswith(" Pan")
            texts[name] = repr(round(v * 100.0, 6) if percent else v)
    return values, texts


def check(version: str) -> int:
    OLD = released(version)
    presets = reg.old_presets(version)
    doubles = [p for p in presets if p["parameters"].get("doublerOn") or p["parameters"].get("vocalOn")]
    others = [p for p in presets if p not in doubles]
    chosen = presets if "--all" in sys.argv else doubles + others[::6]
    ids, shown = names_by_id(version), parameter_names(version)
    with tempfile.TemporaryDirectory(prefix="zses_") as tmp:
        tmp = Path(tmp)
        x = vp.MATERIALS["mix"][:, : 3 * vp.FS]
        h.write(tmp / "in.wav", x)
        h.write(tmp / "short.wav", x[:, : vp.FS // 4])

        def batch(part):
            save, old, new = [], [], []
            for i, p in part:
                values, texts = job_settings(p["parameters"], ids, shown)
                save.append({"in": tmp / "short.wav", "out": tmp / f"{i}_set.wav", "set": values, "text": texts, "save": tmp / f"{i}.state"})
                old.append({"in": tmp / "in.wav", "out": tmp / f"{i}_old.wav", "state": tmp / f"{i}.state"})
                new.append({"in": tmp / "in.wav", "out": tmp / f"{i}_new.wav", "state": tmp / f"{i}.state"})
            made = h.run_jobs(str(OLD), "", save)
            assert all(j["ok"] for j in made["jobs"]), [j["error"] for j in made["jobs"] if not j["ok"]]
            a, b = h.run_jobs(str(OLD), "", old), h.run_jobs(str(NEW), "", new)
            res = []
            for (i, p), ja, jb in zip(part, a["jobs"], b["jobs"]):
                if not (ja["ok"] and jb["ok"]):
                    res.append((p["name"], np.inf, ja["error"] + jb["error"], 0.0))
                    continue
                ya, yb = h.read(tmp / f"{i}_old.wav"), h.read(tmp / f"{i}_new.wav")
                engine = " / ".join(next((q["text"] for q in jb["parameters"] if q["name"] == n), "?") for n in ("Engine", "Doubling Engine"))
                res.append((p["name"], float(np.max(np.abs(ya - yb))), engine, float(np.max(np.abs(ya - x)))))
            return res

        jobs = list(enumerate(chosen))
        with ThreadPoolExecutor(WORKERS) as ex:
            res = [r for part in ex.map(batch, [jobs[k::WORKERS] for k in range(WORKERS)]) for r in part]
    bad = [r for r in res if r[1] != 0.0]
    for name, d, note, _ in bad:
        print(f"CHANGED  {name}: largest difference {d:.3g} ({note})")
    idle = [r[0] for r in res if r[3] == 0.0]
    if idle:
        print(f"note: {len(idle)} presets leave this material untouched: {idle[:5]}")
    engines = {r[2] for r in res if r[1] == 0.0}
    print(f"{len(res)} sessions saved by {version} ({len(doubles)} with a doubler): {len(res) - len(bad)} open identical, sample for sample; "
          f"engine / doubling engine after loading: {sorted(engines)}", flush=True)
    return len(bad)


def main() -> int:
    versions = [v for v in reg.VERSIONS if v in sys.argv] or list(reg.VERSIONS)
    return 1 if sum(check(v) for v in versions) else 0


if __name__ == "__main__":
    sys.exit(main())
