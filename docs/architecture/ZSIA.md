# ZSIA — ZYGOTE Spatial Intelligence Architecture

Documento di architettura di ZYGOTE STEREO v0.1. Descrive i sottosistemi, dove stanno nel codice, cosa fanno davvero
in questa versione e cosa resta da fare. Convenzioni matematiche: `docs/mathematics/CONVENTIONS.md`.

## Principio

Il plug-in non allarga per allargare. Ogni elaborazione è preceduta e seguita da una misura del campo stereo, e i due
lati della misura (ingresso e uscita) sono sempre visibili all'utente. Con tutti i controlli a riposo l'uscita è
identica bit per bit all'ingresso (test `Default parameters are an exact identity`).

## Flusso del segnale

```
ingresso ─ guadagno ─┬─ SPAE (ingresso) ─────────────────────────────────────────┐
                     │                                                            │
                     └─ [topologia scelta: Repair, Imager, Shaper, Doubler, Voice Doubler, Motion]
                           ─ SIE / MIG (pavimento di correlazione, bass mono)
                           ─ mix globale ─ auto gain ─ guadagno d'uscita ─ SPAE (uscita)
                           ─ monitoraggio (stereo, mono, mid, side, L, R, delta, delta mono) ─ bypass ─ uscita
SDDE confronta SPAE ingresso e uscita ─ SIR (rapporto) ─ ASCE assistito (suggerimenti, applicati solo su richiesta)
```

Latenza: zero in ogni modo della v0.1. Nessuna allocazione, lock o I/O nel thread audio (test
`process() does not allocate, with every module on`).

## I dieci sottosistemi

| Sottosistema | Codice | Stato v0.1 |
|---|---|---|
| SPAE — Spatial Perception Analysis Engine | `Source/DSP/Analysis/StereoAnalyzer.*` | Banco di 6 bande Linkwitz-Riley (150, 500, 1500, 4000, 10000 Hz), momenti del secondo ordine per banda su due scale (0,3 s e 3 s), correlazione, bilancio, larghezza S/M, rapporto mono, asse principale e dispersione della matrice di covarianza, attività di attacco del mid. |
| SDDE — Spatial Defect Detection Engine | `Source/DSP/Analysis/DefectDetector.h` | Otto rilevatori con confidenza e isteresi (1 s sopra 0,6 / 1 s sotto 0,3): immagine fuori centro, side nei bassi, correlazione negativa, polarità invertita, side più forte del mid, perdita di fold-down mono (uscita contro ingresso, per banda), immagine instabile, larghezza artificiale. Non corregge nulla da solo. |
| SFRE — Spatial Field Reconstruction | `Source/DSP/StereoRepair/Repair.*` | Ri-centratura per banda (asse principale della componente coerente), recupero del centro (parte del side coerente col mid), soffitto del side, polarità, allineamento del ritardo (GCC-PHAT). Le modalità Transparent / Natural / Controlled / Aggressive / Restoration / Mastering della specifica sono per ora intensità dei preset, non modalità del motore. |
| ASCE — Adaptive Spatial Control | `Source/Utilities/Advisor.h` | Modalità Assisted: regole esplicite che leggono le rilevazioni e propongono modifiche con la misura che le ha fatte scattare; nulla si applica senza APPLY (un passo annullabile). Adaptive e Fully Adaptive: non ancora. |
| SIE / MIG — Spatial Integrity Engine, Mono Integrity Guardian | `Source/DSP/Spatial/IntegrityGuard.h` | Bass mono a fase coerente (mid e side attraverso lo stesso all-pass) e pavimento di correlazione (limitatore del side). Tocca solo il side: il fold-down mono non cambia mai in questo stadio. |
| SRM — Spatial Reconstruction Memory | rampe, inviluppi e isteresi nei moduli | Medie a due scale, isteresi delle rilevazioni, rampe di 20–300 ms su ogni guadagno, cambi di variazione del Voice Doubler solo nelle pause. |
| SECM — Spatial Effect Coordination Matrix | `Source/DSP/Engine/StereoEngine.cpp` | Coordinamento per posizione: il MIG lavora sull'uscita di tutti i moduli (anche i doppi), quindi limita il side complessivo qualunque modulo lo produca. Una matrice di interazione configurabile non c'è ancora. |
| SRE — Spatial Reconstruction Engine (multi-path) | `Source/DSP/Engine/StereoEngine.cpp` | Quattro topologie: Repair > Imager > Shaper > Doublers, Repair > Doublers > Imager > Shaper, Doublers per primi, doppi in parallelo dal segnale secco. Il grafo libero di nodi della specifica (split L/R, M/S, multibanda, nodi con mix e solo) è lavoro futuro. |
| SAM — Spatial Artifact Monitor | `UI/Scope.*`, `StereoAnalyzer` | Ascolto di originale, elaborato (delta), solo side, solo mid, fold-down mono, singolo canale; misura per banda della perdita di fold-down. Indici di comb filtering, sbavatura dei transienti e modulazione: da aggiungere. |
| SIR — Spatial Integrity Report | `UI/Scope.cpp` (`IntegrityReport`) | Larghezza, correlazione, rapporto mono, bilancio e livello ingresso → uscita, azioni del guardiano e della riparazione, rilevazioni attive con confidenza. Nessun "punteggio di qualità" sintetico. |

## Moduli

| Modulo | Architettura | Codice |
|---|---|---|
| ZYGOTE STEREO IMAGER | M/S multibanda (1–8 bande), quattro strategie di larghezza, larghezza dinamica | `Source/DSP/StereoImager/` |
| ZYGOTE STEREO REPAIR | SFRE | `Source/DSP/StereoRepair/` |
| ZYGOTE SPATIAL SHAPER | focus del centro, inclinazione del side, profondità, posizione | `Source/DSP/StereoShaper/` |
| ZYGOTE DOUBLER | ZVDA (Variable-Difference Doubling) | `Source/DSP/Doubler/` |
| ZYGOTE VOICE DOUBLER | ZVPI (Vocal Performance Independence) | `Source/DSP/VoiceDoubler/` |
| ZYGOTE MOTION | LFO libero o a tempo: auto-pan, larghezza, rotazione, tremolo | `Source/DSP/Motion/` |
| ZYGOTE SCOPE | vectorscope, correlazione, bilancio, livelli L/R/M/S, larghezza per banda, storia | `Source/UI/Scope.*` |
| Monitoraggio | 8 uscite d'ascolto con dissolvenza di 20 ms | `Source/DSP/Monitoring/Monitor.h` |

## Cosa la v0.1 non fa (ancora)

- Nessun modello ML: ogni decisione è DSP deterministico (la specifica chiede di provare prima che il DSP non basti).
- Nessun lookahead: le funzioni che ne trarrebbero vantaggio (ancoraggio dei transienti, consonanti dei doppi) usano
  rilevatori causali.
- Nessun crossover a fase lineare: Linkwitz-Riley a fase minima con compensazione all-pass (somma piatta, fase ruotata
  attorno ai crossover solo quando la banda è usata).
- Nessun grafo di routing libero, nessuna modalità ASCE automatica, nessuno spettro L/R e M/S nel visore.
- Nessuna misura comparativa con i concorrenti e nessun test d'ascolto alla cieca: vedi `docs/validation/`.
