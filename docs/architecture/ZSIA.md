# ZSIA — ZYGOTE Spatial Intelligence Architecture

Documento di architettura di ZYGOTE STEREO v0.4 (motore 0.3). Descrive i sottosistemi, dove stanno nel codice, cosa fanno davvero
in questa versione e cosa resta da fare. Convenzioni matematiche: `docs/mathematics/CONVENTIONS.md`.

## Principio

Il plug-in non allarga per allargare. Ogni elaborazione è preceduta e seguita da una misura del campo stereo, e i due
lati della misura (ingresso e uscita) sono sempre visibili all'utente. Con tutti i controlli a riposo l'uscita è
identica bit per bit all'ingresso (test `Default parameters are an exact identity`).

## Flusso del segnale

```
ingresso ─ guadagno ─ decodifica M/S (opz.) ─ scambio L/R (opz.) ─┬─ SPAE + loudness (ingresso) ──────────┐
                                                                   │                                       │
                     ┌─────────────────────────────────────────────┘                                       │
                     └─ estrazione del centro (opz.)                                                        │
                           ─ [topologia scelta: Repair, Imager, Shaper, Doubler, Voice Doubler, Motion]     │
                           ─ SIE / MIG (pavimento di correlazione anche per banda, bass mono Cut o Fold)   │
                           ─ mix globale ─ auto gain ─ guadagno d'uscita                                    │
                           ─ limitatore true peak (opz.) ─ clip di sicurezza (opz.)                         │
                           ─ SPAE + loudness + true peak (uscita)                                          │
                           ─ monitoraggio (stereo, mono, mid, side, L, R, delta, delta mono, telefono, club) │
                           ─ codifica M/S (opz.) ─ bypass ─ uscita                                          │
SDDE confronta SPAE ingresso e uscita ─ SIR (rapporto) ─ ASCE: Assist (suggerimenti) o Auto (correzioni) ◄─┘
```

Latenza: zero, salvo tre stadi facoltativi che la dichiarano: crossover a fase lineare (48 ms), estrazione del centro (21 ms),
limitatore true peak (2 ms). Nessuna allocazione, lock o I/O nel thread audio (test `process() does not allocate, with every
module on`). Due versioni del motore convivono: ciò che è stato salvato con la 0.1 o la 0.2 suona come allora, campione per
campione ([`engine.md`](../dsp/engine.md) §0).

## I dieci sottosistemi

| Sottosistema | Codice | Stato |
|---|---|---|
| SPAE — Spatial Perception Analysis Engine | `Source/DSP/Analysis/StereoAnalyzer.*`, `Loudness.h` | Banco di 6 bande Linkwitz-Riley (150, 500, 1500, 4000, 10000 Hz), momenti del secondo ordine per banda su due scale (0,3 s e 3 s), correlazione, bilancio, larghezza S/M, rapporto mono, asse principale e dispersione della matrice di covarianza, attività di attacco del mid. Loudness BS.1770-4 (momentary, short-term, integrata con gating) dello stereo **e del suo fold-down mono**, con la differenza tra i due ("mono gap", che BS.1770 da solo non vede); true peak con interpolazione 4x. |
| SDDE — Spatial Defect Detection Engine | `Source/DSP/Analysis/DefectDetector.h` | Otto rilevatori con confidenza e isteresi (1 s sopra 0,6 / 1 s sotto 0,3): immagine fuori centro, side nei bassi, correlazione negativa, polarità invertita, side più forte del mid, perdita di fold-down mono (uscita contro ingresso, per banda), immagine instabile, larghezza artificiale. Correlazione negativa e polarità devono essere confermate sopra 150 Hz: un basso in antifase è diagnosticato come side nei bassi, non come canale invertito. |
| SFRE — Spatial Field Reconstruction | `Source/DSP/StereoRepair/Repair.*` | Ri-centratura per banda (asse principale, pesata sulla coerenza della banda: nessuna correzione dove non c'è un'immagine coerente), recupero del centro (parte del side coerente col mid), soffitto del side, polarità (automatica solo se confermata sopra 250 Hz), allineamento del ritardo (GCC-PHAT), **allineamento di fase** (ritardo, polarità e fino a quattro rotazioni passa-tutto trovate per matching pursuit). Le modalità Transparent / Natural / Controlled / Aggressive / Restoration / Mastering della specifica sono per ora intensità dei preset, non modalità del motore. |
| ASCE — Adaptive Spatial Correction | `Source/Utilities/Advisor.h`, `StereoEngine::effectiveParameters()` | **Assist**: regole esplicite che leggono le rilevazioni e propongono modifiche con la misura che le ha fatte scattare; nulla si applica senza APPLY (un passo annullabile). **Auto**: le correzioni entrano da sole mentre il difetto è misurato (salita circa 1 s, discesa circa 3 s, 10 s di mantenimento per i difetti misurati sull'uscita) e si sommano alle impostazioni dell'utente senza mai indebolirle: Fold dei bassi a 120 Hz, guardia d'integrità con pavimento adatto alla causa, polarità automatica, ribilanciamento, soffitto del side. Un'immagine in movimento non viene mai corretta. |
| SIE / MIG — Spatial Integrity Engine, Mono Integrity Guardian | `Source/DSP/Spatial/IntegrityStage.h`, `IntegrityGuard.h` | Bass mono a 12, 24 o 48 dB per ottava, a fase coerente (mid e side attraverso lo stesso all-pass), in modalità **Cut** (il fold-down mono non cambia) o **Fold** (la banda bassa entra nel centro conservando l'energia: un basso in antifase, che Cut cancellerebbe, torna nel mono); pavimento di correlazione a banda larga o **in sei bande** (limitatore del side, il fold-down mono non cambia). |
| SRM — Spatial Reconstruction Memory | rampe, inviluppi e isteresi nei moduli | Medie a due scale, isteresi delle rilevazioni, rampe di 20–300 ms su ogni guadagno; il Voice Doubler ricorda altezza, note, vibrato e consonanti in una traccia di controllo datata sul segnale (1,28 s), che ogni doppio legge nel punto in cui sta suonando. |
| SECM — Spatial Effect Coordination Matrix | `Source/DSP/Engine/StereoEngine.cpp` | Coordinamento per posizione: il MIG lavora sull'uscita di tutti i moduli (anche i doppi), quindi limita il side complessivo qualunque modulo lo produca. Una matrice di interazione configurabile non c'è ancora. |
| SRE — Spatial Reconstruction Engine (multi-path) | `Source/DSP/Engine/StereoEngine.cpp` | Estrazione del centro con livello proprio. Quattro topologie: Repair > Imager > Shaper > Doublers, Repair > Doublers > Imager > Shaper, Doublers per primi, doppi in parallelo dal segnale secco. Il grafo libero di nodi della specifica (split L/R, M/S, multibanda, nodi con mix e solo) è lavoro futuro. |
| SAM — Spatial Artifact Monitor | `UI/Scope.*`, `StereoAnalyzer` | Ascolto di originale, elaborato (delta), solo side, solo mid, fold-down mono, singolo canale; misura per banda della perdita di fold-down; spettri M/S e L/R; **mappa pan × frequenza** con larghezza = decorrelazione e colore = rischio mono (rosso dove il fold-down perde quella frequenza), ingresso sovrapposto. Prevenzione: cancello con look-ahead nella decorrelazione (gli attacchi non vengono sbavati); altoparlanti simulati (telefono, club). |
| SIR — Spatial Integrity Report | `UI/Scope.cpp` (`IntegrityReport`) | Larghezza, correlazione, rapporto mono, bilancio e livello ingresso → uscita; loudness short-term e integrata stereo / mono, mono gap ingresso → uscita, true peak; azioni del guardiano, di Fold, della riparazione, del clip di sicurezza e di ASCE Auto; rilevazioni attive con confidenza. Nessun "punteggio di qualità" sintetico. |

## Moduli

| Modulo | Architettura | Codice |
|---|---|---|
| ZYGOTE STEREO IMAGER | M/S multibanda (1–8 bande), quattro strategie di larghezza, larghezza dinamica | `Source/DSP/StereoImager/` |
| ZYGOTE STEREO REPAIR | SFRE | `Source/DSP/StereoRepair/` |
| ZYGOTE SPATIAL SHAPER | focus del centro, inclinazione del side, profondità, posizione | `Source/DSP/StereoShaper/` |
| ZYGOTE DOUBLER | ZVDA (Variable-Difference Doubling) | `Source/DSP/Doubler/` |
| ZYGOTE VOICE DOUBLER | ZVPI (Vocal Performance Independence) | `Source/DSP/VoiceDoubler/` |
| ZYGOTE MOTION | LFO libero o a tempo: auto-pan, larghezza, rotazione, tremolo | `Source/DSP/Motion/` |
| ZYGOTE SCOPE | vectorscope, correlazione, bilancio, livelli L/R/M/S, larghezza per banda, spettri M/S e L/R, mappa pan, storia | `Source/UI/Scope.*` |
| Globale | ingresso e uscita L/R o M/S, scambio L/R, limitatore true peak, clip di sicurezza, modalità ASCE, versione del motore | `Source/DSP/Engine/StereoEngine.cpp` |
| **Assistente** | ascolta 10–30 s, prova con il vero motore, propone due impostazioni misurate, impara il gusto, sorveglia il fold-down ([`assistant.md`](../dsp/assistant.md)) | `Source/DSP/Assistant/`, `Source/Assistant/` |
| Monitoraggio | 8 uscite d'ascolto e 2 altoparlanti simulati, con dissolvenza di 20 ms; bypass a pari volume | `Source/DSP/Monitoring/` |

## L'assistente nell'architettura

Sta **accanto** al flusso, non dentro. Il thread audio gli dà due cose: una copia dell'ingresso mentre ascolta e, se richiesto, le misure di
`FoldWatch` (ingresso contro uscita, prima del monitoraggio). Il resto accade in un thread a bassa priorità, con motori suoi: la stessa classe
`StereoEngine` che suona. Per l'host una proposta è un cambio di parametri come quello di un preset. Il suono resta identico campione per
campione mentre ascolta, cerca o sorveglia.

## Cosa la v0.4 non fa (ancora)

- Nessuna rete neurale: ogni decisione è DSP deterministico. L'assistente è una ricerca con vincoli e un modello del gusto di cinque numeri; dove una rete
  servirebbe davvero lo dice lo studio in `research/neural/`.
- L'estrazione del centro è una separazione parziale (6–7 dB di rapporto segnale/errore), non uno *stem*.
- Il look-ahead si usa solo dove è gratuito (il ritardo naturale dei doppi e del decorrelatore) o dove l'utente lo accende.
- Nessun grafo di routing libero (quattro topologie fisse).
- Il confronto con i concorrenti installati è misurato (`docs/benchmarks/COMPETITIVE.md`); nessun test d'ascolto alla
  cieca è stato fatto.
