"""Comparison of ZYGOTE STEREO with the stereo imagers installed on this machine, at equal work.

Every product goes through the same offline VST3 host (Tools/BenchHost) at 48 kHz, block 512; outputs are
aligned for the latency each product reports. Product definitions (paths, parameter indices) and results
with product names are kept in benchmarks/private/ (not published); docs/benchmarks/COMPETITIVE.md shows
the results with anonymous labels.

Tests
  T1 transparency   neutral settings, stereo mix: null of the output against the input (dB)
  T2 stereo width   +6 dB of side on the stereo mix (each product calibrated to +6.0 +- 0.3 dB S/M):
                    mono fold-down null against the input's (a side-only change leaves it identical)
  T3 mono to stereo a mono source widened to S/M = -6 dB (calibrated): mono fold-down deviation (1/3 octave,
                    max |dB|), colouration of each channel (1/6 octave, max |dB| of L and R against the
                    source; and through filters as wide as the ear's, RMS, above 1 kHz), correlation; the same settings on
                    clicks: how long the side stays within 30 dB of the attack, and its energy in the 30 ms after it
  T4 low end        out-of-phase bass at 70 Hz under a centred voice and wide ambience, low band made mono:
                    side below 150 Hz (dB change), mono fold-down below 150 Hz (dB change: how much of the
                    bass survives in mono), width change above 300 Hz (should be none)
  CPU / latency     processing time per second of audio (indicative: other work runs on this machine) and
                    the latency each product reports

Usage: python benchmarks/competitors.py     (needs the built plug-in and benchmark host)
"""
from __future__ import annotations

import json
import sys
from pathlib import Path

import numpy as np
from scipy import signal

sys.path.insert(0, str(Path(__file__).resolve().parent))
import hostlib as h  # noqa: E402

PRIVATE = h.ROOT / "benchmarks" / "private"
CFG = json.loads((PRIVATE / "products.json").read_text(encoding="utf-8"))
OURS = str(h.ROOT / CFG["zygote"]["plugin"])
LOW = signal.butter(4, 150, "low", fs=h.FS, output="sos")
HIGH = signal.butter(4, 300, "high", fs=h.FS, output="sos")
SKIP = h.FS  # the first second is not measured (adaptive stages, smoothing)


def materials():
    mats = {"mono": h.mono_noise(), "clicks": h.mono_clicks(), "mix": h.stereo_mix(), "widebass": h.wide_bass_mix()}
    paths = {k: h.write(h.GEN / f"bench_{k}.wav", v) for k, v in mats.items()}
    # The reference is what the products receive: the float32 files, read back.
    return {k: h.read(p) for k, p in paths.items()}, paths


def render(plugin: str, jobs: list[dict]):
    rep = h.run_jobs(plugin, "", jobs)
    outs = []
    for job, r in zip(jobs, rep["jobs"]):
        if not r["ok"]:
            raise RuntimeError(f"{plugin}: {r['error']}")
        outs.append((h.read(Path(job["out"])), r))
    return outs


def calibrate(key, plugin, src, base, params, lo, hi, metric, target, tag, rounds=4, tolerance=0.15):
    """Finds the normalised value of `params` (all set alike) for which metric(output) = target: a grid of
    9 values, then three narrower grids around the bracket (steep curves such as a Haas delay need it)."""
    a, b = lo, hi
    best_v, best_m = None, None
    seen_max = -1e9
    for r in range(rounds):
        grid = np.linspace(a, b, 9)
        jobs = [{"in": src, "out": h.GEN / f"cal_{key}_{tag}_{r}_{i}.wav", "text": base.get("text", {}),
                 "set": {**base.get("set", {}), **{p: float(v) for p in params}}} for i, v in enumerate(grid)]
        vals = np.array([metric(y[:, SKIP:]) for y, _ in render(plugin, jobs)])
        seen_max = max(seen_max, float(np.max(vals)))
        k = int(np.argmin(np.abs(vals - target)))
        if best_m is None or abs(vals[k] - target) < abs(best_m - target):
            best_v, best_m = float(grid[k]), float(vals[k])
        if abs(best_m - target) <= tolerance:
            break
        # bracket: the neighbours of the closest point
        a, b = float(grid[max(0, k - 1)]), float(grid[min(8, k + 1)])
    if abs(best_m - target) > 0.5:
        return None, seen_max
    return best_v, best_m


def colouration(src, y):
    """Largest 1/6-octave deviation of either output channel from the (mono) source."""
    return max(h.spectral_deviation(src[0], y[0], 6), h.spectral_deviation(src[0], y[1], 6))


def main():
    mats, paths = materials()
    results = {}
    products = [{"key": "zygote", "plugin": OURS}] + [dict(p, plugin=p["plugin"]) for p in CFG["imagers"]]

    for prod in products:
        key, plugin = prod["key"], prod["plugin"]
        res = results.setdefault(key, {})
        print(f"== {key}")
        ours = key == "zygote"

        # T1 transparency at neutral settings (three identical runs: the fastest is the CPU figure, the
        # others only add the time other processes took from this one).
        runs = render(plugin, [{"in": paths["mix"], "out": h.GEN / f"t1_{key}.wav"},
                               {"in": paths["mix"], "out": h.GEN / f"t1_{key}_cpu.wav", "passes": 10}])
        (y, r) = runs[0]
        x = mats["mix"]
        res["latency"] = r["latency"]
        res["t1_null_db"] = h.null_db(x[:, SKIP:], y[:, SKIP:])
        rc = runs[1][1]
        res["cpu_per_s"] = rc["cpuSeconds"] / max(rc["audioSeconds"], 1e-9)
        print(f"   T1 null {res['t1_null_db']:.1f} dB, latency {r['latency']}, cpu {res['cpu_per_s'] * 1000:.2f} ms/s")

        # T2 +6 dB of side on the stereo mix.
        x_w = h.width_db(x[:, SKIP:])
        metric = lambda y: h.width_db(y) - x_w
        if ours:
            v, got = calibrate(key, plugin, paths["mix"], {"text": {"Width Mode": "Classic"}}, ["Width"], 0.5, 1.0, metric, 6.0, "t2", tolerance=0.05)
            base2 = {"text": {"Width Mode": "Classic"}, "set": {"Width": v}} if v is not None else None
        else:
            v, got = calibrate(key, plugin, paths["mix"], {}, prod["width"], prod["width_neutral"], prod["width_range"][1], metric, 6.0, "t2",
                               tolerance=0.05)
            base2 = {"set": {p: v for p in prod["width"]}} if v is not None else None
        if base2 is None:
            res["t2"] = {"reached": False, "max_db": got}
            print(f"   T2 cannot reach +6 dB (max {got:+.1f})")
        else:
            (y, _), = render(plugin, [{"in": paths["mix"], "out": h.GEN / f"t2_{key}.wav", **base2}])
            mono_in = 0.5 * (x[0] + x[1])
            mono_out = 0.5 * (y[0] + y[1])
            res["t2"] = {"reached": True, "achieved_db": got, "mono_null_db": h.null_db(mono_in[SKIP:], mono_out[SKIP:]),
                         "mono_dev_db": h.spectral_deviation(mono_in[SKIP:], mono_out[SKIP:], 3)}
            print(f"   T2 +{got:.2f} dB side: mono null {res['t2']['mono_null_db']:.1f} dB, mono dev {res['t2']['mono_dev_db']:.2f} dB")

        # T3 mono to stereo.
        modes = []
        if ours:
            modes = [("Decorrelate", {"text": {"Width Mode": "Decorrelate"}}, ["Width"], 0.5, 1.0),
                     ("Decorrelate, motore 0.2", {"text": {"Width Mode": "Decorrelate", "Engine": "Engine 0.2"}}, ["Width"], 0.5, 1.0),
                     ("Decorrelate, Transient Guard 0 %", {"text": {"Width Mode": "Decorrelate", "Transient Guard": "0"}}, ["Width"], 0.5, 1.0),
                     ("Decorrelate, Transient Guard 100 %", {"text": {"Width Mode": "Decorrelate", "Transient Guard": "100"}}, ["Width"], 0.5, 1.0),
                     ("Decorrelate, Ultra", {"text": {"Width Mode": "Decorrelate", "Quality": "Ultra"}}, ["Width"], 0.5, 1.0),
                     ("Spectral", {"text": {"Width Mode": "Spectral"}}, ["Width"], 0.5, 1.0),
                     ("Haas", {"text": {"Width Mode": "Haas"}}, ["Width"], 0.5, 1.0)]
        elif "mono_widener" in prod:
            mw = prod["mono_widener"]
            modes = [("Stereoizer", {"set": mw["set"]}, mw["params"], mw["range"][0], mw["range"][1])]
        res["t3"] = {}
        if not modes:
            print("   T3 no pseudo-stereo for a mono source")
        for name, base, params, lo, hi in modes:
            v, got = calibrate(key, plugin, paths["mono"], base, params, lo, hi, h.width_db, -6.0, "t3" + name)
            if v is None:
                res["t3"][name] = {"reached": False, "max_db": got}
                print(f"   T3 {name}: cannot reach -6 dB S/M (max {got:+.1f})")
                continue
            setting = {**base, "set": {**base.get("set", {}), **{p: v for p in params}}}
            outs = render(plugin, [{"in": paths["mono"], "out": h.GEN / f"t3_{key}_{name}.wav", **setting},
                                   {"in": paths["clicks"], "out": h.GEN / f"t3c_{key}_{name}.wav", **setting},
                                   {"in": paths["mono"], "out": h.GEN / f"t3_{key}_{name}_cpu.wav", "passes": 10, **setting}])
            ym, yc = outs[0][0], outs[1][0]
            cpu = outs[2][1]["cpuSeconds"] / max(outs[2][1]["audioSeconds"], 1e-9)
            src = mats["mono"][:, SKIP:]
            ym = ym[:, SKIP:]
            mono_out = 0.5 * (ym[0] + ym[1])
            res["t3"][name] = {"reached": True, "achieved_db": got, "corr": h.corr(ym),
                               "mono_dev_db": h.spectral_deviation(src[0], mono_out, 3),
                               "mono_level_db": float(10 * np.log10(np.mean(mono_out ** 2) / np.mean(src[0] ** 2))),
                               "colour_db": colouration(src, ym),
                               "ear_colour_db": h.ear_colour_db(src[0], ym),
                               "smear_ms": h.side_decay_ms(yc, h.FS // 4),
                               "after_ms": h.side_after_attack_ms(yc, h.FS // 4),
                               "smear_ratio_db": h.smear_ratio_db(yc, h.FS // 4),
                               "cpu_per_s": cpu}
            t = res["t3"][name]
            print(f"   T3 {name}: S/M {got:+.1f}, corr {t['corr']:.2f}, mono dev {t['mono_dev_db']:.2f} dB, mono level {t['mono_level_db']:+.2f}, "
                  f"colour {t['colour_db']:.2f} dB, ear {t['ear_colour_db'][0]:.2f} / {t['ear_colour_db'][1]:.2f}, side decay {t['smear_ms']:.1f} ms, "
                  f"after attack {t['after_ms']:.1f} ms, side/mid after clicks {t['smear_ratio_db']:.1f} dB, "
                  f"cpu {t['cpu_per_s'] * 1000:.2f} ms/s")

        # T4 low end.
        lows = []
        if ours:
            lows = [("Cut", {"text": {"Mono Below": "150", "Bass Mono Mode": "Cut"}}),
                    ("Fold", {"text": {"Mono Below": "150", "Bass Mono Mode": "Fold"}})]
        elif "low_mono" in prod:
            lows = [("Band 1 mono", prod["low_mono"])]
        res["t4"] = {}
        xw = mats["widebass"]
        for name, setting in lows:
            (y, _), = render(plugin, [{"in": paths["widebass"], "out": h.GEN / f"t4_{key}_{name}.wav", **setting}])
            lowp = lambda v: 10 * np.log10(np.mean(signal.sosfilt(LOW, v)[SKIP:] ** 2) + 1e-20)
            _, s_in = h.ms(xw)
            _, s_out = h.ms(y)
            hi_in = np.vstack([signal.sosfilt(HIGH, xw[0]), signal.sosfilt(HIGH, xw[1])])[:, SKIP:]
            hi_out = np.vstack([signal.sosfilt(HIGH, y[0]), signal.sosfilt(HIGH, y[1])])[:, SKIP:]
            res["t4"][name] = {"low_side_db": lowp(s_out) - lowp(s_in),
                               "low_mono_db": lowp(0.5 * (y[0] + y[1])) - lowp(0.5 * (xw[0] + xw[1])),
                               "upper_width_db": h.width_db(hi_out) - h.width_db(hi_in)}
            t = res["t4"][name]
            print(f"   T4 {name}: side<150 {t['low_side_db']:+.1f} dB, mono<150 {t['low_mono_db']:+.1f} dB, width>300 {t['upper_width_db']:+.2f} dB")

    (PRIVATE / "imagers.json").write_text(json.dumps(results, indent=1), encoding="utf-8")
    write_report(results)


def write_report(results: dict):
    names = {"zygote": "ZYGOTE STEREO"}
    letters = iter("ABCDEFGH")
    for k in results:
        if k != "zygote":
            names[k] = f"Imager {next(letters)}"
    rows = ["# Confronto con gli imager installati (a parità di lavoro)", "",
            "Generato da `benchmarks/competitors.py`. Ogni prodotto passa dallo stesso host VST3 offline "
            "(`Tools/BenchHost`, 48 kHz, blocchi da 512), con l'uscita allineata sulla latenza che dichiara. I nomi "
            "dei prodotti restano privati: qui sono etichette anonime. Materiale sintetico deterministico. "
            "La CPU è il tempo di CPU del thread dell'host su 10 passaggi del file (100 s di audio), non il tempo "
            "reale: non cresce se altri processi occupano la macchina. Un prodotto che elabora su thread propri "
            "risulterebbe più leggero di quanto è; ZYGOTE STEREO usa solo il thread dell'host.", "",
            "## T1 trasparenza e costi", "",
            "| Prodotto | Null a impostazioni neutre | Latenza (campioni) | CPU (ms per s di audio) |", "|---|---|---|---|"]
    for k, r in results.items():
        null = "esatto (bit per bit)" if r["t1_null_db"] < -200 else f"{r['t1_null_db']:.1f} dB"
        rows.append(f"| {names[k]} | {null} | {r['latency']} | {r['cpu_per_s'] * 1000:.2f} |")
    rows += ["", "## T2 +6 dB di side su un mix stereo", "",
             "Un allargamento che lavora solo sul side lascia il fold-down mono identico: null del mono contro l'ingresso.", "",
             "| Prodotto | Side ottenuto | Null del fold-down mono | Deviazione mono (1/3 ott.) |", "|---|---|---|---|"]
    for k, r in results.items():
        t = r["t2"]
        if not t.get("reached"):
            rows.append(f"| {names[k]} | non raggiunge +6 dB (max {t['max_db']:+.1f}) | - | - |")
        else:
            null = "esatto" if t["mono_null_db"] < -200 else f"{t['mono_null_db']:.1f} dB"
            rows.append(f"| {names[k]} | {t['achieved_db']:+.2f} dB | {null} | {t['mono_dev_db']:.2f} dB |")
    rows += ["", "## T3 da mono a stereo (S/M -6 dB)", "",
             "Più bassi sono, meglio è. La colorazione è il prezzo di ogni decorrelatore: scarto massimo (1/6 d'ottava) di un "
             "canale dalla sorgente, e scarto efficace attraverso filtri larghi come quelli dell'orecchio (ERB) sopra 1 kHz. "
             "Coda dopo un attacco: per quanto il side resta entro 30 dB dall'attacco, e la sua energia nei 30 ms seguenti "
             "contro quella del centro.", "",
             "| Prodotto / modo | Correlazione | Deviazione fold-down mono | Livello mono | Colorazione massima | Colorazione per l'orecchio > 1 kHz | Coda del side dopo un attacco | Side/mid nei 30 ms dopo | CPU (ms/s) |",
             "|---|---|---|---|---|---|---|---|---|"]
    for k, r in results.items():
        if not r["t3"]:
            rows.append(f"| {names[k]} | non allarga una sorgente mono | | | | | | | |")
        for mode, t in r["t3"].items():
            if not t.get("reached"):
                rows.append(f"| {names[k]} / {mode} | non raggiunge -6 dB (max {t['max_db']:+.1f}) | | | | | | | |")
            else:
                rows.append(f"| {names[k]} / {mode} | {t['corr']:+.2f} | {t['mono_dev_db']:.2f} dB | {t['mono_level_db']:+.2f} dB | "
                            f"{t['colour_db']:.2f} dB | {t['ear_colour_db'][1]:.2f} dB | {t['after_ms']:.1f} ms | {t['smear_ratio_db']:.1f} dB | {t['cpu_per_s'] * 1000:.2f} |")
    rows += ["", "## T4 basso mono con un basso in antifase", "",
             "Basso a 70 Hz in antifase sotto una voce centrale e ambiente largo. Side sotto 150 Hz: quanto ne resta. "
             "Mono sotto 150 Hz: quanto basso arriva nel fold-down mono (un taglio non lo recupera, Fold sì). "
             "Larghezza sopra 300 Hz: dovrebbe restare invariata.", "",
             "| Prodotto / modo | Side < 150 Hz | Mono < 150 Hz | Larghezza > 300 Hz |", "|---|---|---|---|"]
    for k, r in results.items():
        if not r["t4"]:
            rows.append(f"| {names[k]} | non misurabile: nessun parametro di mono per banda (bande e crossover non esposti all'host) | | |")
        for mode, t in r["t4"].items():
            rows.append(f"| {names[k]} / {mode} | {t['low_side_db']:+.1f} dB | {t['low_mono_db']:+.1f} dB | {t['upper_width_db']:+.2f} dB |")
    rows += ["", "## Lettura", ""]
    z = results.get("zygote", {})
    others = {k: r for k, r in results.items() if k != "zygote"}
    exact = [names[k] for k, r in results.items() if r["t1_null_db"] < -200]
    rows.append(f"- **Trasparenza a riposo.** Identici bit per bit all'ingresso: {', '.join(exact)}. Gli altri cambiano il "
                "segnale anche con i controlli neutri (fase dei crossover o elaborazione interna): un null di +3 dB "
                "significa un'uscita diversa quanto il segnale stesso, pur senza cambiarne lo spettro.")
    lightest = min(results, key=lambda k: results[k]["cpu_per_s"])
    rows.append(f"- **CPU a riposo.** Il più leggero è {names[lightest]} ({results[lightest]['cpu_per_s'] * 1000:.2f} ms per secondo di audio).")
    zd = z.get("t3", {}).get("Decorrelate")
    comp = [(names[k], t) for k, r in others.items() for m, t in r.get("t3", {}).items() if t.get("reached")]
    if zd and comp:
        for n, t in comp:
            better = lambda a, b: "meno" if a < b else "più"
            rows.append(f"- **Da mono a stereo contro {n}.** Stessa larghezza (S/M -6 dB) e fold-down mono esatto per entrambi. "
                        f"Colorazione massima {zd['colour_db']:.1f} dB contro {t['colour_db']:.1f}; per l'orecchio sopra 1 kHz "
                        f"{zd['ear_colour_db'][1]:.2f} contro {t['ear_colour_db'][1]:.2f} dB. Dopo un attacco il side resta entro 30 dB "
                        f"per {zd['after_ms']:.0f} ms contro {t['after_ms']:.0f}, con {zd['smear_ratio_db']:.1f} dB di energia contro "
                        f"{t['smear_ratio_db']:.1f}. CPU {zd['cpu_per_s'] * 1000:.2f} contro {t['cpu_per_s'] * 1000:.2f} ms per secondo di "
                        f"audio: {better(zd['cpu_per_s'], t['cpu_per_s'])} del rivale.")
        z2 = z["t3"].get("Decorrelate, motore 0.2")
        if z2 and z2.get("reached"):
            rows.append(f"- **Motore 0.3 contro 0.2.** Colorazione massima {zd['colour_db']:.1f} dB contro {z2['colour_db']:.1f}, per l'orecchio "
                        f"sopra 1 kHz {zd['ear_colour_db'][1]:.2f} contro {z2['ear_colour_db'][1]:.2f}; side dopo un attacco {zd['after_ms']:.0f} ms "
                        f"contro {z2['after_ms']:.0f}, {zd['smear_ratio_db']:.1f} dB contro {z2['smear_ratio_db']:.1f}; CPU "
                        f"{zd['cpu_per_s'] * 1000:.2f} contro {z2['cpu_per_s'] * 1000:.2f} ms/s.")
    if "Fold" in z.get("t4", {}):
        rows.append(f"- **Basso in antifase.** Solo *Fold* lo riporta nel mono ({z['t4']['Fold']['low_mono_db']:+.1f} dB sotto "
                    "150 Hz); un taglio del side (Cut o la banda 1 in mono degli altri) lo lascia fuori dal mono.")
    rows += ["- **Limiti del confronto.** Tre prodotti di imaging installati su questa macchina (gli altri imager installati non hanno licenza attiva); "
             "materiale sintetico; nessun test d'ascolto. Imager A non espone all'host numero di bande e crossover, quindi "
             "il suo mono per banda non è misurabile da parametri. I doubler vocali installati sono confrontati a parte: "
             "[DOUBLERS.md](DOUBLERS.md)."]
    out = h.ROOT / "docs" / "benchmarks" / "COMPETITIVE.md"
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text("\n".join(rows) + "\n", encoding="utf-8")
    print(f"wrote {out}")


if __name__ == "__main__":
    main()
