# Costo di CPU

> **Le tabelle "Modulo per modulo" e "Configurazioni" sono della versione 0.1.0** e non sono state ripetute. Della 0.3.0 è misurato,
> con una prova breve, ciò che è cambiato o nuovo: la tabella qui sotto. Il costo di un doppio vocale è nel [confronto con gli
> altri doubler](DOUBLERS.md).

## Versione 0.3.0: motore 0.2 contro motore 0.3, e gli stadi nuovi

Solo il motore DSP, senza analisi (interfaccia chiusa), 48 kHz, blocchi da 512, miglior risultato di quattordici prove alternate,
sulla stessa macchina e nella stessa sessione: valgono i rapporti, non i valori assoluti. Millisecondi per secondo di
audio (10 ms/s = 1 % di un core).

| Che cosa lavora | Motore 0.2 | Motore 0.3 |
|---|---|---|
| niente (a riposo) | 0,6 | 0,6 |
| *Decorrelate* su una sorgente mono | 6,4 | **3,8** |
| 8 bande | 51,7 | **9,4** |
| 8 bande, fase lineare | – | 24,4 |
| bass mono | 4,5 | 3,1 |
| bass mono, fase lineare | – | 8,2 |
| ribilanciamento | 14,6 | 9,9 |
| Shaper (focus e inclinazione) | 3,7 | 3,2 |
| larghezza *Classic* con auto gain | 4,6 | 3,4 |
| doubler, 2 voci | 9,5 | 10,2 |
| voice doubler, 2 voci | 12,4 | 11,9 |
| guardia a banda larga / per banda | – | 2,7 / 7,1 |
| allineamento del ritardo / di fase | – | 12,8 / 14,1 |
| estrazione del centro | – | 22,4 |
| limitatore, a riposo / in riduzione | – | 4,7 / 12,1 |

**Tutto acceso insieme, blocco per blocco.** Ogni modulo, *Ultra*, 8 bande e bass mono a fase lineare, estrazione del centro,
limitatore, 16 doppi, ASCE *Auto*, blocchi da 256 campioni; cicli del solo thread:

| Frequenza | Carico medio | 99 % dei blocchi sotto | Blocco peggiore |
|---|---|---|---|
| 44,1 kHz | 14 % | 19 % | 21 % |
| 88,2 kHz | 27 % | 54 % | 71 % |
| 192 kHz | 61 % | 178 % | 227 % |

Il lavoro degli stadi a blocchi (fase lineare, centro) arriva a scatti: a 192 kHz ogni 1024 campioni. Con quella configurazione estrema
serve un buffer di almeno 1024 campioni; a 44,1–96 kHz bastano 256.

Il costo a riposo della 0.2.0 pubblicata era circa quattro volte tanto: il motore interrogava ogni stadio d'uscita campione per campione.
Ora un ciclo diretto li salta quando sono fermi, con la stessa aritmetica, e ne beneficia anche il motore 0.2.

Generato con `Tools/PerfTool` (`zystereo_perf modules 10` e `zystereo_perf 6`) sulla build Release, Windows x64. Il
carico è il **tempo di CPU del thread** che elabora diviso per la durata dell'audio (miglior risultato di tre prove):
a differenza del tempo reale non cresce se altri processi occupano la macchina. La risoluzione del timer di Windows è
di 15,6 ms: con 10 s di audio i valori sono a passi di circa 0,16 %. Un core, stereo, blocchi da 256 campioni.
Latenza: **zero** in ogni riga.

## Modulo per modulo (Balanced, 48 kHz)

Ogni riga accende un solo modulo; tutte tranne la prima includono l'analisi (SPAE, loudness, true peak), che gira
quando l'interfaccia è aperta o ASCE è in Auto. A interfaccia chiusa e con ASCE in Assist l'analisi si ferma: una
istanza a riposo non costa praticamente nulla.

| module (Balanced, 48 kHz, block 256) | real-time load (%) |
|---|---|
| neutral, editor closed (no analysis) | 0.00 |
| neutral (analysis only) | 1.09 |
| imager, Classic 150 % | 1.72 |
| imager, Decorrelate 150 % | 2.19 |
| imager, Spectral 150 % | 2.34 |
| imager, 8 bands | 5.62 |
| integrity: guard + bass mono | 1.88 |
| repair: rebalance, centre, side | 2.66 |
| repair: delay align + polarity | 2.66 |
| shaper | 1.88 |
| doubler, 2 voices | 2.50 |
| doubler, 8 voices | 3.75 |
| voice doubler, 2 voices | 2.81 |
| voice doubler, 8 voices | 4.06 |
| motion, width LFO | 1.72 |

## Configurazioni e qualità

- *neutral*: impostazioni di default (identità esatta), analisi accesa;
- *typical*: allargamento Decorrelate 140 %, guardiano d'integrità, bass mono;
- *full*: tutto acceso: riparazione con allineamento del ritardo, imager a 8 bande con larghezza dinamica, shaper,
  doubler a 8 voci, voice doubler a 8 voci, motion.

| configuration | quality | fs (Hz) | block | real-time load (%) |
|---|---|---|---|---|
| neutral | Balanced | 48000 | 256 | 1.04 |
| typical | Eco | 48000 | 256 | 2.34 |
| typical | Low Latency | 48000 | 256 | 1.82 |
| typical | Balanced | 48000 | 256 | 2.08 |
| typical | High | 48000 | 256 | 2.60 |
| typical | Ultra | 48000 | 256 | 2.08 |
| full | Eco | 48000 | 256 | 13.28 |
| full | Low Latency | 48000 | 256 | 13.28 |
| full | Balanced | 48000 | 256 | 13.54 |
| full | High | 48000 | 256 | 14.58 |
| full | Ultra | 48000 | 256 | 20.05 |
| neutral | Balanced | 96000 | 256 | 1.82 |
| typical | Eco | 96000 | 256 | 4.95 |
| typical | Low Latency | 96000 | 256 | 4.95 |
| typical | Balanced | 96000 | 256 | 4.69 |
| typical | High | 96000 | 256 | 5.21 |
| typical | Ultra | 96000 | 256 | 5.21 |
| full | Eco | 96000 | 256 | 27.08 |
| full | Low Latency | 96000 | 256 | 28.12 |
| full | Balanced | 96000 | 256 | 28.91 |
| full | High | 96000 | 256 | 29.43 |
| full | Ultra | 96000 | 256 | 39.06 |

## Come si è arrivati qui

Prima dell'ottimizzazione della v0.1 in sviluppo, la stessa macchina misurava (tempo reale, con altri processi
attivi, quindi solo indicativo) circa il 5,9 % a riposo, l'8,5 % in *typical* e il 28-47 % in *full* a 48 kHz. Gli
interventi, tutti senza latenza e senza cambiare il suono oltre la precisione numerica dichiarata:

- funzioni trascendenti fuori dal campione: ricentratura (atan2, tan, pow) ogni 32 campioni, calcolatore del
  soffitto del side ogni 8 con interpolazione del guadagno, confronto in dB dei rilevatori di transienti ogni 8 o 16
  campioni, livelli delle voci del Voice Doubler ogni 16;
- conversioni cents → rapporto e piccoli dB → guadagno con un polinomio di Taylor (errore relativo sotto 4·10⁻⁷)
  invece di `pow`; pan delle voci calcolati una volta per blocco; seni e coseni del pan per banda e della rotazione
  ricalcolati solo quando il valore cambia; derive casuali con interpolazione smoothstep invece del coseno;
- true peak senza divisioni intere nel ciclo interno (buffer duplicato);
- sezioni all-pass dei decorrelatori in forma diretta trasposta (3 moltiplicazioni invece di circa 10), protezione
  dai denormali ogni 64 campioni invece che a ogni sezione;
- banco di analisi SPAE con un solo Linkwitz-Riley 4 (150 Hz) e filtri del secondo ordine sopra, misure derivate una
  volta per blocco; analisi d'uscita sostituita da quella d'ingresso finché la catena è un'identità esatta; analisi
  ferma senza interfaccia aperta (salvo ASCE Auto);
- guadagni del multibanda non aggiornati a ogni campione quando il multibanda non lavora.

Confronto con altri prodotti a parità di lavoro: [`COMPETITIVE.md`](COMPETITIVE.md).
