# Limitatore true peak

Codice: [`Source/DSP/Limiter/TruePeakLimiter.h`](../../Source/DSP/Limiter/TruePeakLimiter.h) e
[`.cpp`](../../Source/DSP/Limiter/TruePeakLimiter.cpp). Pagina LOOKAHEAD, `Limiter`. Ultimo stadio prima del clip di sicurezza.
Dalla versione 0.3.

## Scopo

Tenere sotto il tetto i picchi *tra* i campioni, quelli che un convertitore o un codec ricostruisce e un meter a campioni non
vede. Un solo guadagno per i due canali: l'immagine non si sposta. Non è un massimizzatore: è una protezione pulita.

## Funzionamento

```
domanda   ogni intervallo tra due campioni è interpolato in 7 punti (8×; 4× a 88,2–96 kHz, 2× oltre) con sinc finestrate a 48 prese
          r = min(1, tetto/p),  p = il massimo sul campione e sui due intervalli vicini
guadagno  e = il minimo di r negli ultimi W + H campioni, rilasciato in modo esponenziale
          g = e mediato su W + 1 campioni da due medie mobili in cascata
uscita    x ritardato di W campioni · g
```

Il segnale esce `W` campioni dopo: ogni valore che entra nella media ha già visto la domanda del campione a cui sarà applicato,
quindi `g ≤ r` lì, qualunque cosa faccia il segnale. `H` (10 ms) tiene il guadagno fermo tra le due metà del ciclo di una nota
bassa, che altrimenti verrebbe modulata. Finché il tetto non viene toccato l'uscita è l'ingresso ritardato, bit per bit.

**Latenza: 2 ms** (a 48 kHz 72 campioni di anticipo e 24 di interpolazione).

## Misure

| Materiale | Oltre il tetto |
|---|---|
| contenuto fino a 20 kHz, riduzioni fino a 8 dB | al massimo 0,035 dB |
| rumore bianco a piena banda, 8 dB di riduzione | 0,22 dB |
| distorsione armonica a 50 Hz in riduzione | sotto −160 dB |

Il guadagno riserva 0,02 dB. Con 24 prese al posto di 48 il rumore sopra 20 kHz sfuggiva di 0,65 dB: per questo sono 48.
Test `True-peak limiter: holds the ceiling between the samples, and does nothing below it` (44,1, 48 e 96 kHz; true peak misurato a 16×
con un nucleo lungo 96).

## Parametri

| Parametro (ID) | Intervallo | Default |
|---|---|---|
| Limiter (`limiterOn`) | on/off | off |
| Ceiling (`limiterCeiling`) | −12…0 dBTP | −1 dBTP |
| Release (`limiterRelease`) | 20–1000 ms | 120 ms |

Esclusi dai preset, come il clip di sicurezza: proteggono l'uscita della sessione.

## Limiti

- Riduzioni forti e continue si sentono pompare, come con ogni limitatore a banda unica: per alzare il volume serve altro.
- Il rilascio è uno solo, non dipende dal programma.
