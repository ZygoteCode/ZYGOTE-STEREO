# Integrità spaziale (SIE / MIG, Mono Integrity Guardian)

Codice: [`Source/DSP/Spatial/IntegrityStage.h`](../../Source/DSP/Spatial/IntegrityStage.h) (motore 0.3, sezione 3) e
[`IntegrityGuard.h`](../../Source/DSP/Spatial/IntegrityGuard.h) (motore 0.2); inserimento nel motore
in [`Source/DSP/Engine/StereoEngine.cpp`](../../Source/DSP/Engine/StereoEngine.cpp). Convenzioni matematiche:
[`docs/mathematics/CONVENTIONS.md`](../mathematics/CONVENTIONS.md).

## Scopo

Proteggere il fold-down mono e i bassi dopo tutti i moduli: **bass mono** (in due modi, *Cut* e *Fold*) e
**pavimento di correlazione**, un limitatore che agisce solo sul side. Poiché lavora sull'uscita di tutta la catena,
limita il side complessivo qualunque modulo lo abbia prodotto, doppi compresi.

## Posizione nel flusso

```
… moduli (tutte le topologie, doppi compresi) → L, R → M = (L+R)/√2, S = (L−R)/√2
   → bass mono (Cut | Fold) → pavimento di correlazione → L, R → mix globale → auto gain → …
```

Il motore chiama lo stadio finché `IntegrityGuard::needsProcessing()` è vero: `Integrity > 0`, bass mono acceso,
dissolvenza del bass mono in corso o non ancora a zero, oppure guadagno del side ancora sotto 1. La condizione è
ricalcolata in `applyModules` e dopo ogni campione elaborato: lo spegnimento del bass mono fa sempre la sua
dissolvenza di 20 ms e poi lo stadio torna un'identità esatta (in una prima versione, con `Integrity = 0`, lo
spegnimento saltava la dissolvenza: corretto). Lo stadio viene prima del mix
globale: con `Mix` sotto il 100 % il segnale secco si somma dopo e la protezione riguarda solo la parte elaborata.
ASCE in modo *Auto* può attivare bass mono e pavimento da solo ([`engine.md`](engine.md)).

## 1. Bass mono

Attivo con `Mono Below` ≥ 20 Hz (sotto 20 Hz l'interfaccia mostra "Off"). Mid e side passano per due split
Linkwitz-Riley del quarto ordine identici alla frequenza `f` (ricalcolati solo quando `f` cambia):
`M = M_low + M_high`, `S = S_low + S_high`. L'accensione è una dissolvenza incrociata lineare di 20 ms tra segnale
diretto e segnale elaborato (lo split ruota la fase). `a` = `Mono Amount` (0–100 %).

**Cut** (default):

```
M' = M_low + M_high                (= passa-tutto di M: modulo invariato, fase ruotata attorno a f)
S' = S_high + (1 − a)·S_low
```

Il side sotto `f` viene tolto; il fold-down mono resta uguale in modulo (subisce solo la rotazione di fase del
passa-tutto del crossover, la stessa del side). Un basso in antifase, che vive tutto nel side, viene cancellato.

**Fold** (`BassMonoMode::Fold`): conserva l'energia della banda bassa e la porta al centro.

```
E_M = E[M_low²], E_S = E[S_low²]                     medie esponenziali con costante 300 ms
scelta della sorgente:
    passa al side  se E_S > 2·E_M (oltre 3 dB) ininterrottamente per 0,4 s
    torna al mid   se E_M > E_S ininterrottamente per 0,4 s
    t va da 0 (mid) a 1 (side) con una rampa lineare di 100 ms
sel = (1 − t)·M_low + t·S_low,  E_sel = (1 − t)·E_M + t·E_S
g   = clamp(√((E_M + E_S)/E_sel), 1, 10^(5/20))     recupero d'energia, massimo +5 dB, filtro a un polo di 200 ms
M'_low = M_low + a·(g·sel − M_low)
S'     = S_high + (1 − a)·S_low
M'     = M'_low + M_high
```

Comportamento per i casi tipici (con `a = 100 %`, derivazione dalle formule):

| Basso in ingresso | Sorgente scelta | `g` | Risultato |
|---|---|---|---|
| Al centro (`L = R`) | mid | 1 | invariato (a meno della fase del crossover) |
| Tutto a sinistra | mid (`E_S = E_M`) | √2 | al centro, energia stereo conservata; fold-down +3 dB |
| Incorrelato, pari livello | mid | √2 | al centro, energia conservata; fold-down +3 dB |
| In antifase (`R = −L`) | side (dopo 0,4 s) | 1 | al centro in fase, livello per canale invariato; nel fold-down ricompare. Nei primi 0,4 s (sorgente ancora mid, `M_low ≈ 0`) viene tolto come in *Cut*, poi rientra con la rampa di 100 ms |

Il modo *Fold* quindi cambia il fold-down mono della banda bassa (lo alza fino a +3 dB o fa ricomparire un basso in
antifase), mentre *Cut* non lo cambia. Il basso in antifase rientra con la polarità del canale sinistro
(`S = (L − R)/√2` segue `L`). Durante la rampa di 100 ms la sorgente è la somma pesata dei due segnali.

Telemetria: `bassMonoActive`, `bassFoldFromSide` (vero mentre *Fold* usa il side), `bassFoldMakeupDb`.

## 2. Pavimento di correlazione

Se mid e side sono incorrelati (`E[M·S] = 0`, cioè canali di pari livello):

```
ρ = (E[M²] − E[S²])/(E[M²] + E[S²])
ρ ≥ ρf  ⇔  E[S²]/E[M²] ≤ r = (1 − ρf)/(1 + ρf)
```

Il guardiano calcola `E[M²]` ed `E[S²]` con filtri a un polo di 50 ms e applica al solo side:

```
g* = min(1, √(r·E[M²]/E[S²]))                   (1 se E[S²] ≤ 1e-14)
g_target = 1 − i·(1 − g*)                        i = Integrity (0–100 %)
g: discesa con costante 20 ms, risalita con costante 250 ms (filtro a un polo)
S ← g·S
```

`ρf` è limitato a [−0,999, 0,95]. Rapporto S/M massimo per alcuni pavimenti:

| `ρf` | `r` | S/M massimo |
|---|---|---|
| −0,5 | 3 | +4,77 dB |
| −0,1 (default) | 1,222 | +0,87 dB |
| 0 | 1 | 0 dB |
| 0,2 | 0,667 | −1,76 dB |
| 0,6 (massimo dell'interfaccia) | 0,25 | −6,02 dB |

Il mid non viene toccato: questo stadio non cambia mai il fold-down mono. Con `Integrity = 0` il guadagno torna a 1
dal campione successivo. Telemetria: `guardSideGainDb`.

Con un'immagine sbilanciata (`E[M·S] ≠ 0`) la correlazione reale vale
`(E[M²] − E[S²])/√((E[M²] + E[S²])² − 4·E[M·S]²)`, con modulo maggiore della stima (derivazione): per pavimenti
≥ 0 il pavimento è comunque rispettato; per pavimenti negativi la correlazione reale può scendere sotto il pavimento.

## 3. Motore 0.3: pendenze, fase lineare, guardia per banda

Le stesse leggi, con tre possibilità in più (`IntegrityStage`). Servono anche al motore 0.2, se una di loro è accesa.

- **Pendenza del bass mono** (`Bass Mono Slope`): 12, 24 (default, come prima) o 48 dB per ottava, cioè Linkwitz-Riley 2, 4 e 8. Il
  mid resta piatto entro 0,02 dB con tutte e tre, a −6 dB esatti sulla frequenza scelta. Acceso o spento durante l'ascolto, il
  crossover entra e esce da sotto la banda audio: nessun buco.
- **Fase lineare** ([`linear_phase.md`](linear_phase.md)): con *Cut* il fold-down mono è l'ingresso, campione per campione, solo
  ritardato.
- **Guardia per banda** (`Guard Per Band`). Le potenze di mid e side nelle sei bande dell'analisi (50 ms) danno sei guadagni con la
  legge della sezione 2, e una catena di cinque *high shelf* sul solo side, uno per confine, disegna quella curva. A riposo gli
  scaffali sono piatti e la catena è trasparente, senza fase; il mid non è mai toccato, quindi il fold-down mono non cambia.
  - Gli scaffali sono dolci, e quanto lasciano in una banda dipende da dove sta l'energia. Il side viene perciò rimisurato
    dopo di loro e i guadagni corretti (0,2 s) finché ogni banda sta dove deve: il pavimento è rispettato entro 0,02 di
    correlazione nelle sei bande (senza correzione mancava fino a 0,17).
  - Una banda il cui side sta 45 dB sotto tutto il segnale è lasciata stare. Nessuna banda scende di più di 24 dB, 12 sotto
    150 Hz: ciò che vive solo nel side, un basso in antifase prima di tutto, verrebbe cancellato, ed è un lavoro per *Fold*.

  Esempio (voce al centro, aria in controfase sopra 4,5 kHz, pavimento 0,2): correlazione 4–10 kHz da −0,46 a −0,43 con la guardia
  a banda larga, a +0,20 per banda; sotto 1,5 kHz non cambia nulla.

## Parametri

| Parametro (ID) | Intervallo | Default | Note |
|---|---|---|---|
| Integrity (`integrity`) | 0–100 % | 0 | quanto del guadagno `g*` viene applicato |
| Correlation Floor (`correlationFloor`) | −1…+0,6 | −0,10 | `ρf` |
| Mono Below (`monoBelow`) | 0–500 Hz, sotto 20 Hz = Off | Off | frequenza del bass mono |
| Mono Amount (`monoAmount`) | 0–100 % | 100 % | `a` |
| Bass Mono Mode (`monoMode`) | Cut, Fold | Cut | |
| Bass Mono Slope (`monoSlope`) | 12, 24, 48 dB/oct | 24 | dalla 0.3 |
| Guard Per Band (`guardPerBand`) | on/off | off | dalla 0.3; ASCE *Auto* la usa per una perdita di mono localizzata |

Il commento di `Parameters.h` indica per `monoBelowHz` l'intervallo 40–500 Hz; interfaccia e DSP accettano valori da
20 Hz.

## Latenza e CPU

- Latenza: zero, salvo la fase lineare (48 ms).
- Per campione con bass mono attivo: due split LR4 (8 sezioni SVF); in *Fold* anche due medie, una radice, la logica
  di scelta e una rampa. Pavimento: due medie, una radice, una divisione.

## Verifiche automatiche

- `Bass mono removes the side below the frequency and keeps it above` (`tests/Unit/ModuleTests.cpp`): side puro con
  bass mono a 150 Hz; a 50 Hz il side deve scendere di oltre 30 dB, a 2 kHz restare entro ±0,1 dB.
- `The integrity guard holds the correlation floor` (`ModuleTests.cpp`): rumore fortemente anti-correlato,
  `Integrity 100 %`, pavimento 0; la correlazione d'uscita deve superare −0,05.
- `Bass mono Fold keeps an out-of-phase bass that Cut deletes` (`tests/Unit/AnalysisTests.cpp`): seno a 50 Hz in
  antifase, bass mono a 150 Hz; con *Cut* il livello del canale sinistro deve scendere di oltre 30 dB; con *Fold*
  restare entro ±1 dB, con correlazione L/R maggiore di 0,99.
- `Guard per band: a narrow problem is held to the floor, the rest is left alone, mono does not change` e `Bass mono slopes: 12, 24 and
  48 dB per octave, the mid stays flat, in minimum and in linear phase` (`tests/Unit/Engine3Tests.cpp`).

## Limiti noti

- *Cut* elimina un basso in antifase; *Fold* lo recupera ma cambia il fold-down e, quando sceglie il side, sostituisce
  la forma d'onda del mid basso con quella del side.
- La scelta di *Fold* è a banda unica sotto `f` e a soglia fissa (3 dB, 0,4 s).
- La guardia per banda lavora sulle bande dell'analisi, con pendenze di 12 dB per ottava: dentro una banda, una striscia più
  stretta può restare sotto il pavimento.

## Riferimenti alla ricerca

Scelte del codice che vengono dalla ricerca:

- bass mono con crossover Linkwitz-Riley sul side e lo stesso passa-tutto sul mid, frequenza regolabile, default
  spento: [research/scientific_papers/decorrelation_ms_fractional_delay.md](../../research/scientific_papers/decorrelation_ms_fractional_delay.md),
  sezione 4.5 e regola MS3;
- consenso sui bassi mono sotto circa 80–120 Hz e somma consapevole della fase (non cancellare un basso in antifase):
  [research/user_complaints/taxonomy.md](../../research/user_complaints/taxonomy.md), ST-07 e principio P9;
  [research/competitors/stereo_imagers.md](../../research/competitors/stereo_imagers.md), principio 5 della sezione 21
  e riga 9 della sezione 22 ("fold" delle basse consapevole della fase). Il valore di 120 Hz usato da ASCE *Auto*
  sta in questo intervallo;
- limitazione del side solo sul canale S, così il fold-down non cambia, e "width guard" adattivo:
  `stereo_imagers.md`, sezione 22, riga 13; `taxonomy.md`, ST-03 ("Mono Loss Budget": `ρ_min = 2·10^(−B/10) − 1`);
- immagini con S > M che si riducono drasticamente in mono (Gerzon 1986):
  [research/mono_compatibility/mono_foldown.md](../../research/mono_compatibility/mono_foldown.md), sezioni 6.4 e
  6.5 punto 6.

Differenze tra ricerca e codice:

- la ricerca propone frequenza del bass mono nell'ordine 40–300 Hz con pendenza regolabile
  (`decorrelation_ms_fractional_delay.md` 4.5; ST-07 propone 40–300 Hz, default 100–120 Hz); il codice accetta
  20–500 Hz, tre pendenze, default spento;
- per il "fold" consapevole della fase la ricerca propone di stimare ritardo e polarità (GCC-PHAT) e allineare prima
  di sommare (P9; ST-07); *Fold* sceglie tra mid e side in base all'energia, senza stima del ritardo;
- il "Mono Loss Budget" di ST-03 è espresso in dB di perdita; il codice chiede una correlazione minima, a banda larga o per
  banda.
