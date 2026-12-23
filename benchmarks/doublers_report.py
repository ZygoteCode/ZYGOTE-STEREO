"""Writes docs/benchmarks/DOUBLERS.md from the private results of doublers.py (products under anonymous labels).

Usage: python benchmarks/doublers_report.py      after   python benchmarks/doublers.py --set dev, dev2, held and held3
"""
from __future__ import annotations

import json
import sys
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[1]
PRIVATE = ROOT / "benchmarks" / "private"
NEW, OLD = "zy_v030", "zy_v020"      # keys of this version and of the previous one in doublers.json
SETTINGS = {"natural": "naturale", "tight": "stretto", "default": "default"}
COLS = [("latency", "latenza (camp.)", 0), ("cpu", "CPU (ms/s)", 1), ("delay_step_ms", "tempo nota→nota (ms)", 1), ("pitch_sd", "scarto per nota, DS (cents)", 1),
        ("pitch_step", "nota→nota (cents)", 1), ("attack_offset", "attacco (cents)", 1), ("vibrato_corr", "vibrato uguale", 2), ("rough_pct", "frame ruvidi (%)", 2),
        ("hnr_loss_p5", "HNR, 5 % peggiore (dB)", 1), ("env_sd", "livello, DS (dB)", 2), ("dips_pct", "buchi (%)", 2), ("cons_rel_db", "consonanti (dB)", 1), ("mono_colour_db", "colore in mono (dB)", 1)]


def num(v: float, d: int) -> str:
    if not np.isfinite(v):
        return "–"
    return (f"{v:.{d}f}" if abs(v) >= 0.5 * 10 ** -d else f"{0:.{d}f}").replace(".", ",").replace("-", "−")


def main():
    products = json.loads((PRIVATE / "doublers.json").read_text(encoding="utf-8"))["products"]
    anon = {p["key"]: p["anon"] for p in products}
    single, ensembles = [p["key"] for p in products if not p.get("ensemble")], [p["key"] for p in products if p.get("ensemble")]
    load = lambda s: json.loads((PRIVATE / f"doublers_{s}.json").read_text(encoding="utf-8"))
    sets = {"held": load("held3"), "dev": load("dev") + load("dev2") + load("held")}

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
    for col, name, higher in (("vibrato_corr", "vibrato meno uguale alla guida", False), ("env_sd", "livello più uniforme", False), ("dips_pct", "meno buchi", False),
                              ("pitch_step", "scarto d'altezza nota→nota più grande", True), ("attack_offset", "attacco più proprio", True), ("rough_pct", "meno frame ruvidi", False)):
        w = [wins(s, col, higher) for s in ("held", "dev")]
        lines.append(f"- {name}: {w[0][0]} voci su {w[0][1]} (verifica), {w[1][0]} su {w[1][1]} (le altre);")
    text = f"""# Doubler vocali a confronto

> Generato da `benchmarks/doublers_report.py` dai risultati di `benchmarks/doublers.py`. I nomi dei prodotti restano
> privati. Sono misure oggettive: **nessun test d'ascolto alla cieca è stato fatto**, e una misura migliore non prova che
> un doppio piaccia di più.

## Come

Ogni prodotto riceve la stessa voce mono dallo stesso host VST3 offline (48 kHz, blocchi da 512) e produce **un solo
doppio**, isolato: le misure confrontano quel doppio con la voce guida, nota per nota. Impostazioni: *default* (quelle
del prodotto, un doppio) e *naturale* (i suoi controlli di variazione a metà corsa); per ZYGOTE STEREO gli stili *Natural
Double* e *Tight Double*. Voci reali cantate, 12 s ciascuna. *Verifica*: {voices["held"]} cantanti mai usati prima, misurati una volta sola a
lavoro finito. *Altre voci*: {voices["dev"]}, di cui 16 usate per mettere a punto i motori 0.2 e 0.3 e 8 che erano state la verifica
della 0.2.0. Nessun cantante sta in due gruppi.

| Misura | Che cosa dice |
|---|---|
| tempo nota→nota, scarto per nota, nota→nota, attacco | quanto il doppio è un'esecuzione: una copia ritardata ha zero ovunque |
| vibrato uguale | correlazione tra il vibrato del doppio e quello della guida (1 = clonato: suona come chorus) |
| frame ruvidi, HNR 5 % peggiore | rumore aggiunto dal motore dentro le note: giunzioni fuori fase, granularità. Periodicità del doppio contro la più bassa della guida entro ±20 ms; ruvido = oltre 10 dB persi (meno è meglio; più vicino a 0 è meglio) |
| livello, DS; buchi | quanto il livello del doppio esce da tutto ciò che la guida copre entro ±20 ms: deviazione standard, e quota di tempo oltre 2 dB sotto |
| consonanti | livello delle consonanti nel doppio rispetto alle vocali (più basso: meno "s" e "t" doppie) |
| colore in mono | scarto massimo per terzi d'ottava nel mix mono, doppio 6 dB sotto la guida |

## Voci di verifica ({voices["held"]})

{tables["held"]}

## Altre voci ({voices["dev"]})

{tables["dev"]}

Il prodotto B di default produce una copia identica alla guida. Il prodotto D è un ensemble (4 voci insieme, non separabili):
latenza {num(mean(choir, "latency"), 0)} campioni, CPU {num(mean(choir, "cpu"), 1)} ms/s, frame ruvidi {num(mean(choir, "rough_pct"), 0)} %; non è confrontabile sulle altre misure.

## Dalla 0.2.0 alla 0.3.0 (stile naturale), voce per voce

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
- **Vibrato.** Era il punto debole della 0.2: il doppio restava legato a quello della guida. Il motore 0.3 toglie dal doppio
  quasi tutto il movimento della guida (vibrato, tremolio, piccoli scivolamenti) e ne mette uno suo della stessa ampiezza. Ora
  sta dove stanno A e C in posizione *naturale*, e più lontano di B.
- **Livello.** Più uniforme di prima e, tra i doppi con la variazione accesa, il più uniforme di tutti, con meno buchi. Il
  passa-alto dei doppi toglieva la fondamentale alle note basse, e con lei fino a 3 dB: ora vengono recuperati.
- **Esecuzione.** Ogni nota ha altezza, attacco, tempo e vibrato propri. A e B, in posizione *naturale*, spostano le note di più
  (A 17, B 36 cents di scarto) e pagano con più ruvidità; A di default è quasi una copia.
- **Pulizia.** I frame ruvidi sono un poco più della 0.2 (il doppio si muove di più dentro le note) e restano meno di quelli
  di A, B e C in posizione *naturale* sulle voci di verifica.
- **Consonanti.** Nessun altro prodotto le abbassa nel doppio.
- **Dove gli altri fanno meglio.** A di default ha il livello più uniforme di tutti e nessun buco: è quasi una copia. A in
  posizione *naturale* stacca il vibrato quanto noi e varia di più il tempo.

## Strumenti (ZVDA)

`benchmarks/instrument_doubles.py`: il doubler per strumenti su chitarra, piano elettrico, archi e voce, detune −7 e
+14 cents. Frame che non somigliano più alla sorgente (correlazione sotto 0,9): 2,9 % con il motore 0.1, 1,3 % con 0.2 e
0.3; frame con un buco oltre 1,5 dB: 0,53 e 0,21 %. Il motore 0.3 usa le stesse giunzioni dello 0.2; cambia la modulazione, che
ora raggiunge la profondità scelta a ogni velocità ([`doubler.md`](../dsp/doubler.md)).

## Doppi che spariscono in mono

*Vanish* al 100 %: ogni voce suona in polarità opposta a sinistra e a destra. Il fold-down è la guida da sola (errore sotto
2·10⁻⁸ con 1, 2 e 5 voci, in entrambi i doubler), senza filtro a pettine; il livello stereo dei doppi resta entro 0,2 dB.
"""
    (ROOT / "docs" / "benchmarks" / "DOUBLERS.md").write_text(text, encoding="utf-8", newline="\n")
    sys.stdout.reconfigure(encoding="utf-8")
    print(text[text.index("## Voci di verifica"):text.index("## Take vere")])


if __name__ == "__main__":
    main()
