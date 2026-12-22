# Confronto con gli imager installati (a parità di lavoro)

Generato da `benchmarks/competitors.py`. Ogni prodotto passa dallo stesso host VST3 offline (`Tools/BenchHost`, 48 kHz, blocchi da 512), con l'uscita allineata sulla latenza che dichiara. I nomi dei prodotti restano privati: qui sono etichette anonime. Materiale sintetico deterministico. La CPU è il tempo di CPU del thread dell'host su 10 passaggi del file (100 s di audio), non il tempo reale: non cresce se altri processi occupano la macchina. Un prodotto che elabora su thread propri risulterebbe più leggero di quanto è; ZYGOTE STEREO usa solo il thread dell'host.

## T1 trasparenza e costi

| Prodotto | Null a impostazioni neutre | Latenza (campioni) | CPU (ms per s di audio) |
|---|---|---|---|
| ZYGOTE STEREO | esatto (bit per bit) | 0 | 1.41 |
| Imager A | esatto (bit per bit) | 0 | 4.69 |
| Imager B | 3.4 dB | 3 | 8.28 |
| Imager C | -98.1 dB | 3 | 39.06 |

## T2 +6 dB di side su un mix stereo

Un allargamento che lavora solo sul side lascia il fold-down mono identico: null del mono contro l'ingresso.

| Prodotto | Side ottenuto | Null del fold-down mono | Deviazione mono (1/3 ott.) |
|---|---|---|---|
| ZYGOTE STEREO | +6.02 dB | -152.0 dB | 0.00 dB |
| Imager A | +6.02 dB | -148.7 dB | 0.00 dB |
| Imager B | +6.02 dB | 3.2 dB | 0.01 dB |
| Imager C | +6.02 dB | -99.6 dB | 0.00 dB |

## T3 da mono a stereo (S/M -6 dB)

Più bassi sono deviazione mono, colorazione e decadimento del side, meglio è. La colorazione è lo scarto massimo (1/6 d'ottava) di un canale dalla sorgente: il prezzo di ogni decorrelatore.

| Prodotto / modo | Correlazione | Deviazione fold-down mono | Livello mono | Colorazione per canale | Decadimento del side sui click | Side/mid nei 30 ms dopo i click | CPU (ms/s) |
|---|---|---|---|---|---|---|---|
| ZYGOTE STEREO / Decorrelate | +0.60 | 0.00 dB | +0.00 dB | 5.02 dB | 7.0 ms | -9.3 dB | 6.09 |
| ZYGOTE STEREO / Decorrelate, Transient Guard 100 % | +0.60 | 0.00 dB | +0.00 dB | 4.99 dB | 1.0 ms | -24.1 dB | 5.94 |
| ZYGOTE STEREO / Decorrelate, Ultra | +0.60 | 0.00 dB | +0.00 dB | 4.99 dB | 11.0 ms | -9.4 dB | 7.34 |
| ZYGOTE STEREO / Spectral | non raggiunge -6 dB (max -8.3) | | | | | | |
| ZYGOTE STEREO / Haas | +0.61 | 18.68 dB | -1.06 dB | 2.81 dB | 1.0 ms | -0.0 dB | 4.38 |
| Imager A / Stereoizer | +0.60 | 0.00 dB | -0.00 dB | 6.61 dB | 1.0 ms | -6.0 dB | 5.00 |
| Imager B | non allarga una sorgente mono | | | | | | |
| Imager C | non allarga una sorgente mono | | | | | | |

## T4 basso mono con un basso in antifase

Basso a 70 Hz in antifase sotto una voce centrale e ambiente largo. Side sotto 150 Hz: quanto ne resta. Mono sotto 150 Hz: quanto basso arriva nel fold-down mono (un taglio non lo recupera, Fold sì). Larghezza sopra 300 Hz: dovrebbe restare invariata.

| Prodotto / modo | Side < 150 Hz | Mono < 150 Hz | Larghezza > 300 Hz |
|---|---|---|---|
| ZYGOTE STEREO / Cut | -26.6 dB | +0.0 dB | -0.01 dB |
| ZYGOTE STEREO / Fold | -26.6 dB | +30.3 dB | +0.01 dB |
| Imager A | non misurabile: nessun parametro di mono per banda (bande e crossover non esposti all'host) | | |
| Imager B / Band 1 mono | -14.7 dB | +0.0 dB | -0.04 dB |
| Imager C | non misurabile: nessun parametro di mono per banda (bande e crossover non esposti all'host) | | |

## Lettura

- **Trasparenza a riposo.** Identici bit per bit all'ingresso: ZYGOTE STEREO, Imager A. Gli altri cambiano il segnale anche con i controlli neutri (fase dei crossover o elaborazione interna): un null di +3 dB significa un'uscita diversa quanto il segnale stesso, pur senza cambiarne lo spettro.
- **CPU a riposo.** Il più leggero è ZYGOTE STEREO (1.41 ms per secondo di audio).
- **Da mono a stereo contro Imager A.** Stessa larghezza (S/M -6 dB) e fold-down mono esatto per entrambi; colorazione per canale 5.0 dB contro 6.6 dB; side nei 30 ms dopo un attacco -9.3 dB contro -6.0 dB (con Transient Guard al 100 %: -24.1 dB); CPU 6.09 contro 5.00 ms/s. Il side di Imager A decade più in fretta (durata), quello di ZYGOTE STEREO porta meno energia dopo l'attacco.
- **Basso in antifase.** Solo *Fold* lo riporta nel mono (+30.3 dB sotto 150 Hz); un taglio del side (Cut o la banda 1 in mono degli altri) lo lascia fuori dal mono.
- **Limiti del confronto.** Tre prodotti di imaging installati su questa macchina (gli altri imager installati non hanno licenza attiva); materiale sintetico; nessun test d'ascolto. Imager A non espone all'host numero di bande e crossover, quindi il suo mono per banda non è misurabile da parametri. I doubler vocali installati non sono ancora stati confrontati: la variazione naturale dei doppi va valutata anche all'ascolto.
