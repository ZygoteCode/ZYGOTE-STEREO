# ZYGOTE DOUBLER (ZVDA, Variable-Difference Doubling Architecture)

Codice: [`Source/DSP/Doubler/Doubler.h`](../../Source/DSP/Doubler/Doubler.h),
[`Doubler.cpp`](../../Source/DSP/Doubler/Doubler.cpp),
[`SyncTap.h`](../../Source/DSP/Doubler/SyncTap.h) (motore 0.2),
[`DoubleVoice.h`](../../Source/DSP/Doubler/DoubleVoice.h) (motore 0.1). Convenzioni matematiche:
[`docs/mathematics/CONVENTIONS.md`](../mathematics/CONVENTIONS.md).

## Scopo

Generare da 1 a 8 copie del segnale che si comportino come esecuzioni sovrapposte: ognuna con il proprio ritardo,
la propria posizione, il proprio livello e un piccolo detune statico, più derive lente e casuali di tempo, altezza e
livello. È pensato per strumenti e sorgenti generiche (anche polifoniche); la voce ha un modulo dedicato
([`voice_doubler.md`](voice_doubler.md)). Tutto è deterministico per seme.

## Posizione nel flusso

Il doubler riceve una coppia `(l, r)` e **aggiunge** le copie a un'uscita: non sostituisce il segnale. Quale
coppia riceva (prima o dopo la catena d'immagine, oppure l'ingresso secco) dipende dalla topologia scelta, vedi
[`engine.md`](engine.md). Il modulo è eseguito solo mentre è acceso o mentre il suo livello sta ancora scendendo a
zero.

## Flusso del segnale

```
(l + r)/2 ─ passa-alto (HPF) ─ [tono: low shelf 900 Hz, high shelf 2,5 kHz] ─┬─ linea di ritardo condivisa (160 ms)
                                                                            └─ inviluppi: attacco (duck), pausa (quiet)
linea ─ voce 1 … voce N (DoubleVoice: ritardo + modulazione + detune a giunzioni) ─ livello ─ pan a potenza costante ─ Σ
Σ · mix · duck · √2  → aggiunto all'uscita (L, R)
```

## Sorgente delle copie

```
src = HP(0,5·(l + r))                         SVF di Butterworth, frequenza HPF (20–1000 Hz)
se tone ≠ 0: src = HighShelf(2,5 kHz, +6·tone dB) ∘ LowShelf(900 Hz, −3·tone dB) (src)    RBJ, pendenza 0,6
```

Il passa-alto lascia il registro grave all'originale. La sorgente è scritta una sola volta per campione in una linea
condivisa da tutte le voci (capacità `ceil(0,16·fs) + 64` campioni, arrotondata alla potenza di due: circa 170 ms
a 48 e 96 kHz, 186 ms a 44,1 kHz).

## Voce (DoubleVoice): ritardo, modulazione e detune a giunzioni

Ritardo letto dalla voce `v` al campione `n`:

```
d(n) = base + mod(n) + ramp(n)
```

| Termine | Formula nel codice |
|---|---|
| Ritardo base | `baseMs = clamp(voiceDelay_v, 0, 80 ms)·Delay` (Delay da 0 a 200 %) |
| Vibrato | `A = (ModDepth/1731,2)/(2π·rate_v)` secondi, `rate_v = ModRate·k_v`, `k_v = 0,8 + 0,45·U` (per voce, dal seme), fase iniziale casuale |
| Deriva di tempo | `0,003·Drift·tDrift_v(n)` secondi, `tDrift_v` = `SmoothRandom` a 0,15 Hz |
| `mod(n)` | `(A·sin(2π·φ_v) + 0,003·Drift·tDrift_v)·fs` campioni |
| Escursione | `modRange = (A + 0,003·Drift)·fs` |
| Finestra di giunzione | `W = clamp(2·(baseMs·0,001·fs − modRange − 0,001·fs), 0,004·fs, 0,040·fs)` (da 4 a 40 ms) |
| Base effettiva | `base = max(baseMs·0,001·fs, W/2 + modRange + 0,001·fs)` |
| Altezza | `cents_v = clamp(voiceDetune_v, ±100)·Detune + Drift·4·pDrift_v(n)`, `pDrift_v` = `SmoothRandom` a 0,35 Hz; `ρ = 2^(cents/1200)` |

La metà della finestra, `W/2`, è lo spazio che resta tra il ritardo base e la somma di 1 ms e dell'escursione di
modulazione: così il ritardo totale non scende mai sotto 1 ms. Se quello spazio è minore di 2 ms (finestra minima di
4 ms), il ritardo base viene alzato.

**Detune a giunzioni.** Un detune statico di rapporto `ρ` è un ritardo che cambia di `(1 − ρ)` campioni a ogni
campione ([`CONVENTIONS.md`](../mathematics/CONVENTIONS.md) §6). `DoubleVoice` accumula questa rampa in `ramp` e la
tiene dentro `±W/2`:

```
ramp += 1 − ρ
se non in dissolvenza e ρ ≠ 1 e (|ramp| > W/2  oppure  (pausa e |ramp| > W/4)):
    seconda presa a ramp2 = −clamp(ramp, −W/2, W/2)        (posizione speculare)
    dissolvenza a potenza costante in 25 ms: y = cos(π/2·x)·presa1 + sin(π/2·x)·presa2,  x da 0 a 1
    a fine dissolvenza ramp ← ramp2
se ρ = 1 e ramp ≠ 0 e pausa: dissolvenza di ritorno verso ramp2 = 0
```

Durante la dissolvenza anche `ramp2` avanza di `1 − ρ` per campione. Il tempo tra due giunzioni forzate è
`T = W/|1 − ρ|`: con `W = 40 ms`, 6,9 s a 10 cents, 2,75 s a 25 cents, 1,37 s a 50 cents. In pausa la giunzione
anticipata (a `W/4`) cade dove non si sente. Senza detune né deriva di altezza (`ρ = 1`) la voce è un puro ritardo
modulato e non fa giunzioni. Le letture sono limitate a un ritardo minimo di 1 campione e usano l'interpolazione
della qualità scelta (Hermite in *Eco*, *Low Latency*, *Balanced*; Lagrange 5 in *High*; Lagrange 7 in *Ultra*).

**Motore 0.2: giunzioni in fase.** La posizione speculare di `DoubleVoice` ignora la forma d'onda: due pezzi fuori fase
in dissolvenza danno un buco. `SyncVoice` cerca invece, entro ±`min(W/4, 8 ms)` dal punto d'arrivo (il lato opposto della
finestra, a 0,6·W/2), il ritardo in cui il segnale *continua*, accordi compresi, con la ricerca per correlazione di
`SpliceSource` ([`voice_doubler.md`](voice_doubler.md) §4). Comincia a cercare a `|ramp| = 0,35·W` chiedendo una
correlazione di 0,97; se non la trova riprova ogni 4 ms accontentandosi via via di meno, fino a `W/2`. La dissolvenza dura
10 ms in fase, 25 ms alla cieca, a potenza costante per la correlazione misurata. Modulazioni, livelli e pan sono
calcolati ogni 16 campioni e interpolati. Un salto del ritardo base (Delay, Drift, Mod Depth o Seed mossi durante
l'ascolto) si raggiunge con una giunzione, non con un salto. Il duck degli attacchi scende in 0,5 ms invece che in un
campione.

Misura (`benchmarks/instrument_doubles.py`, una voce, materiale polifonico sintetico e una voce parlata, detune −7 e
+14 cents): quota di frame di 20 ms che non somigliano più alla sorgente (correlazione sotto 0,9) da 2,9 a 1,3 %, frame
con un buco oltre 1,5 dB da 0,53 a 0,21 %; il caso peggiore, un piano elettrico, da 3,8 % a zero. Nessuna riga peggiora.

**Motore 0.3: il vibrato è altezza, non ritardo.** Il vibrato di Mod Depth era un movimento del ritardo: 30 cents a 0,01 Hz chiedono
345 ms di escursione, la linea ne ha 160, e la modulazione veniva tagliata. Ora è parte del rapporto d'altezza della voce, `ρ`,
e il ritardo resta dentro la finestra di giunzione a qualunque velocità e profondità, su una linea da 220 ms. Verifica (`Doubler: a
slow, deep modulation reaches its depth`): 30 cents a 0,02 Hz danno da −30,0 a +30,0 cents. Tutto il resto (giunzioni, livelli,
estrazioni) è quello del motore 0.2.

## Livello, posizione e somma

```
livello_v = g_v·10^(Drift·1·lDrift_v(n)/20)        g_v = Voice Level (rampa 30 ms; 0 per v ≥ Voices)
                                                   lDrift_v = SmoothRandom a 0,25 Hz
(gL, gR)  = equalPowerPan(clamp(voicePan_v, ±1)·Spread)
uscita   += mix·duck·√2·Σ_v y_v·livello_v·(gL, gR)
```

Il fattore √2 compensa i −3 dB del pan a potenza costante: una voce al centro esce con il livello di `mix`. Le voci
con livello nullo non vengono lette, ma le loro sorgenti casuali e la fase del vibrato avanzano comunque: cambiare il
numero di voci non cambia le traiettorie delle altre.

Ampiezze delle derive al default (`Drift = 30 %`): ±0,9 ms di tempo, ±1,2 cents di altezza, ±0,3 dB di livello.
La pendenza massima della deriva di tempo è `(π/2)·0,15 Hz·2·3 ms·Drift = 1,41·Drift` ms/s, cioè al massimo circa
2,4 cents di Doppler con `Drift = 100 %` (derivazione dalla forma di `SmoothRandom`).

**Vanish (dalla 0.3, tutti i motori).** Con `Vanish` al 100 % ogni voce va in polarità opposta a sinistra e a destra: `gL = −gR`, con la
stessa potenza di prima. Nel fold-down la voce si annulla esattamente e resta l'originale, senza filtro a pettine; in stereo le
copie stanno ai lati, qualunque sia il loro pan. Valori intermedi mescolano le due posizioni. Errore del fold-down sotto 2·10⁻⁸ con
1, 2 e 5 voci; livello stereo delle copie entro 0,2 dB.

## Conservazione dei transienti e pause

Sulla potenza della sorgente `p = src²`:

```
envFast: attacco 0,5 ms, rilascio 10 ms
envSlow: un polo, 80 ms
envPeak = max(envFast, envFast + a_2s·(envPeak − envFast))       tenuta del picco con decadimento di 2 s
attacco = smoothstep(dB(envFast) − dB(envSlow); 3, 10)
duck    → 1 − Attack Keep·attacco        discesa istantanea, risalita con costante 40 ms
pausa   = envFast < 0,01·envPeak  (20 dB sotto il picco recente)  oppure  envPeak < 1e-10
```

Durante un attacco della sorgente tutte le copie si abbassano (fino a zero con `Attack Keep = 100 %`): l'originale
guida l'attacco e le copie non lo ripetono. Telemetria: `doublerDuckDb`.

## Determinismo

Per ogni voce tre flussi `SmoothRandom` indipendenti (tempo, altezza, livello) con semi
`mixSeed(seed, v, 1|2|3)`; fase e fattore di velocità del vibrato da `Rng(mixSeed(seed, 0xD0B1))`
([`CONVENTIONS.md`](../mathematics/CONVENTIONS.md) §10). `reset()` rigenera i flussi dal seme corrente: due render
dallo stesso punto con lo stesso seme sono identici.

## Parametri

| Parametro (ID) | Intervallo | Default | Note |
|---|---|---|---|
| Doubler On (`doublerOn`) | on/off | off | |
| Doubler Voices (`doublerVoices`) | 1–8 | 2 | |
| Doubler Mix (`doublerMix`) | 0–100 % | 50 % | livello delle copie (rampa 30 ms), non un dry/wet |
| Doubler Spread (`doublerSpread`) | 0–100 % | 80 % | scala le posizioni delle voci |
| Doubler Detune (`doublerDetune`) | 0–200 % | 100 % | scala il detune statico delle voci |
| Doubler Delay (`doublerDelay`) | 0–200 % | 100 % | scala i ritardi delle voci |
| Doubler Mod Rate (`doublerModRate`) | 0,01–10 Hz | 0,4 Hz | |
| Doubler Mod Depth (`doublerModDepth`) | 0–30 cents (il DSP accetta fino a 50) | 0 | vibrato periodico, spento di default |
| Doubler Drift (`doublerDrift`) | 0–100 % | 30 % | derive casuali di tempo, altezza e livello |
| Doubler Tone (`doublerTone`) | −100…+100 % | 0 | copie più scure o più brillanti |
| Doubler HPF (`doublerHpf`) | 20–1000 Hz | 120 Hz | |
| Doubler Attack Keep (`doublerAttack`) | 0–100 % | 50 % | profondità del duck sugli attacchi |
| Doubler Seed (`doublerSeed`) | 1–999 | 1 | |
| Doubler Vanish (`doublerVanish`) | 0–100 % | 0 | dalla 0.3: le copie escono dal fold-down mono |
| Voice k Level (`voiceLevelk`) | −60…+6 dB | 0, 0, −1, −1, −2, −2, −3, −3 | |
| Voice k Pan (`voicePank`) | −1…+1 | −0,8, 0,8, −0,45, 0,45, −1, 1, −0,2, 0,2 | |
| Voice k Delay (`voiceDelayk`) | 0–80 ms | 14, 21, 11, 27, 18, 33, 24, 12 | |
| Voice k Detune (`voiceDetunek`) | −50…+50 cents (il DSP accetta ±100) | −7, 6, −11, 10, −4, 4, −14, 13 | |

Le coppie di voci di default stanno su lati opposti con detune di segno opposto.

## Latenza e CPU

- Latenza: zero (le copie sono ritardate rispetto all'originale, non c'è anticipo).
- Per campione: un passa-alto, due shelf se il tono è attivo, tre inseguitori di inviluppo (il confronto in dB
  dell'attacco ogni 16 campioni); per ogni voce attiva una o due letture interpolate (due durante una giunzione), il
  rapporto d'altezza e la deriva di livello con un polinomio (`centsToRatioFast`, `smallDbToGain`, nessun `pow`), il
  `sin` del vibrato solo se Mod Depth > 0, tre sorgenti casuali con raccordo smoothstep; il pan delle voci è calcolato
  una volta per blocco. Il costo cresce con il numero di voci attive ([`CPU.md`](../benchmarks/CPU.md)).
- Nessuna allocazione dopo `prepare()`.

## Verifiche automatiche

- `A detuned voice on a held note: engine 0.2 splices without dips, and in tune` (`tests/Unit/DoublingTests.cpp`): buco e
  gobba sotto 0,8 dB, meno profondi del motore 0.1, altezza entro 0,7 cents.
- `Changing the voices, the spread or the engine, or switching on and off, does not click` e
  `Switching a module or throwing a control from one end to the other does not click`.

- `A splicing voice shifts the pitch by the requested cents` (`tests/Unit/PrimitivesTests.cpp`): una voce con
  detune −20, 10 e 25 cents su una sinusoide a 500 Hz deve misurare la frequenza attesa entro 1 Hz.
- `Doublers are deterministic per seed and add decorrelated width` (`tests/Unit/ModuleTests.cpp`): due render con
  lo stesso seme sono identici, un seme diverso cambia l'uscita; su una sorgente mono con 4 voci la correlazione in
  uscita deve scendere sotto 0,95 e la larghezza S/M superare −25 dB.

## Limiti noti

- **Mono.** Le copie sono sommate in entrambi i canali (topologia A di
  [research/mono_compatibility/mono_foldown.md](../../research/mono_compatibility/mono_foldown.md), sezione 6.8): nel
  fold-down mono originale e copie formano un filtro a pettine che si muove nel tempo (chorus o flanger in mono).
  `Vanish` lo evita, al prezzo di togliere le copie dal mono.
- **Formanti.** Il detune a ritardo variabile ricampiona: sposta le formanti dello stesso rapporto (fino a circa
  ±104 cents con detune al 200 % e deriva massima).
- **Decisione della giunzione.** La pausa è valutata sulla sorgente attuale, mentre la voce legge un segnale di
  `base` millisecondi prima: all'inizio di una pausa la giunzione può cadere sulla coda del suono precedente.
- **Motore 0.1, controlli mossi durante l'ascolto.** Delay, Drift, Mod Depth e Seed fanno saltare il ritardo letto (un
  click); il motore 0.2 li raggiunge con una giunzione in fase.
- **Capacità della linea (motori 0.1 e 0.2).** Con ritardo 80 ms al 200 % più finestra e modulazione, oppure con profondità di
  modulazione a velocità molto basse (per 30 cents a 0,01 Hz servono da 220 a 345 ms di escursione), il ritardo
  richiesto supera la capacità della linea e la lettura viene saturata: la modulazione non viene più resa.
- **Giunzione fissa (motore 0.1).** La seconda presa è sempre in posizione speculare (`−ramp`), non scelta per
  somiglianza con la prima.

## Riferimenti alla ricerca

Scelte del codice che vengono dalla ricerca:

- modulazione casuale e liscia al posto di un LFO periodico, che suona come un chorus: vibrato periodico spento di
  default (commento di `doublerModRateHz` in `Parameters.h`) e derive `SmoothRandom`;
  [research/vocal_doubling/doubling_science.md](../../research/vocal_doubling/doubling_science.md), §1.5 e §2.8
  regola 1; [research/user_complaints/taxonomy.md](../../research/user_complaints/taxonomy.md), DB-02 e DB-03;
  [research/competitors/doublers_and_meters.md](../../research/competitors/doublers_and_meters.md), §4.1;
- linea di ritardo a due prese con dissolvenza e giunzioni preferibilmente nei silenzi, `T = W/|r − 1|`; salto scelto
  massimizzando la correlazione tra le prese (motore 0.2): `doubling_science.md` §3.2;
- relazione tra pendenza del ritardo e altezza e limite di pendenza (≤ 3 ms/s per restare sotto circa 5 cents):
  `doubling_science.md` §2.5 e §2.8 regola 3; principio P5 di `taxonomy.md` (pendenza ≤ 0,29 % di default: la deriva
  di tempo del codice resta sotto 0,141 %);
- detune di segno opposto tra le voci di sinistra e di destra: `doubling_science.md` §2.8 regola 5;
- niente raddoppio del registro grave (passa-alto a 120 Hz di default): `doubling_science.md` §1.6 (riga ZVDA) e §2.4;
- transienti tenuti stretti o attacco della copia attenuato: `doubling_science.md` §1.6 (note ZVDA) e §3.6 regola 5;
  `taxonomy.md` DB-06;
- determinismo per seme: `doubling_science.md` §4.5; `doublers_and_meters.md` §4.4.

Differenze tra ricerca e codice:

- la ricerca indica un ritardo nominale tra 10 e 40 ms (`doubling_science.md` §2.8 regola 2); i default stanno tra 11 e
  33 ms, ma i parametri permettono da 0 a 160 ms;
- la ricerca propone un tetto del detune in funzione di f0 e, per strumenti a intonazione fissa, un detune di default
  di 2–6 cents (`doubling_science.md` §1.6); il codice non stima f0 e usa detune di default da 4 a 14 cents;
- la ricerca propone una politica esplicita per il fold-down, con un modo in cui il doppio va solo nel side
  (`doublers_and_meters.md` §4.1; `mono_foldown.md` §6.8 topologia B): è `Vanish`, dalla 0.3.
