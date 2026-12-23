# ZYGOTE SPATIAL SHAPER

Codice: [`Source/DSP/StereoShaper/Shaper.h`](../../Source/DSP/StereoShaper/Shaper.h). Convenzioni matematiche:
[`docs/mathematics/CONVENTIONS.md`](../mathematics/CONVENTIONS.md).

## Scopo

Modellare il campo stereo in modo convenzionale, in M/S: rafforzare o ammorbidire il centro nella zona di presenza
(focus), inclinare lo spettro del side, aggiungere un'impressione di profondità al side, spostare il centro
(posizione). Il codice non dichiara la creazione di una scena tridimensionale.

## Posizione nel flusso

Terzo stadio della catena d'immagine (`Repair → Imager → Shaper`), vedi [`engine.md`](engine.md). Con tutti i
controlli a zero (o `Shaper On` spento) e le rampe concluse lo stadio è saltato: uscita = ingresso, bit per bit.

## Flusso del segnale

```
L, R → M = (L+R)/√2, S = (L−R)/√2
M ─ campana +4,5·f dB a 2,5 kHz ──────────────────────────────┬─ pan del mid (posizione) ─┐
S ─ campana −4,5·f dB a 2,5 kHz ─ low shelf 1 kHz −t/2 dB ─ high shelf 1 kHz +t/2 dB ─ + profondità ─┴─ L, R
                                                               ↑
M ─ passa-alto 200 Hz ─ linea di ritardo ─ 4 prese ± ─ passa-basso 6 kHz ─ ×(0,28·d)
```

## Elaborazione

Tutti i controlli seguono rampe lineari di 30 ms. I coefficienti dei biquad vengono ricalcolati ogni 32 campioni,
oppure prima se il focus è cambiato di più di 0,01 o l'inclinazione di più di 0,05 dB.

| Funzione | Formula nel codice | Filtri |
|---|---|---|
| Focus del centro `f` (−1…1) | `M` ← campana `+4,5·f` dB; `S` ← campana `−4,5·f` dB | RBJ peaking, 2,5 kHz, `Q = 0,7` (applicate solo se `f ≠ 0`) |
| Inclinazione del side `t` (dB) | `S` ← low shelf `−t/2` dB poi high shelf `+t/2` dB | RBJ, 1 kHz, pendenza `S = 0,5` (applicate solo se `t ≠ 0`) |
| Profondità `d` (0…1) | `S += d·0,28·LP6k(0,5·(e(7,1) − e(11,3) + e(16,7) − e(22,9)))` | `e(τ)` = presa a `τ` ms della linea alimentata da `HP200(M)`; HP e LP SVF di Butterworth |
| Posizione `p` (−1…1) | `L = (gL·M + S)/√2`, `R = (gR·M − S)/√2`, `gL = √2·cos a`, `gR = √2·sin a`, `a = (p+1)·π/4` | nessuno |

Dettagli:

- **Focus.** Con `f > 0` il centro sale e il side scende nella zona di presenza dove di solito sta la voce
  (commento del codice); con `f < 0` il contrario (centro più morbido, più aperto). Le due campane sono uguali e di
  segno opposto.
- **Inclinazione.** I due shelf di segno opposto alla stessa frequenza producono un'inclinazione di `t` dB tra
  bassi e alti del solo side ("first-order-like" nel commento del codice), senza toccare il centro.
- **Profondità.** La linea di ritardo (30 ms più 16 campioni) riceve il mid passato in un passa-alto a 200 Hz a ogni
  campione in cui lo stadio è attivo, anche con `d = 0`. Le quattro prese a 7,1, 11,3, 16,7 e 22,9 ms hanno segni
  alternati e interpolazione lineare. Ogni presa pesa `0,5·0,28 = 0,14` (−17,1 dB); per un ingresso di tipo rumore la
  potenza complessiva del motivo vale `4·0,14² = 0,078`, cioè −11,1 dB rispetto al mid filtrato, prima del passa-basso
  (è il "−11 dB × d" del commento). Il motivo entra solo nel side.
- **Posizione.** Il mid viene panpottato a potenza costante con guadagno unitario al centro (`gL = gR = 1` per
  `p = 0`), mentre il side resta dov'è: la larghezza attorno al nuovo centro si conserva.

## Motore 0.3: le stesse curve, nessuno sfasamento

Codice: [`PhaseMatchedShelving.h`](../../Source/DSP/StereoShaper/PhaseMatchedShelving.h). Un equalizzatore mid/side vuole che il
rapporto `M/S` abbia un modulo e nessuna fase. Due filtri a fase minima non possono darlo: la fase di ciascuno segue dal suo
modulo, e il rapporto ruota (29° con il focus al massimo, 39° con 12 dB d'inclinazione): l'immagine che si voleva modellare si
sfoca. Ma gli zeri possono stare anche dall'altra parte. Se `B = N/D` è un filtro a fase minima e `N~`, `D~` i suoi polinomi con gli
zeri riflessi (stesso modulo):

```
M = N~/D,   S = D~/N       |M| = |B|,  |S| = 1/|B|,   M/S = (N·N~)/(D·D~)  reale e positivo a ogni frequenza
```

Mid e side condividono la fase di un passa-tutto e nient'altro, a latenza zero. Il focus è una campana per ciascuno,
l'inclinazione due sezioni del primo ordine sul side e un passa-tutto del primo ordine sul mid.

Misura (`Shaper 0.3: the curves of 0.2, and no phase between mid and side`): le stesse curve della 0.2 entro 0,05 dB, sfasamento
sotto 0,1°. Le sezioni sono a variabili di stato, quindi il passa-tutto comune può entrare scivolando dalla cima dello spettro
mentre si ascolta. La linea della profondità, riaccesa, riparte vuota e senza gradini.

## Effetti sul fold-down mono

| Funzione | Fold-down `(L+R)/2` |
|---|---|
| Inclinazione, profondità | invariato (agiscono solo su `S`) |
| Focus | cambia: la campana su `M` (`±4,5·f` dB a 2,5 kHz) passa nel mono |
| Posizione | il mid nel mono vale `M·(gL + gR)/(2√2) = (M/√2)·sin(a + π/4)`: 0 dB al centro, −3,0 dB agli estremi (`p = ±1`) |

## Parametri

| Parametro (ID) | Intervallo | Default | Note |
|---|---|---|---|
| Shaper On (`shaperOn`) | on/off | off | spento: tutti i controlli tornano a zero con le rampe |
| Center Focus (`centerFocus`) | −100…+100 % | 0 | `f` da −1 a 1 |
| Side Tilt (`sideTilt`) | −12…+12 dB | 0 | `t` |
| Depth (`depth`) | 0–100 % | 0 | `d` |
| Position (`position`) | −1…+1 (mostrato come L/R) | 0 | `p` |

## Latenza e CPU

- Latenza: zero.
- Per campione: 2 biquad (focus) e 2 biquad (inclinazione) quando attivi, 2 sezioni SVF (passa-alto e passa-basso
  della profondità), 4 letture lineari, `cos` e `sin` per la posizione quando `p ≠ 0`. Ogni 32 campioni vengono
  riprogettati i 4 biquad (anche se i controlli non sono cambiati).

## Limiti noti

- Motore 0.2: focus e inclinazione sono filtri a fase minima diversi su `M` e `S`: introducono uno sfasamento tra mid e side
  vicino a 2,5 kHz e attorno a 1 kHz. La ricerca segnala che un EQ a fase minima su `S` altera l'immagine anche se il
  mono non cambia (phasiness) e raccomanda shuffler ed equalizzazione spaziale con fase compensata o lineare
  ([research/scientific_papers/decorrelation_ms_fractional_delay.md](../../research/scientific_papers/decorrelation_ms_fractional_delay.md),
  sezione 4.3 limite 3, regola MS2; [research/competitors/stereo_imagers.md](../../research/competitors/stereo_imagers.md),
  principio 4 della sezione 21). Il motore 0.3 lo elimina.
- La profondità è un motivo fisso di quattro riflessioni a segni alternati: non è un modello di sala né una scena
  3D, e non è stata validata con test d'ascolto.
- La posizione abbassa di 3 dB il mid nel fold-down mono agli estremi.

## Riferimenti alla ricerca

- Equalizzazione del side e shuffling (Blumlein, Gerzon, Griesinger) e loro limiti:
  [decorrelation_ms_fractional_delay.md](../../research/scientific_papers/decorrelation_ms_fractional_delay.md),
  sezioni 4.2–4.4.
- Riflessioni laterali precoci e impressione spaziale (Barron & Marshall 1981; Blauert & Lindemann 1986a: con
  componenti sopra circa 3 kHz allargano, senza di esse l'immagine si espande in profondità):
  [research/psychoacoustics/correlation_width_localisation.md](../../research/psychoacoustics/correlation_width_localisation.md),
  sezione 1.2. Il motivo di profondità del codice è filtrato a 6 kHz e alimenta solo il side.
- Riflessioni brevi e plausibili al posto di ritardi intercanale fuori scala:
  [research/user_complaints/taxonomy.md](../../research/user_complaints/taxonomy.md), ST-01.
- Zona di presenza 2–4 kHz: [research/vocal_doubling/doubling_science.md](../../research/vocal_doubling/doubling_science.md),
  §2.6.
- Rotazione in M/S di una sorgente centrale equivalente a un pan a potenza costante dell'intera immagine:
  [decorrelation_ms_fractional_delay.md](../../research/scientific_papers/decorrelation_ms_fractional_delay.md),
  sezione 4.6. La posizione dello Shaper non è una rotazione: sposta solo il mid.
