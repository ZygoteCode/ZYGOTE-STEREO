# Estrazione del centro

Codice: [`Source/DSP/Centre/CentreExtractor.h`](../../Source/DSP/Centre/CentreExtractor.h) e
[`.cpp`](../../Source/DSP/Centre/CentreExtractor.cpp). Pagina LOOKAHEAD, `Center Extract`. Dalla versione 0.3.

## Scopo

Separare ciò che i due canali hanno in comune (la voce, il basso, la cassa di un mix) da tutto il resto, e dare un livello a
ciascuno. Non è il mid: il mid contiene anche metà di ogni strumento messo a lato.

## Modello

In ogni bin di uno spettro a breve termine `L = C + A`, `R = C + B`: `C` il centro, `A` e `B` i lati. Dalle statistiche lisciate
(50 ms, tre bin) la potenza del centro è

```
P = min( Re E[L R*]⁺ ,  det Φ / (E|L|² + E|R|² − 2 Re E[L R*]) )
```

Il primo termine è esatto quando i lati sono incorrelati. Il secondo è la potenza che la migliore combinazione lineare dei
due canali lascia passare dalla direzione del centro (Capon): uno strumento spostato a lato correla anch'esso i canali, ma è
solo nel suo bin, il determinante si annulla, e non viene scambiato per centro.

```
C  = (L + R)/2 · ( P / E|(L + R)/2|² )^e            e = 0,5 · 1 · 2 · 4 · 8 per Focus 0 · 25 · 50 · 75 · 100 %
L' = s·L + (c − s)·C,   R' = s·R + (c − s)·C        c: livello del centro, s: livello del resto
```

Solo la differenza tra i due guadagni passa dallo spettro: con `c = s` l'uscita è l'ingresso ritardato, campione per campione.

## Latenza

La finestra di analisi è lunga 85 ms, per la risoluzione, ma scende negli ultimi millisecondi; la finestra di sintesi copre solo
quella coda (Mauler e Martin 2007). La latenza è quella della sintesi: **21 ms** (11 ms in *Eco* e *Low Latency*), non gli 85
della coppia consueta.

## Misure

Miscele sintetiche con sorgenti note, rapporto segnale/errore medio sul centro estratto:

| Metodo | SDR medio | Latenza |
|---|---|---|
| mid semplice | 1,7 dB | 0 |
| **questo, 1024 campioni** | **6,6 dB** | 21 ms |
| questo, 512 campioni | 6,3 dB | 11 ms |
| finestre lunghe consuete | 6,7 dB | 85 ms |

Test `Centre extraction: takes the centre out of the sides, exact at equal levels`: almeno 6 dB meglio del mid; tolto il centro, lo
strumento di sinistra resta con almeno 6 dB di rapporto; con i lati spenti l'uscita è mono.

## Limiti

- È una separazione parziale, non uno *stem*: 6–7 dB di rapporto, non 20. Con impostazioni estreme si sente il lavoro
  spettrale, e Focus alto lo rende più evidente.
- Va via (o resta) tutto ciò che è al centro, non solo la voce.
- Il riverbero stereo della voce sta nei lati: togliendo il centro resta un'ombra della voce.
- Nessun modello addestrato: è una scelta, non una dimenticanza. Un separatore neurale fa molto meglio e costa molto di più.
