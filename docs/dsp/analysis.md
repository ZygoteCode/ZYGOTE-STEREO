# Analisi: SPAE, SDDE, loudness e true peak

Codice: [`Source/DSP/Analysis/StereoAnalyzer.h`](../../Source/DSP/Analysis/StereoAnalyzer.h) e
[`StereoAnalyzer.cpp`](../../Source/DSP/Analysis/StereoAnalyzer.cpp) (SPAE, Spatial Perception Analysis Engine),
[`DefectDetector.h`](../../Source/DSP/Analysis/DefectDetector.h) (SDDE, Spatial Defect Detection Engine),
[`Loudness.h`](../../Source/DSP/Analysis/Loudness.h) (loudness BS.1770 e true peak). Convenzioni matematiche:
[`docs/mathematics/CONVENTIONS.md`](../mathematics/CONVENTIONS.md).

## Scopo

Misurare il campo stereo prima e dopo l'elaborazione, trasformare le misure in rilevazioni di difetti con una
confidenza, e misurare la loudness dello stereo e del suo fold-down mono. L'analisi non modifica l'audio: alimenta
i meter, il rapporto d'integrità (SIR), i suggerimenti di ASCE in modo *Assist* e le correzioni di ASCE in modo
*Auto* ([`engine.md`](engine.md)).

## Dove si misura

| Istanza | Punto di misura (`StereoEngine::process`) |
|---|---|
| `analyzerIn`, `loudIn` | ingresso dopo guadagno d'ingresso, decodifica M/S e scambio dei canali; prima dei moduli |
| `analyzerOut`, `loudOut`, `truePeak` | uscita dopo guadagno d'uscita e limitatore di sicurezza; prima di monitor, codifica M/S d'uscita e bypass |
| `defects` (SDDE) | aggiornato con le statistiche d'ingresso e d'uscita: ogni 10 ms di audio con il motore 0.3, una volta per blocco con il motore 0.2 |

Le misure girano sempre, anche in bypass e con qualunque modo di monitor. L'ingresso è misurato dopo il guadagno
d'ingresso e l'uscita dopo il guadagno d'uscita (e l'eventuale auto gain): il confronto dei livelli include questi
guadagni.

---

## 1. SPAE: statistiche del secondo ordine

### Banco di filtri

Sei bande a 150, 500, 1500, 4000 e 10000 Hz (`kAnalysisEdgesHz`): basso, medio-basso, medio, presenza, brillanza,
aria. Lo split a 150 Hz è un Linkwitz-Riley del quarto ordine (24 dB/ottava: la banda bassa decide il bass mono e la
sua rilevazione); gli altri quattro sono filtri a variabili di stato del secondo ordine di Butterworth (12 dB/ottava,
uscite passa-basso e passa-alto della stessa sezione), sufficienti per statistiche. La banda `j` è l'uscita
passa-basso dello split `j` applicato a ciò che gli split precedenti hanno lasciato; la sesta banda è il resto sopra
10 kHz. Non
c'è compensazione di fase tra le bande: servono solo energie e correlazioni, e in ogni banda L e R attraversano
filtri identici. È un banco di filtri nel tempo, senza blocchi e senza latenza.

### Momenti e medie

Per ogni campione si accumulano `L·L`, `R·R`, `L·R` per le sei bande e per il segnale intero. Ogni 32 campioni
(`kControlInterval`) le somme diventano medie di blocco e aggiornano due medie esponenziali calcolate alla frequenza
di controllo `fs/32`:

| Scala | Costante di tempo | Uso |
|---|---|---|
| veloce (`fast`) | 0,3 s | meter e visualizzazione |
| lenta (`slow`) | 3 s | rilevazioni dei difetti e report |

### Misure

Formule e convenzioni sono quelle di [`CONVENTIONS.md`](../mathematics/CONVENTIONS.md) §4, calcolate dalla struttura
`Moments`. Uscite (`FieldStats`, aggiornate ogni 32 campioni):

| Campo | Contenuto | Limiti nel codice |
|---|---|---|
| `levelL`, `levelR` | `10·log10(LL)`, `10·log10(RR)` (veloci) | −240 dB per il silenzio |
| `levelM`, `levelS` | `10·log10(E[M²])`, `10·log10(E[S²])` (veloci) | |
| `correlation` | `LR/√(LL·RR)` | +1 se un canale è muto |
| `balanceDb` | `10·log10(LL/RR)` | ±40 dB; 0 se un canale è muto |
| `widthDb` | `10·log10(E[S²]/E[M²])` | [−60, +30] dB |
| `monoRatioDb` | `10·log10((1 + c)/2)`, `c = 2·LR/(LL + RR)` | minimo −60 dB |
| `angleDeg` | asse principale `0,5·atan2(2·LR, LL − RR)` | (−90°, 90°], 45° = centro |
| `spread` | `λmin/λmax` della covarianza | [0, 1] |
| `transient` | attività d'attacco del mid (sotto) | [0, 1] |
| `bands[6]`, `slowBands[6]` | per banda: livello `10·log10((LL + RR)/2)`, larghezza, correlazione, bilancio, rapporto mono | come sopra |
| `slowCorrelation`, `slowBalanceDb`, `slowWidthDb`, `slowAngleDeg`, `slowLevelDb` | versioni lente a banda intera | come sopra |

Il livello è la potenza media dei canali in dB: una sinusoide a fondo scala vale −3,01 dB.

### Rivelatore di transitori del mid

Sulla potenza del mid ortonormale `M² = (L + R)²/2`, due filtri a un polo simmetrici: 2 ms (veloce) e 60 ms (lento).
Ogni 32 campioni `transient = smoothstep(dB(veloce) − dB(lento); 3, 10)`.

---

## 2. SDDE: rilevazioni dei difetti

Otto rilevatori producono una confidenza in [0, 1] dalle statistiche dell'ingresso (e, dove indicato, dell'uscita).
`S(x; a, b)` indica `smoothstep(x, a, b)`. Pedici: `in`/`out` ingresso/uscita, `slow` statistica a 3 s, `b0` prima
banda (sotto 150 Hz). Se il livello lento d'ingresso non supera −60 dB, tutte le confidenze bersaglio valgono zero.

| # | Difetto (`DefectType`) | Confidenza bersaglio | Intensità riportata |
|---|---|---|---|
| 0 | `Imbalance`: immagine coerente fuori centro | `S(abs(bal_in,slow); 1, 3)·S(ρ_in,slow; 0,2, 0,5)` | bilancio (dB) |
| 1 | `LowFrequencySide`: side nei bassi | `S(W_b0,in,slow; −14, −6)·S(L_b0 − L_in,slow; −30, −20)` | larghezza della banda 0 (dB) |
| 2 | `PhaseProblem`: correlazione negativa | `S(−ρ_in,slow; 0,1, 0,4)·S(−ρ_sopra; 0,05, 0,3)` | correlazione |
| 3 | `PolarityInverted`: canale probabilmente invertito | `S(−ρ_in,slow; 0,6, 0,85)·S(−ρ_sopra; 0,3, 0,6)` | correlazione |
| 4 | `ExcessiveSide`: side più forte del mid | `S(W_in,slow; −1, 2)` | larghezza (dB) |
| 5 | `MonoCancellation`: l'elaborazione abbassa il fold-down di una banda | `S(worst; 2, 5)`, `worst = max_b (R_b,in − R_b,out)` in dB, solo bande con livello ≥ livello totale − 30 dB | caduta peggiore (dB) e indice di banda |
| 6 | `UnstableImage`: l'asse principale si muove | `S(abs(θ_in,fast − θ_in,slow); 8°, 20°)·S(ρ_in,slow; 0,3, 0,6)` | deriva (gradi) |
| 7 | `OverDecorrelated`: larghezza artificiale prodotta dall'elaborazione | `(1 − S(abs(ρ_out,slow); 0,1, 0,25))·S(W_out,slow; −4, −1)·(1 − S(W_in,slow; −4, −1))` | correlazione d'uscita |

`R_b` è il rapporto mono della banda in dB (`monoRatioDb`), `W` la larghezza S/M in dB, `L` il livello.

**Confidenza e isteresi.** A ogni aggiornamento (motore 0.3: ogni 10 ms, con `e^(−dt/48 ms)` al posto di 0,8; motore 0.2: una volta per
blocco audio, con `dt` = durata del blocco):

```
confidenza ← c + 0,8·(confidenza − c)
se confidenza ≥ 0,6:   sopra += dt, sotto = 0
se confidenza < 0,3:   sotto += dt, sopra = 0
(tra 0,3 e 0,6 i due contatori restano fermi)
attiva dopo sopra ≥ 1 s;  inattiva dopo sotto ≥ 1 s;  "seconds" = tempo da cui è attiva
```

SDDE non corregge nulla: un "difetto" può essere una scelta artistica (commento del codice). Le rilevazioni attive
sono mostrate nel rapporto d'integrità, alimentano i suggerimenti di ASCE *Assist* (`Source/Utilities/Advisor.h`) e,
in modo *Auto*, le correzioni descritte in [`engine.md`](engine.md).

---

## 3. Loudness (BS.1770) dello stereo e del fold-down mono

`LoudnessMeter` misura, uno accanto all'altro, la loudness dello stereo e quella del fold-down mono.

**Pesatura K** (`designKWeighting`), ricavata per ogni frequenza di campionamento dai prototipi analogici con
`k = tan(π·f0/fs)`:

| Stadio | Parametri | Coefficienti (`a0 = 1 + k/q + k²`) |
|---|---|---|
| Shelf "pre-filter" | `f0 = 1681,974 Hz`, `G = +3,99984 dB`, `q = 0,70718`; `vh = 10^(G/20)`, `vb = vh^0,49967` | `b0 = (vh + vb·k/q + k²)/a0`, `b1 = 2·(k² − vh)/a0`, `b2 = (vh − vb·k/q + k²)/a0`, `a1 = 2·(k² − 1)/a0`, `a2 = (1 − k/q + k²)/a0` |
| Passa-alto RLB | `f0 = 38,135 Hz`, `q = 0,50033` | `b = (1, −2, 1)`, `a1 = 2·(k² − 1)/a0`, `a2 = (1 − k/q + k²)/a0` |

A 48 kHz i coefficienti coincidono con le tabelle della raccomandazione entro 1e-6 (test sotto).

**Misura.** Tre canali pesati: `L`, `R` e `(L + R)/2`. Per blocchi di 100 ms (`round(0,1·fs)` campioni):

```
z_stereo = media(kL² + kR²)                   (pesi dei canali 1)
z_mono   = media(2·kM²),  kM = K((L + R)/2)    (fold-down riprodotto su due canali)
LUFS     = −0,691 + 10·log10(z)                (−120 se z ≤ 1e-15)
momentary  = ultimi 4 blocchi (400 ms)
short-term = ultimi 30 blocchi (3 s; meno all'avvio)
integrated = dal 4° blocco, ogni 100 ms il blocco di 400 ms (sovrapposizione 75 %) entra in un istogramma di
             1000 classi da 0,1 LU tra −70 e +30 LUFS (soglia assoluta −70 LUFS); soglia relativa −10 LU sotto
             la media dei blocchi accettati, applicata alla risoluzione delle classi
```

L'integrato riparte da zero con `StereoEngine::requestLoudnessReset()`, chiamabile da qualunque thread ed eseguito
all'inizio del blocco successivo. Letture: `momentary`, `shortTerm`, `integrated` e le corrispondenti `mono…`,
pubblicate in `loudnessIn` e `loudnessOut`.

Lettura del fold-down: canali identici danno lo stesso valore in stereo e in mono; canali incorrelati di pari
livello danno 3 dB in meno in mono; contenuto in antifase scompare dalla lettura mono. La differenza mono − stereo è
lo scarto ("mono gap") che una misura BS.1770 del solo stereo non vede.

## 4. True peak

`TruePeakMeter`: sovracampionamento 4×. Per ogni campione si interpolano tre punti a +1/4, +1/2 e +3/4 di campione
con interpolatori sinc a 12 coefficienti con finestra di Kaiser (`β = 6`, semi-ampiezza 6 campioni, ciascuno
normalizzato a guadagno unitario in continua; coefficienti propri del progetto, commento del codice). Il true peak è
il massimo valore assoluto tra campioni e punti interpolati, sui due canali. Ritardo interno di 6 campioni: è un
meter fuori dal percorso del segnale. `takePeak()` restituisce il massimo del blocco e riparte; telemetria
`truePeakOutDb`.

---

## Parametri

SPAE, SDDE, loudness e true peak non hanno parametri: sono sempre attivi. Il modo di ASCE (*Assist* o *Auto*) è un
parametro del motore ([`engine.md`](engine.md)).

## Latenza e CPU

- Latenza: zero per il segnale (il true peak ha 6 campioni di ritardo interno, solo nella misura).
- Per campione e per istanza SPAE: 8 sezioni SVF per canale (un LR4 e quattro sezioni del secondo ordine), 21
  accumuli, 2 medie per i transitori; ogni 32 campioni le medie; le misure derivate (logaritmi, angoli) una volta per
  blocco audio (`refreshField`). Le istanze SPAE sono due (ingresso e uscita); finché la catena è un'identità esatta
  l'istanza d'uscita è ferma e rispecchia quella d'ingresso. Senza interfaccia aperta, e con ASCE in Assist, SPAE,
  rilevazioni, loudness e true peak sono fermi (servono solo alla visualizzazione e ai suggerimenti).
- Loudness: 6 biquad per istanza per campione (due istanze); ogni 100 ms una media su 30 valori e, per l'integrato,
  una scansione dell'istogramma da 1000 classi.
- True peak: 3 interpolatori da 12 coefficienti per canale per campione (72 moltiplicazioni).
- SDDE: ogni 10 ms (motore 0.3) o una volta per blocco (motore 0.2).
- Memoria fissa allocata in `prepare()` o negli oggetti stessi (istogrammi a dimensione fissa).

## Verifiche automatiche

`tests/Unit/AnalysisTests.cpp`:

- `K-weighting at 48 kHz equals the BS.1770-4 coefficient tables` (tolleranza 1e-6);
- `Loudness: a 0 dBFS 997 Hz sine on both channels reads 0 LUFS in stereo and in mono` (±0,1 LU);
- `Loudness: one channel reads -3.01 LUFS; out-of-phase content vanishes in the mono reading` (un canale −3,01 LUFS;
  antifase sotto −100 LUFS in mono; incorrelati −3,0 ± 0,3 LU tra mono e stereo);
- `True peak: an inter-sample peak is found where the sample peak misses it` (seno a fs/4 con fase π/4: picco dei
  campioni −3,01 dB, true peak 0 ± 0,25 dB).

## Limiti noti

- **Smoothing della confidenza dipendente dal blocco (motore 0.2; risolto nel motore 0.3).** Il fattore 0,8 è applicato a ogni chiamata, una per blocco:
  la costante di tempo vale circa `N/(0,223·fs)` per blocchi di `N` campioni (circa 48 ms con 512 campioni a
  48 kHz, 191 ms con 2048). I tempi di isteresi (1 s) sono invece in secondi. L'uscita audio non dipende dalla
  dimensione del blocco (test `Output does not depend on the block size`), le rilevazioni sì, in questa misura.
- **Convenzioni sui canali muti.** Con un canale in silenzio digitale bilancio = 0 dB e correlazione = +1
  ([`CONVENTIONS.md`](../mathematics/CONVENTIONS.md) §4).
- **Angolo modulo 180°.** `+90°` e `−90°` indicano la stessa direzione: per immagini vicine al solo canale destro la
  differenza tra angolo veloce e lento di `UnstableImage` può saltare; il fattore di correlazione limita il caso.
- **`UnstableImage`** confronta l'angolo veloce (0,3 s) con quello lento: è l'unico rilevatore che usa una
  statistica veloce, mentre il commento della classe dice che tutti usano quelle lente.
- **`MonoCancellation`** misura solo la perdita causata dall'elaborazione (uscita contro ingresso, per banda); i
  problemi di mono già presenti nell'ingresso sono coperti da `PhaseProblem` e `PolarityInverted`.
- **`ρ_sopra`** (righe 2 e 3 della tabella) è la correlazione lenta delle bande 1-5 (sopra 150 Hz), media pesata
  sulla potenza delle bande entro 40 dB dal livello totale. Un basso in antifase rende negativa la correlazione a
  banda larga ma non quella sopra 150 Hz: viene diagnosticato come `LowFrequencySide` e non come problema di fase o
  di polarità dell'intera immagine (così ASCE Auto lo tratta con Fold e non invertendo un canale).
- **Loudness integrata.** La soglia relativa è applicata alla risoluzione di 0,1 LU dell'istogramma; blocchi sopra
  +30 LUFS finiscono nell'ultima classe.
- **True peak.** Coefficienti propri, non quelli di riferimento della raccomandazione; la tolleranza verificata è
  ±0,25 dB su un caso di prova.

## Riferimenti alla ricerca

Scelte del codice che vengono dalla ricerca:

- correlazione con segno, larghezza S/M, quota mono `(1 + c)/2` e perdita mono `10·log10((1 + c)/2)` per banda:
  [research/mono_compatibility/mono_foldown.md](../../research/mono_compatibility/mono_foldown.md), sezioni 6.2 e 6.5
  (punti 1, 2 e 6); [research/competitors/doublers_and_meters.md](../../research/competitors/doublers_and_meters.md),
  §1.2;
- non tradurre la correlazione in "gradi di larghezza", ma affiancarle una stima di posizione e un indice di
  dispersione: [research/psychoacoustics/correlation_width_localisation.md](../../research/psychoacoustics/correlation_width_localisation.md),
  regole R2, R3 e R12 (asse principale e `spread` del codice);
- separare la controfase istantanea da quella persistente: `doublers_and_meters.md` §3.1 e §4.3 (statistiche a 3 s e
  isteresi di 1 s);
- loudness BS.1770 del fold-down accanto a quella dello stereo, perché BS.1770 è cieca alla fase:
  `doublers_and_meters.md` §3.3, §4.3 e §4.5 (metrica ΔLUFS_fold);
  [research/user_complaints/taxonomy.md](../../research/user_complaints/taxonomy.md), ST-11 e MET-3 ("Translation
  Gap"); [research/competitors/stereo_imagers.md](../../research/competitors/stereo_imagers.md), sezione 22, riga 1;
- rilevazioni con grado di confidenza, mai applicate di nascosto: `stereo_imagers.md`, sezione 22, riga 4; ST-09 di
  `taxonomy.md`.

Differenze tra ricerca e codice:

- la ricerca propone bande da 1/3 d'ottava o ERB (R1; `mono_foldown.md` 6.5 punto 2); il codice usa 6 bande;
- la ricerca propone una costante "percettiva" di 80–100 ms, legata alla finestra binaurale di circa 86 ms, più
  statistiche di lungo periodo in percentili (R1; `mono_foldown.md` 6.5 punto 7); il codice usa 0,3 s e 3 s, senza
  percentili;
- la ricerca propone anche la coerenza γ², il massimo di |ICC| entro ±1 ms con il ritardo trovato e i notch previsti
  dal ritardo stimato (R1; regola MC3); SPAE non li calcola (il ritardo è stimato solo da `Repair`, a banda larga);
- l'avviso di polarità è proposto sulle bande sotto 150 Hz (`mono_foldown.md` 6.5 punto 5); `PolarityInverted` usa
  la correlazione a banda larga, confermata da quella sopra 150 Hz;
- la ricerca propone soglie d'avviso assolute per la perdita mono (−3, −6, −10 dB); `MonoCancellation` usa la caduta
  relativa all'ingresso (2–5 dB);
- `mono_foldown.md` (sezione 6.6 e nota finale) segna come "da verificare" la cecità di BS.1770 alla fase;
  `doublers_and_meters.md` l'ha verificata sul testo di BS.1770-5. Il codice cita BS.1770-4.
