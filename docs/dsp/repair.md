# ZYGOTE STEREO REPAIR (SFRE)

Codice: [`Source/DSP/StereoRepair/Repair.h`](../../Source/DSP/StereoRepair/Repair.h),
[`Repair.cpp`](../../Source/DSP/StereoRepair/Repair.cpp). Convenzioni matematiche:
[`docs/mathematics/CONVENTIONS.md`](../mathematics/CONVENTIONS.md).

## Scopo

Correggere difetti dell'immagine stereo in ingresso: polarità invertita, ritardo tra i canali, immagine coerente
spostata da un lato (per banda), sorgenti fuori centro da riportare al centro, side eccessivo. È il sottosistema
SFRE (Spatial Field Reconstruction) di ZSIA. Ogni correzione è manuale o, per polarità e ritardo, automatica con
soglie esplicite; i valori applicati sono pubblicati nella telemetria.

## Posizione nel flusso

`Repair` è il primo stadio della catena d'immagine (`Repair → Imager → Shaper`). Nella topologia
*Double > Repair > Image > Shape* lavora sul segnale che contiene già i doppi; nelle altre topologie i doppi vengono
aggiunti dopo di lui (nella topologia a doppi paralleli Repair lavora solo sul percorso principale). Dettagli in
[`engine.md`](engine.md).

Lo stadio è saltato (uscita = ingresso, bit per bit) quando `Repair On` è spento oppure quando tutte le correzioni
sono a zero e tutte le rampe sono concluse (`Repair::isActive()`); in quel caso anche lo stato della polarità
automatica viene azzerato.

## Flusso del segnale

```
L, R ─ polarità ─ allineamento del ritardo ─┬─────────────────────────────────────────────┬─ dissolvenza ─ soffitto del side ─ L, R
                                            └─ 3 bande (250 Hz, 4 kHz), per banda:         │   30 ms
                                               ri-centratura → recupero del centro ─ somma ┘
```

## 1. Polarità

Modi: `Off`, `Auto`, `Invert Left`, `Invert Right`.

- **Manuale.** Il canale scelto è moltiplicato per `1 − 2·g`, con `g` che va da 0 a 1 in una rampa lineare di
  30 ms: il guadagno passa da +1 a −1 attraversando lo zero.
- **Automatica (solo canale destro).** Sul segnale in ingresso al modulo (prima della correzione) si calcolano
  `LL`, `RR`, `LR` con un filtro a un polo di costante 1,5 s e `ρ = LR/√(LL·RR)` (0 se `√(LL·RR) ≤ 1e-14`).
  Due contatori di tempo continuo:

  | Condizione | Effetto |
  |---|---|
  | `ρ < −0,5` e banda sopra 250 Hz d'accordo, ininterrottamente per più di 1 s | il canale destro viene invertito (rampa di 30 ms) |
  | `ρ > −0,2` ininterrottamente per più di 1 s | l'inversione viene tolta (rampa di 30 ms) |

  "D'accordo": le stesse statistiche, calcolate dopo un passa-alto di Butterworth a 250 Hz su entrambi i canali,
  danno `ρ_alta < −0,3`, oppure quella banda porta meno dello 0,1 % della potenza (materiale solo grave). Un canale
  collegato al contrario è negativo a tutte le frequenze; un basso in antifase rende negativa la correlazione a banda
  larga ma lascia positiva quella sopra 250 Hz: in quel caso il canale non viene invertito (il basso è un lavoro per
  Fold, [`integrity.md`](integrity.md)). Test: `An out-of-phase bass alone: Polarity Auto does not flip the channel`.
  Poiché `ρ` è misurata prima della correzione, l'inversione resta attiva finché l'ingresso resta in antifase.
  Telemetria: `repairPolarityFlipped`.

## 2. Allineamento del ritardo (GCC-PHAT)

Stimatore `DelayEstimator` (correlazione incrociata generalizzata con trasformazione di fase, Knapp & Carter 1976,
citato nel codice), applicato al segnale dopo la polarità.

| Grandezza | Valore nel codice |
|---|---|
| Lunghezza del frame `n` | la più piccola potenza di due ≥ max(1024, 0,085·fs): 4096 a 44,1 e 48 kHz (92,9 e 85,3 ms), 8192 a 88,2 e 96 kHz |
| Passo | `n/2` |
| Finestra | Hann periodica `w[i] = 0,5 − 0,5·cos(2π·i/n)` |
| Silenzio | se l'energia di un canale nel frame è `< 1e-9·n` il frame è ignorato |
| Intervallo di ricerca | `±maxLag`, `maxLag = round(0,005·fs)` (±5 ms; 240 campioni a 48 kHz) |
| Soglia di affidabilità | picco `≥ 0,25` |

Per ogni frame:

```
G_k  = X_L,k · conj(X_R,k)                    spettro incrociato
U_k  = G_k/|G_k|   (0 se |G_k| ≤ 1e-18)       solo fase (PHAT)
C_k ← 0,6·C_k + 0,4·U_k                       media esponenziale tra frame
r[k] = Re(IFFT(C)[k mod n])/n                 per k in [−maxLag, +maxLag]
k*   = argmax r[k];  forza = r[k*]
se forza < 0,25: la stima precedente resta valida
δ    = 0,5·(r[k*−1] − r[k*+1]) / (r[k*−1] − 2·r[k*] + r[k*+1]),  limitato a ±0,5
lag  = k* + δ                                 positivo: L in ritardo rispetto a R
```

Applicazione (`Repair::process`):

1. una stima entra nella storia solo se la sua forza è ≥ 0,25;
2. con almeno tre stime, se `max − min ≤ 0,75` campioni tra le ultime tre, il bersaglio diventa la loro mediana;
3. il ritardo applicato segue il bersaglio con una rampa lineare di 200 ms;
4. ritardo positivo: il canale destro viene ritardato; negativo: il sinistro. Lettura con interpolazione Hermite
   (linee di 6 ms più 16 campioni).

Con `Delay Align` spento il ritardo torna a zero con la stessa rampa di 200 ms. A 48 kHz le prime tre stime arrivano
dopo `n + 2·(n/2)` campioni, cioè 170,7 ms, a cui si aggiunge la rampa. Telemetria: `repairAlignmentMs` (ms, con
segno).

## 3. Divisione in bande

Due split Linkwitz-Riley del quarto ordine su ciascun canale, a 250 Hz e 4 kHz; la banda bassa attraversa il
passa-tutto dello split a 4 kHz, così le tre bande sommano a `AP_250·AP_4000·x` (modulo piatto,
[`CONVENTIONS.md`](../mathematics/CONVENTIONS.md) §7.4–7.5). La divisione entra solo se `Balance Correction > 0` o
`Center Recovery > 0`, con una dissolvenza incrociata di 30 ms tra il segnale non diviso e la somma delle bande.

## 4. Ri-centratura dell'immagine coerente (per banda)

Per ogni banda `b` (segnali `x = L_b`, `y = R_b` prima dei guadagni):

```
bLL, bRR, bLR: medie esponenziali con costante 3 s
w = S(bLR/√(bLL·bRR); 0,3, 0,6)         coerenza della banda (0 se √(bLL·bRR) ≤ 1e-12)
se Balance Correction a > 0 e w > 0:
    θ  = 0,5·atan2(2·bLR, bLL − bRR)
    t  = clamp(tan(clamp(θ, 0,05, π/2 − 0,05)), 0,25, 4)
    gL = clamp(t^(a·w/2), 0,5, 2)        gR = 1/gL
altrimenti:  gL = gR = 1               (banda non coerente: nessuna correzione)
L_b ← L_b·gL,  R_b ← R_b·gR           (rampa di 300 ms verso i nuovi valori)
```

Con `a = 100 %` una sorgente coerente con guadagni `(cos α, sin α)` ha `θ = α` e dopo la correzione i due canali
valgono entrambi `√(cos α·sin α)`: torna al centro. La media geometrica dei due guadagni è 1. La correzione massima
è ±6,02 dB per canale (`t` tra 0,25 e 4, cioè `θ` tra 14,0° e 76,0°). Il bersaglio dei guadagni cambia a ogni
campione, quindi la rampa da 300 ms agisce come un filtro a un polo di circa 300 ms
([`CONVENTIONS.md`](../mathematics/CONVENTIONS.md) §1). Telemetria: `repairBalanceDb[b] = 20·log10(gL)` per le tre
bande.

**Nota sul comportamento con elementi non correlati.** `θ` è l'asse principale di tutta la matrice di covarianza
della banda, quindi anche energia non correlata concentrata su un lato lo sposta. Esempio (derivazione): componente
coerente al centro di potenza `q` per canale più un elemento non correlato solo a sinistra di potenza `q`:
`LL = 2q`, `RR = q`, `LR = q`, `ρ = 0,707` (sopra la soglia di 0,3), `θ = 0,5·atan2(2q, q) = 31,7°`; con `a = 100 %`
si applicano −2,1 dB a sinistra e +2,1 dB a destra e la componente centrale si sposta verso destra. Un'energia non
correlata distribuita in modo uguale sui due canali (ambiente, riverbero stereo) invece non sposta l'asse: aggiunge la
stessa quantità a `LL` e `RR` e lascia invariati gli autovettori. Con statistiche del secondo ordine i due casi non si
possono separare; il commento di `Repair.h` e il README lo dichiarano.

**Correzione del difetto della v0.1 in sviluppo.** Nella prima versione, quando la correlazione di una banda scendeva
sotto la soglia il guadagno restava fermo sull'ultimo valore calcolato: su un basso in antifase la banda bassa poteva
restare corretta di ±4,8 dB per sempre (valore calcolato nei primi campioni). Ora il guadagno torna a 1 e la
correzione entra in modo continuo con la coerenza `w`; la validazione dei preset lo verifica sul materiale con basso
in antifase.

## 5. Recupero del centro (per banda)

Dopo la ri-centratura, su ogni banda:

```
M = (x + y)/√2,   S = (x − y)/√2
bMM = E[M²], bMS = E[M·S]          medie esponenziali con costante 0,5 s
β   = clamp(bMS/bMM, −1, 1)        (0 se bMM ≤ 1e-14); seguito con una rampa di 50 ms
S'  = S − c·β·M                    c = Center Recovery
```

`β` è il coefficiente di regressione ai minimi quadrati di `S` su `M`: si toglie dal side la parte linearmente
prevedibile dal mid a ritardo zero. Per una sorgente coerente con guadagni `(gL, gR)` vale
`β = (gL − gR)/(gL + gR)` e con `c = 100 %` il side della sorgente si annulla: la sorgente va al centro e `M` (quindi
il fold-down mono) non cambia. Il side non correlato con il mid (`E[M·S] = 0`: ambienza, riverbero stereo
bilanciato) non viene toccato. `β` è uno solo per banda: due sorgenti panpottate in modo simmetrico e di pari potenza
danno `E[M·S] = 0` e non vengono spostate; viene corretto lo sbilanciamento netto della banda. Una sorgente
completamente a sinistra ha `S = M` e quindi viene riportata al centro.

## 6. Soffitto del side

Sul segnale a banda intera, dopo le bande:

```
eM, eS: potenze di M e S con attacco 30 ms e rilascio 300 ms
over   = dB(eS) − dB(eM) − ceiling
excess = over                       se over > 1,5
       = (over + 1,5)²/6            se −1,5 < over ≤ 1,5      (ginocchio di 3 dB)
       = 0                          altrimenti
ratio  = 1 + 3·Side Reduction        (da 1:1 a 4:1)
GR     = excess·(1 − 1/ratio)  dB    S ← S·10^(−GR/20)
```

È un compressore del rapporto S/M che agisce solo sul side: il fold-down mono non cambia. Con `Side Reduction = 0`
la riduzione vale 0 dal campione successivo. Telemetria: `repairSideReductionDb`.

## Parametri

Intervalli dell'interfaccia (`Source/Parameters/ParameterLayout.cpp`) e limiti applicati dal DSP.

| Parametro (ID) | Intervallo | Default | Note |
|---|---|---|---|
| Repair On (`repairOn`) | on/off | off | spento: tutte le correzioni a zero |
| Balance Correction (`balanceFix`) | 0–100 % | 0 | esponente `a` della ri-centratura |
| Center Recovery (`centerRecovery`) | 0–100 % | 0 | `c` del recupero del centro |
| Side Reduction (`sideReduction`) | 0–100 % | 0 | rapporto da 1:1 a 4:1 |
| Side Ceiling (`sideCeiling`) | −30…+6 dB | −6 dB | soglia S/M del soffitto |
| Polarity (`polarity`) | Off, Auto, Invert Left, Invert Right | Off | |
| Delay Align (`delayAlign`) | on/off | off | ritardo stimato entro ±5 ms |

## Latenza e CPU

- Latenza: zero. L'allineamento ritarda solo il canale in anticipo; non c'è lookahead.
- Per campione: polarità (2 moltiplicazioni, più 3 medie e una radice in `Auto`); allineamento (2 scritture, una
  lettura Hermite); bande (6 split LR4 e 2 passa-tutto = 26 sezioni SVF) e, per ciascuna delle 3 bande, `atan2`,
  `tan`, `pow` e `log10` della ri-centratura; soffitto (2 medie, 2 `log10`, 1 `pow`).
- Stimatore di ritardo: ogni `n/2` campioni (42,7 ms a 48 kHz) due FFT dirette e una inversa di `n` punti, più la
  normalizzazione di `n` bin. Il calcolo avviene dentro il campione in cui scatta l'analisi, quindi il costo è
  concentrato in un blocco ogni 42,7 ms, non distribuito.
- Memoria allocata solo in `prepare()`.

## Verifiche automatiche

`tests/Unit/ModuleTests.cpp`:

- `Repair: automatic polarity restores an inverted channel`: rumore con `R = −L`, polarità `Auto`; nell'ultimo
  quarto di 4 s la correlazione deve superare 0,99.
- `Repair: delay alignment finds and removes an interchannel delay`: R in anticipo di 24 campioni; nell'ultimo terzo
  di 3 s la correlazione deve superare 0,98.
- `Repair: rebalance brings a lopsided coherent image back to the centre`: `R = 0,5·L`, `Balance Correction 100 %`;
  negli ultimi 2 s il bilancio deve stare entro ±1 dB.

## Limiti noti

- La ri-centratura risponde anche a energia non correlata sbilanciata (sezione 4).
- Polarità automatica e stima del ritardo sono a banda larga: un'inversione limitata ai bassi o ritardi diversi per
  banda non vengono distinti.
- La stima del ritardo richiede contenuto coerente tra i canali (picco ≥ 0,25) ed è limitata a ±5 ms.
- La rampa di 200 ms dell'allineamento è un ritardo variabile, quindi produce un breve scarto d'altezza sul canale
  ritardato (relazione di [`CONVENTIONS.md`](../mathematics/CONVENTIONS.md) §6): circa 4,3 cents per 24 campioni a
  48 kHz, fino a circa 43 cents per un salto di 5 ms.
- Durante le dissolvenze di 30 ms (attivazione delle bande) la somma del percorso diretto e di quello diviso ha un
  minimo vicino a 250 Hz e 4 kHz ([`CONVENTIONS.md`](../mathematics/CONVENTIONS.md) §7.5).
- La polarità manuale passa per guadagno zero a metà della rampa di 30 ms.
- Il ritardo frazionario usa Hermite a latenza zero.

## Riferimenti alla ricerca

- Analisi e riparazione con stima del ritardo (GCC-PHAT), polarità e ribilanciamento, ciascuna con una misura
  dichiarata: [research/competitors/stereo_imagers.md](../../research/competitors/stereo_imagers.md) (scheda 17 e
  tabella della sezione 22, righe 4 e 5) e
  [research/user_complaints/taxonomy.md](../../research/user_complaints/taxonomy.md) (ST-09; principio P9).
- Origini dei ritardi intercanale nel materiale (microfoni distanziati, azimut, convertitori):
  [research/mono_compatibility/mono_foldown.md](../../research/mono_compatibility/mono_foldown.md), sezione 6.3; stima
  del ritardo dall'argmax della correlazione, sezione 6.5 punto 4.
- Posizione per banda, ritardo stimato e correlazione con segno come misure dell'analyzer:
  [research/psychoacoustics/correlation_width_localisation.md](../../research/psychoacoustics/correlation_width_localisation.md),
  regola R12.
- Ritardi frazionari: [research/scientific_papers/decorrelation_ms_fractional_delay.md](../../research/scientific_papers/decorrelation_ms_fractional_delay.md),
  sezione 5.5.

Differenze tra ricerca e codice:

- la ricerca propone l'avviso di polarità sulle bande sotto circa 150 Hz (`mono_foldown.md` 6.5 punto 5;
  `decorrelation_ms_fractional_delay.md` 4.5); il codice decide sulla correlazione a banda larga confermata da quella
  sopra 250 Hz, così un basso in antifase da solo non fa invertire il canale;
- la ricerca propone stime per banda del ritardo e della fase (`stereo_imagers.md`, sezione 22, riga 4); il codice
  stima un solo ritardo a banda larga e non corregge rotazioni di fase;
- per i ritardi statici fini la ricerca indica un FIR a sinc finestrata con latenza dichiarata e una lisciatura di
  20–50 ms (regole FD2 e FD3); il codice usa Hermite a latenza zero e una rampa di 200 ms;
- le soglie di prova di ST-09 (guadagno ±0,1 dB, ritardo ±10 µs) non sono quelle dei test automatici, che verificano
  correlazione (> 0,98, > 0,99) e bilancio (±1 dB).
