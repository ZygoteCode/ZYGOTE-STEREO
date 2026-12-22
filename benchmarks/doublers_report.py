"""Writes docs/benchmarks/DOUBLERS.md from the private results of doublers.py (products under anonymous labels).

Usage: python benchmarks/doublers_report.py      after   python benchmarks/doublers.py --set dev, --set dev2 and --set held
"""
from __future__ import annotations

import json
import sys
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[1]
PRIVATE = ROOT / "benchmarks" / "private"
NEW, OLD = "zy_v020", "zy_v010"      # keys of this version and of the previous one in doublers.json
SETTINGS = {"natural": "naturale", "tight": "stretto", "default": "default"}
COLS = [("latency", "latenza (camp.)", 0), ("cpu", "CPU (ms/s)", 1), ("delay_step_ms", "tempo nota→nota (ms)", 1), ("pitch_sd", "scarto per nota, DS (cents)", 1),
        ("pitch_step", "nota→nota (cents)", 1), ("attack_offset", "attacco (cents)", 1), ("vibrato_corr", "vibrato uguale", 2), ("rough_pct", "frame ruvidi (%)", 2),
        ("hnr_loss_p5", "HNR, 5 % peggiore (dB)", 1), ("dips_pct", "buchi (%)", 2), ("cons_rel_db", "consonanti (dB)", 1), ("mono_colour_db", "colore in mono (dB)", 1)]


def num(v: float, d: int) -> str:
    if not np.isfinite(v):
        return "–"
    return (f"{v:.{d}f}" if abs(v) >= 0.5 * 10 ** -d else f"{0:.{d}f}").replace(".", ",").replace("-", "−")


def main():
    products = json.loads((PRIVATE / "doublers.json").read_text(encoding="utf-8"))["products"]
    anon = {p["key"]: p["anon"] for p in products}
    single, ensembles = [p["key"] for p in products if not p.get("ensemble")], [p["key"] for p in products if p.get("ensemble")]
    load = lambda s: json.loads((PRIVATE / f"doublers_{s}.json").read_text(encoding="utf-8"))
    sets = {"held": load("held"), "dev": load("dev") + load("dev2")}

    def mean(rows, col):
        v = [r[col] for r in rows if r.get(col) is not None and np.isfinite(r[col])]
        return float(np.mean(v)) if v else float("nan")

    tables = {}
    for s, rows in sets.items():
        out = ["| | " + " | ".join(c[1] for c in COLS) + " |", "|---" * (len(COLS) + 1) + "|"]
        for key in single:
            for setting in dict.fromkeys(r["setting"] for r in rows if r["key"] == key):
                sel = [r for r in rows if r["key"] == key and r["setting"] == setting]
                out.append(f"| {anon[key]}, {SETTINGS.get(setting, setting)} | " + " | ".join(num(mean(sel, c), d) for c, _, d in COLS) + " |")
        tables[s] = "\n".join(out)
    choir = [r for r in sets["held"] if r["key"] in ensembles]
    voices = {s: len({r["voice"] for r in rows}) for s, rows in sets.items()}

    # Voice by voice: how often the present version is better than the previous one (natural).
    def wins(s, col, higher):
        a = {r["voice"]: r[col] for r in sets[s] if r["key"] == NEW and r["setting"] == "natural"}
        b = {r["voice"]: r[col] for r in sets[s] if r["key"] == OLD and r["setting"] == "natural"}
        k = [n for n in a if np.isfinite(a[n]) and np.isfinite(b[n])]
        return sum((a[n] > b[n]) == higher for n in k), len(k)

    lines = []
    for col, name, higher in (("pitch_step", "scarto d'altezza nota→nota", True), ("attack_offset", "attacco proprio", True), ("delay_step_ms", "tempo nota→nota", True),
                              ("vibrato_corr", "vibrato meno uguale alla guida", False), ("rough_pct", "meno frame ruvidi", False), ("cons_rel_db", "consonanti più basse", False)):
        w = [wins(s, col, higher) for s in ("held", "dev")]
        lines.append(f"- {name}: {w[0][0]} voci su {w[0][1]} (verifica), {w[1][0]} su {w[1][1]} (sviluppo);")
    text = f"""# Doubler vocali a confronto

> Generato da `benchmarks/doublers_report.py` dai risultati di `benchmarks/doublers.py`. I nomi dei prodotti restano
> privati. Sono misure oggettive: **nessun test d'ascolto alla cieca è stato fatto**, e una misura migliore non prova che
> un doppio piaccia di più.

## Come

Ogni prodotto riceve la stessa voce mono dallo stesso host VST3 offline (48 kHz, blocchi da 512) e produce **un solo
doppio**, isolato: le misure confrontano quel doppio con la voce guida, nota per nota. Impostazioni: *default* (quelle
del prodotto, un doppio) e *naturale* (i suoi controlli di variazione a metà corsa); per ZYGOTE STEREO gli stili *Natural
Double* e *Tight Double*. Voci reali cantate, 12 s ciascuna: {voices["dev"]} usate per mettere a punto il motore (*sviluppo*) e {voices["held"]} di altri
cantanti, misurate una volta sola a lavoro finito (*verifica*). Un primo gruppo di verifica (8 voci) aveva mostrato un
difetto, i respiri confusi con le code delle note; corretto quello, il gruppo è passato allo sviluppo e la verifica è
stata rifatta su cantanti nuovi.

| Misura | Che cosa dice |
|---|---|
| tempo nota→nota, scarto per nota, nota→nota, attacco | quanto il doppio è un'esecuzione: una copia ritardata ha zero ovunque |
| vibrato uguale | correlazione tra il vibrato del doppio e quello della guida (1 = clonato: suona come chorus) |
| frame ruvidi, HNR 5 % peggiore | rumore aggiunto dal motore dentro le note: giunzioni fuori fase, granularità. Periodicità del doppio contro la più bassa della guida entro ±20 ms; ruvido = oltre 10 dB persi (meno è meglio; più vicino a 0 è meglio) |
| buchi | quota di tempo con il livello oltre 2 dB sotto tutto ciò che la guida copre entro ±20 ms |
| consonanti | livello delle consonanti nel doppio rispetto alle vocali (più basso: meno "s" e "t" doppie) |
| colore in mono | scarto massimo per terzi d'ottava nel mix mono, doppio 6 dB sotto la guida |

## Voci di verifica ({voices["held"]})

{tables["held"]}

## Voci di sviluppo ({voices["dev"]})

{tables["dev"]}

Il prodotto B di default produce una copia identica alla guida. Il prodotto D è un ensemble (4 voci insieme, non separabili):
latenza {num(mean(choir, "latency"), 0)} campioni, CPU {num(mean(choir, "cpu"), 1)} ms/s, frame ruvidi {num(mean(choir, "rough_pct"), 0)} %; non è confrontabile sulle altre misure.

## Dalla 0.1.0 alla 0.2.0 (stile naturale)

{chr(10).join(lines)}

## Take vere, per riferimento

54 coppie di take dello stesso cantante (VocalSet, 1256 note, `benchmarks/real_doubles.py`; mediana, 10° e 90° percentile):
scarto per nota 27 cents (15–51), nota→nota 26 (13–55), attacco 44 (8–142), movimento lento dentro la nota 19 (8–42). Sono
take a tempo libero, senza guida in cuffia: chi si raddoppia ascoltandosi è più preciso. Il tempo non è misurabile per lo
stesso motivo. ZYGOTE STEREO resta volutamente sotto questi valori: la ricerca indica come preferiti scarti tenuti
piccoli e tollerati fino a circa 14 cents
([`doubling_science.md`](../../research/vocal_doubling/doubling_science.md) §1.2).

## Lettura

- **Latenza.** Zero per ZYGOTE STEREO e per il prodotto B; A e C ritardano tutta la traccia (67 e 27 ms a 48 kHz).
- **CPU.** La più bassa del gruppo: da 2,5 a 7 volte meno degli altri tre. È tempo di CPU del thread, misurato con la
  macchina occupata da altri lavori: vale il confronto tra le righe, non il valore assoluto.
- **Pulizia.** Sulle voci di verifica il motore 0.2 è quello con meno frame ruvidi, insieme alla copia identica di B. L'HNR
  peggiore è migliore di quello di A e B in posizione *naturale*; C e A di default fanno un po' meglio.
- **Esecuzione.** Ogni nota ha altezza, attacco, tempo e vibrato propri, con zero latenza. A e B, in posizione *naturale*,
  variano di più (17–31 cents di scarto) e pagano con più ruvidità; A di default è quasi una copia.
- **Consonanti.** Nessun altro prodotto le abbassa nel doppio.
- **Dove gli altri fanno meglio.** A di default ha il livello più uniforme e nessun buco (0,1–0,3 % per ZYGOTE STEREO, in parte
  voluti: sono le consonanti abbassate); in posizione *naturale* A e C staccano di più il vibrato dalla guida. ZYGOTE
  STEREO limita la differenza di vibrato a 40 cents, perché oltre lo spostatore muoverebbe le formanti in modo udibile.

## Strumenti (ZVDA)

`benchmarks/instrument_doubles.py`: il doubler per strumenti, motore 0.1 contro 0.2, su chitarra, piano elettrico, archi
e voce, detune −7 e +14 cents. Frame che non somigliano più alla sorgente (correlazione sotto 0,9): da 2,9 a 1,3 %;
frame con un buco oltre 1,5 dB: da 0,53 a 0,21 %. Nessun materiale peggiora.
"""
    (ROOT / "docs" / "benchmarks" / "DOUBLERS.md").write_text(text, encoding="utf-8", newline="\n")
    sys.stdout.reconfigure(encoding="utf-8")
    print(text[text.index("## Voci di verifica"):text.index("## Take vere")])


if __name__ == "__main__":
    main()
