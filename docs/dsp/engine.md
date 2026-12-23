# Motore (ZSIA, livello superiore)

Codice: [`Source/DSP/Engine/StereoEngine.h`](../../Source/DSP/Engine/StereoEngine.h),
[`StereoEngine.cpp`](../../Source/DSP/Engine/StereoEngine.cpp),
[`Parameters.h`](../../Source/DSP/Engine/Parameters.h); adattamento all'host in
[`Source/PluginProcessor/PluginProcessor.cpp`](../../Source/PluginProcessor/PluginProcessor.cpp); lettura dei
parametri in [`Source/Parameters/ParameterLayout.cpp`](../../Source/Parameters/ParameterLayout.cpp). Convenzioni
matematiche: [`docs/mathematics/CONVENTIONS.md`](../mathematics/CONVENTIONS.md). Architettura generale:
[`docs/architecture/ZSIA.md`](../architecture/ZSIA.md).

## Scopo

`StereoEngine` possiede tutti i moduli e li esegue campione per campione nella topologia scelta, poi applica lo stadio
di integrità, il mix globale, l'auto gain, il guadagno d'uscita, il limitatore di sicurezza, il monitoraggio, la
codifica d'uscita e il bypass. Misura ingresso e uscita, aggiorna le rilevazioni e, in modo *Auto*, applica le
correzioni di ASCE. Latenza zero, salvo che uno dei tre stadi che guardano avanti sia acceso (sezione 0, *Latenza*).

## 0. Versioni del motore

`EngineVersion` (parametro `engine`, pagina GLOBAL) dice quale versione dell'elaborazione suona.

- Ciò che cambia il suono di un controllo esistente appartiene alla versione 0.3. Con il motore 0.2 girano i percorsi di allora,
  campione per campione: 856 render dei preset della 0.1.0 e della 0.2.0 sono identici a quelli dei renderer pubblicati
  (`validation/regression.py`), e così le sessioni salvate dai plug-in pubblicati (`validation/session_compat.py`).
- Le funzioni nuove sono spente o neutre di default e funzionano con entrambi i motori.
- Un file salvato con la 0.1 o la 0.2 non contiene `engine`: si apre con il motore 0.2 (`params::valueForOlderFile`).

| Che cosa cambia con il motore 0.3 | Dove |
|---|---|
| crossover che entrano scivolando, decorrelatore, larghezza | [`imager.md`](imager.md) §0 |
| bande di Repair | [`repair.md`](repair.md) §7 |
| focus e inclinazione senza sfasamento | [`shaper.md`](shaper.md) |
| vibrato e livello dei doppi vocali, modulazione del doubler | [`voice_doubler.md`](voice_doubler.md) §7, [`doubler.md`](doubler.md) |
| forme casuali, loop | [`motion.md`](motion.md) |
| secco in fase nel Mix, auto gain in loudness, rilevazioni a tempi fissi | sezioni 3, 4 e 7 |

### Latenza degli stadi che guardano avanti

| Stadio | Latenza a 48 kHz | Documento |
|---|---|---|
| estrazione del centro | 1024 campioni, 21 ms (512 in *Eco* e *Low Latency*) | [`centre.md`](centre.md) |
| bande a fase lineare | 2304 campioni, 48 ms | [`linear_phase.md`](linear_phase.md) |
| bass mono a fase lineare | 2304 campioni, 48 ms | [`linear_phase.md`](linear_phase.md) |
| limitatore true peak | 96 campioni, 2 ms | [`limiter.md`](limiter.md) |

Si sommano, e spenti non costano nulla. Il secco del Mix, i doppi in parallelo, il segnale in bypass e il riferimento dei monitor
*Delta* aspettano quanto serve; la posizione del brano usata da Motion è corretta. `latencyFor()` dà il totale, che il
processore comunica all'host: alla preparazione, quando si carica una sessione e, dal thread dei messaggi, entro 50 ms da un
cambio. Interruttori della latenza e versione del motore non sono automatizzabili.

## Flusso del segnale (per campione)

```
ingresso (float) → sanitise (NaN, inf → 0; limite a +120 dBFS) → × guadagno d'ingresso
  → decodifica M/S d'ingresso (se attiva) → scambio L/R (se attivo)
  → SPAE d'ingresso, loudness d'ingresso                                   = segnale "secco" di riferimento
  → estrazione del centro (se accesa)
  → catena dei moduli nella topologia scelta (Repair, Imager, Shaper, Doubler, Voice Doubler, Motion)
  → integrità (bass mono, pavimento di correlazione)
  → mix globale con il secco
  → auto gain
  → × guadagno d'uscita
  → limitatore true peak (se acceso)
  → limitatore di sicurezza (soft clip)
  → SPAE d'uscita, loudness d'uscita, true peak
  → monitor → altoparlante simulato (Phone, Club)
  → codifica M/S d'uscita (se attiva)
  → bypass (verso l'ingresso grezzo, prima del guadagno d'ingresso)
  → uscita (float)
ogni 10 ms (motore 0.3) o a fine blocco (motore 0.2): SDDE, ASCE Auto; a fine blocco: telemetria
```

Internamente tutto è in doppia precisione; ingresso e uscita sono `float`. Ogni commutazione (guadagni, mix, bypass,
formati, scambio, limitatore) è una rampa lineare di 20 ms.

**Percorso diretto.** Quando tra ingresso e uscita non c'è altro che la catena e due guadagni fermi (il caso normale) il motore
usa un ciclo che non interroga gli altri stadi (`runPlain`); altrimenti quello completo (`runFull`). Fanno la stessa aritmetica,
campione per campione; a riposo il costo è un quarto.

**Cambi di struttura.** Topologia, qualità, versione del motore, modo di Motion, modo e pendenza del bass mono, numero di bande
lineari e stadi con latenza cambiano *di che cosa è fatta* la catena, non una quantità. Durante l'ascolto (`Swap`):

1. l'uscita si dissolve in 8 ms verso il secco o, se cambia la latenza, verso il silenzio, perché allora si sposta il tempo;
2. i punti interni il cui segnale sta per saltare si chiudono in 3 ms: dopo l'estrazione del centro, dopo l'Imager, all'ingresso e
   all'uscita dei doppi. Un gradino lì tornerebbe fuori dalle linee di ritardo dopo 2–90 ms, a uscita già riaperta: era il
   caso, udibile, fino alla 0.2.0;
3. la nuova struttura prende il posto della vecchia; le risposte dei crossover lineari sono calcolate una per blocco;
4. i punti si riaprono, si aspetta ciò che arriva in ritardo, l'uscita torna in 8 ms.

A flusso fermo, o se la catena è neutra, il cambio è immediato. Un modulo dei doppi riacceso durante l'ascolto riparte da una linea
di ritardo vuota, con l'ingresso che vi entra in 10 ms (`LineEntry`).

## 1. Bus, formati d'ingresso e d'uscita

**Bus** (`PluginProcessor`): stereo → stereo, mono → stereo (il canale viene copiato sul destro), mono → mono (la
coppia stereo elaborata internamente viene restituita come `(L + R)/2`).

| Funzione | Formula | Commutazione |
|---|---|---|
| Decodifica M/S d'ingresso (`Input Format` = M/S) | il canale sinistro porta M, il destro S: `L = (M + S)/√2`, `R = (M − S)/√2` | dissolvenza 20 ms |
| Scambio (`Swap L/R`) | `L ↔ R` | dissolvenza 20 ms |
| Codifica M/S d'uscita (`Output Format` = M/S) | `out_L = (L + R)/√2`, `out_R = (L − R)/√2` | dissolvenza 20 ms, dopo il monitor |

Formati e scambio sono proprietà del cablaggio della sessione: sono esclusi dai preset, da annulla/ripeti e dal
confronto A/B (`isMonitoringParameter`, `isExcludedFromPresets`).

## 2. Topologie

`Routing` sceglie l'ordine dei moduli e la sorgente dei doppi. "Doppi" indica `Doubler` seguito dal doubler vocale
(`VocalPerformer`, oppure `VoiceDoubler` con il motore 0.1; ne suona uno solo):
ricevono la stessa coppia sorgente e sommano le loro copie nello stesso accumulatore, che viene poi aggiunto al
percorso principale.

| Topologia (interfaccia) | Ordine | Sorgente dei doppi |
|---|---|---|
| Repair > Image > Shape > Double (`Standard`, default) | Repair → Imager → Shaper → doppi → Motion | il segnale già elaborato da Repair, Imager e Shaper |
| Repair > Double > Image > Shape (`DoubleThenImage`) | Repair → doppi → Imager → Shaper → Motion | il segnale riparato; i doppi passano poi per Imager e Shaper |
| Double > Repair > Image > Shape (`DoubleFirst`) | doppi → Repair → Imager → Shaper → Motion | l'ingresso; i doppi passano per tutta la catena |
| Parallel Doubles (`ParallelDoubles`) | Repair → Imager → Shaper → Motion; doppi aggiunti alla fine | l'ingresso secco; i doppi non passano né per l'immagine né per Motion |

Ogni modulo viene chiamato solo se è attivo (`isActive()`); i moduli neutri sono saltati e non costano nulla. Lo
stadio di integrità segue sempre la catena, quindi limita anche i doppi ([`integrity.md`](integrity.md)).

## 3. Mix globale

```
l = in_L + wet·(l − in_L),   r = in_R + wet·(r − in_R)       wet = Mix (0–1), rampa 20 ms
```

`in` è l'ingresso dopo guadagno, decodifica e scambio, ritardato della latenza della catena se ce n'è una. Il
mix viene dopo lo stadio di integrità: con `Mix` sotto il 100 % la protezione riguarda solo la parte elaborata.

**Motore 0.3: secco in fase.** I crossover e lo Shaper girano la fase del segnale elaborato: sommato all'ingresso com'è, si cancella
attorno a ogni frequenza di taglio. Il secco attraversa perciò gli stessi passa-tutto (`matchPhase` di Repair, Imager, Shaper e
integrità). Con il Mix a 0 % resta l'ingresso esatto. Errore più grande sul livello di una banda di un terzo d'ottava, Mix al 50 %,
con multibanda, bass mono, ribilanciamento o Shaper accesi: 21,9 dB con il motore 0.2, 0,1 dB con lo 0.3.

## 4. Auto gain e bypass a pari volume

**Motore 0.3** ([`LoudnessMatch.h`](../../Source/DSP/Analysis/LoudnessMatch.h)). Ingresso e uscita sono pesati come nei misuratori
LUFS (ponderazione K di BS.1770, potenze di sinistra e destra sommate) e mediati su 3 s a passi di 100 ms. I passi in cui uno dei
due sta sotto −60 LUFS non contano: una pausa lascia il guadagno dov'è. Il guadagno li pareggia, entro ±12 dB, e non salta mai:
scivola in 50 ms nel primo mezzo secondo di una misura, poi in 0,25 s. Lo stesso misuratore serve il bypass a pari volume
([`monitoring.md`](monitoring.md)). Scarto misurato tra ingresso e uscita: 0,14 LU, mentre con il motore 0.2, che pareggia solo
il fold-down mono, un allargamento poteva uscire più forte di 3,7 LU.

**Motore 0.2.** Con `Auto Gain` acceso:

```
p_dry = E[((in_L + in_R)/2)²],  p_wet = E[((l + r)/2)²]       filtri a un polo di 3 s
target = clamp(√(p_dry/p_wet), 0,25, 4)                       (±12,04 dB; se una potenza è ≤ 1e-12 il guadagno resta)
g ← target + a_0,5s·(g − target)                              filtro a un polo di 0,5 s
l, r ← g·l, g·r
```

Spento, il guadagno torna a 1 con lo stesso filtro di 0,5 s (e viene fissato a 1 sotto 1e-6 di scarto). L'auto gain
mantiene quindi la **potenza del fold-down mono** uguale a quella dell'ingresso: con la larghezza *Classic*, che non
cambia il mono, non interviene, mentre il livello stereo può salire; con *Haas*, doppi o correzioni che cambiano il
mono, compensa. Telemetria: `autoGainDb`.

## 5. Guadagni e limitatore di sicurezza

- Guadagno d'ingresso e d'uscita: ±24 dB, rampe di 20 ms.
- **Limitatore di sicurezza** (`Safety Clip`, `Ceiling` da −12 a 0 dBFS, default −0,3 dBFS), canale per canale,
  campione per campione, a latenza zero:

  ```
  c = 10^(Ceiling/20),  k = c·10^(−1,5/20)            ginocchio 1,5 dB sotto il tetto
  y = x                                                se |x| ≤ k
  y = sign(x)·(k + (c − k)·tanh((|x| − k)/(c − k)))    altrimenti (raggiunge c in modo asintotico)
  ```

  Valore e pendenza sono continui al ginocchio. Accensione e spegnimento con dissolvenza di 20 ms. Telemetria
  `ceilingReductionDb`: la riduzione di picco più grande del blocco.

## 6. Bypass

Il parametro `Bypass` è anche il parametro di bypass dell'host (`getBypassParameter`). Una dissolvenza di 20 ms porta
l'uscita all'ingresso grezzo (prima del guadagno d'ingresso, ritardato della latenza totale); a dissolvenza conclusa
l'uscita è identica all'ingresso, bit per bit, salvo che `Matched Bypass` sia acceso. In bypass il motore continua a elaborare: moduli, analisi e meter restano aggiornati
(nessun risparmio di CPU, nessun transitorio alla riattivazione).

## 7. ASCE: modi Assist e Auto

`ASCE` (parametro `asceMode`): in *Assist* (default) le rilevazioni producono suggerimenti con la misura che li ha
causati, applicati solo su richiesta dell'utente (`Source/Utilities/Advisor.h`, fuori dalla libreria DSP). In *Auto*
il motore applica le correzioni da solo finché la rilevazione dura.

**Inserimento** (`updateAuto`; motore 0.3: ogni 10 ms di audio, qualunque sia il blocco dell'host, quindi l'uscita con ASCE *Auto* è
la stessa a ogni dimensione di buffer, bit per bit; motore 0.2: a fine blocco, `dt` = durata del blocco). Per ogni difetto tranne `UnstableImage`
(un'immagine in movimento è di solito voluta e non viene mai corretta):

```
target = confidenza se la rilevazione è attiva (e il modo è Auto), altrimenti 0
per MonoCancellation e OverDecorrelated (misurati sull'uscita): dopo la fine della rilevazione il valore viene
    mantenuto per 10 s, perché la correzione non si spenga eliminando ciò che l'ha fatta scattare
quantità ← quantità + (1 − e^(−dt/τ))·(target − quantità),   τ = 1 s in salita, 3 s in discesa
sotto 1e-3 con target 0 la quantità va a zero
```

Se una quantità cambia (più di 1e-4), i moduli vengono riparametrizzati con `effectiveParameters()`: i parametri
dell'utente più le correzioni. Tornando ad *Assist* il bersaglio diventa 0 e le correzioni già inserite scendono con
la costante di 3 s (senza la tenuta di 10 s).

| Rilevazione (quantità) | Correzione applicata |
|---|---|
| `LowFrequencySide` (`a`) | bass mono spento: bass mono a 120 Hz in modo *Fold* con `Mono Amount = a`; già acceso: `Mono Amount = max(utente, a)` |
| `PhaseProblem` (`a_p`), `MonoCancellation` (`a_l`), `OverDecorrelated` (`a_o`) | `a = max(a_p, 0,9·a_l, 0,8·a_o)`; `Integrity = max(utente, a)`; pavimento `= max(utente, 0,2 se a_l > 0, altrimenti 0,15 se a_o > 0, altrimenti 0)` |
| `PolarityInverted` (`a_pol`), `Imbalance` (`a_i`), `ExcessiveSide` (`a_s`) | se Repair è spento viene acceso solo per la correzione, con le impostazioni di riparazione dell'utente azzerate; `Balance Correction = max(…, 0,7·a_i)`; se `a_s > 0`: `Side Reduction = max(…, 0,6·a_s)` e `Side Ceiling = min(…, −1 dB)`; se `a_pol > 0,3` e la polarità è Off: polarità `Auto` |

Una correzione è considerata attiva sopra 1e-3. Telemetria: `asceAuto` e `autoAmount[8]` (quanto è inserita ogni
correzione).

## 8. Parametri globali

| Parametro (ID) | Intervallo | Default | Note |
|---|---|---|---|
| Bypass (`bypass`) | on/off | off | escluso da preset e da annulla/ripeti |
| Input Gain (`inputGain`) | −24…+24 dB | 0 dB | |
| Output Gain (`outputGain`) | −24…+24 dB | 0 dB | |
| Mix (`mix`) | 0–100 % | 100 % | |
| Quality (`quality`) | Eco, Low Latency, Balanced, High, Ultra | Balanced | escluso dai preset; vedi [`imager.md`](imager.md) |
| Routing (`routing`) | 4 topologie (sezione 2) | Repair > Image > Shape > Double | |
| Monitor (`monitor`) | 8 modi ([`monitoring.md`](monitoring.md)) | Stereo | escluso da preset e da annulla/ripeti |
| Auto Gain (`autoGain`) | on/off | off | |
| Input Format (`inputMode`), Output Format (`outputMode`) | L/R, M/S | L/R | esclusi da preset e da annulla/ripeti |
| Swap L/R (`swapChannels`) | on/off | off | escluso da preset e da annulla/ripeti |
| Safety Clip (`ceilingOn`) | on/off | off | escluso dai preset |
| Ceiling (`ceiling`) | −12…0 dBFS | −0,3 dBFS | escluso dai preset |
| ASCE (`asceMode`) | Assist, Auto | Assist | |
| Doubling Engine (`doublingEngine`) | Engine 0.1, Engine 0.2 | Engine 0.2 | dalla 0.2; assente in sessioni e preset della 0.1, che si aprono con il motore 0.1 (`params::valueForOlderFile`); vale solo con il motore 0.2 |
| Engine (`engine`) | Engine 0.2, Engine 0.3 | Engine 0.3 | dalla 0.3; sezione 0. Non automatizzabile |
| Linear Phase (`linearPhase`) | on/off | off | latenza; escluso dai preset, non automatizzabile |
| Center Extraction (`extractOn`), Extracted Center / Sides (`extractCenter`, `extractSides`), Extraction Focus (`extractFocus`) | on/off; −60 (Off)…+12 dB; 0–100 % | off; 0 dB; 50 % | latenza; l'interruttore non è automatizzabile |
| Limiter (`limiterOn`), Ceiling (`limiterCeiling`), Release (`limiterRelease`) | on/off; −12…0 dBTP; 20–1000 ms | off; −1 dBTP; 120 ms | latenza; esclusi dai preset |
| Speaker (`speaker`), Matched Bypass (`matchedBypass`) | [`monitoring.md`](monitoring.md) | Full Range, off | esclusi da preset e da annulla/ripeti |

Con tutti i parametri al default il motore è un'identità esatta.

## 9. Parametri e thread audio

- `ParameterReader` legge una volta per blocco i valori grezzi dei parametri (letture atomiche `relaxed` da puntatori
  memorizzati) e costruisce una struttura `StereoParameters`; il processore chiama `setTransport` (tempo e posizione
  dell'host, per Motion) e poi `setParameters` prima di ogni `process`. I moduli ricevono i nuovi valori ai confini di
  blocco e li raggiungono con le proprie rampe. Con il motore 0.3 un blocco senza cambiamenti non li tocca, e i moduli rivedono i
  propri parametri ogni 10 ms: ciò che decidono in quel momento non dipende dal buffer, e i buffer piccoli costano meno.
- Se l'host supera la dimensione di blocco annunciata, il processore elabora il blocco a pezzi della dimensione
  preparata.
- Latenza dichiarata all'host: sezione 0, *Latenza*; coda dichiarata: 0,25 s più la latenza.

## 10. Regole real-time

| Regola | Come è rispettata |
|---|---|
| Nessuna allocazione in `process()` | buffer, linee di ritardo, FFT e istogrammi allocati in `prepare()` o a dimensione fissa; test `process() does not allocate, with every module on` |
| Nessun lock, nessuna attesa | telemetria pubblicata con un triple buffer senza lock (`Source/Utilities/TelemetryExchange.h`); reset della loudness con un `std::atomic<bool>`; dati per oscilloscopio e spettro in FIFO a produttore e consumatore singoli |
| Nessun I/O nel thread audio | il motore non apre file né scrive log |
| Denormali | `ScopedNoDenormals` nel `processBlock` e `flushTiny` sugli stati ricorsivi |
| Ingressi non finiti o assurdi | `sanitise` porta NaN e infiniti a 0 e limita a +120 dBFS; test `A level that grows without end does not stop the audio thread` (un feedback fuori controllo: nella 0.2.0 il thread audio restava in un ciclo infinito quando il segnale passava 10¹⁹) |
| Cambi di parametro senza click | rampe: guadagni, mix, bypass, formati, limitatore 20 ms; Imager 20 ms (Haas 50 ms); Repair 30 ms (polarità, bande), 300 ms (ri-centratura), 200 ms (allineamento); Shaper 30 ms; doppi 30 ms (livelli); Motion 30 ms; monitor 20 ms; bass mono 20 ms (Fold: 100 ms); ASCE Auto 1 s e 3 s |
| Indipendenza dal blocco | test `Output does not depend on the block size` (blocchi da 1, 37, 512 e 2048 campioni, uscita identica bit per bit con tutti i moduli accesi, in cinque configurazioni dei tre motori) e `ASCE Auto does not depend on the host's block size` |
| Robustezza | test `Extreme settings and signals stay finite` (rumore a fondo scala, continua ±1, impulsi, silenzio; impostazioni estreme) |

## 11. Telemetria

Pubblicata una volta per blocco (`EngineTelemetry`):

| Campo | Contenuto |
|---|---|
| `input`, `output` | statistiche SPAE ([`analysis.md`](analysis.md)) |
| `defects` | le otto rilevazioni SDDE |
| `guardSideGainDb`, `bassMonoActive`, `bassFoldFromSide`, `bassFoldMakeupDb` | stato dell'integrità |
| `imagerDynamicGainDb` | guadagno della larghezza dinamica |
| `repairSideReductionDb`, `repairAlignmentMs`, `repairPolarityFlipped`, `repairBalanceDb[3]` | stato di Repair |
| `doublerDuckDb` | abbassamento delle copie sugli attacchi |
| `vocalVoiced`, `vocalConsonant`, `vocalBreath`, `vocalPhrase` | analisi vocale |
| `motionLfo` | valore dell'LFO |
| `autoGainDb` | auto gain |
| `peakInL/R`, `peakOutL/R` | picchi dei campioni del blocco (ingresso grezzo, uscita finale) |
| `loudnessIn`, `loudnessOut`, `truePeakOutDb` | loudness BS.1770 di stereo e fold-down, true peak d'uscita |
| `ceilingReductionDb` | riduzione del limitatore di sicurezza |
| `asceAuto`, `autoAmount[8]` | stato di ASCE *Auto* |
| `latencySamples`, `limiterReductionDb`, `centreShare` | stadi che guardano avanti |
| `guardPerBand`, `guardBandGainDb[6]`, `phaseAlignOn`, `phaseAlignment` | guardia per banda, allineamento di fase |
| `bypassMatchDb` | guadagno del bypass a pari volume |

## Latenza e CPU

- **Identità e analisi.** Finché tutta la catena è un'identità esatta (moduli spenti, guardiano fermo, nessun auto
  gain, guadagno d'uscita 1, clip di sicurezza spento) l'analisi d'uscita non gira: le sue misure sono quelle
  d'ingresso. Quando l'elaborazione riparte, gli analizzatori d'uscita prendono lo stato di quelli d'ingresso (che è
  la storia dell'uscita). Senza interfaccia aperta e con ASCE in Assist l'intera analisi (SPAE, rilevazioni,
  loudness, true peak) è ferma: il processore lo comunica con `setAnalysisWanted`. Alla ripresa le statistiche di
  campo ripartono da zero. Tabelle di costo in [`CPU.md`](../benchmarks/CPU.md).

- Latenza: zero in tutti i modi e in tutte le qualità, salvo gli stadi che guardano avanti (sezione 0).
- Sempre attivi: due istanze SPAE, due misuratori di loudness, il true peak, i guadagni; tutto il resto dipende dai
  moduli attivi. I costi per modulo sono nei rispettivi documenti. Il bypass non riduce il carico.

## Verifiche automatiche

`tests/Unit/EngineTests.cpp`: `Default parameters are an exact identity` (44,1, 48 e 96 kHz), `Output does not depend
on the block size`, `process() does not allocate, with every module on`, `Extreme settings and signals stay finite`,
`Bypass returns the input exactly once the fade is over`. `tests/Unit/AnalysisTests.cpp`: `M/S input decoded and M/S
output encoded give back the input; swap exchanges the channels`, `Safety clip keeps the output under the ceiling and
leaves quiet signals alone` (seno ad ampiezza 2 con tetto −1 dBFS: picco dei campioni ≤ −1 dB; un seno debole resta
identico), `ASCE Auto engages bass mono on side energy in the bass; Assist leaves it alone` (basso in antifase a 60 Hz
più rumore: in *Auto* il side finale è almeno 10 dB sotto quello in *Assist*). `tests/Unit/Engine3Tests.cpp`: latenza
dichiarata e misurata, Mix in fase, loudness, cambi di struttura; `Switches thrown at random, faster than they can be carried out, leave
nothing behind` (nove interruttori e sei scelte mossi a caso per 2 s, poi tutto neutro: l'uscita torna l'ingresso, bit per bit).

## Limiti noti

- **Limitatore di sicurezza.** È una curva di saturazione istantanea: sopra il ginocchio distorce, e agisce sui
  campioni, quindi non garantisce il true peak (che è misurato dopo).
- **Auto gain.** Limitato a ±12 dB; segue una media di 3 s, quindi impiega qualche secondo dopo un cambio grande. Con il motore
  0.2 confronta potenze del fold-down mono, non loudness.
- **Mix dopo l'integrità.** Con `Mix` sotto il 100 % la protezione del mono riguarda solo la parte elaborata.
- **ASCE Auto, motore 0.2.** Dipende dalle rilevazioni, la cui confidenza è lisciata per blocco ([`analysis.md`](analysis.md)); le
  correzioni cambiano i parametri dei moduli ai confini di blocco.
- **Cambi di latenza.** L'uscita tace per la latenza nuova più circa 20 ms, e l'host riallinea le tracce a modo suo: sono
  interruttori da toccare a riproduzione ferma.

## Riferimenti alla ricerca

Scelte del codice che vengono dalla ricerca:

- trasparenza a riposo (identità bit per bit ai valori di default) e latenza dichiarata esatta:
  [research/competitors/stereo_imagers.md](../../research/competitors/stereo_imagers.md), sezione 22, righe 6 e 8;
  [research/user_complaints/taxonomy.md](../../research/user_complaints/taxonomy.md), DB-09 (nucleo a latenza zero) e
  MET-17;
- confronti a livello allineato e riferimento di livello dichiarato, perché allargare cambia per forza il livello
  stereo o quello mono: `taxonomy.md`, ST-11 e principio P3;
  [research/scientific_papers/decorrelation_ms_fractional_delay.md](../../research/scientific_papers/decorrelation_ms_fractional_delay.md),
  sezione 4.2 (+4 dB in stereo per una sorgente laterale a `w = 2`, mono invariato);
- correzioni automatiche con confidenza, che non scattano sotto soglia e mostrano perché intervengono: `taxonomy.md`,
  ST-09; `stereo_imagers.md`, sezione 22, righe 4, 5 e 13;
- separare la controfase persistente da quella istantanea prima di correggere:
  [research/competitors/doublers_and_meters.md](../../research/competitors/doublers_and_meters.md), §3.1 e §4.3;
- determinismo e ripetibilità dei render: `doublers_and_meters.md` §4.4;
  [research/vocal_doubling/doubling_science.md](../../research/vocal_doubling/doubling_science.md), §4.5;
- true peak con sovracampionamento 4×: `stereo_imagers.md`, sezione 22, riga 8; loudness dello stereo e della somma
  mono: `taxonomy.md`, MET-3.

Differenze tra ricerca e codice:

- ST-11 propone un selettore "Level Reference" (stereo costante, mono costante, bilanciato); il codice tiene costante la
  loudness stereo (motore 0.3) o la potenza del fold-down mono (motore 0.2), senza scelta;
- le topologie della ricerca per il doubling riguardano il mono (doppi ai lati, solo nel side, senza originale:
  [research/mono_compatibility/mono_foldown.md](../../research/mono_compatibility/mono_foldown.md), sezione 6.8); le
  topologie del codice riguardano l'ordine dei moduli. I doppi solo nel side si ottengono con `Vanish`
  ([`doubler.md`](doubler.md)).
