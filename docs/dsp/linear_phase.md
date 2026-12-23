# Crossover a fase lineare

Codice: [`Source/DSP/Core/LinearCrossover.h`](../../Source/DSP/Core/LinearCrossover.h),
[`FastFft.h`](../../Source/DSP/Core/FastFft.h). Usato dall'Imager ([`imager.md`](imager.md)) per le bande e dallo stadio di
integrità ([`integrity.md`](integrity.md)) per il bass mono. Dalla versione 0.3.

## Scopo

I crossover a latenza zero ruotano la fase attorno a ogni frequenza di taglio: le bande sommano piatte, ma l'uscita è un
passa-tutto dell'ingresso. Con `Linear Phase` (pagina LOOKAHEAD) le stesse bande si ottengono **senza nessuna rotazione**, al
prezzo di una latenza dichiarata. È una scelta dell'utente, spenta di default, e non è salvata nei preset.

## Risposta

Con `w = tan(π f/fs)/tan(π f_c/fs)`, cioè la stessa deformazione dei filtri a latenza zero:

```
basso = 1/(1 + w^(2p)),   alto = w^(2p)/(1 + w^(2p))        p = 1: LR 2 (12 dB/ott), 2: LR 4 (24), 4: LR 8 (48)
```

Reali, a fase zero e complementari (`basso + alto = 1`). Le bande dell'albero sono prodotti di queste risposte e sommano a uno a
ogni frequenza. L'ultima banda si ottiene per sottrazione: con i guadagni neutri l'uscita è l'ingresso ritardato, esatto.

## FIR e convoluzione

| Grandezza | Valore a 48 kHz | Regola |
|---|---|---|
| Metà risposta `H` | 2048 campioni | potenza di due ≥ 42,7 ms |
| Blocco `P` | 256 campioni | `H/8` |
| **Latenza `H + P`** | **2304 campioni, 48 ms** | 52,2 ms a 44,1 e 88,2 kHz; 48 ms a 96 e 192 |

- Ogni banda è la trasformata inversa della sua risposta su `4H` punti, finestrata a `±H` (coseno rialzato sulla metà
  esterna). La finestra vale uno al centro, quindi anche le bande finestrate sommano a un ritardo puro.
- Convoluzione a partizioni uniformi (overlap-save). I due segnali viaggiano come parte reale e immaginaria di uno solo: un
  blocco costa una trasformata, pochi prodotti e una trasformata inversa per banda. Le partizioni sotto −220 dB sono saltate.
- Una frequenza spostata durante l'ascolto: la risposta nuova viene calcolata nel thread audio, una banda per blocco, senza
  allocazioni, e poi dissolta con quella vecchia in un blocco. L'uscita non dipende dalla dimensione di blocco dell'host.

Bande e bass mono stanno in due punti diversi della catena: con entrambi in fase lineare la latenza è 96 ms.

## Verifiche

`Linear-phase crossover: the bands have the magnitudes of the tree, no phase, and add up to a delay`: per 12, 24 e 48 dB/ottava
le bande hanno il modulo teorico entro 0,001 (0,004 a 48 dB/ottava) da 41 Hz in su e fase nulla entro 10⁻⁹; la somma è un
ritardo entro 10⁻¹². `Every look-ahead stage is as late as it says`: a 44,1, 48 e 96 kHz, a riposo, in bypass e con Mix a 0 %,
l'uscita è l'ingresso ritardato della latenza dichiarata.

## Limiti

- **Pre-eco.** Una fase lineare suona anche *prima* dell'evento: attorno a una banda molto cambiata, su un attacco secco, il
  filtro si sente arrivare. È il motivo per cui il modo a latenza zero resta il default.
- **Latenza.** 48 ms: per il missaggio e il mastering, non per suonare dal vivo.
- **CPU.** Circa 2,5 volte l'albero a latenza zero con 8 bande ([`CPU.md`](../benchmarks/CPU.md)); il calcolo è concentrato ogni
  `P` campioni (1024 a 192 kHz): a frequenze alte conviene un buffer non più piccolo di `P`.
