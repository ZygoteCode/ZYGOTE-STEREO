# Convenzioni matematiche di ZYGOTE STEREO

Questo documento fissa le convenzioni che tutto il DSP usa: Mid/Side, fold-down mono, misure del campo stereo,
legge di pan, decibel e costanti di tempo, relazione tra pendenza del ritardo e altezza, filtri e interpolatori.
Ogni formula è quella implementata nel codice, citato per file. I primitivi stanno in `Source/DSP/Core/`
(`MathUtils.h`, `Filters.h`, `DelayLine.h`, `Modulation.h`, `Fft.h`); le misure del campo stereo in
`Source/DSP/Analysis/StereoAnalyzer.h` (struttura `Moments`).

Notazione: `L`, `R` canali; `fs` frequenza di campionamento; `LL = E[L²]`, `RR = E[R²]`, `LR = E[L·R]`, dove `E[·]`
è la media esponenziale effettivamente calcolata dal modulo che la usa (costanti di tempo indicate nei documenti di
modulo). Le formule sono scritte in testo semplice: `√` radice, `·` prodotto, `log10` logaritmo decimale.

---

## 1. Decibel, costanti di tempo e funzioni di base

`Source/DSP/Core/MathUtils.h`:

| Funzione | Formula | Note |
|---|---|---|
| `dbToGain(dB)` | `10^(dB/20)` | |
| `gainToDb(g)` | `20·log10(g)` se `g > 1e-12`, altrimenti `-240` | il valore `-240 dB` è il "silenzio" convenzionale |
| `powerToDb(p)` | `10·log10(p)` se `p > 1e-24`, altrimenti `-240` | |
| `dbToPower(dB)` | `10^(dB/10)` | |
| `onePoleCoefficient(τ, fs)` | `a = exp(-1/(τ·fs))` | `a = 0` se `τ ≤ 0` |
| `smoothstep(x, lo, hi)` | `t²·(3 − 2t)`, con `t = clamp((x − lo)/(hi − lo), 0, 1)` | 0 sotto `lo`, 1 sopra `hi` |
| `centsToRatio(c)` | `2^(c/1200)` | |
| `sanitise(x)` | `x` se finito, altrimenti `0` | applicato a ogni campione d'ingresso |
| `flushTiny(x)` | `0` se `abs(x) < 1e-30`, altrimenti `x` | negli stati dei filtri ricorsivi (anti-denormali) |

**Filtro a un polo.** Ovunque nel codice la media esponenziale è scritta `y = x + a·(y − x)`, cioè
`y += (1 − a)·(x − y)` con `a = exp(-1/(τ·fs))`: dopo un gradino, `y` raggiunge il 63 % del salto in `τ` secondi
(convenzione del 63 %). Quando il filtro gira a una frequenza di controllo diversa da `fs` (per esempio ogni 32
campioni), il coefficiente è calcolato con quella frequenza (`onePoleCoefficient(τ, fs/32)`), quindi `τ` resta in
secondi reali.

**Inseguitori con attacco e rilascio.** Quando un documento indica "attacco `τa`, rilascio `τr`" il codice usa il
coefficiente di attacco se il nuovo valore supera lo stato e quello di rilascio altrimenti:
`y = x + (x > y ? aAttacco : aRilascio)·(y − x)`. Alcuni moduli usano un attacco istantaneo:
`g = target < g ? target : target + aRilascio·(g − target)`.

**Rampe lineari (`LinearSmoother`, `Modulation.h`).** `prepare(fs, T)` fissa `N = max(1, round(T·fs))` passi;
`setTarget(v)` fa partire una rampa lineare che arriva a `v` in esattamente `N` campioni
(`Δ = (v − corrente)/N`). Nota: se il bersaglio cambia a ogni campione (come accade per alcuni guadagni di
`Repair` e `VoiceDoubler`), ogni passo vale `(v − corrente)/N`, quindi la rampa si comporta come un filtro a un
polo con costante di tempo di circa `N` campioni (`T` secondi).

**Indicatore di attacco.** Più moduli (analisi, imager, doubler) rilevano gli attacchi con lo stesso schema:
due inseguitori di potenza, uno veloce e uno lento, e
`attacco = smoothstep(dB(veloce) − dB(lento); 3, 10)` (0 sotto 3 dB di differenza, 1 sopra 10 dB). L'imager usa
anche il simmetrico `decadimento = smoothstep(dB(lento) − dB(veloce); 3, 9)`. Le costanti di tempo dei due
inseguitori sono diverse per modulo e sono riportate nei rispettivi documenti.

---

## 2. Mid/Side ortonormale

Tutto il DSP usa la forma **ortonormale** (conserva l'energia):

```
M = (L + R)/√2          S = (L − R)/√2
L = (M + S)/√2          R = (M − S)/√2
L² + R² = M² + S²       (identità di energia, campione per campione)
```

In codice: `kSqrtHalf = 0.70710678118654752440` (`MathUtils.h`), usato da `Imager`, `Repair`, `Shaper`, `Motion`,
dal guardiano di integrità e dallo stadio di integrità del motore (`StereoEngine.cpp`).

Le tre convenzioni M/S in circolazione differiscono solo per un fattore di scala
([research/scientific_papers/decorrelation_ms_fractional_delay.md](../../research/scientific_papers/decorrelation_ms_fractional_delay.md),
sezione 4.1):

| Convenzione | Codifica | Centro mono (L = R = 1) | Uso in ZYGOTE STEREO |
|---|---|---|---|
| Blumlein/Gerzon | `M = L+R`, `S = L−R` | `M = 2` | non usata |
| Semisomma | `M = (L+R)/2`, `S = (L−R)/2` | `M = 1` | solo per l'ascolto: monitor Mono/Mid e Side (`Monitor.h`) |
| Ortonormale | `M = (L+R)/√2`, `S = (L−R)/√2` | `M = √2` | tutta l'elaborazione e tutte le misure |

La ricerca chiede di usare la forma ortonormale per le misure di energia e di non mescolare convenzioni tra moduli
(regola citata nella sezione 4.1 del documento sopra). Il codice la segue per l'elaborazione; il monitor usa la
semisomma perché riproduce ciò che un altoparlante mono suona (vedi sezione 3).

Potenze in funzione dei momenti dei canali (`Moments::midPower`, `Moments::sidePower`):

```
E[M²] = (LL + RR + 2·LR)/2
E[S²] = max(0, (LL + RR − 2·LR)/2)
E[M²] + E[S²] = LL + RR
```

---

## 3. Fold-down mono

Il fold-down mono di riferimento è la **semisomma** `(L + R)/2 = M/√2`, riprodotta su entrambi i canali. La usano:

- il monitor `Mono` (e `Mid`, identico) e il `Mono Delta` (`Source/DSP/Monitoring/Monitor.h`);
- il bus mono → mono del processore, che elabora una coppia stereo e restituisce `(L + R)/2`
  (`Source/PluginProcessor/PluginProcessor.cpp`);
- la sorgente dei due doubler (`0.5·(l + r)`, `Doubler.cpp`, `VoiceDoubler.cpp`);
- l'auto gain, che confronta la potenza del fold-down secco e di quello elaborato (`StereoEngine.cpp`).

Un'elaborazione che modifica solo `S` lascia il fold-down identico, perché `(L' + R')/2 = M/√2` qualunque sia `S'`.
Su questa proprietà si basano le strategie di larghezza *Classic*, *Decorrelate* e *Spectral*, il soffitto del side
di `Repair`, il pavimento di correlazione del guardiano e la profondità di `Shaper`. Vale per il fold-down
elettrico ideale `L + R`: con guadagni diversi tra i canali, con la riproduzione di un solo canale o con la somma
acustica non vale più ([decorrelation_ms_fractional_delay.md](../../research/scientific_papers/decorrelation_ms_fractional_delay.md),
sezione 4.3; [research/mono_compatibility/mono_foldown.md](../../research/mono_compatibility/mono_foldown.md), sezione 6.6).

---

## 4. Misure del campo stereo

Tutte le misure di SPAE derivano dai tre momenti `LL`, `RR`, `LR` (`Moments` in `StereoAnalyzer.h`).

| Misura | Formula nel codice | Convenzioni e limiti |
|---|---|---|
| Correlazione | `ρ = LR/√(LL·RR)`, limitata a [−1, 1] | se `√(LL·RR) ≤ 1e-20` vale **+1** per convenzione |
| Bilancio (dB) | `10·log10(LL/RR)` (positivo = sinistro più forte) | se `LL` o `RR ≤ 1e-20` vale **0 dB**; nei report limitato a ±40 dB |
| Larghezza S/M (dB) | `powerToDb(E[S²]) − powerToDb(E[M²])` | nei report limitata a [−60, +30] dB |
| Rapporto mono | `(LL + RR + 2·LR)/(2·(LL + RR))` | 1 se `LL + RR ≤ 1e-20`; in dB `10·log10`, con minimo −60 dB |
| Asse principale (gradi) | `θ = 0.5·atan2(2·LR, LL − RR)·180/π` | intervallo (−90°, 90°]; 45° = centro |
| Dispersione (spread) | `λmin/λmax`, con `λ = (LL+RR)/2 ± √(((LL−RR)/2)² + LR²)` | 0 se `λmax ≤ 1e-20` |

**Rapporto mono.** È la potenza del fold-down `E[((L+R)/2)²]` divisa per la potenza media dei canali
`(LL + RR)/2`. Con la correlazione pesata sul livello `c = 2·LR/(LL + RR)` vale esattamente `(1 + c)/2`: è la
"quota mono" `R_b` della ricerca ([mono_foldown.md](../../research/mono_compatibility/mono_foldown.md), sezioni 6.2 e
6.5). In dB: 0 dB per canali identici, −3,01 dB per canali incorrelati di pari livello, −∞ (limitato a −60 dB) per
canali opposti.

**Larghezza e correlazione.** Con canali di pari livello `P` e correlazione `ρ`: `E[M²] = P·(1 + ρ)`,
`E[S²] = P·(1 − ρ)`, quindi `S/M = (1 − ρ)/(1 + ρ)`. Moltiplicare `S` per `w` aggiunge `20·log10(w)` dB alla
larghezza.

**Asse principale e dispersione.** `θ` è la direzione dell'autovettore principale della matrice di covarianza
`[[LL, LR], [LR, RR]]`, misurata dall'asse del canale sinistro: 0° = solo sinistro, 45° = centro, 90° = solo destro,
valori negativi = componente prevalente in antifase (−45° per `R = −L`). Per una sorgente coerente con guadagni
`(cos α, sin α)` vale `θ = α`. La dispersione è il rapporto tra il più piccolo e il più grande autovalore: 0 per una
sola direzione coerente, 1 per due canali incorrelati di pari livello. Con canali di pari livello e `ρ ≥ 0` coincide
con il rapporto `E[S²]/E[M²]`. L'angolo è definito modulo 180°: `+90°` e `−90°` indicano la stessa direzione (solo
destro) e un passaggio tra i due estremi appare come un salto. Con `LR = 0` e `LL = RR` la direzione è indefinita
(`atan2(0, 0) = 0`, quindi `θ = 0°`) e va letta insieme a `spread = 1`.

Valori per segnali tipici:

| Segnale | ρ | Bilancio | S/M | Rapporto mono | θ | Spread |
|---|---|---|---|---|---|---|
| Mono al centro (`L = R`) | +1 | 0 dB | −∞ (−60 dB nei report) | 0 dB | 45° | 0 |
| Solo sinistro (`R = 0`) | +1 (convenzione) | 0 dB (convenzione) | 0 dB | −3,01 dB | 0° | 0 |
| Incorrelati, pari livello | 0 | 0 dB | 0 dB | −3,01 dB | indefinito (0°) | 1 |
| Antifase (`R = −L`) | −1 | 0 dB | +∞ (+30 dB nei report) | −∞ (−60 dB) | −45° | 0 |
| Coerente con pan `p` (sezione 5) | +1 | `20·log10(cot a)` | `20·log10(abs(tan(π/4 − a)))` | `10·log10((1 + sin 2a)/2)` | `(p + 1)·45°` | 0 |

Le due righe "per convenzione" sono una scelta del codice: un canale in silenzio digitale produce bilancio 0 dB e
correlazione +1, non ±∞ e un valore indefinito.

La ricerca avverte che la correlazione misura la somiglianza tra i canali, non la larghezza: una sorgente panpottata
in ampiezza ha `ρ = +1` in qualunque posizione
([research/psychoacoustics/correlation_width_localisation.md](../../research/psychoacoustics/correlation_width_localisation.md),
sezioni 1.4 e 2.1). Per questo SPAE riporta accanto alla correlazione la posizione (`θ`) e la dispersione.

---

## 5. Legge di pan e bilanciamento

**Pan a potenza costante** (`equalPowerPan`, `MathUtils.h`), con `p` in [−1, 1]:

```
a  = (clamp(p, −1, 1) + 1)·π/4
gL = cos a        gR = sin a        gL² + gR² = 1
p = 0:  gL = gR = 0,7071  (−3,01 dB al centro)
```

Dove il modulo deve restare a guadagno unitario al centro, il codice moltiplica per √2: `Shaper` (posizione del
mid), `Motion` (auto-pan), pan per banda dell'`Imager` (`√2·cos θ`, `√2·sin θ` con `θ = (p + 1)·π/4`, scritto
direttamente in `Imager.cpp`) e la somma dei doubler (`mix·√2`). Una sorgente coerente panpottata con `p` ha asse
principale `θ = (p + 1)·45°` (sezione 4). La ricerca indica il pan di livello a potenza costante come default
([correlation_width_localisation.md](../../research/psychoacoustics/correlation_width_localisation.md), regola R10).

**Bilanciamento lineare** (`Imager`, parametro `balance` in [−1, 1]): `b > 0` moltiplica `L` per `1 − b`, `b < 0`
moltiplica `R` per `1 + b`. È unitario al centro e azzera il canale opposto agli estremi; non è a potenza costante.

---

## 6. Cents, rapporti di frequenza e ritardo variabile

Leggere una linea di ritardo con ritardo `τ(t)` variabile (`y(t) = x(t − τ(t))`) cambia la frequenza istantanea
(effetto Doppler):

```
rapporto     r(t) = 1 − dτ/dt                     (τ in secondi, oppure in campioni per campione)
cents(t)     = 1200·log2(r) ≈ −(1200/ln 2)·dτ/dt = −1731,23·dτ/dt
```

Verifica della costante: `ln 2 = 0,693147…`, `1200/0,693147 = 1731,234`. Il codice usa `1731.2` (`Doubler.cpp`,
ampiezza del vibrato) e il commento di `DoubleVoice.h` usa 1731. Un ritardo che cresce abbassa l'altezza.

L'approssimazione lineare vale per pendenze piccole: l'errore relativo è circa `|dτ/dt|/2`. A 10 cents è
trascurabile (circa 0,03 cents); a 50 cents la forma lineare sovrastima di circa l'1,5 %.

Relazioni usate nel codice:

| Caso | Relazione | Dove |
|---|---|---|
| Detune statico di rapporto `ρ` | il ritardo varia di `(1 − ρ)` campioni a ogni campione | `DoubleVoice::process` (`ramp += 1 − ratio`) |
| Vibrato sinusoidale `τ = A·sin(2π·f·t)` | pendenza di picco `2π·f·A`, quindi `A = (c/1731,2)/(2π·f)` secondi per `c` cents di picco | `Doubler.cpp` |
| Tempo tra due giunzioni con finestra `W` | `T = W/abs(1 − ρ)` | `DoubleVoice.h` |
| Pendenza per cent | 1 cent ↔ 0,578 ms/s; 5 cents ↔ 2,89 ms/s; 10 cents ↔ 5,78 ms/s | ricerca, [doubling_science.md](../../research/vocal_doubling/doubling_science.md) §2.5 |

Con il vibrato calcolato dalla formula lineare la deviazione reale è lievemente asimmetrica: per 50 cents nominali
risulta circa +49,3 cents in salita e −50,7 cents in discesa.

Tempo tra due giunzioni con `W = 40 ms` (la finestra massima di `DoubleVoice`):

| Detune | `abs(1 − ρ)` | `T` |
|---|---|---|
| 10 cents | 0,00579 | 6,9 s |
| 25 cents | 0,01455 | 2,75 s |
| 50 cents | 0,02930 | 1,37 s |

I valori coincidono con la tabella della ricerca
([doubling_science.md](../../research/vocal_doubling/doubling_science.md), §3.2).

---

## 7. Filtri

### 7.1 SVF a trasformazione che preserva la topologia (TPT)

`class Svf` in `Filters.h` (il commento del codice cita Zavalishin, *The Art of VA Filter Design*, 2012). Una
sola sezione del secondo ordine fornisce passa-basso, passa-banda e passa-alto:

```
f  = clamp(f, 1 Hz, 0,49·fs)
g  = tan(π·f/fs)            k = 1/max(Q, 0,001)
a1 = 1/(1 + g·(g + k))      a2 = g·a1        a3 = g·a2

per ogni campione x:
v3 = x − ic2
v1 = a1·ic1 + a2·v3
v2 = ic2 + a2·ic1 + a3·v3
ic1 = 2·v1 − ic1            ic2 = 2·v2 − ic2          (con flushTiny)
lp = v2      bp = v1      hp = x − k·v1 − v2
```

Prototipi analogici corrispondenti (`s` normalizzato alla frequenza di taglio):

```
H_lp = 1/(s² + k·s + 1)       H_bp = s/(s² + k·s + 1)       H_hp = s²/(s² + k·s + 1)
```

La trasformazione bilineare con pre-distorsione (`g = tan(π·f/fs)`) rende esatta la frequenza caratteristica.
Uscite derivate:

- **passa-tutto del secondo ordine** `allPass(x) = x − 2·k·bp`, cioè
  `H_ap = (s² − k·s + 1)/(s² + k·s + 1)`, modulo 1 a ogni frequenza, fase −180° alla frequenza caratteristica;
- **passa-banda normalizzato** `bandPassNormalised(x) = k·bp`, guadagno 0 dB alla frequenza centrale.

Ritardo di gruppo di una sezione passa-tutto alla sua frequenza `f0` (prototipo analogico, derivazione):
`τg(f0) = 4·Q/(2π·f0) = 2·Q/(π·f0)`. Esempi: `Q = 1,6` a 200 Hz → 5,1 ms; `Q = 0,55` a 200 Hz → 1,75 ms;
`Q = 0,55` a 14 kHz → 0,025 ms.

`Q = 1/√2` (`kButterworthQ`) dà la sezione di Butterworth.

### 7.2 Biquad RBJ

`class Biquad` in `Filters.h` (formule dell'*Audio EQ Cookbook* di R. Bristow-Johnson, citato nel commento del
codice), forma diretta II trasposta:

```
y  = b0·x + z1
z1 = b1·x − a1·y + z2
z2 = b2·x − a2·y          (stati con flushTiny)
```

Progetto (`A = 10^(dB/40)`, `w0 = 2π·clamp(f, 1, 0,49·fs)/fs`, `cw = cos w0`, `sw = sin w0`, coefficienti divisi
per `a0`):

| Tipo | Parametri |
|---|---|
| Campana (`setPeak`) | `α = sw/(2·Q)`; `b0 = 1 + α·A`, `b1 = −2·cw`, `b2 = 1 − α·A`, `a0 = 1 + α/A`, `a1 = −2·cw`, `a2 = 1 − α/A` |
| Shelf (comune) | `α = sw/2·√((A + 1/A)·(1/S − 1) + 2)`, `t = 2·√A·α` (`S` = pendenza dello shelf) |
| Low shelf | `b0 = A·((A+1) − (A−1)·cw + t)`, `b1 = 2A·((A−1) − (A+1)·cw)`, `b2 = A·((A+1) − (A−1)·cw − t)`, `a0 = (A+1) + (A−1)·cw + t`, `a1 = −2·((A−1) + (A+1)·cw)`, `a2 = (A+1) + (A−1)·cw − t` |
| High shelf | `b0 = A·((A+1) + (A−1)·cw + t)`, `b1 = −2A·((A−1) + (A+1)·cw)`, `b2 = A·((A+1) + (A−1)·cw − t)`, `a0 = (A+1) − (A−1)·cw + t`, `a1 = 2·((A−1) − (A+1)·cw)`, `a2 = (A+1) − (A−1)·cw − t` |

Il quarto argomento di `setLowShelf`/`setHighShelf` è la pendenza `S` (default 1); quello di `setPeak` è `Q`. Valori
usati: `S = 0,5` (inclinazione del side in `Shaper`), `S = 0,6` (tono dei doubler), `S = 0,7` (shelf delle
consonanti e timbro per voce del Voice Doubler); `Q = 0,7` (focus di `Shaper`). Sono filtri a fase minima.

### 7.3 Passa-tutto del primo ordine (`AllPass1`)

Il codice calcola `y = c·x + x[n−1] − c·y[n−1]`, cioè `H(z) = (c + z⁻¹)/(1 + c·z⁻¹)`, con
`c = (t − 1)/(t + 1)`, `t = tan(π·f/fs)`, che porta la fase a −90° alla frequenza `f`; `c` è limitato a ±0,999.
Il commento della classe scrive invece `y = −c·x + x[n−1] + c·y[n−1]` (convenzione di segno opposta): vale il codice.
In questa versione la classe non è usata da nessun modulo.

### 7.4 Linkwitz-Riley del quarto ordine e proprietà della somma

`class LinkwitzRiley4` in `Filters.h`: ogni uscita è la cascata di due sezioni SVF di Butterworth (`Q = 1/√2`) alla
stessa frequenza `fc`:

```
low  = LP(LP(x))      H_low  = 1/(s² + √2·s + 1)²
high = HP(HP(x))      H_high = s⁴/(s² + √2·s + 1)²
```

Proprietà della somma: poiché `(s² − √2·s + 1)·(s² + √2·s + 1) = s⁴ + 1`,

```
H_low + H_high = (s⁴ + 1)/(s² + √2·s + 1)² = (s² − √2·s + 1)/(s² + √2·s + 1)
```

cioè un passa-tutto del secondo ordine con `Q = 1/√2` alla frequenza di crossover: modulo piatto, fase che ruota
di 360° attraverso `fc` (−180° a `fc`). Ogni uscita vale −6,02 dB a `fc` e scende di 24 dB/ottava. Poiché tutte le
sezioni usano la stessa trasformazione bilineare (stessi `g` e `k`), l'identità vale anche nel dominio digitale, a
meno degli arrotondamenti. `LinkwitzRiley4::allPass` è proprio questo passa-tutto (una SVF con `Q = 1/√2`) e serve a
dare la stessa fase alle bande che non attraversano uno split.

### 7.5 Albero di crossover a N bande con compensazione

`class Crossover` in `Filters.h`, da 1 a 8 bande, `N − 1` frequenze crescenti `f0 < f1 < … < f(N−2)`:

```
resto = x
banda j      = LP_j(resto),   resto = HP_j(resto)       per j = 0 … N−2
banda N−1    = resto
compensazione: la banda b attraversa i passa-tutto AP_j di ogni split successivo j = b+1 … N−2
somma delle bande = AP_0 · AP_1 · … · AP_(N−2) · x          (modulo piatto)
```

La somma è un passa-tutto dell'ingresso: modulo piatto, fase pari a quella del prodotto dei passa-tutto. Costo per
canale: `N − 1` split (4 sezioni SVF ciascuno) più `(N − 1)·(N − 2)/2` passa-tutto di compensazione (21 con 8 bande).
Il test `Linkwitz-Riley crossover bands sum flat (every band count)` (`tests/Unit/PrimitivesTests.cpp`) verifica la
somma entro ±0,02 dB per 2, 3, 4, 6 e 8 bande a 48 kHz, da 40 Hz a 18 kHz.

Un passaggio tra il segnale non diviso e la somma delle bande (dissolvenza incrociata) somma due segnali con fasi
diverse: a metà dissolvenza `|0,5 + 0,5·e^(jφ)| = |cos(φ/2)|`, nullo dove la fase del passa-tutto vale −180°, cioè
alle frequenze di crossover. È un effetto transitorio, limitato alla durata della dissolvenza (vedi i documenti dei
moduli che commutano tra i due percorsi).

Dove si usano split Linkwitz-Riley:

| Modulo | Struttura | Compensazione |
|---|---|---|
| SPAE (analisi) | 6 bande a 150, 500, 1500, 4000, 10000 Hz, su L e R | nessuna (servono solo le energie) |
| Imager (multibanda) | `Crossover` da 1 a 8 bande, identico su M e S | sì |
| Imager (*Spectral*) | split a 300 Hz e 2,5 kHz del solo mid che alimenta il decorrelatore | non necessaria (il risultato va solo nel side) |
| Repair | 3 bande a 250 Hz e 4 kHz, su L e R | la banda bassa attraversa il passa-tutto a 4 kHz |
| Integrità (bass mono) | 2 bande alla frequenza scelta, su M e S | entrambe le bande ricombinate |

La ricerca chiede che le rotazioni di fase siano applicate in modo identico ai due canali, altrimenti la somma mono
perde energia vicino alla frequenza caratteristica
([mono_foldown.md](../../research/mono_compatibility/mono_foldown.md), sezione 6.1): in tutti i casi della tabella
gli stessi filtri sono applicati alla coppia (L e R, oppure M e S).

---

## 8. Interpolazione a ritardo frazionario

`class DelayLine` in `DelayLine.h`: buffer circolare di lunghezza potenza di due (almeno `ritardo massimo + 16`),
allocato in `prepare()`. `tap(d)` restituisce il campione scritto `d` campioni prima del più recente (`d = 0` è il
più recente); un indice negativo viene saturato a 0. `read(D, modo)` limita `D` a `[0, capacità]`, con
`capacità = dimensione − 9`, e lo divide in parte intera `n` e frazione `f`.

| Modo | Formula |
|---|---|
| `Linear` | `y = x0 + f·(x1 − x0)`, con `x0 = tap(n)`, `x1 = tap(n + 1)` |
| `Hermite` (4 punti) | `c1 = (x1 − xm1)/2`; `c2 = xm1 − 2,5·x0 + 2·x1 − 0,5·x2`; `c3 = 0,5·(x2 − xm1) + 1,5·(x0 − x1)`; `y = ((c3·f + c2)·f + c1)·f + x0`, con `xm1 = tap(n − 1)`, `x2 = tap(n + 2)` |
| `Lagrange5` (6 punti, ordine 5) | `h = 2`, `x = f + h`, `y = Σ_{i=0..5} w_i·tap(n − h + i)`, `w_i = Π_{m≠i} (x − m)/(i − m)` |
| `Lagrange7` (8 punti, ordine 7) | come sopra con `h = 3` e `i, m = 0 … 7` |

La finestra di Lagrange è centrata sull'intervallo `[n, n + 1]`, dove l'interpolatore è più preciso (Laakso et al.
1996, citato nel codice e in
[decorrelation_ms_fractional_delay.md](../../research/scientific_papers/decorrelation_ms_fractional_delay.md),
sezione 5.1). I pesi di Lagrange sono calcolati a ogni lettura (36 o 64 moltiplicazioni).

Risposta in ampiezza nel caso peggiore (`f = 0,5`) a 48 kHz. Le prime tre righe sono la tabella della ricerca
(sezione 5.2 del documento citato); a metà intervallo l'Hermite del codice coincide con il Lagrange a 4 punti (pesi
`−1/16, 9/16, 9/16, −1/16`, verificato sull'algebra dei coefficienti). La riga `Lagrange7` è calcolata con la stessa
formula (pesi `(−5, 49, −245, 1225, 1225, −245, 49, −5)/2048`).

| Interpolatore | 5 kHz | 10 kHz | 15 kHz | 20 kHz |
|---|---|---|---|---|
| Lineare | −0,47 dB | −2,01 dB | −5,11 dB | −11,74 dB |
| Hermite / Lagrange 3 | −0,04 dB | −0,53 dB | −2,53 dB | −8,41 dB |
| Lagrange 5 | 0,00 dB | −0,16 dB | −1,44 dB | −6,67 dB |
| Lagrange 7 | 0,00 dB | −0,05 dB | −0,87 dB | −5,52 dB |

Scelte del codice:

- i ritardi modulati (doubler, Haas) usano Hermite nelle qualità *Eco*, *Low Latency* e *Balanced*, Lagrange 5 in
  *High*, Lagrange 7 in *Ultra*; il lineare non è mai usato per ritardi modulati (commento in `Imager.cpp`,
  `Doubler.cpp`, `VoiceDoubler.cpp`: perde 5 dB a 15 kHz e aggiunge modulazione d'ampiezza sotto modulazione,
  coerente con la ricerca, regola FD1);
- l'allineamento intercanale di `Repair` usa sempre Hermite;
- i quattro tap fissi della profondità di `Shaper` usano il lineare (ritardi statici, segnale filtrato a 6 kHz).

La ricerca raccomanda per la qualità "High" una sinc finestrata polifase e per i ritardi statici fini un FIR a fase
lineare con latenza dichiarata (regole FD1 e FD2): il codice usa Lagrange e Hermite, a latenza zero.

Limite: per ritardi inferiori a 1 campione (Hermite) o a 2–3 campioni (Lagrange) i tap "futuri" vengono saturati al
campione più recente e l'interpolatore perde la sua simmetria. Il test
`Fractional delay reads are accurate (error below -40/-60/-80 dB at 1 kHz)` misura l'errore a 1 kHz con ritardo 10,37
campioni contro le soglie −35 (lineare), −55 (Hermite), −75 (Lagrange 5) e −85 dB (Lagrange 7).

---

## 9. FFT

`class Fft` in `Fft.h`: radix-2 iterativa in place (Cooley-Tukey, decimazione nel tempo), tabella di bit-reversal e
fattori `e^(−j·2π·k/n)` calcolati in `prepare()`. L'inversa usa i fattori coniugati e non è scalata (va divisa per
`n`). È usata solo dallo stimatore di ritardo di `Repair`.

---

## 10. Numeri casuali e forme dell'LFO

`Modulation.h`. Ogni comportamento casuale è deterministico per seme.

- **`Rng`** (SplitMix64, Steele et al. 2014 citato nel codice):
  `z = (stato += 0x9e3779b97f4a7c15)`, `z = (z ^ (z >> 30))·0xbf58476d1ce4e5b9`,
  `z = (z ^ (z >> 27))·0x94d049bb133111eb`, uscita `z ^ (z >> 31)`. `uniform() = (next >> 11)·2^−53` in [0, 1);
  `bipolar() = 2·uniform() − 1` in [−1, 1).
- **`mixSeed(a, b, c)`**: secondo valore di un `Rng` inizializzato con
  `a·0x100000001b3 ^ (b + 0x9e3779b97f4a7c15) ^ (c << 17)`; separa i flussi per voce e per scopo.
- **`SmoothRandom`**: un nuovo bersaglio casuale in [−1, 1) ogni `1/rate` secondi, raccordo smoothstep
  `v = da + p²(3 − 2p)·(a − da)` con `p` = fase (scostamento massimo dal raccordo a coseno della prima versione 0,02;
  nessun coseno per campione). Valore continuo e pendenza nulla ai nodi; pendenza massima
  `1,5·rate·|a − da| ≤ 3·rate` unità al secondo.
- **`expSmall(x)`**: `1 + x + x²/2 + x³/6 + x⁴/24 + x⁵/120`, errore relativo sotto 4·10⁻⁷ per `|x| ≤ 0,25`;
  `centsToRatioFast(c) = expSmall(c·ln2/1200)` (|c| ≤ 400) e `smallDbToGain(d) = expSmall(d·ln10/20)` (|d| ≤ 2): le
  conversioni per campione di cents e piccoli dB senza `pow`.
- **`Lfo`** (fase `p` in [0, 1)):

| Forma | Valore |
|---|---|
| Sine | `sin(2π·p)` |
| Triangle | `4p − 1` per `p < 0,5`, altrimenti `3 − 4p` |
| Saw | `−1 + 2p/0,98` per `p < 0,98`, poi discesa lineare a −1 nell'ultimo 2 % del ciclo |
| Square | `clamp(sin(2π·p)/sin(2π·0,02), −1, 1)`: transizioni lunghe circa il 4 % del ciclo |
| SmoothRandom | raccordo smoothstep tra due valori casuali, nuovo valore a ogni ciclo |
| SampleAndHold | valore casuale costante, nuovo valore a ogni ciclo |

Le classi `EnvelopeFollower` (`Modulation.h`) e `AllPass1` (`Filters.h`) sono definite ma non usate in questa
versione.
