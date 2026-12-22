# Costo di CPU

> **Misure della versione 0.1.0**, non ancora ripetute per la 0.2.0. Della 0.2.0 è misurato solo il costo di un doppio
> vocale, nel [confronto con gli altri doubler](DOUBLERS.md): 9–10 ms di CPU per secondo di audio contro gli 11–12 della
> 0.1.0.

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
