# ZYGOTE STEREO IMAGER

Codice: [`Source/DSP/StereoImager/Imager.h`](../../Source/DSP/StereoImager/Imager.h),
[`Imager.cpp`](../../Source/DSP/StereoImager/Imager.cpp),
[`Decorrelator.h`](../../Source/DSP/StereoImager/Decorrelator.h). Convenzioni matematiche:
[`docs/mathematics/CONVENTIONS.md`](../mathematics/CONVENTIONS.md).

## Scopo

Controllare la larghezza e la posizione dell'immagine: larghezza con quattro strategie (*Classic*, *Decorrelate*,
*Spectral*, *Haas*), guadagni di mid e side, rotazione e bilanciamento, elaborazione M/S multibanda (da 1 a 8 bande,
con larghezza, guadagni e pan per banda) e larghezza dinamica (attacchi al centro, code più larghe).

## Posizione nel flusso

Secondo stadio della catena d'immagine (`Repair → Imager → Shaper`), vedi [`engine.md`](engine.md). Con tutti i
controlli neutri (o `Imager On` spento) e le rampe concluse lo stadio è saltato: uscita = ingresso, bit per bit.

## Flusso del segnale

```
L, R → M = (L+R)/√2, S = (L−R)/√2
  → multibanda (guadagni, larghezza e pan per banda; solo/mute)       [dissolvenza 20 ms rispetto alla banda intera]
  → strategia di larghezza (Classic | Decorrelate | Spectral | restringimento comune)
      └─ guardia dei transitori sulla copia decorrelata
  → larghezza dinamica (S × guadagno dinamico)
  → M × guadagno mid, S × guadagno side
  → L, R → [Haas: R ritardato] → rotazione → bilanciamento
```

Ogni guadagno segue una rampa lineare di 20 ms; il ritardo Haas una rampa di 50 ms.

## 0. Motore 0.3 e motore 0.2

Il parametro `Engine` (pagina GLOBAL) sceglie quale versione suona. Ciò che è stato salvato con la 0.1 o la 0.2 si apre con il
motore 0.2, descritto nelle sezioni seguenti, e suona campione per campione come allora. Il motore 0.3 cambia due parti.

**Crossover che entrano scivolando** ([`BandTree.h`](../../Source/DSP/Core/BandTree.h)). Stesse bande, stesse pendenze. Il motore 0.2
accendeva il multibanda con una dissolvenza tra il segnale diretto e la somma delle bande: a ogni crossover i due sono in
controfase, e a metà strada la frequenza di taglio spariva. Qui uno split nuovo entra in cima allo spettro, dove il suo
passa-tutto è trasparente, e scende al suo posto (90 ottave al secondo: 20 kHz → 100 Hz in 85 ms); chi esce fa la strada
inversa; un crossover spostato scivola. Durante tutto il percorso il livello di una sinusoide su un crossover resta entro
±0,7 dB. Un solo passa-tutto per split, invece di uno per split e per banda, e mid e side calcolati insieme (SSE2): con 8 bande
costa un quinto. In alternativa le bande possono essere a fase lineare: [`linear_phase.md`](linear_phase.md).

**Un altro decorrelatore** ([`Diffuser.h`](../../Source/DSP/StereoImager/Diffuser.h)) per *Decorrelate* e *Spectral*:

```
x → low shelf → cancello → ritardo puro → 8 o 12 passa-tutto del secondo ordine → × guadagno
```

- Le costanti (ritardo, shelf, frequenza e Q di ogni sezione) vengono da una ricerca numerica che minimizza il colore di ogni
  canale: scarto massimo su un sesto d'ottava più increspatura attraverso filtri larghi un ERB, con il decadimento di ogni
  banda non più lungo di quello della 0.2. Un breve ritardo puro fa sopra 3 kHz ciò che facevano 12 sezioni: il suo pettine è
  più fine dei filtri dell'orecchio.
- **Il ritardo è look-ahead.** La copia è comunque in ritardo di 2–3 ms: il cancello guarda il mid mentre entra e si chiude
  all'ingresso della catena prima che l'attacco ci arrivi. L'attacco non viene sbavato affatto; ciò che già risuona continua.
  `Transient Guard` è la profondità: 30 dB al 50 %, 60 dB al 100 %. Si riapre dopo circa 10 ms, per il corpo del suono.
- Due disegni: corto (*Eco*, *Low Latency*: 2,0 ms, 8 sezioni) e denso (*Balanced* e oltre: 3,3 ms, 12 sezioni). Le sezioni
  lavorano in catena di montaggio, due alla volta: quello denso costa quasi quanto quello corto, e l'allargamento intero il 40 %
  in meno del motore 0.2.
- A parità di `Width` la larghezza è quella della 0.2 (entro 1 dB), e il fold-down mono resta esatto.

| Sorgente mono allargata a S/M −6 dB | Motore 0.2 | **Motore 0.3** | 0.3, *Low Latency* |
|---|---|---|---|
| colorazione massima di un canale (1/6 d'ottava) | 5,0 dB | **3,5 dB** | 4,9 dB |
| colorazione attraverso filtri larghi come l'orecchio, efficace | 1,4 dB | **0,6 dB** | 1,3 dB |
| la stessa, sopra 1 kHz | 1,0 dB | **0,1 dB** | 0,2 dB |
| il side resta entro 30 dB da un attacco per (guardia 50 %) | 5 ms | **0 ms** | 0 ms |
| energia del side nei 30 ms dopo un attacco, contro il centro | −9,3 dB | **−32,8 dB** | −32,5 dB |

Con la guardia a zero la copia densa resta vicina all'attacco per 10 ms, quella corta per 6: è il caso in cui conviene *Low
Latency*. Confronto con altri prodotti: [`COMPETITIVE.md`](../benchmarks/COMPETITIVE.md).

## 1. Multibanda

- **Bande.** L'interfaccia offre 1, 2, 3, 4, 6 o 8 bande. Mid e side passano per lo stesso albero di crossover
  Linkwitz-Riley con compensazione di fase ([`CONVENTIONS.md`](../mathematics/CONVENTIONS.md) §7.5): le bande sommano a
  un passa-tutto dell'ingresso.
- **Frequenze di crossover.** `f_j = clamp(Crossover_j, 1,05·f_(j−1), 0,45·fs)`, partendo da 20 Hz: ogni frequenza è
  almeno il 5 % sopra la precedente. Default: 120, 400, 1200, 3000, 6000, 10000, 14000 Hz (si usano le prime
  `bande − 1`).
- **Per banda `b`** (rampe di 20 ms):

  ```
  udibile = non muta e (nessun solo attivo oppure banda in solo)
  g_mid,b  = udibile ? 10^(Mid_b/20)                    : 0        (Mid_b limitato a −24…+12 dB)
  g_side,b = udibile ? Width_b · 10^(Side_b/20)         : 0        (Width_b 0…2; Side_b −60…+12 dB)
  M_b ← g_mid,b·M_b,   S_b ← g_side,b·S_b
  pan p_b (−1…1), sulla coppia L/R della banda:
      θ_b = (p_b + 1)·π/4
      L_b = √2·cos θ_b·(M_b + S_b)/√2,   R_b = √2·sin θ_b·(M_b − S_b)/√2
      M_b = (L_b + R_b)/√2,  S_b = (L_b − R_b)/√2
  M = Σ M_b,   S = Σ S_b
  ```

  Il pan per banda è a potenza costante con guadagno unitario al centro (`√2·cos θ` e `√2·sin θ`): una banda spostata
  conserva la sua potenza stereo; agli estremi un canale si azzera e l'altro sale di 3 dB. Permette di collocare
  regioni di frequenza diverse in punti diversi.
- **Attivazione.** Il percorso multibanda entra solo con più di una banda e almeno un'impostazione di banda non
  neutra (altrimenti l'unico effetto sarebbe la fase del crossover), con una dissolvenza incrociata di 20 ms rispetto
  al segnale a banda intera.

## 2. Strategie di larghezza

`w` = `Width` (0–2, cioè 0–200 %). Il restringimento (`w ≤ 1`) è uguale in tutte le strategie: `S ← w·S`. La
larghezza oltre 1 appartiene alla strategia: `extra = max(0, w − 1)·fade`, dove `fade` è la dissolvenza tra
strategie.

| Strategia | Formula nel codice | Fold-down mono |
|---|---|---|
| Classic | `S ← (min(w, 1) + extra)·S` (a regime `w·S`) | invariato |
| Decorrelate | `S ← min(w, 1)·S + extra·0,7·gG·D_A(HP(M))` | invariato |
| Spectral | `S ← min(w, 1)·S + extra·0,7·gG·(0,5·D_A(M_300–2500) + D_B(M_>2500))` | invariato |
| Haas | `S ← min(w, 1)·S`, poi il canale destro ritardato di `(w − 1)·t_max` ms | cambia (filtro a pettine) |

- `HP`: passa-alto SVF di Butterworth alla frequenza `Decorrelation Low Cut` (40–2000 Hz, default 250 Hz).
- *Spectral*: il mid è diviso con due split LR4 a 300 Hz e 2,5 kHz; sotto 300 Hz non si aggiunge nulla, tra 300 Hz e
  2,5 kHz la copia decorrelata pesa metà, sopra 2,5 kHz per intero. In questo modo la frequenza `Decorrelation Low
  Cut` non è usata.
- `gG`: guadagno della guardia dei transitori (sezione 3).
- **Decorrelatori** (`Decorrelator`): cascate di `N` sezioni passa-tutto del secondo ordine (`AllPass2`, forma
  diretta trasposta con 3 moltiplicazioni per campione, stessa funzione di trasferimento del passa-tutto SVF; modulo
  1 a ogni frequenza), con `Q` alternato 0,55 (indici pari) e 1,6 (dispari). Disposizione **ibrida**: il 15 % delle
  sezioni (almeno una) tra `f_low` e 900 Hz, le altre tra 1 kHz e `f_high`, a passi logaritmici, entrambe le griglie
  spostate di `offset` passi. `D_A`: da 200 Hz a 14 kHz, offset 0; `D_B`: da 300 Hz a 16 kHz, offset di mezzo passo,
  così i due sono decorrelati anche tra loro. Nessuna linea di ritardo e nessuna retroazione: la fase gira di 360° per
  sezione attorno alla sua frequenza; il ritardo di gruppo di ogni sezione vale `2·Q/(π·f_i)` (5,1 ms per `Q = 1,6` a
  200 Hz, meno di 1 ms sopra 1 kHz; [`CONVENTIONS.md`](../mathematics/CONVENTIONS.md) §7.1). I denormali sono
  azzerati negli stati ogni 64 campioni.

  **Perché ibrida.** Aggiunta al side (`L = M + gD`, `R = M − gD`), la copia lascia esatto il fold-down mono ma
  colora ogni canale di `|1 ± g·D|`: più fitti sono i giri di fase, più fine è l'increspatura e meno la sente un
  filtro uditivo. Sotto 1 kHz i filtri uditivi sono larghi e il ritardo di gruppo (quindi lo sbavamento degli attacchi)
  è lungo: lì servono poche sezioni; sopra servono fitte. Simulazione con `g = 0,6` (colorazione = scarto massimo di
  un canale visto da filtri larghi un ERB; decadimento = tempo perché l'energia della copia nella banda 250–500 Hz
  scenda di 30 dB):

  | Disposizione | Sezioni | Colorazione (ERB) | Decadimento 250–500 Hz |
  |---|---|---|---|
  | logaritmica (prima versione) | 8 | 6,7 dB | 20,5 ms |
  | logaritmica | 16 | 3,5 dB | 25,8 ms |
  | ibrida (Balanced) | 20 | 3,5 dB | 20,7 ms |
  | ibrida (Ultra) | 32 | 2,7 dB | 25,8 ms |

  Nel confronto a parità di larghezza ([`COMPETITIVE.md`](../benchmarks/COMPETITIVE.md), T3) la colorazione
  misurata a 1/6 d'ottava è scesa da 9,0 a 5,0 dB.
- **Cambio di strategia.** La larghezza extra della strategia corrente scende a zero in 20 ms, poi entra la nuova
  in 20 ms. Se si torna alla strategia ancora attiva (A → B → A rapido), la si fa risalire subito.
- **Haas.** Il ritardo bersaglio vale `(w − 1)·t_max` (con `t_max` = `Haas Max Delay`, 1–30 ms, default 12 ms) solo
  quando la strategia corrente e quella richiesta sono entrambe *Haas*, altrimenti 0. Rampa lineare di 50 ms; linea
  di 35 ms più 16 campioni; lettura con l'interpolazione della qualità scelta. Il canale destro viene sostituito
  dalla sua versione ritardata.

Fold-down mono: le prime tre strategie modificano solo `S` (prima dei guadagni di mid e side), quindi
`(L + R)/2 = M/√2` resta quello d'ingresso (forma "M ± D" della ricerca per le due decorrelanti). *Haas* somma `L` e
`R` ritardato: notch a `(2k + 1)/(2τ)`, per esempio con `τ = 12 ms` il primo a 41,7 Hz e poi ogni 83,3 Hz
([research/mono_compatibility/mono_foldown.md](../../research/mono_compatibility/mono_foldown.md), sezione 6.1).

## 3. Guardia dei transitori e larghezza dinamica

Un unico rivelatore sul mid (dopo il multibanda) serve alla guardia e alla larghezza dinamica; gira solo quando una
delle due è attiva:

```
p0 = M²;  p = media a un polo di 1 ms
veloce: attacco 1 ms, rilascio 15 ms        lento: attacco 40 ms, rilascio 150 ms
diff = dB(veloce) − dB(lento)
attacco = smoothstep(diff; 3, 10)           decadimento = smoothstep(−diff; 3, 9)
```

**Guardia dei transitori** (`Transient Guard`, solo in *Decorrelate* e *Spectral* con `w > 1`):
`T_h` = attività d'attacco con salita istantanea e rilascio a un polo di 60 ms; `gG = 1 − g·T_h` (`g` =
`Transient Guard`, default 50 %). La copia decorrelata si abbassa sugli attacchi: il decorrelatore non sbava il
transitorio e la larghezza va alla parte sostenuta.

**Larghezza dinamica** (`Transient Center` `c_t` da 0 a 1, `Tail Width` `w_t` da −1 a +1):

```
target = (1 − c_t·attacco)·max(0, 1 + w_t·decadimento)
g_dyn: discesa istantanea, risalita con costante 80 ms
S ← g_dyn·S
```

Gli attacchi restano al centro; durante i decadimenti il side sale (fino a +6 dB con `w_t = +1`) o scende.
Telemetria: `imagerDynamicGainDb`.

## 4. Guadagni, rotazione, bilanciamento

- `M ← 10^(Mid Gain/20)·M` (−24…+12 dB), `S ← 10^(Side Gain/20)·S` (il DSP accetta −60…+12 dB, l'interfaccia
  −30…+12 dB).
- Rotazione `φ` (−45°…+45°), dopo il ritardo Haas: `L' = L·cos φ − R·sin φ`, `R' = L·sin φ + R·cos φ`. Conserva la
  potenza totale e cambia il fold-down (a 45° il canale destro sparisce dal mono).
- Bilanciamento lineare `b` (−1…+1): `b > 0` moltiplica `L` per `1 − b`, `b < 0` moltiplica `R` per `1 + b`.

## Modi di qualità

Il parametro `Quality` (escluso dai preset) agisce su imager e doubler; tutti i modi hanno latenza zero.

| Qualità | Sezioni dei decorrelatori | Interpolazione dei ritardi modulati (Haas, doppi) |
|---|---|---|
| Eco | 12 | Hermite |
| Low Latency | 20 | Hermite |
| Balanced (default) | 20 | Hermite |
| High | 28 | Lagrange 5 |
| Ultra | 32 | Lagrange 7 |

Con il motore 0.3 le sezioni sono 8 in *Eco* e *Low Latency* e 12 negli altri modi.

*Low Latency* e *Balanced* hanno le stesse impostazioni. Il cambio di qualità riprogetta i decorrelatori nel thread
audio, senza allocazioni, e ne azzera lo stato.

## Parametri

| Parametro (ID) | Intervallo | Default |
|---|---|---|
| Imager On (`imagerOn`) | on/off | on |
| Width (`width`) | 0–200 % | 100 % |
| Width Mode (`widthMode`) | Classic, Decorrelate, Spectral, Haas | Classic |
| Mid Gain (`midGain`) | −24…+12 dB | 0 dB |
| Side Gain (`sideGain`) | −30…+12 dB | 0 dB |
| Balance (`balance`) | −1…+1 (mostrato L/R) | 0 |
| Rotation (`rotation`) | −45…+45° | 0° |
| Decorrelation Low Cut (`decorrelationLow`) | 40–2000 Hz | 250 Hz |
| Haas Max Delay (`haasMax`) | 1–30 ms | 12 ms |
| Bands (`bands`) | 1, 2, 3, 4, 6, 8 | 1 |
| Crossover k (`crossoverk`, k = 1…7) | 30–18000 Hz | 120, 400, 1200, 3000, 6000, 10000, 14000 Hz |
| Band k Width (`bandWidthk`) | 0–200 % | 100 % |
| Band k Mid (`bandMidk`) | −24…+12 dB | 0 dB |
| Band k Side (`bandSidek`) | −30…+12 dB | 0 dB |
| Band k Pan (`bandPank`) | −1…+1 | 0 |
| Band k Solo / Mute (`bandSolok`, `bandMutek`) | on/off | off |
| Transient Center (`transientCenter`) | 0–100 % | 0 |
| Tail Width (`tailWidth`) | −100…+100 % | 0 |
| Transient Guard (`decorrelationGuard`) | 0–100 % | 50 % |

I commenti di `Parameters.h` indicano per mid e side di banda gli intervalli −12…+12 e −24…+12 dB; interfaccia e DSP
usano −24…+12 e −30…+12 (DSP fino a −60) dB.

## Latenza e CPU

- Latenza: zero. Il ritardo Haas è un effetto, non una latenza compensata.
- Multibanda con `N` bande: per ciascuno di M e S, `N − 1` split LR4 e `(N − 1)·(N − 2)/2` passa-tutto (con 8 bande:
  28 + 21 sezioni SVF per canale M/S).
- *Decorrelate*: un passa-alto e `N` sezioni passa-tutto (4–16 secondo la qualità); *Spectral*: due split LR4 e due
  decorrelatori.
- Haas: una lettura interpolata; rotazione: `cos` e `sin` per campione quando `φ ≠ 0`.

## Verifiche automatiche

- `Classic width scales the side: 0 % is mono, 200 % adds 6 dB of side` (`tests/Unit/ModuleTests.cpp`): con `w = 0`
  side nullo; con `w = 0,5` e `2` la larghezza cambia di `20·log10(w)` ± 0,05 dB; mid invariato ± 0,01 dB.
- `Decorrelate widens a mono source and leaves its mono fold-down unchanged`: *Decorrelate* e *Spectral* a 200 % su
  rumore mono: correlazione < 0,85, larghezza > −12 dB, errore del fold-down sotto −100 dB.
- `A quick strategy change and back restores the strategy's width`: un blocco in *Classic* e ritorno a *Decorrelate*:
  correlazione finale < 0,85.
- `Haas widening changes the mono fold-down (documented trade-off)`: correlazione < 0,5 e fold-down diverso
  dall'ingresso.
- `All-pass sections and the decorrelator keep the magnitude` (`PrimitivesTests.cpp`): 16 sezioni, modulo 0 ± 0,01 dB
  a 60, 400, 2500 e 9000 Hz.
- `Per-band pan moves only its band` e `Transient guard: less decorrelated side on attacks, the same on sustained
  sound` (`AnalysisTests.cpp`): con due bande (crossover 1,5 kHz) e pan della banda alta tutto a destra, il tono a
  6 kHz sparisce dal canale sinistro (sotto −40 dB), quello a 200 Hz resta (± 0,3 dB) e nel canale destro il tono a
  6 kHz sale di 3,01 dB (± 0,3 dB, pan a potenza costante); con guardia al 100 % il side nei 12,5 ms dopo un click
  scende di almeno 3 dB e sul suono sostenuto resta entro ±1,5 dB.

## Limiti noti

- **Haas e altezza.** Cambiare la larghezza in modo *Haas* sposta il ritardo del canale destro con una rampa di
  50 ms, che è un ritardo variabile ([`CONVENTIONS.md`](../mathematics/CONVENTIONS.md) §6): un salto da 100 % a 200 %
  con `t_max = 12 ms` fa scorrere il ritardo di 12 ms in 50 ms (pendenza 0,24), cioè circa −475 cents per 50 ms sul
  canale destro; il ritorno vale circa +372 cents.
- **Haas e mono.** Il fold-down ha un filtro a pettine; il modo non è compatibile con il mono e il codice lo dichiara.
- **Colorazione per canale.** Nelle strategie decorrelanti ogni canale vale `M ± D`: la somma mono è esatta, i singoli
  canali hanno una risposta che dipende dalla fase del decorrelatore. È misurata nella sezione 0 e in
  [`COMPETITIVE.md`](../benchmarks/COMPETITIVE.md): ridotta, non eliminata.
- **Commutazioni (motore 0.2).** La dissolvenza di attivazione del multibanda (20 ms) somma percorso diretto e percorso diviso: a
  metà dissolvenza c'è un minimo alle frequenze di crossover ([`CONVENTIONS.md`](../mathematics/CONVENTIONS.md) §7.5).
  Il cambio di qualità azzera lo stato dei decorrelatori.
- **Controlli lineari.** `Width` è lineare da 0 a 200 % e il bilanciamento è lineare, non a potenza costante.

## Riferimenti alla ricerca

Scelte del codice che vengono dalla ricerca:

- larghezza tramite il side come base mono-invariante e iniezione nel side di una copia decorrelata del mid
  ("M ± D", mono = 2M esatto) come modo di default delle strategie decorrelanti:
  [research/scientific_papers/decorrelation_ms_fractional_delay.md](../../research/scientific_papers/decorrelation_ms_fractional_delay.md),
  sezioni 3.1, 3.5, 4.2, regole D1 (modo *Mono-safe*) e MS1;
  [research/mono_compatibility/mono_foldown.md](../../research/mono_compatibility/mono_foldown.md), sezione 6.7 e regola
  MC2;
- decorrelazione limitata in banda, bassi coerenti di default, soglia regolabile (150–300 Hz), azione soprattutto
  sopra circa 500 Hz e componenti sopra circa 3 kHz che allargano:
  [research/psychoacoustics/correlation_width_localisation.md](../../research/psychoacoustics/correlation_width_localisation.md),
  regola R4 e sezione 1.2 (Blauert & Lindemann 1986a); regola D2;
- filtri deterministici (nessuna fase casuale): regola D3;
- transitori separati dalla parte sostenuta, decorrelando soprattutto quest'ultima: regola D4;
  [research/user_complaints/taxonomy.md](../../research/user_complaints/taxonomy.md), ST-05 e principio P8;
  [research/competitors/stereo_imagers.md](../../research/competitors/stereo_imagers.md), sezione 22, riga 10 (citata
  nel commento di `Imager.h`);
- il ritardo intercanale non va presentato come compatibile con il mono e ha zone d'uso precise:
  `correlation_width_localisation.md`, regole R8 e R9; `taxonomy.md`, ST-04;
- crossover a fase minima con compensazione passa-tutto e rotazioni di fase identiche sui due percorsi:
  `mono_foldown.md`, sezione 6.1; `stereo_imagers.md`, sezione 22, riga 7; `taxonomy.md`, ST-05;
- rotazione L/R e suo effetto sul mono: `decorrelation_ms_fractional_delay.md`, sezione 4.6; pan per frequenza:
  `stereo_imagers.md`, schede 5 e 9.

Differenze tra ricerca e codice:

- la ricerca propone un secondo modo dichiarato "Full", con passa-tutto o velvet noise su entrambi i canali e
  increspatura mono misurata (regola D1), e decorrelatori con durata effettiva di 10–30 ms e inviluppo decrescente
  (regola D5); il codice ha solo la forma "M ± D" con sezioni passa-tutto brevi, senza linee di ritardo;
- la ricerca chiede di pubblicare per ogni impostazione ICC per banda, increspatura mono, colorazione per canale e
  sbavatura dei transienti (regola D6; `stereo_imagers.md`, sezione 22, riga 2): colorazione e sbavatura sono pubblicate per i
  modi principali, non per ogni impostazione;
- la ricerca suggerisce una mappatura del controllo fine vicino a ICC = 1 (regola R5); `Width` è lineare;
- la ricerca colloca l'uso "doubling/Haas" tra 10 e 40 ms e segnala l'eco possibile sui transitori (R8): il ritardo
  Haas del codice arriva a 30 ms;
- le catene di passa-tutto sbavano i transitori (Moorer 1979, sezione 3.3 della ricerca): il codice usa sezioni del
  secondo ordine senza linee di ritardo e la guardia dei transitori, non un decorrelatore a inviluppo decrescente.
