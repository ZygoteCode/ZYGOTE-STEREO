# Doubler vocali a confronto

> Generato da `benchmarks/doublers_report.py` dai risultati di `benchmarks/doublers.py`. I nomi dei prodotti restano
> privati. Sono misure oggettive: **nessun test d'ascolto alla cieca è stato fatto**, e una misura migliore non prova che
> un doppio piaccia di più.

## Come

Ogni prodotto riceve la stessa voce mono dallo stesso host VST3 offline (48 kHz, blocchi da 512) e produce **un solo
doppio**, isolato: le misure confrontano quel doppio con la voce guida, nota per nota. Impostazioni: *default* (quelle
del prodotto, un doppio) e *naturale* (i suoi controlli di variazione a metà corsa); per ZYGOTE STEREO gli stili *Natural
Double* e *Tight Double*. Voci reali cantate, 12 s ciascuna. *Verifica*: 16 cantanti mai usati prima, misurati una volta sola a
lavoro finito. *Altre voci*: 24, di cui 16 usate per mettere a punto i motori 0.2 e 0.3 e 8 che erano state la verifica
della 0.2.0. Nessun cantante sta in due gruppi.

| Misura | Che cosa dice |
|---|---|
| tempo nota→nota, scarto per nota, nota→nota, attacco | quanto il doppio è un'esecuzione: una copia ritardata ha zero ovunque |
| vibrato uguale | correlazione tra il vibrato del doppio e quello della guida (1 = clonato: suona come chorus) |
| frame ruvidi, HNR 5 % peggiore | rumore aggiunto dal motore dentro le note: giunzioni fuori fase, granularità. Periodicità del doppio contro la più bassa della guida entro ±20 ms; ruvido = oltre 10 dB persi (meno è meglio; più vicino a 0 è meglio) |
| livello, DS; buchi | quanto il livello del doppio esce da tutto ciò che la guida copre entro ±20 ms: deviazione standard, e quota di tempo oltre 2 dB sotto |
| consonanti | livello delle consonanti nel doppio rispetto alle vocali (più basso: meno "s" e "t" doppie) |
| colore in mono | scarto massimo per terzi d'ottava nel mix mono, doppio 6 dB sotto la guida |

## Voci di verifica (16)

| | latenza (camp.) | CPU (ms/s) | tempo nota→nota (ms) | scarto per nota, DS (cents) | nota→nota (cents) | attacco (cents) | vibrato uguale | frame ruvidi (%) | HNR, 5 % peggiore (dB) | livello, DS (dB) | buchi (%) | consonanti (dB) | colore in mono (dB) |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| **ZYGOTE STEREO 0.3.0**, naturale | 0 | 10,0 | 6,3 | 12,8 | 13,6 | 22,3 | 0,70 | 0,35 | −0,8 | 0,25 | 0,18 | −6,0 | 0,8 |
| **ZYGOTE STEREO 0.3.0**, stretto | 0 | 9,0 | 2,6 | 8,1 | 8,5 | 14,7 | 0,91 | 0,21 | −0,3 | 0,14 | 0,05 | −6,1 | 1,0 |
| ZYGOTE STEREO 0.2.0, naturale | 0 | 9,8 | 6,3 | 8,0 | 8,7 | 9,1 | 0,87 | 0,20 | −0,9 | 0,31 | 0,38 | −6,2 | 1,0 |
| ZYGOTE STEREO 0.2.0, stretto | 0 | 8,9 | 2,4 | 4,6 | 5,0 | 5,6 | 0,94 | 0,11 | −0,6 | 0,19 | 0,11 | −6,4 | 1,2 |
| ZYGOTE STEREO 0.1.0, naturale | 0 | 11,4 | 1,9 | 4,8 | 2,2 | 1,3 | 0,98 | 0,99 | −1,3 | 0,17 | 0,11 | −4,6 | 1,3 |
| ZYGOTE STEREO 0.1.0, stretto | 0 | 11,5 | 1,4 | 3,3 | 2,3 | 1,1 | 0,99 | 1,52 | −2,9 | 0,21 | 0,19 | −5,1 | 1,3 |
| Prodotto A (doubler vocale), default | 3200 | 24,9 | 3,7 | 3,1 | 3,2 | 2,5 | 0,98 | 0,06 | −0,1 | 0,05 | 0,00 | −0,1 | 1,9 |
| Prodotto A (doubler vocale), naturale | 3200 | 24,7 | 21,0 | 16,9 | 15,6 | 14,8 | 0,66 | 1,00 | −3,4 | 0,67 | 1,49 | 1,2 | 1,2 |
| Prodotto B (modulo voci di una suite), default | 0 | 40,1 | 0,0 | 0,0 | 0,0 | 0,0 | 1,00 | 0,00 | 0,0 | 0,00 | 0,00 | 0,0 | 0,0 |
| Prodotto B (modulo voci di una suite), naturale | 0 | 43,9 | 14,0 | 36,4 | 38,7 | 24,9 | 0,89 | 1,10 | −3,4 | 0,37 | 0,32 | 0,3 | 1,4 |
| Prodotto C (generatore di armonie), default | 1280 | 70,5 | 13,2 | 8,1 | 9,6 | 23,7 | 0,69 | 0,58 | −0,2 | 0,53 | 0,84 | 1,3 | 1,3 |
| Prodotto C (generatore di armonie), naturale | 1280 | 67,9 | 13,9 | 7,8 | 7,6 | 19,6 | 0,73 | 0,51 | −0,3 | 0,53 | 0,86 | 1,1 | 1,2 |

## Altre voci (24)

| | latenza (camp.) | CPU (ms/s) | tempo nota→nota (ms) | scarto per nota, DS (cents) | nota→nota (cents) | attacco (cents) | vibrato uguale | frame ruvidi (%) | HNR, 5 % peggiore (dB) | livello, DS (dB) | buchi (%) | consonanti (dB) | colore in mono (dB) |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| **ZYGOTE STEREO 0.3.0**, naturale | 0 | 8,8 | 5,9 | 11,9 | 13,1 | 20,7 | 0,65 | 0,13 | −0,5 | 0,23 | 0,10 | −5,6 | 0,9 |
| **ZYGOTE STEREO 0.3.0**, stretto | 0 | 9,2 | 2,6 | 7,3 | 8,3 | 12,0 | 0,89 | 0,04 | −0,2 | 0,13 | 0,01 | −6,2 | 1,4 |
| ZYGOTE STEREO 0.2.0, naturale | 0 | 9,0 | 5,8 | 8,8 | 8,9 | 9,1 | 0,84 | 0,09 | −0,6 | 0,27 | 0,19 | −5,7 | 1,2 |
| ZYGOTE STEREO 0.2.0, stretto | 0 | 9,7 | 2,5 | 5,2 | 5,1 | 5,0 | 0,93 | 0,01 | −0,4 | 0,18 | 0,10 | −6,2 | 1,6 |
| ZYGOTE STEREO 0.1.0, naturale | 0 | 11,8 | 2,0 | 5,5 | 2,2 | 1,2 | 0,97 | 0,47 | −1,2 | 0,25 | 0,33 | −3,9 | 1,5 |
| ZYGOTE STEREO 0.1.0, stretto | 0 | 11,4 | 1,9 | 3,8 | 1,6 | 1,1 | 0,98 | 0,75 | −2,5 | 0,24 | 0,30 | −4,9 | 1,5 |
| Prodotto A (doubler vocale), default | 3200 | 24,7 | 3,3 | 3,6 | 3,4 | 2,7 | 0,97 | 0,20 | −0,1 | 0,06 | 0,00 | −0,1 | 2,4 |
| Prodotto A (doubler vocale), naturale | 3200 | 24,8 | 19,6 | 19,0 | 16,9 | 14,7 | 0,64 | 0,90 | −2,2 | 0,74 | 1,21 | 1,3 | 1,9 |
| Prodotto B (modulo voci di una suite), default | 0 | 37,5 | 0,0 | 0,0 | 0,0 | 0,0 | 1,00 | 0,00 | 0,0 | 0,00 | 0,00 | 0,0 | 0,0 |
| Prodotto B (modulo voci di una suite), naturale | 0 | 40,2 | 13,4 | 33,1 | 41,1 | 22,9 | 0,85 | 2,16 | −4,7 | 0,32 | 0,34 | 0,5 | 2,4 |
| Prodotto C (generatore di armonie), default | 1280 | 65,8 | 11,5 | 9,0 | 10,4 | 23,3 | 0,64 | 0,22 | −0,1 | 0,54 | 0,69 | 0,7 | 1,9 |
| Prodotto C (generatore di armonie), naturale | 1280 | 63,1 | 12,2 | 9,4 | 9,7 | 19,7 | 0,70 | 0,15 | −0,1 | 0,54 | 0,66 | 0,6 | 2,0 |

Il prodotto B di default produce una copia identica alla guida. Il prodotto D è un ensemble (4 voci insieme, non separabili):
latenza 52 campioni, CPU 18,8 ms/s, frame ruvidi 27 %; non è confrontabile sulle altre misure.

## Dalla 0.2.0 alla 0.3.0 (stile naturale), voce per voce

- vibrato meno uguale alla guida: 16 voci su 16 (verifica), 24 su 24 (le altre);
- livello più uniforme: 13 voci su 16 (verifica), 17 su 24 (le altre);
- meno buchi: 14 voci su 16 (verifica), 22 su 24 (le altre);
- scarto d'altezza nota→nota più grande: 15 voci su 16 (verifica), 18 su 24 (le altre);
- attacco più proprio: 16 voci su 16 (verifica), 23 su 24 (le altre);
- meno frame ruvidi: 6 voci su 16 (verifica), 17 su 24 (le altre);

## Take vere, per riferimento

54 coppie di take dello stesso cantante (VocalSet, 1256 note, `benchmarks/real_doubles.py`; mediana, 10° e 90° percentile):
scarto per nota 27 cents (15–51), nota→nota 26 (13–55), attacco 44 (8–142), movimento lento dentro la nota 19 (8–42). Sono
take a tempo libero, senza guida in cuffia: chi si raddoppia ascoltandosi è più preciso. Il tempo non è misurabile per lo
stesso motivo. ZYGOTE STEREO resta volutamente sotto questi valori: la ricerca indica come preferiti scarti tenuti
piccoli e tollerati fino a circa 14 cents
([`doubling_science.md`](../../research/vocal_doubling/doubling_science.md) §1.2).

## Lettura

- **Latenza.** Zero per ZYGOTE STEREO e per il prodotto B; A e C ritardano tutta la traccia (67 e 27 ms a 48 kHz).
- **CPU.** La più bassa del gruppo: da 2,5 a 7 volte meno degli altri tre. È tempo di CPU del thread, misurato con la
  macchina occupata da altri lavori: vale il confronto tra le righe, non il valore assoluto.
- **Vibrato.** Era il punto debole della 0.2: il doppio restava legato a quello della guida. Il motore 0.3 toglie dal doppio
  quasi tutto il movimento della guida (vibrato, tremolio, piccoli scivolamenti) e ne mette uno suo della stessa ampiezza. Ora
  sta dove stanno A e C in posizione *naturale*, e più lontano di B.
- **Livello.** Più uniforme di prima e, tra i doppi con la variazione accesa, il più uniforme di tutti, con meno buchi. Il
  passa-alto dei doppi toglieva la fondamentale alle note basse, e con lei fino a 3 dB: ora vengono recuperati.
- **Esecuzione.** Ogni nota ha altezza, attacco, tempo e vibrato propri. A e B, in posizione *naturale*, spostano le note di più
  (A 17, B 36 cents di scarto) e pagano con più ruvidità; A di default è quasi una copia.
- **Pulizia.** I frame ruvidi sono un poco più della 0.2 (il doppio si muove di più dentro le note) e restano meno di quelli
  di A, B e C in posizione *naturale* sulle voci di verifica.
- **Consonanti.** Nessun altro prodotto le abbassa nel doppio.
- **Dove gli altri fanno meglio.** A di default ha il livello più uniforme di tutti e nessun buco: è quasi una copia. A in
  posizione *naturale* stacca il vibrato quanto noi e varia di più il tempo.

## Strumenti (ZVDA)

`benchmarks/instrument_doubles.py`: il doubler per strumenti su chitarra, piano elettrico, archi e voce, detune −7 e
+14 cents. Frame che non somigliano più alla sorgente (correlazione sotto 0,9): 2,9 % con il motore 0.1, 1,3 % con 0.2 e
0.3; frame con un buco oltre 1,5 dB: 0,53 e 0,21 %. Il motore 0.3 usa le stesse giunzioni dello 0.2; cambia la modulazione, che
ora raggiunge la profondità scelta a ogni velocità ([`doubler.md`](../dsp/doubler.md)).

## Doppi che spariscono in mono

*Vanish* al 100 %: ogni voce suona in polarità opposta a sinistra e a destra. Il fold-down è la guida da sola (errore sotto
2·10⁻⁸ con 1, 2 e 5 voci, in entrambi i doubler), senza filtro a pettine; il livello stereo dei doppi resta entro 0,2 dB.
