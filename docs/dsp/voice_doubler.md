# ZYGOTE VOICE DOUBLER (ZVPI, Vocal Performance Independence)

Codice: [`Source/DSP/VoiceDoubler/VocalPerformer.h`](../../Source/DSP/VoiceDoubler/VocalPerformer.h) e
[`.cpp`](../../Source/DSP/VoiceDoubler/VocalPerformer.cpp) (motori 0.2 e 0.3),
[`Source/DSP/Core/PitchTracker.h`](../../Source/DSP/Core/PitchTracker.h),
[`Source/DSP/Doubler/SyncTap.h`](../../Source/DSP/Doubler/SyncTap.h),
[`SourceEq.h`](../../Source/DSP/Doubler/SourceEq.h). Il motore della versione 0.1 è descritto a parte in
[`voice_doubler_0.1.md`](voice_doubler_0.1.md). Convenzioni:
[`CONVENTIONS.md`](../mathematics/CONVENTIONS.md). Confronto con gli altri prodotti:
[`DOUBLERS.md`](../benchmarks/DOUBLERS.md).

## Scopo

Da una sola take vocale, da 1 a 8 **esecuzioni** secondarie: non copie ritardate, ma voci che su ogni nota sbagliano in
modo diverso, come fa chi si raddoppia davvero. Latenza zero, deterministico per seme.

## Perché un motore nuovo

Il confronto con i doubler installati e con take vere ha mostrato due difetti del motore 0.1:

1. **Le copie non erano esecuzioni.** Su 54 coppie di take vere (VocalSet, 1256 note, `benchmarks/real_doubles.py`) lo
   scarto d'altezza cambia di 26 cents (mediana) da una nota alla successiva, gli attacchi differiscono di 44 cents, il
   movimento lento dentro la nota è di 19 cents. Nel motore 0.1 lo scarto cambiava di 2 cents per nota, l'attacco di 1,
   e il vibrato era quello della voce guida, solo ritardato: è ciò che si sente come chorus.
2. **Giunzioni alla cieca.** Una voce intonata diversamente deriva rispetto al proprio ritardo e ogni tanto deve
   saltare indietro. Il motore 0.1 saltava alla posizione speculare qualunque fosse la forma d'onda: due pezzi fuori
   fase in dissolvenza danno un buco e una ruvidità. Prova sul motore 0.1, stile stretto, 16 voci: con Pitch e Notes a
   zero (nessuna giunzione) i frame ruvidi scendono da 0,68 a 0,01 % e il 5 % peggiore dell'HNR da −2,6 a −0,4 dB.

## L'idea: il ritardo del doppio è look-ahead gratuito

Un doppio arriva per natura almeno 10 ms dopo la voce guida. In quei 10 ms il plug-in conosce già il suono che la copia
sta per eseguire. L'analisi (altezza, note, consonanti, respiri) è scritta in una **traccia di controllo** datata sul
segnale che descrive, e ogni voce la legge nel punto in cui sta suonando: abbassa una consonante *prima* di arrivarci,
sa che inizia una nota *quando* la inizia. Così un'analisi con 14 ms di ritardo proprio non costa latenza.

```
(l + r)/2 ─┬─ VocalAnalyzer (consonanti, respiri, pause, frasi) ─┐
           ├─ PitchTracker (2,5 ms) ─ note, vibrato e quadratura ─┴─► traccia di controllo (512 frame, 1,28 s)
           └─ SourceEq (HPF, Tone) ─► SpliceSource (linea piena + copia a ~12 kHz)        │ letta alla posizione di ogni voce
voce v: SyncTap (altezza = 1 − d(ritardo)/dt, giunzioni in fase) ─ shelf consonanti ─ timbro ─ livello, pan ─ Σ·mix·√2
```

## 1. Altezza: `PitchTracker`

Autocorrelazione normalizzata (NSDF, McLeod e Wyvill 2005) con finestra esponenziale invece che a blocco. Il segnale è
filtrato 70 Hz – 2,2 kHz e decimato a circa 12 kHz; per ogni campione decimato e ogni lag `k`

```
r_k ← a·r_k + x[n]·x[n−k]        a = exp(−1/(12 ms·fs'))        una moltiplicazione-somma per lag
nsdf(k) = 2·r_k / (e[n] + e[n−k])                                e[n] = r_0
```

Il costo è costante nel tempo: nessuna trasformata, nessun picco di lavoro. Ogni 2,5 ms si prende il primo massimo entro
il 90 % del più alto, con interpolazione parabolica; continuità d'ottava rispetto al frame precedente; mediana di tre
frame. Sonoro: chiarezza sopra 0,82 per entrare, sotto 0,70 per uscire. La stima descrive il segnale di circa 12 ms più
mezzo periodo prima.

Verifica automatica: vibrato ±50 cents a 5,5 Hz su note da 90 a 880 Hz, a 44,1, 48, 96 e 192 kHz: errore mediano sotto
5 cents, 95 % sotto 12; rumore e silenzio senza altezza.

## 2. Note e vibrato

- **Nota nuova**: un attacco sonoro dopo almeno 30 ms senza altezza, oppure (legato) il contorno, tolto il vibrato, che
  resta a più di 75 cents dal riferimento per 60 ms. Il riferimento è una media con costante da 40 a 300 ms.
- **Vibrato della guida**: passa-banda a 5,6 Hz (Q 1,1) sul contorno in cents dà `v`; un passa-tutto del primo ordine
  alla stessa frequenza dà la quadratura `v_q`. Entrano in 50–160 ms dall'attacco (prima il filtro non ha visto mezzo
  ciclo).
- **Vibrato proprio**: la guida esegue `v`; una voce con profondità `k` e fase `θ` deve eseguire
  `k·cos θ·v + k·sin θ·v_q`. La copia contiene già `v`, quindi lo spostatore aggiunge solo la differenza:

```
proprio(t) = (k·cos θ(t) − 1)·v(t) + k·sin θ(t)·v_q(t)          θ(t) = θ₀ + 2π·δf·min(età, 3 s),  |δf| ≤ 0,5 Hz
```

  Se l'ampiezza di `proprio` supera 40 cents è ridotta in proporzione: la voce va verso il proprio vibrato quanto lo
  spostatore permette, senza tagliarne le cime. `Vibrato` a 0 % dà `k = 1, θ = 0`: il vibrato della guida, esatto.

## 3. Che cosa estrae ogni voce

Estrazioni gaussiane limitate a ±2,2 σ da `Rng(mixSeed(seme, voce, indice))`; nelle coppie (0-1, 2-3 …) la seconda voce è
estratta con correlazione −0,5 rispetto alla prima: la media tra sinistra e destra, cioè il centro tonale, resta più
ferma di ciascuna.

| Quando | Che cosa | Controllo |
|---|---|---|
| frase | ritardo, scarto d'altezza, livello, timbro (shelf a 2 kHz, raggiunto a passi di 0,1 dB) | Timing, Pitch, Timbre |
| nota | ritardo del prossimo attacco, scarto tenuto, ampiezza dell'attacco, livello | Notes (con Timing per il ritardo) |
| nota | profondità, fase e velocità del vibrato | Vibrato |
| sempre | deriva lenta (1,3 Hz) | Pitch |

Altezza istantanea della voce, in cents, applicata solo sul suono sonoro (`voicing` va a zero in 8 ms sul resto):

```
cents = lim₅₀( ±detune + tenuto + attacco·e^(−età/100 ms) + deriva + proprio ) · voicing
|tenuto| ≤ 1731·beatHz / f0                                      battimenti con la guida: al massimo beatHz al secondo
```

Il tetto in funzione di `f0` viene dalla fisica del battimento: 7 cents su una nota a 200 Hz battono 0,8 volte al
secondo, su una a 800 Hz 3,2. Consonanti e respiri non ricevono alcun movimento d'altezza (verificato: su rumore la
copia è l'ingresso ritardato, correlazione oltre 0,99).

## 4. Giunzioni in fase: `SpliceSource`, `SyncTap`

Quando una voce deve cambiare ritardo (il ritardo estratto per la nota nuova, o la deriva dovuta all'altezza, tenuta
entro 8 ms) cerca il punto in cui la forma d'onda **continua**: massimo della correlazione normalizzata tra 12 ms prima
e fino a 5 ms dopo la posizione di lettura, prima a ~12 kHz su tutto l'intervallo, poi al campione. Costo: circa
25 000 moltiplicazioni, solo al momento della giunzione. La dissolvenza (1,3 periodi, da 3 a 12 ms) conserva la potenza
per la correlazione `r` misurata:

```
y = (a·y₁ + b·y₂) / √(a² + b² + 2·r·a·b)         b = smoothstep, a = 1 − b      r = 1: lineare; r = 0: potenza costante
```

Su suono sonoro la giunzione aspetta una correlazione di 0,97 (scende a 0,87 dopo 0,75 s) e non avviene mai nei primi
70 ms della nota; su consonanti e pause è immediata.

Verifica automatica: nota tenuta con detune −14 e +18 cents, buco e gobba più profondi sotto 0,8 dB.

## 5. Consonanti e respiri

Lette 8 ms in anticipo sulla posizione della voce: shelf a 3 kHz fino a −18 dB e −6 dB a banda larga (`Consonants`),
fino a −20 dB sui respiri (`Breaths`); attacco 2 ms, rilascio 30 ms. Un respiro non ha altezza: dove l'inseguitore ne
trova una (la coda piano di una nota, che per il solo livello passerebbe per respiro) `Breaths` non agisce.

## 6. Profili di stile

Tempi in ms (`base`, `spread` tra le voci, deviazioni standard per frase e per nota), altezze in cents (deviazioni
standard), vibrato come profondità minima e fase massima, `beatHz` tetto dei battimenti. Con i controlli al 50 %.

| Stile | base | spread | tempo frase / nota | frase / nota / attacco / deriva | detune | vibrato k, θ | beatHz |
|---|---|---|---|---|---|---|---|
| Tight Double | 14 | 3 | 2 / 4 | 2 / 4 / 8 / 2 | 0 | 0,80, 50° | 1,5 |
| Natural Double (default) | 22 | 6 | 5 / 10 | 3 / 7 / 16 / 4 | 0 | 0,55, 110° | 2,0 |
| Wide Double | 25 | 8 | 5 / 9 | 3,5 / 8 / 18 / 5 | 0 | 0,60, 100° | 2,2 |
| Intimate Double | 16 | 4 | 2,5 / 5 | 2 / 4,5 / 10 / 3 | 0 | 0,75, 60° | 1,5 |
| Soft Backing Vocal | 30 | 10 | 6 / 12 | 3 / 7 / 16 / 5 | 0 | 0,50, 110° | 2,0 |
| Pop Double | 18 | 5 | 3 / 6 | 2,5 / 5 / 11 / 3 | 5 | 0,70, 70° | 1,8 |
| Rock Double | 28 | 9 | 6 / 13 | 4 / 10 / 24 / 6 | 0 | 0,50, 120° | 3,0 |
| Thick Vocal | 17 | 5 | 3 / 6 | 2 / 5 / 10 / 4 | 8 | 0,70, 80° | 2,0 |
| Choir-Like | 30 | 14 | 8 / 18 | 5 / 12 / 28 / 8 | 0 | 0,40, 180° | 3,0 |
| Subtle Ensemble | 20 | 7 | 3 / 6 | 2 / 5 / 10 / 3 | 4 | 0,70, 90° | 1,8 |
| Aggressive Ensemble | 17 | 8 | 4 / 9 | 4 / 10 / 24 / 6 | 14 | 0,50, 140° | 3,0 |
| Cinematic Vocal | 38 | 15 | 8 / 16 | 4 / 8 / 18 / 6 | 7 | 0,50, 160° | 2,2 |
| Stereo Vocal Layer | 13 | 2,5 | 1,5 / 3 | 1,5 / 3 / 6 / 2 | 4 | 0,85, 40° | 1,5 |
| Artificial Double Tracking | 25 | 4 | 2 / 0 | 2 / 0 / 0 / 8 | 0 | copia | 4,0 |
| Creative Pitch Double | 18 | 5 | 3 / 4 | 0 / 0 / 0 / 2 | 25 | copia | – |

*Artificial Double Tracking* imita una macchina a nastro, non un cantante: niente variazione per nota, vibrato della
guida. Ritardi sotto 10 ms sono riflessi sopra il limite: sotto, una copia suona come un pettine.

## 7. Motore 0.3: un movimento proprio, un livello uniforme

Il confronto con gli altri doubler aveva lasciato due punti deboli alla 0.2: il vibrato del doppio seguiva ancora quello della guida
(correlazione 0,85, contro 0,6–0,7 dei due migliori), e il livello aveva qualche buco.

**Movimento.** Il motore 0.2 correggeva il solo vibrato, entro 40 cents. Ma dentro una nota la guida fa altro ancora: tremolio, piccoli
scivolamenti, un vibrato irregolare che il passa-banda a 5,6 Hz non vede. Il motore 0.3 misura tutto ciò che è più rapido di circa
1 Hz (`fluttuazione`), quanto di esso non è vibrato (`irregolarità`, efficace), e per una quota `q` lo toglie dal doppio e lo sostituisce:

```
proprio = q·( k·cos θ·v + k·sin θ·v_q  +  k·irregolarità·rumore(5 Hz)  −  fluttuazione )
q = min(1; 1,1·Vibrato·((1 − k_stile)/0,45)^0,7)        k tra 0,51 e 0,94,  |θ| fino a 2,4 volte la fase dello stile
```

Limite di 85 cents per il movimento e di 90 per l'altezza intera (5 % sulle formanti, per istanti). La media su mezzo secondo è
tolta: è movimento, non stonatura; lo scarto tenuto resta quello estratto per la nota. A `Vibrato` 0 % `q = 0`: il doppio copia la
guida, come prima. Gli stili stretti ne prendono meno; *Artificial Double Tracking* e *Creative Pitch* niente.

**Livello.** Il passa-alto a 150 Hz dei doppi toglie la fondamentale alle note basse, e con lei fino a 3 dB: la voce arretrava
proprio su quelle. La sorgente filtrata è riportata al livello di quella intera (12 ms, entro ±3 dB).

Su 16 cantanti mai usati prima ([`DOUBLERS.md`](../benchmarks/DOUBLERS.md)), stile naturale: correlazione del vibrato 0,87 → 0,70, buchi
0,38 → 0,18 % del tempo, deviazione del livello 0,31 → 0,25 dB; i frame ruvidi salgono da 0,20 a 0,35 %, sotto quelli degli altri
prodotti con la variazione accesa.

**Vanish** (`vocalVanish`, tutti i motori): i doppi escono dal fold-down mono, come nel [doubler](doubler.md).

## Parametri

Quelli della 0.1 più `Vibrato Variation` (`vocalVibrato`, 0–100 %, default 50 % = lo stile). `Doubling Engine`
(`doublingEngine`, pagina GLOBAL) sceglie il motore dei due doubler.

**Compatibilità.** Una sessione o un preset salvati con la 0.1 non contengono `doublingEngine`: si aprono con il motore
0.1 e suonano come prima, campione per campione (`validation/regression.py`, `validation/session_compat.py`). Allo stesso modo
ciò che è stato salvato con la 0.2 si apre con il motore 0.2 (parametro `engine`). Istanze nuove e preset di fabbrica usano il
motore 0.3. Cambiare motore durante l'ascolto dissolve i doppi in 30 ms.

## Latenza e CPU

Latenza zero. Un doppio costa meno che con il motore 0.1: 9–10 ms di CPU per secondo di audio contro 11–12
([`DOUBLERS.md`](../benchmarks/DOUBLERS.md)). Nessuna allocazione dopo `prepare()`; indipendente dalla dimensione del
blocco, bit per bit.

## Limiti noti

- Sono variazioni simulate: fraseggio, testo e respiri restano quelli della take. Nessun test d'ascolto alla cieca è
  stato ancora fatto.
- Lo spostamento d'altezza muove anche le formanti dello stesso rapporto (al massimo 50 cents, 2,9 %, con il motore 0.2; 90 cents,
  5 %, per istanti, con lo 0.3).
- Il motore riconosce una voce sola: su un accordo non trova un'altezza e la copia resta un ritardo con timbro e
  livello propri. Per gli strumenti c'è [ZVDA](doubler.md).
- Da 65 Hz a 1 kHz di fondamentale; oltre, la voce è trattata come non sonora.
- Gli indici di frase e di nota contano dall'inizio della riproduzione: partire da metà brano dà estrazioni diverse da
  quelle ottenute partendo dall'inizio.
- Nel fold-down mono le copie formano un pettine che si muove, come ogni doppio sommato alla voce guida, salvo con `Vanish`.

## Riferimenti alla ricerca

[`doubling_science.md`](../../research/vocal_doubling/doubling_science.md): variazione casuale e non periodica §1.5, §2.8;
scarti tenuti piccoli e tolleranza intorno a 14 cents (Ternström 1993) §1.2; attacco che si assesta §1.6; vibrato con
profondità e fase proprie §1.3, §1.6; tetto del detune in funzione di `f0` §1.6; salto della giunzione scelto per
correlazione §3.2; niente altezza sui tratti non sonori §3.6.
