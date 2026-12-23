# Confronto con gli imager installati (a parità di lavoro)

Generato da `benchmarks/competitors.py`. Ogni prodotto passa dallo stesso host VST3 offline (`Tools/BenchHost`, 48 kHz, blocchi da 512), con l'uscita allineata sulla latenza che dichiara. I nomi dei prodotti restano privati: qui sono etichette anonime. Materiale sintetico deterministico. La CPU è il tempo di CPU del thread dell'host su 10 passaggi del file (100 s di audio), non il tempo reale: non cresce se altri processi occupano la macchina. Un prodotto che elabora su thread propri risulterebbe più leggero di quanto è; ZYGOTE STEREO usa solo il thread dell'host.

## T1 trasparenza e costi

| Prodotto | Null a impostazioni neutre | Latenza (campioni) | CPU (ms per s di audio) |
|---|---|---|---|
| ZYGOTE STEREO | esatto (bit per bit) | 0 | 0.94 |
| Imager A | esatto (bit per bit) | 0 | 5.94 |
| Imager B | 3.4 dB | 3 | 8.91 |
| Imager C | -98.1 dB | 3 | 44.06 |

## T2 +6 dB di side su un mix stereo

Un allargamento che lavora solo sul side lascia il fold-down mono identico: null del mono contro l'ingresso.

| Prodotto | Side ottenuto | Null del fold-down mono | Deviazione mono (1/3 ott.) |
|---|---|---|---|
| ZYGOTE STEREO | +6.02 dB | -152.0 dB | 0.00 dB |
| Imager A | +6.02 dB | -148.7 dB | 0.00 dB |
| Imager B | +6.02 dB | 3.2 dB | 0.01 dB |
| Imager C | +6.02 dB | -99.6 dB | 0.00 dB |

## T3 da mono a stereo (S/M -6 dB)

Più bassi sono, meglio è. La colorazione è il prezzo di ogni decorrelatore: scarto massimo (1/6 d'ottava) di un canale dalla sorgente, e scarto efficace attraverso filtri larghi come quelli dell'orecchio (ERB) sopra 1 kHz. Coda dopo un attacco: per quanto il side resta entro 30 dB dall'attacco, e la sua energia nei 30 ms seguenti contro quella del centro.

| Prodotto / modo | Correlazione | Deviazione fold-down mono | Livello mono | Colorazione massima | Colorazione per l'orecchio > 1 kHz | Coda del side dopo un attacco | Side/mid nei 30 ms dopo | CPU (ms/s) |
|---|---|---|---|---|---|---|---|---|
| ZYGOTE STEREO / Decorrelate | +0.59 | 0.00 dB | +0.00 dB | 3.49 dB | 0.10 dB | 0.0 ms | -32.7 dB | 3.91 |
| ZYGOTE STEREO / Decorrelate, motore 0.2 | +0.60 | 0.00 dB | +0.00 dB | 5.02 dB | 0.99 dB | 5.0 ms | -9.3 dB | 6.88 |
| ZYGOTE STEREO / Decorrelate, Transient Guard 0 % | +0.59 | 0.00 dB | +0.00 dB | 3.51 dB | 0.10 dB | 10.0 ms | -3.0 dB | 4.06 |
| ZYGOTE STEREO / Decorrelate, Transient Guard 100 % | +0.59 | 0.00 dB | +0.00 dB | 3.48 dB | 0.10 dB | 0.0 ms | -45.3 dB | 4.38 |
| ZYGOTE STEREO / Decorrelate, Ultra | +0.59 | 0.00 dB | +0.00 dB | 3.49 dB | 0.10 dB | 0.0 ms | -32.7 dB | 4.38 |
| ZYGOTE STEREO / Spectral | non raggiunge -6 dB (max -8.6) | | | | | | | |
| ZYGOTE STEREO / Haas | +0.61 | 18.68 dB | -1.06 dB | 2.81 dB | 0.07 dB | 1.0 ms | -0.0 dB | 4.06 |
| Imager A / Stereoizer | +0.60 | 0.00 dB | -0.00 dB | 6.61 dB | 0.05 dB | 7.0 ms | -6.0 dB | 5.62 |
| Imager B | non allarga una sorgente mono | | | | | | | |
| Imager C | non allarga una sorgente mono | | | | | | | |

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
- **CPU a riposo.** Il più leggero è ZYGOTE STEREO (0.94 ms per secondo di audio).
- **Da mono a stereo contro Imager A.** Stessa larghezza (S/M -6 dB) e fold-down mono esatto per entrambi. Colorazione massima 3.5 dB contro 6.6; per l'orecchio sopra 1 kHz 0.10 contro 0.05 dB. Dopo un attacco il side resta entro 30 dB per 0 ms contro 7, con -32.7 dB di energia contro -6.0. CPU 3.91 contro 5.62 ms per secondo di audio: meno del rivale.
- **Motore 0.3 contro 0.2.** Colorazione massima 3.5 dB contro 5.0, per l'orecchio sopra 1 kHz 0.10 contro 0.99; side dopo un attacco 0 ms contro 5, -32.7 dB contro -9.3; CPU 3.91 contro 6.88 ms/s.
- **Basso in antifase.** Solo *Fold* lo riporta nel mono (+30.3 dB sotto 150 Hz); un taglio del side (Cut o la banda 1 in mono degli altri) lo lascia fuori dal mono.
- **Limiti del confronto.** Tre prodotti di imaging installati su questa macchina (gli altri imager installati non hanno licenza attiva); materiale sintetico; nessun test d'ascolto. Imager A non espone all'host numero di bande e crossover, quindi il suo mono per banda non è misurabile da parametri. I doubler vocali installati sono confrontati a parte: [DOUBLERS.md](DOUBLERS.md).
