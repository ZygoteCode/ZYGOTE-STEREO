# ZYGOTE MOTION

Codice: [`Source/DSP/Motion/Motion.h`](../../Source/DSP/Motion/Motion.h); forme dell'LFO in
[`Source/DSP/Core/Modulation.h`](../../Source/DSP/Core/Modulation.h). Convenzioni matematiche:
[`docs/mathematics/CONVENTIONS.md`](../mathematics/CONVENTIONS.md).

## Scopo

Movimento stereo creativo con un solo LFO: auto-pan, larghezza modulata, rotazione dell'immagine, tremolo stereo.
L'LFO può essere libero o agganciato al tempo e alla posizione dell'host.

## Posizione nel flusso

Ultimo stadio dei moduli, dopo la catena d'immagine e i doppi. Nella topologia a doppi paralleli agisce sul
percorso principale prima che i doppi vengano aggiunti, quindi i doppi non si muovono
([`engine.md`](engine.md)). Con profondità zero (o `Motion On` spento) e rampa conclusa lo stadio è saltato
(uscita = ingresso).

## LFO

Un accumulatore di fase in [0, 1) e sei forme (`LfoShape`):

| Forma | Valore `u` in [−1, 1] |
|---|---|
| Sine | `sin(2π·p)` |
| Triangle | `4p − 1` per `p < 0,5`, altrimenti `3 − 4p` |
| Saw | rampa crescente `−1 + 2p/0,98`, discesa lineare nell'ultimo 2 % del ciclo |
| Square | `clamp(sin(2π·p)/sin(2π·0,02), −1, 1)`: transizioni lunghe circa il 4 % del ciclo |
| Smooth Random | raccordo a coseno tra due valori casuali, nuovo valore a ogni ciclo |
| Sample & Hold | valore casuale costante, nuovo valore a ogni ciclo |

Gli spigoli di Saw e Square sono ammorbiditi perché un guadagno modulato non produca click. Le forme casuali usano
un generatore inizializzato con un seme fisso (`0x5a17`, assegnato dal motore in `prepare()`): sono ripetibili da
una preparazione all'altra.

**Velocità e aggancio.**

- Libero: `rate = clamp(Motion Rate, 0,01, 20)` Hz.
- Agganciato (`Motion Sync` acceso e host con tempo `bpm > 1`):
  `rate = bpm/60/beats`, con `beats` (lunghezza del ciclo in semiminime, limitata a [1/16, 64]) dalla tabella delle
  divisioni. Durante la riproduzione, a ogni blocco la fase viene riallineata alla posizione dell'host:
  `p = ppq/beats + offset`.

| Divisione | 4 bars | 2 bars | 1 bar | 1/2 | 1/4 | 1/8 | 1/16 | 1/4 T | 1/8 T | 1/4 D | 1/8 D |
|---|---|---|---|---|---|---|---|---|---|---|---|
| `beats` | 16 | 8 | 4 | 2 | 1 | 0,5 | 0,25 | 2/3 | 1/3 | 1,5 | 0,75 |

**Offset di fase.** `offset = Motion Phase/360°`. In modo libero sposta solo il canale destro del tremolo; in modo
agganciato sposta anche la fase dell'LFO.

**Motore 0.3: una linea del tempo.** Le forme sono funzioni della posizione, contata in cicli (`TimelineLfo`):

- il valore casuale del ciclo `k` è estratto da `(seme, k)`. Il canale destro di un tremolo legge la stessa linea più avanti,
  invece di saltare a ogni ciclo, e un passaggio del brano si muove sempre allo stesso modo;
- gli spigoli durano almeno 3 ms a ogni velocità, *Sample & Hold* compreso;
- quando l'host salta (un loop, un riposizionamento, l'inizio della riproduzione) la differenza si dissolve in 20 ms;
- dietro uno stadio con latenza la posizione del brano è corretta di quel ritardo.

Massima variazione del guadagno da un campione al successivo, tremolo al 100 % a 2 Hz: *Smooth Random* con offset di fase da 0,85 a
0,00005; loop che non chiude il ciclo da 0,46 a 0,002.

## Modi

Con `d` = profondità (rampa lineare di 30 ms) e `u` = valore dell'LFO:

| Modo | Formula nel codice | Fold-down mono |
|---|---|---|
| Auto-Pan | `L ← L·√2·cos(a)`, `R ← R·√2·sin(a)`, `a = (1 + d·u)·π/4` | cambia: per una sorgente al centro va da 0 dB (`d·u = 0`) a −3 dB (`d·u = ±1`) |
| Width LFO | `S ← S·max(0, 1 + d·u)` (M/S ortonormale) | invariato |
| Rotation | rotazione L/R di `φ = d·u·π/4` (±45°): `L' = L·cos φ − R·sin φ`, `R' = L·sin φ + R·cos φ` | cambia: `L' + R' = L·(cos φ + sin φ) + R·(cos φ − sin φ)` |
| Tremolo | `L ← L·(1 − d·(1 + u)/2)`, `R ← R·(1 − d·(1 + u_R)/2)`, `u_R` = forma alla fase `p + offset` | cambia (modulazione d'ampiezza) |

L'auto-pan è a potenza costante con guadagno unitario a riposo (`d·u = 0`); a `d·u = −1` il canale destro è muto e
il sinistro sale di 3 dB. Telemetria: `motionLfo` (ultimo valore di `u`).

## Parametri

| Parametro (ID) | Intervallo | Default |
|---|---|---|
| Motion On (`motionOn`) | on/off | off |
| Motion Mode (`motionMode`) | Auto-Pan, Width LFO, Rotation, Tremolo | Auto-Pan |
| Motion Rate (`motionRate`) | 0,01–20 Hz | 0,5 Hz |
| Motion Sync (`motionSync`) | on/off | off |
| Motion Division (`motionDivision`) | 4 bars … 1/8 D (tabella sopra) | 1/4 |
| Motion Depth (`motionDepth`) | 0–100 % | 50 % |
| Motion Shape (`motionShape`) | Sine, Triangle, Saw, Square, Smooth Random, Sample & Hold | Sine |
| Motion Phase (`motionPhase`) | 0–360° | 0° |

## Latenza e CPU

Latenza zero. Per campione: un passo dell'LFO e, secondo il modo, `cos` e `sin` (auto-pan, rotazione) oppure due
valutazioni della forma (tremolo).

## Verifiche automatiche

`Motion auto-pan moves the balance and is an identity at depth 0` (`tests/Unit/ModuleTests.cpp`): con profondità
100 % e 1 Hz il bilancio misurato su finestre di 1/32 s deve variare di più di 20 dB; con profondità 0 l'uscita deve
essere identica all'ingresso.

## Limiti noti

I primi tre punti riguardano il motore 0.2 e sono risolti nel motore 0.3.

- **Tremolo con forme casuali e offset di fase.** Il canale destro legge lo stesso segmento casuale del sinistro a
  una fase spostata: con *Smooth Random* il valore del canale destro salta quando la fase spostata si riavvolge
  (discontinuità del guadagno); con *Sample & Hold* i due canali hanno sempre lo stesso valore e l'offset non ha
  effetto.
- **Velocità alte.** Le transizioni ammorbidite durano il 2 % (Saw) e il 4 % (Square) del ciclo: a 20 Hz sono 1 ms
  e 2 ms, abbastanza brevi da poter essere udibili su un guadagno modulato in profondità.
- **Aggancio.** In riproduzione la fase viene riscritta a ogni blocco dalla posizione dell'host: un salto della
  posizione (loop, riposizionamento) produce un salto di fase dell'LFO.
- Il movimento è un effetto periodico deliberato. La ricerca raccomanda di non usare LFO periodici sui parametri
  intercanale nelle modalità "naturali" e nei doppi
  ([research/user_complaints/taxonomy.md](../../research/user_complaints/taxonomy.md), ST-10;
  [research/vocal_doubling/doubling_science.md](../../research/vocal_doubling/doubling_science.md), §2.8 regola 1):
  Motion è separato da quelle funzioni ed è spento di default.

## Riferimenti alla ricerca

- Rotazione ortogonale L/R e suo effetto sul mono (a 45° il canale destro sparisce dal fold-down):
  [research/scientific_papers/decorrelation_ms_fractional_delay.md](../../research/scientific_papers/decorrelation_ms_fractional_delay.md),
  sezione 4.6, regola: i controlli di rotazione devono mostrare l'effetto sul mono.
- Modulazioni con forme sinusoidali, triangolari, quadre e casuali e aggancio al tempo nei prodotti esistenti:
  [research/competitors/stereo_imagers.md](../../research/competitors/stereo_imagers.md) (scheda 8, sezione Dynamics);
  [research/competitors/doublers_and_meters.md](../../research/competitors/doublers_and_meters.md) (schede 2.2 e 2.4).
