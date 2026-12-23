# Monitoraggio

Codice: [`Source/DSP/Monitoring/Monitor.h`](../../Source/DSP/Monitoring/Monitor.h) (classe `MonitorStage`);
inserimento nel motore in [`Source/DSP/Engine/StereoEngine.cpp`](../../Source/DSP/Engine/StereoEngine.cpp).
Convenzioni matematiche: [`docs/mathematics/CONVENTIONS.md`](../mathematics/CONVENTIONS.md).

## Scopo

Ascoltare l'uscita in modi diversi per giudicare ciò che il plug-in fa: fold-down mono, mid, side, un solo canale,
e la differenza tra uscita e ingresso (delta). È una funzione d'ascolto: non cambia le misure.

## Posizione nel flusso

Il monitor sta dopo il guadagno d'uscita, dopo il limitatore di sicurezza e dopo l'analisi dell'uscita (SPAE,
loudness e true peak), e prima della codifica M/S d'uscita e del bypass ([`engine.md`](engine.md)). Quindi:

- le misure (SPAE d'uscita, loudness, true peak, rapporto d'integrità) descrivono sempre l'uscita reale, qualunque sia
  il modo d'ascolto;
- con il plug-in in bypass l'uscita è l'ingresso grezzo e il monitor non si sente;
- con formato d'uscita M/S anche il segnale d'ascolto viene codificato in M/S.

In modo `Stereo`, a dissolvenza conclusa, lo stadio è saltato.

## Modi d'ascolto

`l`, `r` = uscita elaborata; `inL`, `inR` = riferimento d'ingresso, cioè l'ingresso dopo guadagno d'ingresso,
decodifica M/S e scambio dei canali, moltiplicato per il guadagno d'uscita corrente (`monitor.process(l, r, inL·gOut,
inR·gOut)` nel motore).

| Modo | Canale sinistro | Canale destro | Significato |
|---|---|---|---|
| Stereo | `l` | `r` | uscita normale |
| Mono | `(l + r)/2` | `(l + r)/2` | fold-down mono riprodotto su entrambi i canali |
| Mid | `(l + r)/2` | `(l + r)/2` | identico a Mono: il mid ortonormale scalato di `1/√2` |
| Side | `(l − r)/2` | `(l − r)/2` | side in fase su entrambi i canali |
| Left | `l` | `l` | solo il canale sinistro |
| Right | `r` | `r` | solo il canale destro |
| Delta | `l − inL` | `r − inR` | ciò che il plug-in aggiunge o toglie |
| Mono Delta | `(l + r)/2 − (inL + inR)/2` | uguale | ciò che cambia nel fold-down mono |

Il delta usa la stessa catena di guadagni dell'uscita (guadagno d'ingresso e d'uscita), quindi con elaborazione
neutra è nullo. L'auto gain non è applicato al riferimento: se è attivo, la sua correzione compare nel delta.

## Altoparlanti simulati (dalla 0.3)

Codice: [`Speaker.h`](../../Source/DSP/Monitoring/Speaker.h), dopo il monitor. Sono le ultime due voci dello stesso elenco. Non
imitano un prodotto: riproducono i pochi tratti che decidono che cosa resta di un mix.

| Voce | Elaborazione |
|---|---|
| Phone | fold-down mono; niente sotto 400 Hz (24 dB per ottava), +4 dB larghi attorno a 2,2 kHz, in calo sopra 10 kHz |
| Club | un solo segnale ai subwoofer: la somma mono sotto 100 Hz; sopra resta stereo, 4 dB più piano (il peso consueto di un impianto da club, senza mandare in clip il convertitore) |

Passaggio in 20 ms. Non toccano le misure e non sono salvati nei preset. In bypass si sente l'ingresso, non l'altoparlante.

## Bypass a pari volume (dalla 0.3)

`Matched Bypass` (pagina GLOBAL): il segnale in bypass suona alla loudness di quello elaborato (ponderazione K, 3 s, fino a ±12 dB;
[`engine.md`](engine.md) §4), così si confronta il suono e non il livello. Spento di default: il bypass resta l'ingresso esatto.

## Commutazione

Al cambio di modo parte una dissolvenza incrociata lineare di 20 ms dal modo precedente al nuovo. Se si cambia di
nuovo durante una dissolvenza, il modo "precedente" diventa quello che stava entrando e la dissolvenza riparte da
zero: il passaggio può avere un piccolo salto.

Bypass e selettore di monitor non sono memorizzati nei preset e sono esclusi da annulla/ripeti e dal confronto A/B
(`isMonitoringParameter`, `isExcludedFromPresets` in `Source/Parameters/ParameterLayout.cpp`).

## Parametri

| Parametro (ID) | Valori | Default |
|---|---|---|
| Monitor (`monitor`) | Stereo, Mono, Mid, Side, Left, Right, Delta, Mono Delta | Stereo |
| Speaker (`speaker`) | Full Range, Phone, Club | Full Range |
| Matched Bypass (`matchedBypass`) | on/off | off |

## Latenza e CPU

Latenza zero. Costo trascurabile: due combinazioni lineari per campione (quattro durante una dissolvenza).

## Verifiche automatiche

`Monitoring: mono and delta outputs` (`tests/Unit/ModuleTests.cpp`): in modo Mono i due canali devono essere
identici e pari a `(a + b)/2` entro 1e-6; in modo Delta, con elaborazione neutra, l'uscita deve stare sotto 1e-6.
`Speakers: the phone is mono and has no bass, the club hears one bass and two tops` e `Auto gain and matched bypass: the same loudness,
whatever the processing adds` (`tests/Unit/Engine3Tests.cpp`).

## Limiti noti

- Mono e Mid producono lo stesso segnale.
- Il fold-down offerto è solo `(L + R)/2`; la somma `(L + R)·0,707` cambia solo il livello.
- Phone e Club sono semplificazioni: niente distorsione, niente stanza. Gli ascolti che la ricerca chiede sono in
  [research/user_complaints/taxonomy.md](../../research/user_complaints/taxonomy.md), ST-03 e CX-01.

## Riferimenti alla ricerca

- Scale diverse dello stesso mono (`L+R`, `(L+R)/2`, −3 dB) cambiano solo il livello; la riproduzione di un solo
  canale riceve il side a pieno livello:
  [research/mono_compatibility/mono_foldown.md](../../research/mono_compatibility/mono_foldown.md), sezione 6.6. Da
  qui i modi Left e Right.
- "Non si sente in stereo" non implica "non si sente in mono": la somma mono è un ascolto diotico e toglie il
  vantaggio binaurale (Buchholz 2007), quindi il mono va ascoltato direttamente: `mono_foldown.md`, sezione 6.4 e
  regola MC5.
- Ascolto di sinistro, destro, mono, differenza e solo del side nei prodotti esistenti:
  [research/competitors/doublers_and_meters.md](../../research/competitors/doublers_and_meters.md) (MAAT 2BC multiCORR,
  sezione 3.2) e [research/competitors/stereo_imagers.md](../../research/competitors/stereo_imagers.md) (bx_control
  V2, scheda 7: solo del side in fase su entrambi gli altoparlanti).
- Il delta mono risponde alla richiesta di rendere visibile e udibile la variazione del fold-down
  ([research/competitors/stereo_imagers.md](../../research/competitors/stereo_imagers.md), sezione 22, riga 1).
