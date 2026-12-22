# Doubler vocali a confronto

> Generato da `benchmarks/doublers_report.py` dai risultati di `benchmarks/doublers.py`. I nomi dei prodotti restano
> privati. Sono misure oggettive: **nessun test d'ascolto alla cieca è stato fatto**, e una misura migliore non prova che
> un doppio piaccia di più.

## Come

Ogni prodotto riceve la stessa voce mono dallo stesso host VST3 offline (48 kHz, blocchi da 512) e produce **un solo
doppio**, isolato: le misure confrontano quel doppio con la voce guida, nota per nota. Impostazioni: *default* (quelle
del prodotto, un doppio) e *naturale* (i suoi controlli di variazione a metà corsa); per ZYGOTE STEREO gli stili *Natural
Double* e *Tight Double*. Voci reali cantate, 12 s ciascuna: 16 usate per mettere a punto il motore (*sviluppo*) e 8 di altri
cantanti, misurate una volta sola a lavoro finito (*verifica*). Un primo gruppo di verifica (8 voci) aveva mostrato un
difetto, i respiri confusi con le code delle note; corretto quello, il gruppo è passato allo sviluppo e la verifica è
stata rifatta su cantanti nuovi.

| Misura | Che cosa dice |
|---|---|
| tempo nota→nota, scarto per nota, nota→nota, attacco | quanto il doppio è un'esecuzione: una copia ritardata ha zero ovunque |
| vibrato uguale | correlazione tra il vibrato del doppio e quello della guida (1 = clonato: suona come chorus) |
| frame ruvidi, HNR 5 % peggiore | rumore aggiunto dal motore dentro le note: giunzioni fuori fase, granularità. Periodicità del doppio contro la più bassa della guida entro ±20 ms; ruvido = oltre 10 dB persi (meno è meglio; più vicino a 0 è meglio) |
| buchi | quota di tempo con il livello oltre 2 dB sotto tutto ciò che la guida copre entro ±20 ms |
| consonanti | livello delle consonanti nel doppio rispetto alle vocali (più basso: meno "s" e "t" doppie) |
| colore in mono | scarto massimo per terzi d'ottava nel mix mono, doppio 6 dB sotto la guida |

## Voci di verifica (8)

| | latenza (camp.) | CPU (ms/s) | tempo nota→nota (ms) | scarto per nota, DS (cents) | nota→nota (cents) | attacco (cents) | vibrato uguale | frame ruvidi (%) | HNR, 5 % peggiore (dB) | buchi (%) | consonanti (dB) | colore in mono (dB) |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| **ZYGOTE STEREO 0.2.0**, naturale | 0 | 9,1 | 6,0 | 8,9 | 10,2 | 8,9 | 0,84 | 0,01 | −0,6 | 0,26 | −4,1 | 1,1 |
| **ZYGOTE STEREO 0.2.0**, stretto | 0 | 10,4 | 2,6 | 5,4 | 5,2 | 5,4 | 0,92 | 0,00 | −0,5 | 0,13 | −4,6 | 1,4 |
| ZYGOTE STEREO 0.1.0, naturale | 0 | 11,1 | 2,5 | 5,4 | 2,4 | 1,3 | 0,98 | 0,60 | −1,6 | 0,22 | −2,5 | 1,7 |
| ZYGOTE STEREO 0.1.0, stretto | 0 | 11,1 | 2,2 | 3,3 | 1,6 | 0,8 | 0,99 | 0,90 | −2,5 | 0,40 | −3,4 | 1,3 |
| Prodotto A (doubler vocale), default | 3200 | 24,9 | 3,1 | 3,7 | 3,4 | 2,7 | 0,98 | 0,55 | −0,2 | 0,00 | −0,1 | 2,2 |
| Prodotto A (doubler vocale), naturale | 3200 | 23,8 | 17,8 | 17,3 | 18,1 | 15,9 | 0,66 | 1,40 | −2,8 | 0,84 | 2,8 | 1,4 |
| Prodotto B (modulo voci di una suite), default | 0 | 36,0 | 0,0 | 0,0 | 0,0 | 0,0 | 1,00 | 0,00 | 0,0 | 0,00 | 0,0 | 0,0 |
| Prodotto B (modulo voci di una suite), naturale | 0 | 38,2 | 12,5 | 31,0 | 39,8 | 24,7 | 0,87 | 2,26 | −4,3 | 0,29 | 1,1 | 2,3 |
| Prodotto C (generatore di armonie), default | 1280 | 65,3 | 11,1 | 8,3 | 9,1 | 20,9 | 0,70 | 0,41 | −0,2 | 0,78 | 1,4 | 1,9 |
| Prodotto C (generatore di armonie), naturale | 1280 | 64,6 | 10,9 | 9,9 | 9,5 | 18,2 | 0,76 | 0,22 | 0,0 | 0,69 | 1,2 | 2,0 |

## Voci di sviluppo (16)

| | latenza (camp.) | CPU (ms/s) | tempo nota→nota (ms) | scarto per nota, DS (cents) | nota→nota (cents) | attacco (cents) | vibrato uguale | frame ruvidi (%) | HNR, 5 % peggiore (dB) | buchi (%) | consonanti (dB) | colore in mono (dB) |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| **ZYGOTE STEREO 0.2.0**, naturale | 0 | 9,0 | 5,8 | 8,7 | 8,3 | 9,3 | 0,85 | 0,13 | −0,6 | 0,15 | −6,5 | 1,3 |
| **ZYGOTE STEREO 0.2.0**, stretto | 0 | 9,3 | 2,5 | 5,1 | 5,1 | 4,8 | 0,93 | 0,02 | −0,4 | 0,09 | −7,2 | 1,8 |
| ZYGOTE STEREO 0.1.0, naturale | 0 | 12,2 | 1,7 | 5,6 | 2,2 | 1,2 | 0,96 | 0,40 | −1,0 | 0,38 | −4,7 | 1,4 |
| ZYGOTE STEREO 0.1.0, stretto | 0 | 11,5 | 1,8 | 4,1 | 1,7 | 1,2 | 0,98 | 0,68 | −2,6 | 0,26 | −5,8 | 1,7 |
| Prodotto A (doubler vocale), default | 3200 | 24,6 | 3,5 | 3,5 | 3,4 | 2,6 | 0,97 | 0,03 | −0,1 | 0,01 | −0,1 | 2,4 |
| Prodotto A (doubler vocale), naturale | 3200 | 25,3 | 20,6 | 19,8 | 16,4 | 14,1 | 0,63 | 0,65 | −2,0 | 1,40 | 0,5 | 2,1 |
| Prodotto B (modulo voci di una suite), default | 0 | 38,3 | 0,0 | 0,0 | 0,0 | 0,0 | 1,00 | 0,00 | 0,0 | 0,00 | 0,0 | 0,0 |
| Prodotto B (modulo voci di una suite), naturale | 0 | 41,1 | 13,9 | 34,2 | 41,8 | 22,0 | 0,84 | 2,10 | −4,9 | 0,37 | 0,1 | 2,5 |
| Prodotto C (generatore di armonie), default | 1280 | 66,1 | 11,7 | 9,3 | 11,0 | 24,6 | 0,61 | 0,12 | 0,0 | 0,65 | 0,2 | 1,9 |
| Prodotto C (generatore di armonie), naturale | 1280 | 62,4 | 12,8 | 9,1 | 9,9 | 20,5 | 0,67 | 0,12 | −0,1 | 0,65 | 0,2 | 1,9 |

Il prodotto B di default produce una copia identica alla guida. Il prodotto D è un ensemble (4 voci insieme, non separabili):
latenza 52 campioni, CPU 16,6 ms/s, frame ruvidi 24 %; non è confrontabile sulle altre misure.

## Dalla 0.1.0 alla 0.2.0 (stile naturale)

- scarto d'altezza nota→nota: 8 voci su 8 (verifica), 16 su 16 (sviluppo);
- attacco proprio: 8 voci su 8 (verifica), 16 su 16 (sviluppo);
- tempo nota→nota: 7 voci su 8 (verifica), 15 su 16 (sviluppo);
- vibrato meno uguale alla guida: 8 voci su 8 (verifica), 15 su 16 (sviluppo);
- meno frame ruvidi: 7 voci su 8 (verifica), 15 su 16 (sviluppo);
- consonanti più basse: 8 voci su 8 (verifica), 12 su 14 (sviluppo);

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
- **Pulizia.** Sulle voci di verifica il motore 0.2 è quello con meno frame ruvidi, insieme alla copia identica di B. L'HNR
  peggiore è migliore di quello di A e B in posizione *naturale*; C e A di default fanno un po' meglio.
- **Esecuzione.** Ogni nota ha altezza, attacco, tempo e vibrato propri, con zero latenza. A e B, in posizione *naturale*,
  variano di più (17–31 cents di scarto) e pagano con più ruvidità; A di default è quasi una copia.
- **Consonanti.** Nessun altro prodotto le abbassa nel doppio.
- **Dove gli altri fanno meglio.** A di default ha il livello più uniforme e nessun buco (0,1–0,3 % per ZYGOTE STEREO, in parte
  voluti: sono le consonanti abbassate); in posizione *naturale* A e C staccano di più il vibrato dalla guida. ZYGOTE
  STEREO limita la differenza di vibrato a 40 cents, perché oltre lo spostatore muoverebbe le formanti in modo udibile.

## Strumenti (ZVDA)

`benchmarks/instrument_doubles.py`: il doubler per strumenti, motore 0.1 contro 0.2, su chitarra, piano elettrico, archi
e voce, detune −7 e +14 cents. Frame che non somigliano più alla sorgente (correlazione sotto 0,9): da 2,9 a 1,3 %;
frame con un buco oltre 1,5 dB: da 0,53 a 0,21 %. Nessun materiale peggiora.
