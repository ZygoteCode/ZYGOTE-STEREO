# ZYGOTE STEREO: ricerca sui competitor (stereo imager, M/S, pseudo-stereo, upmix)

Data: 2026-12-22. Ambito: i 19 prodotti della lista ricevuta. Lingua: italiano; nomi di prodotti, parametri e modalità restano in originale.

## Metodo e legenda

- Fonti usate: manuali ufficiali (PDF), help online e pagine prodotto; recensioni (MusicRadar/Computer Music, Mix, Production Expert, Bedroom Producers Blog, gearnews); forum KVR e Audiofanzine solo per le opinioni degli utenti.
- Nessun plug-in è stato installato, ascoltato o misurato per questa ricerca. Ogni dato su qualità o prestazioni viene da documentazione o recensioni.
- Le dichiarazioni dei produttori (per esempio "mono compatibile") sono riportate come dichiarazioni, non come fatti verificati.
- Le affermazioni sono parafrasate in italiano; non ci sono citazioni letterali lunghe.
- Etichette usate in ogni punto:
  - **[documented](URL)**: il contenuto è nella fonte collegata.
  - **[technical inference]**: deduzione da principi DSP noti o da comportamenti documentati; non confermata dal produttore.
  - **[hypothesis]**: ipotesi o proposta da verificare. Tutte le proposte per ZYGOTE STEREO sono ipotesi finché non sono misurate.
- Quando un dato manca lo scrivo ("non dichiarato nelle fonti consultate"). L'assenza è etichettata [documented] solo quando ho letto la fonte completa o la sezione pertinente.

## Indice

1. FabFilter Pro-Q 4
2. iZotope Ozone Imager (gratuito) e modulo Imager di Ozone
3. Waves S1 Stereo Imager
4. Waves Center
5. Waves PS22 StereoMaker
6. Brainworx bx_digital V3
7. Brainworx bx_control V2
8. NUGEN Audio Stereoizer
9. NUGEN Audio Stereoplacer
10. NUGEN Audio Halo Upmix
11. Leapwing Audio StageOne / StageOne 2
12. Mathew Lane StereoDelta
13. Goodhertz Midside
14. Oeksound Bloom (solo aspetti rilevanti)
15. Polyverse Wider
16. Voxengo MSED
17. Voxengo PHA-979
18. MeldaProduction MStereoGenerator
19. MeldaProduction "MMultiBandStereoProcessor" (nome non verificato: MStereoProcessor e MStereoSpread)
20. Matrice comparativa
21. Principi tecnici trasversali emersi
22. Sintesi: cosa fa il mercato, lacune, opportunità misurabili per ZYGOTE STEREO
23. Fonti

---

## 1. FabFilter Pro-Q 4

Che cos'è: un equalizzatore parametrico con posizionamento stereo per banda. Non è un imager dedicato, ma è lo strumento più comune per modellare la larghezza per frequenza tramite EQ M/S.

**Architettura e approccio dichiarati**
- Ogni banda ha un'impostazione di stereo placement: Stereo (predefinita, entrambi i canali), Left, Right, Mid, Side [documented](https://www.fabfilter.com/help/pro-q/using/stereo).
- La funzione Split duplica una banda in due copie, una per il canale sinistro e una per il destro, per correggere un lato rispetto all'altro [documented](https://www.fabfilter.com/help/pro-q/using/stereo).
- Supporta configurazioni immersive fino a 9.1.6 con selezione degli altoparlanti [documented](https://www.fabfilter.com/products/pro-q-4-equalizer-plug-in).

**Funzioni rilevanti**
- Elaborazione M/S o L/R per banda, Dynamic EQ, Spectral dynamics (la dinamica agisce sulle singole frequenze dentro una banda), Instance list, analizzatore pre-EQ, post-EQ ed esterno [documented](https://www.fabfilter.com/products/pro-q-4-equalizer-plug-in).
- Il display colora le curve per canale: bianco L, rosso R, verde Mid, blu Side, giallo tutti i canali [documented](https://www.fabfilter.com/help/pro-q/using/stereo).
- La pagina di help sullo stereo non descrive né un analizzatore stereo/M-S dedicato né un correlatore [documented](https://www.fabfilter.com/help/pro-q/using/stereo).
- Una banda impostata su Side con dinamica attiva diventa di fatto un controllo dinamico della larghezza in quella regione di frequenza [technical inference].

**Parametri**: per banda frequenza, guadagno, Q, forma, stereo placement e opzioni dinamiche; le opzioni stereo non sono disponibili nelle istanze mono [documented](https://www.fabfilter.com/help/pro-q/using/stereo).

**Modalità operative**: Zero Latency, Natural Phase, Linear Phase con cinque risoluzioni (Low, Medium, High, Very High, Maximum) [documented](https://www.fabfilter.com/help/pro-q/using/processingmode).

**Algoritmi documentati**: FabFilter descrive il M/S come una rappresentazione più naturale dello stereo, utile per correggere artefatti o modificare l'informazione stereo. Non documenta l'implementazione dei filtri oltre ai modi di fase [documented](https://www.fabfilter.com/help/pro-q/using/stereo).

**Latenza dichiarata**
- Zero Latency: nessuna latenza [documented](https://www.fabfilter.com/help/pro-q/using/processingmode).
- Linear Phase a 44.1 kHz: Low 3072 campioni (circa 70 ms), Medium 5120 (circa 116 ms), High 9216 (circa 209 ms), Very High 17408 (circa 395 ms), Maximum 66560 (circa 1509 ms) [documented](https://www.fabfilter.com/help/pro-q/using/processingmode).
- Natural Phase: nessun numero; dichiara solo di evitare latenze lunghe e pre-ring evidente [documented](https://www.fabfilter.com/help/pro-q/using/processingmode).

**Limiti noti e problemi ricorrenti**
- FabFilter raccomanda la fase lineare quando si filtrano in modo diverso L, R, Mid o Side, per non introdurre cambi di fase indesiderati [documented](https://www.fabfilter.com/help/pro-q/using/stereo).
- In Zero Latency, un'EQ diversa su M e S crea differenze di fase tra M e S. Dopo la decodifica queste diventano differenze di fase tra L e R, con possibile spostamento o sfocatura delle immagini panoramicate [technical inference].
- Le risoluzioni lineari più alte producono pre-ring che può smussare i transienti. La modalità Maximum avverte di possibili pre-echo [documented](https://www.fabfilter.com/help/pro-q/using/processingmode).
- Nessuna misura di larghezza, correlazione o perdita in mono: l'utente deduce la larghezza dalla curva del Side [technical inference].
- La recensione di Mix osserva che serve un po' di tempo per sfruttarlo bene e che le modalità Character sono molto sottili [documented](https://www.mixonline.com/technology/reviews/plug-ins/fabfilter-pro-q-4-a-mix-real-world-review).

**Cosa apprezzano gli utenti**: Mix lo descrive come un EQ moderno di alta qualità, senza rivali per utilità, e loda l'Instance List e l'help contestuale di Spectral Dynamics [documented](https://www.mixonline.com/technology/reviews/plug-ins/fabfilter-pro-q-4-a-mix-real-world-review).

**Cosa potrebbe fare meglio ZYGOTE STEREO**
- Una "Width EQ" dedicata: curva di larghezza per frequenza, con filtri a fase identica sui percorsi M e S (lo stesso principio di compensazione di fase che Waves documenta per lo shuffler S1), così da avere bassa latenza senza sfasamento M/S [hypothesis]. Misura: differenza di fase L/R introdotta su una sorgente panoramicata (obiettivo vicino a 0°) e latenza in campioni.
- Mostrare accanto alla curva la perdita stimata in mono e la correlazione per banda [hypothesis].

---

## 2. iZotope Ozone Imager (gratuito) e modulo Imager di Ozone

Fonti principali: help di Ozone 11 (l'help di Ozone 12 ha risposto con 403 e non è stato letto), help di Ozone 9, articolo iZotope Learn, Bedroom Producers Blog. L'edizione esatta di Ozone che include il modulo multibanda non è stata verificata.

**Architettura e approccio dichiarati**
- Modulo di Ozone: fino a 4 bande. Per ogni banda Width regola il guadagno del contenuto Side: valori positivi allargano, negativi restringono, -100 rende la banda in pratica mono. Amount (0-100%) scala tutte le Width; Link Bands sposta tutte le bande della stessa quantità [documented](https://docs.izotope.com/ozone11/en/imager/index.html).
- Learn sposta i crossover sui minimi dello spettro e poi si disattiva. Il tipo e la pendenza dei crossover non sono specificati [documented](https://docs.izotope.com/ozone11/en/imager/index.html).
- Stereoize si applica in modo uguale a tutte le bande ed è disponibile solo se almeno una banda viene allargata [documented](https://docs.izotope.com/ozone11/en/imager/index.html).
- Recover Sides si applica a tutte le bande ed è disponibile solo se almeno una banda viene ristretta. Ha accensione, un offset di guadagno per il segnale recuperato e un solo, che fa ascoltare solo il contenuto Side recuperato e aggiunto al centro dell'immagine [documented](https://docs.izotope.com/ozone11/en/imager/index.html).
- Ozone Imager gratuito (V2): una sola banda, senza controllo separato per gamme di frequenza, che resta prerogativa del modulo di Ozone [documented](https://www.izotope.com/en/learn/6-tips-for-using-imager-in-ozone-9.html). Include Stereoize I e II, interfaccia ridimensionabile e nuovi meter [documented](https://bedroomproducersblog.com/2019/12/12/izotope-ozone-imager-v2/).

**Algoritmi documentati**
- Stereoize Mode I: decorrelazione basata sull'effetto Haas; una copia ritardata del Mid viene iniettata nel Side [documented](https://docs.izotope.com/ozone11/en/imager/index.html).
- Stereoize Mode II: alternativa più recente, con tonalità leggermente diversa, che preserva meglio i transienti ai valori alti [documented](https://docs.izotope.com/ozone11/en/imager/index.html). Secondo iZotope Learn usa decorrelazione con velvet noise e convoluzione per trasformare Mid in Side [documented](https://www.izotope.com/en/learn/6-tips-for-using-imager-in-ozone-9.html).
- iZotope afferma che entrambe le modalità creano solo contenuto Side e quindi non compromettono la compatibilità mono [documented](https://www.izotope.com/en/learn/6-tips-for-using-imager-in-ozone-9.html).
- Conseguenza: la somma mono resta identica, ma ogni canale contiene M ± D (D è il segnale decorrelato). Con D ritardato (Mode I) ciascun canale ha una colorazione a pettine, udibile soprattutto in cuffia o fuori dallo sweet spot [technical inference].
- Recover Sides: oltre a "contenuto Side recuperato e aggiunto al centro" il meccanismo non è descritto [documented](https://docs.izotope.com/ozone11/en/imager/index.html). Come eviti cancellazioni (rotazione di fase, decorrelazione o altro) non è noto [hypothesis].

**Parametri**
- Ozone: Width per banda, Amount, Link Bands, Stereoize (on, quantità, Mode), Recover Sides (on, gain, solo), crossover, Learn [documented](https://docs.izotope.com/ozone11/en/imager/index.html).
- Gratuito: Width (sotto 0% riduce il Side verso il silenzio, da 0 a 100% lo alza fino a +6 dB) e Stereoize con un cursore di tempo da regolare per ogni sorgente [documented](https://www.izotope.com/en/learn/6-tips-for-using-imager-in-ozone-9.html).

**Modalità operative e analisi**: viste Crossover Spectrum, Correlation Trace (negativo in rosso) e Stereo Width Spectrum (spettro specchiato, un segnale mono è una linea centrale); vectorscope Polar Sample, Polar Level, Lissajous; barra di correlazione da +1 a -1; meter di bilanciamento. I vectorscope mostrano sempre l'uscita finale [documented](https://docs.izotope.com/ozone11/en/imager/index.html).

**Latenza dichiarata**: non indicata nella pagina di help del modulo [documented](https://docs.izotope.com/ozone11/en/imager/index.html).

**Limiti noti e problemi ricorrenti**
- Stereoize è globale e non si può limitare a una banda [documented](https://docs.izotope.com/ozone11/en/imager/index.html). Per ottenere pseudo-stereo solo sugli acuti servono soluzioni indirette [technical inference].
- iZotope stessa avverte che gli elementi allargati tendono a perdere livello quando la somma passa in mono; sul master consiglia ritocchi minimi (circa 25%) con Stereoize spento, e ricorda che non esiste un tempo di Stereoize valido per tutte le sorgenti [documented](https://www.izotope.com/en/learn/6-tips-for-using-imager-in-ozone-9.html).
- L'help segnala che letture di correlazione nella metà bassa e figure orizzontali nel Lissajous possono indicare problemi in mono [documented](https://s3.amazonaws.com/izotopedownloads/docs/ozone9/en/imager/index.html).
- Tipo di crossover e latenza non documentati [documented](https://docs.izotope.com/ozone11/en/imager/index.html).

**Cosa apprezzano gli utenti**
- L'autore iZotope preferisce Mode II perché più naturale e capace di larghezze maggiori [documented](https://www.izotope.com/en/learn/6-tips-for-using-imager-in-ozone-9.html).
- Bedroom Producers Blog lo trova stabile, ben progettato, leggero sulla CPU e semplice [documented](https://bedroomproducersblog.com/2019/12/12/izotope-ozone-imager-v2/).
- Su KVR un utente scrive che la versione gratuita di iZotope funziona bene [documented](https://www.kvraudio.com/forum/viewtopic.php?p=7791953).

**Cosa potrebbe fare meglio ZYGOTE STEREO**
- Pseudo-stereo assegnabile per banda, con misura della colorazione per canale [hypothesis]. Misura: ripple di L e R presi singolarmente con ingresso mono (dB), coerenza inter-canale per frequenza, indice di phasiness.
- Un "recover" documentato: allineamento di fase del Side prima di sommarlo al Mid, con meter dell'energia recuperata [hypothesis]. Misura: energia della banda ristretta nella somma mono, prima e dopo (dB).
- Dichiarare latenza e tipo di crossover [hypothesis].

---

## 3. Waves S1 Stereo Imager

Fonti principali: manuale S1 (CDN ufficiale Waves) e recensioni utenti Audiofanzine.

**Architettura e approccio dichiarati**
- Una "cassetta degli attrezzi" di tecniche stereo classiche per mastering ed editing, per correggere difetti o migliorare uno stereo esistente. Il manuale dichiara che S1 non crea un campo tridimensionale e non produce pseudo-stereo da sorgenti mono, e che offre alta compatibilità mono con effetti collaterali minimi [documented](https://assets.wavescdn.com/pdf/plugins/s1-stereo-imager.pdf).
- Componenti: S1 Shuffler (completo), S1 Imager (senza Shuffler e Bass Trim, meno CPU), S1 MS (matrice L/R↔M/S senza controlli; -3 dB a ogni conversione, quindi -6 dB nominali con due moduli in catena). Tutti sono plug-in con uscita stereo [documented](https://assets.wavescdn.com/pdf/plugins/s1-stereo-imager.pdf).

**Parametri**
- Gain (dB); Width (1 = invariato, 0 = mono, sopra 1 i suoni ai bordi vanno oltre gli altoparlanti; scala 0-3 nell'interfaccia); Asymmetry (agisce dopo Width e cambia il livello relativo di sinistra e destra lasciando il centro al centro; ±90 nell'interfaccia); Rotation (ricentra l'intera immagine senza cambiare i bilanciamenti interni, un vero pan stereo; ±45°); Shuffling (da 1 a 3, valori consigliati 1.6-2.5); Frequency (350-1400 Hz, 600-700 Hz per un ascolto normale); Bass Trim; ingresso LR/MS; polarità per canale; scambio canali; Reset [documented](https://assets.wavescdn.com/pdf/plugins/s1-stereo-imager.pdf).
- Ordine del segnale: modo d'ingresso, polarità, scambio, Width, Asymmetry, Rotation, Shuffling, Gain [documented](https://assets.wavescdn.com/pdf/plugins/s1-stereo-imager.pdf).

**Modalità operative**: ingresso L/R o M/S; meter L/R o M/S. Lo Stereo Vector Display mostra posizione e livello in uscita dei suoni originali sinistro, centrale e destro; non mostra l'ingresso e non mostra lo shuffling [documented](https://assets.wavescdn.com/pdf/plugins/s1-stereo-imager.pdf).

**Algoritmi documentati**
- Matrice: M = (L+R)/2, S = (L-R)/2; ricostruzione L = M+S, R = M-S [documented](https://assets.wavescdn.com/pdf/plugins/s1-stereo-imager.pdf).
- Shuffling: allarga le basse frequenze per compensare il fatto che sotto i 700 Hz circa l'immagine sembra più stretta; è "phase compensated" (nessun errore di fase indesiderato tra i canali), non agisce sulle immagini centrali e non ha effetti significativi sulla compatibilità mono [documented](https://assets.wavescdn.com/pdf/plugins/s1-stereo-imager.pdf).
- Storia riportata dal manuale: Width (Blumlein, 1931), Asymmetry (Gerzon, metà anni '80), Rotation (Telefunken, anni '50), shuffling (termine di Blumlein; variante di Vanderlyn in EMI negli anni '50; Griesinger in Lexicon negli anni '80). S1 si dichiara il primo shuffler commerciale con compensazione di fase [documented](https://assets.wavescdn.com/pdf/plugins/s1-stereo-imager.pdf).
- Width cambia il rapporto tra suoni centrali e laterali solo in stereo, non per chi ascolta in mono; Asymmetry cambia il bilanciamento sia in stereo sia in mono [documented](https://assets.wavescdn.com/pdf/plugins/s1-stereo-imager.pdf).
- Regola pratica per la compatibilità mono dal vector display: buona se le tre linee (sinistra, centro, destra) stanno entro 45° dalla verticale, accettabile entro 60° [documented](https://assets.wavescdn.com/pdf/plugins/s1-stereo-imager.pdf).
- Diagnosi della polarità: se S supera stabilmente M la causa più probabile è un'inversione di polarità; il manuale propone test d'ascolto (restringere, ruotare e osservare il centro) per distinguerla da una larghezza eccessiva [documented](https://assets.wavescdn.com/pdf/plugins/s1-stereo-imager.pdf).

**Latenza dichiarata**: nessun dato nel manuale [documented](https://assets.wavescdn.com/pdf/plugins/s1-stereo-imager.pdf). Una struttura a matrice con shuffler compensato da filtri di fase fa pensare a latenza nulla o minima [hypothesis].

**Limiti noti e problemi ricorrenti**
- Può far clippare file ad alto livello anche alle impostazioni di default: la compensazione di fase cambia i picchi. Waves consiglia di abbassare il gain di 2-3 dB e di limitare dopo S1 [documented](https://assets.wavescdn.com/pdf/plugins/s1-stereo-imager.pdf).
- I meter di picco e clip sono affidabili solo in modalità L/R [documented](https://assets.wavescdn.com/pdf/plugins/s1-stereo-imager.pdf).
- Con coppie microfoniche distanziate (da pochi cm a circa 1 m) Width può colorare e sfocare le immagini; è poco efficace su testa binaurale, sfera Schoeps o Crown SASS [documented](https://assets.wavescdn.com/pdf/plugins/s1-stereo-imager.pdf).
- Nessuna funzione pseudo-stereo e nessuna istanza mono-in [documented](https://assets.wavescdn.com/pdf/plugins/s1-stereo-imager.pdf).

**Cosa apprezzano gli utenti**: su Audiofanzine lo descrivono come semplice, stabile e leggero, molto efficace su overhead e microfoni ambiente della batteria; avvertono di non esagerare e notano che sul bus batteria può spostare il rullante dal centro [documented](https://en.audiofanzine.com/surround-sound-spacialization-software/waves/s1-stereo-imager/user_reviews).

**Cosa potrebbe fare meglio ZYGOTE STEREO**
- Rotation e Asymmetry (concetti pubblicati, operazioni di matrice) disponibili per banda e con stima automatica della correzione necessaria [hypothesis]. Misura: errore residuo di azimut del centro dopo la correzione, su materiale di prova con sbilanciamento noto.
- Garantire che alle impostazioni neutre il true-peak non cambi (null test) e dichiararlo [hypothesis].
- Display vettoriale con ingresso e uscita sovrapposti e indicatore mono basato su misure, non solo sulla geometria [hypothesis].

---

## 4. Waves Center

Fonti principali: manuale ufficiale e recensione MusicRadar/Computer Music (2009).

**Architettura e approccio dichiarati**
- Separa il contenuto del centro fantasma da quello laterale con un motore dinamico che considera ampiezza, frequenza e inviluppo temporale. Un rilevatore cerca gli elementi con proprietà di tempo e frequenza uguali in L e R; il centro estratto va su un bus interno e viene rimiscelato con i Sides [documented](https://assets.wavescdn.com/pdf/plugins/center.pdf).
- Center è un segnale mono; Sides è un segnale stereo che contiene tutto ciò che non è uguale tra L e R [documented](https://assets.wavescdn.com/pdf/plugins/center.pdf).

**Parametri**: Low (0-100, sposta le basse tra Center e Sides), High (0-100, le alte), Punch (0-100, distribuisce i transienti e influenza il rilevamento), Master Gain (da +6 a -24 dB), Center (da +6 dB a Off), Sides (da +6 dB a Off), meter d'uscita (da 0 a -36 dBFS), Center Detection Meter (dopo Punch e prima dei guadagni; pieno con ingresso mono, vuoto con programmi diversi in L e R) [documented](https://assets.wavescdn.com/pdf/plugins/center.pdf). Le frequenze di separazione di Low e High non sono regolabili [documented](https://assets.wavescdn.com/pdf/plugins/center.pdf).

**Modalità operative**: una sola. Usi dichiarati: dialoghi, controllo dell'ambiente, compatibilità mono, voce nel mix finito, rimozione della voce e remix per DJ [documented](https://assets.wavescdn.com/pdf/plugins/center.pdf).

**Algoritmi documentati**: solo la descrizione qualitativa sopra; l'implementazione è proprietaria [documented](https://assets.wavescdn.com/pdf/plugins/center.pdf). Il criterio "proprietà uguali in tempo e frequenza" è compatibile con maschere tempo-frequenza basate sulla somiglianza tra canali, note nella letteratura sull'upmix [technical inference]. Che Waves usi davvero una STFT non è noto [hypothesis].

**Latenza dichiarata**: nessun dato nel manuale [documented](https://assets.wavescdn.com/pdf/plugins/center.pdf).

**Limiti noti e problemi ricorrenti**
- Togliendo la voce resta udibile la sua parte stereo, per esempio il riverbero; il segnale cambia anche con i controlli neutri; centro e lati sono interdipendenti; mancano bilanciamento, pan, solo e mute; il funzionamento non è spiegato; il prezzo è alto [documented](https://musicradar.com/reviews/tech/waves-center-205496).
- Con impostazioni estreme sono plausibili artefatti tipici dei metodi a maschera, come rumore musicale e transienti sbavati [hypothesis].

**Cosa apprezzano gli utenti**: interfaccia semplice, ribilanciamento rapido tra centro e lati, Punch utile sui suoni stereo, rimozione della voce ragionevolmente efficace [documented](https://musicradar.com/reviews/tech/waves-center-205496).

**Cosa potrebbe fare meglio ZYGOTE STEREO**
- Scomposizione centro/lati con ricostruzione perfetta a guadagni unitari (Center + Sides = ingresso) e null test documentato [hypothesis]. Misura: residuo del null alle impostazioni neutre; SDR/SIR del centro estratto su mix sintetici con stem noti.
- Solo, mute, frequenze di separazione esposte e un meter di "leakage" [hypothesis].

---

## 5. Waves PS22 StereoMaker

Fonte principale: manuale PS22 versione 3 (anno 2000) sul CDN Waves. La disponibilità commerciale attuale non è stata verificata.

**Architettura e approccio dichiarati**
- Strumenti per creare stereo da mono e per arricchire uno stereo esistente, con ingresso e uscita stereo. Due processi: PS-Spread distribuisce le frequenze tra L e R con un andamento "sinusoidale" (varianti PS22-Spread fino a 22 sweep e PS22-Spread(10) fino a 10, con meno DSP); PS-Split ha un andamento "a onda quadra" e divide il suono tra due posizioni [documented](https://assets.wavescdn.com/pdf/plugins/ps22-stereo-maker.pdf).
- Squadra: Michael Gerzon (inventore del processo), Meir Shashua, Seva. Il processo è concesso in licenza da Trifield Productions, brevetto US 5671287 [documented](https://assets.wavescdn.com/pdf/plugins/ps22-stereo-maker.pdf). Lo stato attuale del brevetto non è stato verificato e va controllato prima di qualsiasi approccio simile [hypothesis].

**Parametri**
- Ingresso: Gain (da 0 a -24 dB), Width (da 0 a 1), Rotation (±45°, come in S1), polarità e scambio canali [documented](https://assets.wavescdn.com/pdf/plugins/ps22-stereo-maker.pdf).
- Inviluppo dello spread: Spread (da 0 a 1.2; 1 riempie lo spazio tra gli altoparlanti), Freq (da 32 Hz a 16 kHz, partenza consigliata 630 Hz, dove inizia lo spread del basso), LFspread (fattore di spread sulle basse) [documented](https://assets.wavescdn.com/pdf/plugins/ps22-stereo-maker.pdf).
- Statistiche dello spread: Sweeps (da 2 a 22 passaggi L↔R lungo lo spettro, cioè il numero di bande), FCenter e FDensity (dove concentrare gli sweep), Tweak (da -1 a +1, cambia come viene panoramicata ogni frequenza) [documented](https://assets.wavescdn.com/pdf/plugins/ps22-stereo-maker.pdf).
- Solo PS-Split: Shape da 0.00 a 1.25 (triangolo, seno a 0.15, quadra a 1.00, "HyperSquare" con overshoot a 1.25) [documented](https://assets.wavescdn.com/pdf/plugins/ps22-stereo-maker.pdf).
- Display: posizione stereo in funzione della frequenza; oltre le linee L/R significa antifase [documented](https://assets.wavescdn.com/pdf/plugins/ps22-stereo-maker.pdf).

**Algoritmi documentati** (sezione tecnica del manuale)
- Processi lineari e tempo-invarianti, senza dinamica né modulazioni: filtri IIR con alimentazioni incrociate tra i due canali che spostano le frequenze avanti e indietro tra L e R [documented](https://assets.wavescdn.com/pdf/plugins/ps22-stereo-maker.pdf).
- Filtri a basso Q per limitare la colorazione ma di ordine molto alto: con 22 sweep ciascuno dei quattro percorsi (L→L, L→R, R→L, R→R) è un IIR del 46° ordine, con noise shaping interno [documented](https://assets.wavescdn.com/pdf/plugins/ps22-stereo-maker.pdf).
- Tre obiettivi dichiarati: conservare l'energia totale stereo; nessuna differenza di fase tra i canali (salvo l'antifase delle posizioni oltre gli altoparlanti, limitata soprattutto ai bassi); nessun processo a ritardo. Dichiara inoltre nessun ritardo complessivo importante, a differenza di possibili schemi FIR [documented](https://assets.wavescdn.com/pdf/plugins/ps22-stereo-maker.pdf).

**Compatibilità mono** (uno dei pochi dati numerici del mercato)
- Ripple della somma mono: circa ±0.67 dB con Spread 0.6, ±1.5 dB con 1.0, ±1.94 dB con 1.2. Con molti sweep i ripple sono più fitti per ottava e quindi meno udibili [documented](https://assets.wavescdn.com/pdf/plugins/ps22-stereo-maker.pdf).
- Il manuale afferma che uno pseudo-stereo con compatibilità mono quasi perfetta suona molto "phasey" in stereo, a meno che l'effetto sia molto stretto o si accetti un'alterazione tonale [documented](https://assets.wavescdn.com/pdf/plugins/ps22-stereo-maker.pdf).
- Soluzione proposta per i casi critici: PS-Spread seguito da S1 con Width 1.4 e Spread ridotto a circa 0.7. Il ripple si divide tra stereo e mono e si dimezza in ciascuno [documented](https://assets.wavescdn.com/pdf/plugins/ps22-stereo-maker.pdf).
- Tolleranza citata: differenze di fase tra i canali sotto circa 45° a 12 kHz, indicate come limite usato dalla BBC per la compatibilità mono (nel contesto dei nastri mono) [documented](https://assets.wavescdn.com/pdf/plugins/ps22-stereo-maker.pdf).

**Latenza dichiarata**: nessun numero; dichiara solo che gli IIR evitano grandi ritardi [documented](https://assets.wavescdn.com/pdf/plugins/ps22-stereo-maker.pdf).

**Limiti noti e problemi ricorrenti**: la somma mono non è identica all'originale (vedi i ripple); l'antifase oltre gli altoparlanti va evitata sugli acuti; su nastri "mono" con errori di azimut, sommare a mono all'ingresso può alterare gli acuti [documented](https://assets.wavescdn.com/pdf/plugins/ps22-stereo-maker.pdf). Interfaccia e documentazione sono di circa 25 anni fa [technical inference].

**Cosa apprezzano gli utenti**: non ho consultato recensioni d'uso. Il valore per ZYGOTE sta nella documentazione, che quantifica il compromesso tra stereo e mono [documented](https://assets.wavescdn.com/pdf/plugins/ps22-stereo-maker.pdf).

**Cosa potrebbe fare meglio ZYGOTE STEREO**
- Pubblicare per ogni modalità pseudo-stereo il ripple mono, il ripple per canale e la conservazione dell'energia, come fa il manuale PS22 [hypothesis]. Misura: risposta della somma mono e dei singoli canali con sweep e rumore rosa; PS22 come riferimento storico. L'obiettivo numerico va fissato dopo le misure.
- Un controllo esplicito del compromesso stereo/mono, che generalizzi la soluzione PS22 + S1 [hypothesis].

---

## 6. Brainworx bx_digital V3

Fonte principale: manuale V3 (Plugin Alliance).

**Architettura e approccio dichiarati**: EQ M/S a 11 bande dichiarato "ultra low-latency", con modalità L/R e due modalità M/S, de-esser/Dynamic EQ, filtri e strumenti stereo. Deriva dagli hardware bx1 (EQ) e bx2 (Image Shifter, de-esser, Mono-Maker) [documented](https://files.plugin-alliance.com/products/bx_digital_v3/bx_digital_v3_manual.pdf).

**Parametri stereo e modalità**
- Stereo Width da 0% a 400% (100% neutro), regolando il volume relativo del segnale S; Balance L/R; Pan M; Pan S (effetto molto più sottile, non per correzioni drastiche); Auto Solo; Modus L/R, M/S Master, M/S Record; scambio L<>R; Channel link [documented](https://files.plugin-alliance.com/products/bx_digital_v3/bx_digital_v3_manual.pdf).
- Mono Maker da 20 Hz a 22 kHz: rende mono il segnale alla frequenza impostata e sotto; impostazione tipica 100-200 Hz [documented](https://files.plugin-alliance.com/products/bx_digital_v3/bx_digital_v3_manual.pdf).
- Bass Shift e Presence Shift (tilt con tre caratteri A/B/C, ±12 dB, collegabili tra M e S), Dynamic EQ (boost o cut dipendente dall'ampiezza, due velocità, modo inverso), Gain Scale da -200 a 200%, Q proporzionale, filtri HP/LP d'ingresso, Auto Listen [documented](https://files.plugin-alliance.com/products/bx_digital_v3/bx_digital_v3_manual.pdf).
- Le funzioni stereo mancano nella versione Mix [documented](https://files.plugin-alliance.com/products/bx_digital_v3/bx_digital_v3_manual.pdf).
- Metering: livelli pre, post (sempre in M/S) e d'uscita; Balance meter; Correlation meter (+1 coerente e compatibile mono, 0 = sfasamento di 90°, -1 = inversione completa) [documented](https://files.plugin-alliance.com/products/bx_digital_v3/bx_digital_v3_manual.pdf).

**Algoritmi documentati**
- La larghezza è il livello di S [documented](https://files.plugin-alliance.com/products/bx_digital_v3/bx_digital_v3_manual.pdf).
- Il manuale afferma che allargando con Stereo Width non si perde potenza di cassa o voce e che in mono non cambia nulla; consiglia di alzare il Mono Maker se la correlazione scende sotto "90°" [documented](https://files.plugin-alliance.com/products/bx_digital_v3/bx_digital_v3_manual.pdf). L'unità "gradi" non è coerente con la scala da -1 a +1 descritta nella stessa pagina [technical inference].
- Il produttore riconosce che lavorare in M/S altera di proposito la fase del segnale stereo [documented](https://files.plugin-alliance.com/products/bx_digital_v3/bx_digital_v3_manual.pdf). Con EQ a fase minima diverse su M e S nascono differenze di fase tra L e R [technical inference].

**Latenza dichiarata**: "ultra low-latency", senza numero [documented](https://files.plugin-alliance.com/products/bx_digital_v3/bx_digital_v3_manual.pdf).

**Limiti noti e problemi ricorrenti**
- Width fino al 400% può generare molto contenuto in antifase; lo stesso produttore, nel manuale di bx_control V2, avverte di seri problemi di fase e chiede di guardare sempre il correlatore [documented](https://www.barryrudolph.com/recall/manuals/bx_control_v2_manual.pdf).
- Il Mono Maker rende mono tutto sotto la soglia: eventuali componenti di basso in antifase si cancellano nella somma [technical inference]. Il manuale V3 non descrive una compensazione di questa perdita, che invece è descritta per bx_control V2 [documented](https://files.plugin-alliance.com/products/bx_digital_v3/bx_digital_v3_manual.pdf).
- Nessuno pseudo-stereo; correlazione solo a banda larga [documented](https://files.plugin-alliance.com/products/bx_digital_v3/bx_digital_v3_manual.pdf).

**Cosa apprezzano gli utenti**: il produttore cita il titolo di miglior plug-in del decennio assegnato da Future Music alla V2 (dichiarazione del produttore) [documented](https://files.plugin-alliance.com/products/bx_digital_v3/bx_digital_v3_manual.pdf). Non ho consultato recensioni d'uso della V3.

**Cosa potrebbe fare meglio ZYGOTE STEREO**: EQ e width M/S a fase coerente (vedi Pro-Q 4), Mono Maker che tiene conto della fase e misura l'energia di basso persa o recuperata, correlazione per banda [hypothesis].

---

## 7. Brainworx bx_control V2

Fonti principali: manuale (copia ospitata da terzi) e scheda KVR.

**Architettura e approccio dichiarati**: strumento di ascolto e controllo e matrice M/S con Mono Maker e Stereo Width; due istanze possono fare da encoder e decoder M/S per altri plug-in [documented](https://www.barryrudolph.com/recall/manuals/bx_control_v2_manual.pdf).

**Parametri e funzioni**: interruttori d'ingresso e d'uscita; L/R flip; inversione di fase per L e per R; solo di L, R, M o S (resi mono; il Solo S esce in fase su entrambi gli altoparlanti); Solo in place; Balance; Pan M; Pan S; Mono Maker da 20 Hz a 22 kHz che compensa automaticamente la possibile perdita di basso; Stereo Width da 0 a 400% (sotto l'1% indica Mono); Input Gain; LED di Peak, RMS e gamma dinamica secondo gli standard AES17 o Square, in L/R o M/S; LED di clip; Balance meter; Correlation meter; 32 passi di undo; memorie A/B/C/D [documented](https://www.barryrudolph.com/recall/manuals/bx_control_v2_manual.pdf).

**Modalità operative**: elaborazione L/R, matrice M/S (encoder e decoder in istanze separate), solo con o senza correzione di fase [documented](https://www.barryrudolph.com/recall/manuals/bx_control_v2_manual.pdf). La scheda KVR menziona anche un nuovo "Inverse Mode" [documented](https://www.kvraudio.com/product/brainworx-bx_control-v2-by-plugin-alliance/review).

**Algoritmi documentati**: width e Mono Maker "tramite tecnica M/S interna"; il metodo di compensazione del basso non è descritto [documented](https://www.barryrudolph.com/recall/manuals/bx_control_v2_manual.pdf).

**Latenza dichiarata**: la descrizione del produttore su KVR la presenta come matrice M/S senza latenza [documented](https://www.kvraudio.com/product/brainworx-bx_control-v2-by-plugin-alliance/review).

**Limiti noti e problemi ricorrenti**
- Il manuale avverte che una width troppo alta può causare seri problemi di fase [documented](https://www.barryrudolph.com/recall/manuals/bx_control_v2_manual.pdf).
- Nessuna analisi per frequenza; correzioni solo manuali [documented](https://www.barryrudolph.com/recall/manuals/bx_control_v2_manual.pdf). Non sapendo come avviene la compensazione del basso, il comportamento su bassi in antifase non è prevedibile [technical inference].
- Non è gratuito: KVR lo elenca a 139 USD [documented](https://www.kvraudio.com/product/brainworx-bx_control-v2-by-plugin-alliance/review).

**Cosa apprezzano gli utenti**: la pagina KVR non ha recensioni (0) [documented](https://www.kvraudio.com/product/brainworx-bx_control-v2-by-plugin-alliance/review). Lodi d'uso non verificate.

**Cosa potrebbe fare meglio ZYGOTE STEREO**: solo di L, R, M e S "in place" e corretti con valori numerici a fianco; compensazione del basso descritta e misurata [hypothesis].

---

## 8. NUGEN Audio Stereoizer

Fonti principali: manuale Stereoizer (2022) e recensione MusicRadar di Stereoizer 3.

**Architettura e approccio dichiarati**
- Introduce e controlla uno spread stereo variabile su segnali mono e stereo, con attenzione particolare a controlli separati che producono immagini compatibili con il mono. Usa i principi con cui l'orecchio localizza i suoni e non aggiunge riverbero [documented](https://nugenaudio.com/files/manuals/Stereoizer3%20Manual.pdf).
- Zone di controllo: IID, ITD, Linear Width, analisi in frequenza, Stereometer con bilanciamento d'uscita, I/O, Dynamics, utility [documented](https://nugenaudio.com/files/manuals/Stereoizer3%20Manual.pdf).

**Algoritmi e parametri documentati**
- IID (differenza di intensità interaurale): modifica le differenze di livello tra L e R lungo lo spettro; funziona anche su mono ed è dichiarato compatibile mono. Parametri: on/off, width, limiti di frequenza superiore e inferiore, resolution (densità e uniformità dell'effetto), focus superiore e inferiore, Invert (scambia l'effetto tra i canali), collegamento IID/ITD [documented](https://nugenaudio.com/files/manuals/Stereoizer3%20Manual.pdf).
- ITD (differenza di tempo interaurale): modifica le differenze di tempo d'arrivo; descritto come più sottile di un semplice Haas o phase shift e dichiarato pienamente compatibile mono. Parametri: on/off, width, limiti di frequenza, acuity (nitidezza, utile sui transienti), fill (aggiunge densità; dichiarato non compatibile mono) [documented](https://nugenaudio.com/files/manuals/Stereoizer3%20Manual.pdf).
- Linear Width: 100% neutro, sopra 100% espande, sotto 100% va verso il mono (0%); estrapolazione matematica dello stereo esistente; nessun effetto su un segnale mono [documented](https://nugenaudio.com/files/manuals/Stereoizer3%20Manual.pdf).
- Phase shift nella sezione I/O: sposta la fase relativa L/R o inverte un lato; utile per l'allineamento; come allargamento psicoacustico non è compatibile mono [documented](https://nugenaudio.com/files/manuals/Stereoizer3%20Manual.pdf).
- Dynamics: modula IID e ITD con forme Sine, Triangular, Square, RND1 e RND2, profondità, velocità, aggancio al tempo [documented](https://nugenaudio.com/files/manuals/Stereoizer3%20Manual.pdf).
- Utility: regolazione automatica del livello d'ingresso, somma mono per controllo, solo di L e R in uscita, bilanciamento globale [documented](https://nugenaudio.com/files/manuals/Stereoizer3%20Manual.pdf).

**Modalità di analisi**: deviazione dello stereo dal centro in funzione della frequenza (da 20 Hz a 22 kHz); un segnale mono lascia il display vuoto [documented](https://nugenaudio.com/files/manuals/Stereoizer3%20Manual.pdf).

**Latenza dichiarata**: nessun dato nel manuale [documented](https://nugenaudio.com/files/manuals/Stereoizer3%20Manual.pdf).

**Limiti noti e problemi ricorrenti**
- Controlli compatibili e non compatibili con il mono (fill, phase shift) convivono; NUGEN consiglia di evitare phase e fill in mastering [documented](https://nugenaudio.com/files/manuals/Stereoizer3%20Manual.pdf).
- Nessuna misura numerica di compatibilità mono pubblicata [documented](https://nugenaudio.com/files/manuals/Stereoizer3%20Manual.pdf).
- Regolare l'acuity dell'ITD richiede tentativi [documented](https://musicradar.com/reviews/tech/nugen-audio-stereoizer-3-258937).

**Cosa apprezzano gli utenti**: MusicRadar loda l'interfaccia ad arco legata all'audio, risultati migliori della versione 2, un suono uniforme che non diventa "phasey" o granuloso e buoni risultati su sorgenti mono come il synth bass [documented](https://musicradar.com/reviews/tech/nugen-audio-stereoizer-3-258937).

**Cosa potrebbe fare meglio ZYGOTE STEREO**: separare in modo visibile i processi sicuri per il mono da quelli non sicuri, con un indicatore numerico in tempo reale (variazione della somma mono in dB); ITD e IID per banda con rilevamento automatico dei transienti al posto di un'acuity manuale [hypothesis].

---

## 9. NUGEN Audio Stereoplacer

Fonti principali: manuale Stereoplacer (2022) e pagina prodotto.

**Architettura e approccio dichiarati**: serve a riallineare, correggere e ridistribuire il bilanciamento stereo per frequenza, con filtri ottimizzati per la trasparenza [documented](https://nugenaudio.com/files/manuals/Stereoplacer3%20Manual.pdf).

**Parametri**: un inviluppo di bilanciamento stereo costruito con un massimo di 10 punti di controllo di tipo high shelf, bell o low shelf, ciascuno con Freq, Q e Position (spostamento verso L o R); solo con livello di "bleed" regolabile e mute per punto; sezione Harmonics per punto (Number di campane armoniche collegate e Decay) [documented](https://nugenaudio.com/files/manuals/Stereoplacer3%20Manual.pdf).

**Modalità operative**: Zero Latency; Linear Phase (latenza "leggera", consigliata per mix e mastering); HQ (kernel FFT più grande, più CPU e più latenza in Linear Phase). Per default il cambio di modalità è permesso solo a trasporto fermo, perché l'host deve ricalcolare la compensazione del ritardo; un comando collega la modalità tra istanze [documented](https://nugenaudio.com/files/manuals/Stereoplacer3%20Manual.pdf). Il paragrafo nomina "Monofilter", probabilmente un refuso copiato da un altro manuale [documented](https://nugenaudio.com/files/manuals/Stereoplacer3%20Manual.pdf).

**Analisi**: distribuzione stereo in funzione della frequenza, prima o dopo l'elaborazione [documented](https://nugenaudio.com/files/manuals/Stereoplacer3%20Manual.pdf).

**Algoritmi documentati**: solo i modi dei filtri sopra (fase lineare con kernel FFT nel modo HQ). La pagina prodotto dichiara ottima compatibilità mono, la possibilità di ricostruire l'immagine mono e bilanciamenti di livello preservati [documented](https://nugenaudio.com/stereoplacer/).

**Latenza dichiarata**: nessun numero [documented](https://nugenaudio.com/files/manuals/Stereoplacer3%20Manual.pdf).

**Limiti noti e problemi ricorrenti**
- Nessun preset di fabbrica, perché il risultato dipende dal materiale [documented](https://nugenaudio.com/files/manuals/Stereoplacer3%20Manual.pdf).
- Il pan per frequenza sposta tutto ciò che occupa quella frequenza, non una sola sorgente [technical inference].
- Nessuna misura di compatibilità mono pubblicata [documented](https://nugenaudio.com/stereoplacer/).

**Cosa apprezzano gli utenti**: non ho trovato recensioni recenti accessibili.

**Cosa potrebbe fare meglio ZYGOTE STEREO**: pan o rotazione per frequenza con aggancio armonico automatico (stima della fondamentale sulle sorgenti tonali) e latenza dichiarata per ogni modo [hypothesis].

---

## 10. NUGEN Audio Halo Upmix

Fonti principali: manuale (edizione 2022), pagina prodotto, anteprima di Production Expert (2015). La rilevanza per un plug-in a uscita stereo come ZYGOTE STEREO è indiretta.

**Architettura e approccio dichiarati**
- Upmix da stereo (o multicanale) a 5.1 e 7.1, più LCR, 3.1, 4.0, 4.1, 5.0, 6.0, 6.1 e 7.0. Con la 3D Immersive Extension produce 7.1.2, 5.1.4, 7.1.4 e Ambisonics di 1°, 2° e 3° ordine (AmbiX o FuMa). È progettato per essere molto compatibile con il downmix [documented](https://nugenaudio.com/files/manuals/Halo%20Upmix%20Manual.pdf).
- Il produttore dichiara che non aggiunge riverbero, chorus o delay artificiali [documented](https://nugenaudio.com/?p=5093).

**Parametri**
- Mix type (obiettivo dell'algoritmo, scelto per la compatibilità con il downmix), Surround Scope, arco di Centre Channel Divergence (rimanda il centro estratto in L/R), Diffusion (più diffuso significa più morbido, meno significa più dettagliato), LFE (più modi; Split non è del tutto compatibile con il downmix), monitor Source/Upmix/Downmix/Exact [documented](https://nugenaudio.com/files/manuals/Halo%20Upmix%20Manual.pdf).
- Exact disattiva i parametri che impedirebbero un downmix identico all'originale; esiste solo partendo da stereo [documented](https://nugenaudio.com/files/manuals/Halo%20Upmix%20Manual.pdf).
- Dialog Iso con Aggression: un algoritmo a rete neurale per isolare il dialogo nel centro, ottimizzato per il parlato [documented](https://nugenaudio.com/files/manuals/Halo%20Upmix%20Manual.pdf).
- 3D: On-phase Vertical (segnale correlato) e Off-phase Vertical (segnale con correlazione minore di 1, più ambiente) [documented](https://nugenaudio.com/files/manuals/Halo%20Upmix%20Manual.pdf).

**Latenza dichiarata**: nessun numero; il manuale dice solo che la compensazione del ritardo funziona normalmente in Fairlight [documented](https://nugenaudio.com/files/manuals/Halo%20Upmix%20Manual.pdf).

**Limiti noti e problemi ricorrenti**: Dialog Iso è pensato per il parlato televisivo e può isolare troppo quando il dialogo manca; il manuale consiglia di automatizzarlo [documented](https://nugenaudio.com/files/manuals/Halo%20Upmix%20Manual.pdf).

**Cosa apprezzano gli utenti**: Production Expert (anteprima di una beta) loda il Surroundscope che conferma ciò che si sente, il controllo del downmix integrato e i comandi intuitivi [documented](https://www.production-expert.com/home-page/2015/8/27/preview-nugen-halo-upmix-plug-in?rq=halo).

**Cosa potrebbe fare meglio ZYGOTE STEREO**
- Una modalità "Exact Mono" per ogni effetto di larghezza, con somma mono garantita identica al bypass, ispirata al concetto di Exact downmix [hypothesis]. Misura: null test tra somma mono elaborata e somma mono in bypass.
- Scomporre il segnale in parte correlata e decorrelata per trattare separatamente suono diretto e ambiente anche in stereo [hypothesis].

---

## 11. Leapwing Audio StageOne / StageOne 2

Fonti principali: pagina prodotto, blog e note di rilascio Leapwing, recensioni MusicRadar e Mix.

**Architettura e approccio dichiarati**
- Plug-in di larghezza e profondità. StageOne 2 mantiene Width, Depth, Mono Spread e Centre Gravity della versione 1 e aggiunge Phase Recovery, il controllo a tre bande e un visualizzatore [documented](https://www.musicradar.com/reviews/leapwing-audio-stageone-2-review).
- Tre bande (Low, Mid, High) con crossover regolabili [documented](https://www.leapwingaudio.com/product/stageone2/). Secondo Mix la divisione è uno schema a pesi equivalente a circa 12 dB/ottava, non filtri a pendenza fissa [documented](https://www.mixonline.com/technology/reviews/plug-ins/leapwing-stageone2-a-mix-real-world-review).

**Algoritmi** (solo descrizioni qualitative)
- Width: allarga la percezione del contenuto fuori centro lasciando intatto il centro fantasma [documented](https://www.leapwingaudio.com/product/stageone2/); da -100 a +100, i valori negativi vanno verso il mono [documented](https://www.mixonline.com/technology/reviews/plug-ins/leapwing-stageone2-a-mix-real-world-review).
- Depth: riflessioni "directionally optimized" che spostano psicoacusticamente la posizione nel campo [documented](https://www.leapwingaudio.com/product/stageone2/).
- Mono Spread: porta una sorgente mono nel campo stereo [documented](https://www.leapwingaudio.com/product/stageone2/); secondo Mix crea pseudo-stereo e alza il centro fantasma senza ridurre la larghezza [documented](https://www.mixonline.com/technology/reviews/plug-ins/leapwing-stageone2-a-mix-real-world-review).
- Centre Gravity: sposta il centro fantasma a sinistra o a destra [documented](https://www.mixonline.com/technology/reviews/plug-ins/leapwing-stageone2-a-mix-real-world-review).
- Phase Recovery: individua e riallinea le componenti fuori fase per non perdere informazione in mono [documented](https://www.leapwingaudio.com/product/stageone2/); si attiva per banda [documented](https://www.musicradar.com/reviews/leapwing-audio-stageone-2-review). Il blog Leapwing lo usa sulla banda bassa per rendere il basso compatibile mono [documented](https://www.leapwingaudio.com/blog/how-to-create-a-wide-mix-without-affecting-phase/).
- Il visualizzatore mostra ampiezza, frequenza e larghezza percepita di ingresso e uscita [documented](https://www.leapwingaudio.com/product/stageone2/).
- Il produttore dichiara regolazioni di width, depth e mono spread senza problemi di fase o di compatibilità mono, ma non pubblica metriche [documented](https://www.leapwingaudio.com/product/stageone2/).

**Latenza dichiarata**: non indicata sulla pagina prodotto [documented](https://www.leapwingaudio.com/product/stageone2/). Uno snippet di ricerca di un thread Gearspace riporta più di 40 ms secondo un utente; la pagina non era accessibile e il dato non è verificato [hypothesis]. Le note di rilascio citano una correzione della compensazione di latenza in Studio One (1.10.2) e un minor carico CPU (2.0.1) [documented](https://www.leapwingaudio.com/support/stageone-release-notes/).

**Limiti noti e problemi ricorrenti**
- MusicRadar: bande non ascoltabili in solo, niente correlatore, niente pulsante mono, Depth meno intuitivo, Phase Recovery non funziona su tutto, Mono Spread e Width estremi producono pre-ringing [documented](https://www.musicradar.com/reviews/leapwing-audio-stageone-2-review).
- Mix: crossover difficili da impostare con il mouse, nessun reset rapido, colori blu su blu poco leggibili, facile esagerare [documented](https://www.mixonline.com/technology/reviews/plug-ins/leapwing-stageone2-a-mix-real-world-review).
- Il pre-ringing fa pensare a un'elaborazione a fase lineare o a blocchi FFT [hypothesis].

**Cosa apprezzano gli utenti**
- Algoritmi trasparenti e di qualità, molto naturali a bassi valori, Phase Recovery efficace su registrazioni problematiche, visualizzatore [documented](https://www.musicradar.com/reviews/leapwing-audio-stageone-2-review).
- Mix lo trova ottimo per costruire mix più grandi e utile su pad, rientri di riverbero, cori e stem orchestrali [documented](https://www.mixonline.com/technology/reviews/plug-ins/leapwing-stageone2-a-mix-real-world-review).
- Su KVR un utente lo trova trasparente e compatibile mono, ma caro [documented](https://www.kvraudio.com/forum/viewtopic.php?p=7791953).
- Prezzo indicato: 249 USD; aggiornamento dalla versione 1 a 50 USD [documented](https://www.musicradar.com/reviews/leapwing-audio-stageone-2-review).

**Cosa potrebbe fare meglio ZYGOTE STEREO**: correlatore, controllo mono e solo per banda; numeri su cosa fa Phase Recovery (quanto contenuto è stato riallineato, quanti dB recupera la somma mono); latenza dichiarata [hypothesis]. Misura: variazione in dB della somma mono prima e dopo la correzione, su materiale con sfasamenti noti.

---

## 12. Mathew Lane StereoDelta

Fonti principali: scheda KVR e articolo gearnews. Il sito del produttore non è comparso nelle ricerche.

**Architettura e approccio dichiarati**: processore spaziale a una sola manopola, basato sull'algoritmo DrMS. A sinistra fa un fold-down mono che dichiara di conservare l'informazione stereo; a ore 12 lascia l'originale; a destra produce uno stereo espanso "3D" [documented](https://kvraudio.com/product/stereodelta-by-mathew-lane). Secondo gearnews DrMS è basato sul M/S, con sezioni Focus e Depth che mescolano mid e side tra loro [documented](https://www.gearnews.com/mathew-lane-releases-stereodelta-plugin-3d-audio).

**Parametri**: una manopola; autogain interno per un livello d'uscita costante [documented](https://kvraudio.com/product/stereodelta-by-mathew-lane).

**Modalità operative**: una sola. Versione 2.5.3 su KVR, formati AAX, AU, VST e VST3, autorizzazione via computer o iLok [documented](https://kvraudio.com/product/stereodelta-by-mathew-lane).

**Algoritmi documentati**: solo il legame con DrMS sopra descritto. Come il fold-down "salvi" il Side nel mono non è spiegato [documented](https://kvraudio.com/product/stereodelta-by-mathew-lane); un possibile meccanismo è un cross-feed del Side decorrelato o ruotato di fase [hypothesis].

**Latenza dichiarata**: non indicata [documented](https://kvraudio.com/product/stereodelta-by-mathew-lane).

**Limiti noti e problemi ricorrenti**
- Il produttore dichiara piena compatibilità mono; il giornalista di gearnews, che non lo aveva provato, consiglia comunque di controllare sempre il mono [documented](https://www.gearnews.com/mathew-lane-releases-stereodelta-plugin-3d-audio).
- Nessun controllo per frequenza e nessun metering descritto [documented](https://kvraudio.com/product/stereodelta-by-mathew-lane).
- L'autogain può nascondere le differenze di loudness nei confronti A/B [technical inference].

**Cosa apprezzano gli utenti**: la pagina KVR non ha recensioni (0) [documented](https://kvraudio.com/product/stereodelta-by-mathew-lane).

**Cosa potrebbe fare meglio ZYGOTE STEREO**: una macro a manopola singola opzionale che muove parametri documentati, mostrando cosa cambia e con i numeri di sicurezza mono [hypothesis].

---

## 13. Goodhertz Midside

Fonti principali: pagina prodotto e manuale (versione 3.15).

**Architettura e approccio dichiarati**: processore M/S completo su una sola traccia stereo: fader M/S ad alta risoluzione, tilt EQ su mid e side (dal plug-in Tiltshift), mute e solo senza click, pan M/S, codifica e decodifica, metering; pensato per l'automazione [documented](https://goodhertz.com/midside/).

**Parametri e modalità**
- Width modes: Standard (0% mono, 200% = side +6 dB); Natural (taratura psicoacustica: sotto il 100% restringe di più i bassi, sopra il 100% allarga lasciando i bassi ancorati); Shuffler A, B e C (shuffling udibile soprattutto sotto 320, 640 e 1250 Hz); M/S Blend (0% solo mid, 200% solo side in antifase) [documented](https://goodhertz.com/midside/manual/).
- Mono Below: Strength (0% spento, circa 50% shelf morbido, 100% taglio delle basse sui lati più deciso), Freq, Bass Makeup (rinforza il basso nel mid per compensare quello tolto dai lati), Listen (ascolto del materiale side rimosso) [documented](https://goodhertz.com/midside/manual/).
- Tilt EQ: guadagno di tilt per mid e side, estremi della gamma, Loudness Mode (Auto, Standard, Treble, Bass), collegamento [documented](https://goodhertz.com/midside/manual/).
- Pagina avanzata: Input Mode e Output Mode (L|R o M|S), Flip L/R, Mid Pan e Side Pan (collegati diventano un bilanciamento), guadagni pre e post [documented](https://goodhertz.com/midside/manual/).

**Algoritmi documentati**: Natural si basa sulla ricerca in audio spaziale e psicoacustica, senza altri dettagli; l'elaborazione in doppia precisione non clippa internamente [documented](https://goodhertz.com/midside/manual/).

**Latenza dichiarata**: il manuale non la menziona [documented](https://goodhertz.com/midside/manual/).

**Limiti noti e problemi ricorrenti**: nessuno pseudo-stereo da mono e nessuna correlazione per banda descritti [documented](https://goodhertz.com/midside/). La modalità Natural non è descritta abbastanza da poterla verificare [technical inference].

**Cosa apprezzano gli utenti**: la pagina Gearspace con i commenti non era accessibile; lodi d'uso non verificate. Il produttore evidenzia mute e solo senza click e il design per l'automazione [documented](https://goodhertz.com/midside/).

**Cosa potrebbe fare meglio ZYGOTE STEREO**: shuffler con frequenza continua invece di tre preset, con misura di fase; compensazione del basso basata sull'energia misurata invece che su una percentuale [hypothesis].

---

## 14. Oeksound Bloom (solo aspetti rilevanti)

Fonti principali: pagina prodotto e manuale.

**Rilevanza**: non è uno stereo imager ma un "adaptive tone shaper" che analizza il carattere del segnale. Serve a ZYGOTE come riferimento per l'elaborazione adattiva in M/S [documented](https://oeksound.com/plugins/bloom/).

**Architettura stereo**: modalità Linked (canali analizzati insieme ed elaborati allo stesso modo), L/R split e M/S split. Link dell'analisi da 0 a 100% (0 = analisi separata); Focus regola quanta elaborazione riceve ciascun canale (per esempio mid 100 e side 50); nei modi split i controlli di tono sono separati per canale [documented](https://oeksound.com/manuals/bloom).

**Parametri principali**: Amount (da 0 a 7 indipendente dal livello; da 7 a 10 zona "squash" con compressione verso l'alto e verso il basso dipendente dalla frequenza) e quattro controlli di tono (bassi, medio-bassi, medio-alti, alti) [documented](https://oeksound.com/manuals/bloom).

**Latenza dichiarata**: modalità Low latency (senza lookahead): 64 campioni a 44.1 e 48 kHz (1.45 e 1.33 ms), 256 a 88.2 e 96 kHz, 448 a 192 kHz. Nessun numero per le altre modalità [documented](https://oeksound.com/manuals/bloom).

**Effetto sullo stereo**: in M/S split un trattamento tonale adattivo diverso su mid e side cambia dinamicamente la larghezza percepita per banda [technical inference].

**Limiti**: nessuna misura di larghezza o correlazione [documented](https://oeksound.com/plugins/bloom/).

**Cosa potrebbe fare meglio ZYGOTE STEREO**: adottare la stessa buona pratica di una tabella di latenze per frequenza di campionamento; un "width guard" adattivo per banda ispirato al concetto di Focus per canale [hypothesis].

---

## 15. Polyverse Wider

Fonti principali: manuale V2.0.0 e forum KVR.

**Architettura e approccio dichiarati**: strumento pseudo-stereo con una serie di filtri all-pass e comb; pensato per mono→stereo, usabile su stereo se i due lati sono simili [documented](https://polyversemusic.com/downloads/manuals/Wider%20Manual.pdf). Sound On Sound lo ha presentato come plug-in gratuito [documented](https://www.soundonsound.com/news/polyverse-launch-free-mono-compatible-wider-plug).

**Dichiarazione chiave**: pienamente compatibile mono; secondo il manuale il segnale allargato resta in fase con sé stesso e, sommato in mono, l'effetto si annulla lasciando intatto l'originale [documented](https://polyversemusic.com/downloads/manuals/Wider%20Manual.pdf).

**Parametri**: Wider (100% = stereo pieno, fino a 200%), Low Bypass (esclude le frequenze sotto il valore; manopola da 20 Hz a 20 kHz), Mono (somma l'uscita per il controllo), Power (bypass), GUI Size, Knob Mode (Round o Linear). La versione 2 è compatibile con i progetti della 1.x [documented](https://polyversemusic.com/downloads/manuals/Wider%20Manual.pdf).

**Algoritmi documentati**: solo "all-pass + comb" [documented](https://polyversemusic.com/downloads/manuals/Wider%20Manual.pdf). L'annullamento in mono è coerente con l'aggiunta di un segnale filtrato D con polarità opposta su L e R (contenuto puramente Side): (L+R)/2 = M, mentre L = M + D e R = M − D. Ciascun canale ha quindi una colorazione a pettine, e l'energia in stereo supera quella in mono di |D|² [technical inference].

**Latenza dichiarata**: non indicata [documented](https://polyversemusic.com/downloads/manuals/Wider%20Manual.pdf).

**Limiti noti e problemi ricorrenti** (opinioni sul forum KVR)
- Sopra il 50% circa suona innaturale per alcuni; a valori estremi il filtraggio a pettine rovina lo strumento; un utente lo giudica un pasticcio "phasey" [documented](https://www.kvraudio.com/forum/viewtopic.php?p=7791953).
- Un utente sostiene che sia in sostanza un Haas sul canale Side. Questo contraddice la descrizione ufficiale e non è verificato [documented](https://www.kvraudio.com/forum/viewtopic.php?p=7791953).

**Cosa apprezzano gli utenti**: la somma mono è quasi perfetta; a pochi punti percentuali su sorgenti mono è utile [documented](https://www.kvraudio.com/forum/viewtopic.php?p=7791953).

**Cosa potrebbe fare meglio ZYGOTE STEREO**: decorrelatori con un limite al ripple per canale e un indice di phasiness pubblicato; riduzione automatica della larghezza sui transienti [hypothesis]. Misura: ripple per canale (dB) e coerenza in funzione della frequenza al 100% e al 200%.

---

## 16. Voxengo MSED

Fonti principali: pagina prodotto e manuale.

**Architettura e approccio dichiarati**: encoder/decoder M/S gratuito con modalità Inline [documented](https://www.voxengo.com/product/msed/).

**Parametri e modalità**
- Mode: Encode (da L/R a M/S), Decode (da M/S a L/R), Inline (codifica, guadagni e pan, decodifica) [documented](https://www.voxengo.com/files/userguides/VoxengoMSED_en.pdf/getbyname/Voxengo%20MSED%20User%20Guide%20en.pdf).
- Ch Swap; Flip 180 (entrambi i canali); S 180 (solo il Side); Mid Gain e Mid Mute; Side Gain e Side Mute (trascinando con il tasto destro i due guadagni si muovono in senso opposto); Mid Pan e Side Pan con legge di pan a 0 dB (coseno semplice) [documented](https://www.voxengo.com/files/userguides/VoxengoMSED_en.pdf/getbyname/Voxengo%20MSED%20User%20Guide%20en.pdf).
- Meter: correlazione (media su 500 ms) e bilanciamento in dB (500 ms) [documented](https://www.voxengo.com/files/userguides/VoxengoMSED_en.pdf/getbyname/Voxengo%20MSED%20User%20Guide%20en.pdf).
- Plasma Vector Scope: normalizzato in loudness; le frequenze sotto 100 Hz stanno all'esterno, quelle sopra 10 kHz a circa il 40% del raggio; linee verticali = centro, diagonali = panoramicato, orizzontali = fuori fase, cerchi = non correlato [documented](https://www.voxengo.com/files/userguides/VoxengoMSED_en.pdf/getbyname/Voxengo%20MSED%20User%20Guide%20en.pdf).

**Algoritmi documentati**: matrice M/S, guadagni e pan; elaborazione in virgola mobile a 64 bit [documented](https://www.voxengo.com/files/userguides/VoxengoMSED_en.pdf/getbyname/Voxengo%20MSED%20User%20Guide%20en.pdf).

**Latenza dichiarata**: zero [documented](https://www.voxengo.com/files/userguides/VoxengoMSED_en.pdf/getbyname/Voxengo%20MSED%20User%20Guide%20en.pdf).

**Limiti**: nessuna larghezza per frequenza, nessun basso mono, nessuno pseudo-stereo; correlazione solo a banda larga [documented](https://www.voxengo.com/files/userguides/VoxengoMSED_en.pdf/getbyname/Voxengo%20MSED%20User%20Guide%20en.pdf).

**Cosa apprezzano gli utenti**: non ho consultato recensioni d'uso. Il produttore insiste su latenza zero, precisione e gratuità [documented](https://www.voxengo.com/product/msed/).

**Cosa potrebbe fare meglio ZYGOTE STEREO**: un vectorscope che separi le frequenze (come idea, senza copiare la grafica) affiancato da una correlazione per banda [hypothesis].

---

## 17. Voxengo PHA-979

Fonte principale: manuale versione 2.13.

**Architettura e approccio dichiarati**: rotazione di fase arbitraria, cioè tutte le frequenze ruotate dello stesso angolo, ottenuta con un progetto a fase lineare; ritardo positivo e negativo; strumenti di bilanciamento M/S e di pan; correlometro multibanda. Usi: allineamento di microfoni multipli, batterie, registrazione di coppie stereo su una traccia, ascolto in cuffia più simile agli altoparlanti [documented](https://www.voxengo.com/files/userguides/VoxengoPHA979_en.pdf/getbyname/Voxengo%20PHA-979%20User%20Guide%20en.pdf).

**Parametri**: Delay (L e R in ms, con Enable) e calcolatore di ritardo che parte dalle posizioni in campioni di due transienti; Phase (L e R in gradi, con Enable); L 180 e R 180; Side Mix (100% = solo Side, +6 dB rispetto al 50%); Pan (legge a 0 dB); Out Gain; Force Mono (elabora solo il canale sinistro); L-R Swap; Mono Mix; letture di Balance e RMS (integrazione 3 s) [documented](https://www.voxengo.com/files/userguides/VoxengoPHA979_en.pdf/getbyname/Voxengo%20PHA-979%20User%20Guide%20en.pdf).

**Algoritmi documentati**
- Filtri FIR con risposta di fase lineare su tutto lo spettro; a -90° si comporta come un trasformatore di Hilbert; la rotazione non supera mai π, a differenza di un ritardo [documented](https://www.voxengo.com/files/userguides/VoxengoPHA979_en.pdf/getbyname/Voxengo%20PHA-979%20User%20Guide%20en.pdf).
- Unico difetto dichiarato: calo dello spettro sotto 20 Hz e sopra 20 kHz, maggiore vicino ai 90° [documented](https://www.voxengo.com/files/userguides/VoxengoPHA979_en.pdf/getbyname/Voxengo%20PHA-979%20User%20Guide%20en.pdf).
- Correlometro: banco di filtri passa-banda vicini alle frequenze ISO ("analog-style"); parametri Pri e Sec (anche sidechain), Bandwidth in ottave, Scale (Full, Pos, Neg, Null), Avg Time. Regola pratica: quando si allinea una traccia a un'altra, puntare a una correlazione vicina a 1 sotto 1 kHz [documented](https://www.voxengo.com/files/userguides/VoxengoPHA979_en.pdf/getbyname/Voxengo%20PHA-979%20User%20Guide%20en.pdf).

**Latenza dichiarata**: 48 ms a 44.1 kHz e circa 46 ms a 96 kHz; non si può azzerare per via della fase lineare; inadatto al tracking in tempo reale [documented](https://www.voxengo.com/files/userguides/VoxengoPHA979_en.pdf/getbyname/Voxengo%20PHA-979%20User%20Guide%20en.pdf).

**Limiti**: tutto è manuale, senza stima automatica di ritardo o fase ottimali; latenza alta [documented](https://www.voxengo.com/files/userguides/VoxengoPHA979_en.pdf/getbyname/Voxengo%20PHA-979%20User%20Guide%20en.pdf).

**Cosa apprezzano gli utenti**: un utente KVR suggerisce di ruotare di 90° un canale con PHA-979 come tecnica di allargamento migliore di molti strumenti commerciali (opinione) [documented](https://www.kvraudio.com/forum/viewtopic.php?p=7791953).

**Cosa potrebbe fare meglio ZYGOTE STEREO**: stima automatica del ritardo frazionario (per esempio GCC-PHAT) e della rotazione di fase per banda, con una correzione proposta e la misura della correlazione recuperata; una modalità IIR a bassa latenza con errore di fase dichiarato [hypothesis].

---

## 18. MeldaProduction MStereoGenerator

Fonti principali: pagina prodotto, pagina delle funzioni, scheda KVR.

**Architettura e approccio dichiarati**: espansore da mono a stereo (o surround) dal suono naturale, pensato soprattutto per registrazioni acustiche; un equalizzatore parametrico integrato sceglie quali parti dello spettro espandere; analizzatore del campo stereo [documented](https://meldaproduction.com/MStereoGenerator).

**Funzioni e parametri**
- Upsampling 16x, preset da A a H, help integrato [documented](https://meldaproduction.com/MStereoGenerator).
- Compensazione automatica del guadagno, safety limiter, 4 modulatori (LFO, follower, ADSR, randomizzatore, rilevatore di pitch), multiparametri, randomizzazione, modalità di canale mono, stereo, M/S, L/R o M/S separati, surround fino a 8 canali, ambisonics fino a 64 canali, MIDI learn [documented](https://www.meldaproduction.com/MStereoGenerator/features).

**Algoritmi documentati**: nessuno; la pagina parla solo di "algoritmi più veloci" [documented](https://www.meldaproduction.com/MStereoGenerator/features). La scheda KVR lo dice "quasi completamente" compatibile mono [documented](https://www.kvraudio.com/product/mstereogenerator-by-meldaproduction).

**Latenza dichiarata**: non indicata [documented](https://www.meldaproduction.com/MStereoGenerator/features).

**Limiti**: dichiarazione di compatibilità mono qualificata ("quasi") e senza numeri; algoritmo non descritto [documented](https://www.kvraudio.com/product/mstereogenerator-by-meldaproduction). L'interfaccia molto ricca tipica di Melda può rallentare chi cerca un uso rapido [hypothesis].

**Cosa apprezzano gli utenti**: la pagina KVR non ha recensioni [documented](https://www.kvraudio.com/product/mstereogenerator-by-meldaproduction); su un forum KVR un utente scrive che i plug-in Melda funzionano bene [documented](https://www.kvraudio.com/forum/viewtopic.php?p=7791953).

**Cosa potrebbe fare meglio ZYGOTE STEREO**: dire quanto vale "quasi", cioè la variazione della somma mono in dB per ogni impostazione [hypothesis].

---

## 19. MeldaProduction "MMultiBandStereoProcessor" (nome non verificato)

- L'indirizzo del prodotto con questo nome sul sito Melda risponde 404 e una ricerca limitata al sito non trova un prodotto con questo nome [documented](https://www.meldaproduction.com/MMultiBandStereoProcessor). Probabilmente si intende MStereoProcessor, che Melda descrive come analizzatore ed enhancer stereo multibanda per il mastering [documented](https://www.meldaproduction.com/MStereoProcessor). L'identificazione del prodotto richiesto resta un'ipotesi [hypothesis].

**MStereoProcessor**
- 4 bande separate e 3 tipi di crossover (non nominati); per ogni banda un controllo di larghezza e un exciter; analizzatore del campo stereo e peak meter; upsampling 16x [documented](https://www.meldaproduction.com/MStereoProcessor).
- Compensazione automatica del guadagno, safety limiter, meter tra cui larghezza stereo e bande [documented](https://www.meldaproduction.com/MStereoProcessor/features).
- Latenza e tipi di crossover non dichiarati [documented](https://www.meldaproduction.com/MStereoProcessor/features).

**Prodotti Melda collegati**
- MStereoSpread: espansore psicoacustico; Melda lo dichiara pienamente compatibile mono e ammette che l'algoritmo standard a comb ha diversi difetti [documented](https://www.meldaproduction.com/MStereoSpread). Secondo lo snippet di ricerca della documentazione PDF, gli algoritmi sono due (uno spettrale con Bands da 2 a 100, default 20, e Min frequency di default 50 Hz contro gli artefatti di fase in basso; l'altro a comb filter); il PDF supera i 10 MB e non è stato verificato direttamente [documented](https://www.meldaproduction.com/download/documentation/MStereoSpread.pdf).
- MStereoExpander: correzione M/S di base, descritta come pienamente compatibile mono [documented](https://www.meldaproduction.com/guides/stereo).

**Cosa potrebbe fare meglio ZYGOTE STEREO**: crossover documentati con null test pubblicato; pseudo-stereo spettrale con ripple dichiarato [hypothesis].

---

## 20. Matrice comparativa

Ogni cella riassume le schede sopra, dove si trovano etichette e fonti. "n.d." = non dichiarato nelle fonti consultate.

| Prodotto | Width tramite Side | Width per banda | Pseudo-stereo da mono | Compatibilità mono quantificata | Correlazione per banda | Riparazione (fase, tempo, centro) | Latenza dichiarata |
|---|---|---|---|---|---|---|---|
| Pro-Q 4 | indiretta (EQ sul Side) | sì (bande EQ) | no | no | no | no | sì (ZL = 0; LP da 3072 a 66560 campioni) |
| Ozone Imager (modulo) | sì | fino a 4 bande | sì (Stereoize I/II, globale) | no (solo qualitativa) | no (trace e width spectrum) | no | n.d. |
| Ozone Imager gratuito | sì | no | sì | no | no | no | n.d. |
| S1 | sì (Width) | solo shuffler sulle basse | no | regola angolare 45°/60° | no | polarità, swap, Rotation, Asymmetry | n.d. |
| Center | no (gain di Center e Sides) | Low/High fissi | no | no | no | ribilanciamento del centro | n.d. |
| PS22 | Width d'ingresso | spread per frequenza | sì | sì (ripple mono pubblicato) | no | Rotation, polarità, swap | nessun grande ritardo (senza numero) |
| bx_digital V3 | sì (0-400%) | no (solo Mono Maker) | no | no | no | Pan M/S, Balance, swap | "ultra low-latency" (senza numero) |
| bx_control V2 | sì (0-400%) | no (solo Mono Maker) | no | no | no | fase L/R, swap, Pan M/S | senza latenza (descrizione KVR) |
| Stereoizer | Linear Width | limiti di frequenza IID/ITD | sì (IID, ITD) | no | no | phase shift | n.d. |
| Stereoplacer | no (pan per frequenza) | fino a 10 nodi | no | no | no | pan per frequenza | ZL; LP "leggera" senza numero |
| Halo Upmix | non applicabile (upmix) | no | non applicabile | downmix Exact (qualitativo) | no | estrazione del centro | n.d. |
| StageOne 2 | sì | 3 bande | sì (Mono Spread) | no | no | Phase Recovery, Centre Gravity | n.d. |
| StereoDelta | manopola unica | no | n.d. | no | no | no | n.d. |
| Midside | sì (Standard, Natural, Shuffler) | Mono Below, shuffler | no | no | no | Pan M/S, flip | n.d. |
| Bloom | no (tono adattivo M/S) | 4 controlli di tono | no | no | no | no | sì (solo Low latency) |
| Wider | sì (pseudo-stereo, 0-200%) | Low Bypass | sì | no (solo qualitativa) | no | no | n.d. |
| MSED | sì (Side Gain) | no | no | non applicabile | no (banda larga, 500 ms) | swap, flip, S 180, Pan M/S | 0 |
| PHA-979 | Side Mix | no | no | non applicabile | sì | ritardo ±, rotazione di fase, polarità | 48 ms a 44.1 kHz |
| MStereoGenerator | n.d. | EQ integrato | sì | no ("quasi") | no | no | n.d. |
| MStereoProcessor | sì per banda | 4 bande | no | no | no | no | n.d. |

---

## 21. Principi tecnici trasversali emersi

1. **Width tramite il Side**: alzare o abbassare S lascia invariata la somma mono, ma cambia il rapporto tra suoni centrali e laterali solo per chi ascolta in stereo. "Compatibile mono" non significa quindi "stesso bilanciamento in mono" [documented](https://assets.wavescdn.com/pdf/plugins/s1-stereo-imager.pdf). iZotope avverte di conseguenza che gli elementi allargati perdono livello in mono [documented](https://www.izotope.com/en/learn/6-tips-for-using-imager-in-ozone-9.html).
2. **Decorrelazione solo nel Side** (Ozone Stereoize, e con ogni probabilità Wider): la somma mono è esatta, ma ogni canale contiene M ± D, con colorazione per canale e più energia in stereo che in mono [technical inference]. Gerzon documenta il compromesso di fondo: la compatibilità mono quasi perfetta si paga con suono "phasey", effetto stretto o alterazioni tonali [documented](https://assets.wavescdn.com/pdf/plugins/ps22-stereo-maker.pdf).
3. **Pan dipendente dalla frequenza con conservazione dell'energia** (PS22): niente differenze di fase tra i canali, ma ripple della somma mono da ±0.67 a ±1.94 dB secondo lo Spread [documented](https://assets.wavescdn.com/pdf/plugins/ps22-stereo-maker.pdf).
4. **EQ M/S a fase minima**: crea differenze di fase tra L e R. FabFilter consiglia la fase lineare [documented](https://www.fabfilter.com/help/pro-q/using/stereo) e Brainworx dichiara che l'alterazione di fase è intenzionale [documented](https://files.plugin-alliance.com/products/bx_digital_v3/bx_digital_v3_manual.pdf). La fase lineare porta latenza e pre-ring [documented](https://www.fabfilter.com/help/pro-q/using/processingmode).
5. **Basso mono**: le strategie vanno dalla somma netta (Mono Maker) al taglio dei lati con recupero del basso (Bass Makeup, compensazione automatica di bx_control, Recover Sides), fino all'esclusione delle basse dall'effetto (Low Bypass). Nessuna fonte consultata descrive come gestire bassi in antifase senza perdere energia [documented](https://goodhertz.com/midside/manual/) [documented](https://www.barryrudolph.com/recall/manuals/bx_control_v2_manual.pdf) [documented](https://docs.izotope.com/ozone11/en/imager/index.html).
6. **Rotazione di fase contro ritardo**: una rotazione costante (Hilbert a -90°) non produce comb filtering crescente con la frequenza come un ritardo, ma con FIR a fase lineare costa latenza (48 ms in PHA-979) [documented](https://www.voxengo.com/files/userguides/VoxengoPHA979_en.pdf/getbyname/Voxengo%20PHA-979%20User%20Guide%20en.pdf).
7. **Neutralità alle impostazioni di default**: S1 può cambiare i picchi anche a riposo [documented](https://assets.wavescdn.com/pdf/plugins/s1-stereo-imager.pdf) e Center colora anche con i controlli neutri [documented](https://musicradar.com/reviews/tech/waves-center-205496).

---

## 22. Sintesi: cosa fa il mercato, lacune, opportunità misurabili per ZYGOTE STEREO

### Cosa fa il mercato

- Il controllo di larghezza è quasi ovunque un guadagno sul Side, globale o per banda (S1, bx, Ozone, MSED, Midside Standard, StageOne) [documented](https://docs.izotope.com/ozone11/en/imager/index.html) [documented](https://files.plugin-alliance.com/products/bx_digital_v3/bx_digital_v3_manual.pdf).
- Lo pseudo-stereo si ottiene con decorrelatori (Haas, velvet noise, all-pass/comb), con differenze interaurali di livello e di tempo (Stereoizer) o con pan dipendente dalla frequenza (PS22) [documented](https://docs.izotope.com/ozone11/en/imager/index.html) [documented](https://polyversemusic.com/downloads/manuals/Wider%20Manual.pdf) [documented](https://nugenaudio.com/files/manuals/Stereoizer3%20Manual.pdf) [documented](https://assets.wavescdn.com/pdf/plugins/ps22-stereo-maker.pdf).
- La "riparazione" è soprattutto manuale: polarità, scambio, rotazione, asimmetria, pan M/S, ritardo e fase. Gli unici automatismi sono scatole nere (Phase Recovery di StageOne, Center) [documented](https://www.leapwingaudio.com/product/stageone2/) [documented](https://assets.wavescdn.com/pdf/plugins/center.pdf).
- L'analisi si basa su vectorscope, correlazione e bilanciamento, quasi sempre a banda larga. Tra i prodotti esaminati la correlazione multibanda esiste solo in PHA-979 [documented](https://www.voxengo.com/files/userguides/VoxengoPHA979_en.pdf/getbyname/Voxengo%20PHA-979%20User%20Guide%20en.pdf). Viste che dipendono dalla frequenza ci sono in Ozone (Stereo Width Spectrum) [documented](https://docs.izotope.com/ozone11/en/imager/index.html), Stereoizer e Stereoplacer (deviazione stereo per frequenza) [documented](https://nugenaudio.com/files/manuals/Stereoizer3%20Manual.pdf) [documented](https://nugenaudio.com/files/manuals/Stereoplacer3%20Manual.pdf), StageOne 2 (visualizzatore) [documented](https://www.leapwingaudio.com/product/stageone2/) e MSED (vectorscope con raggio che dipende dalla frequenza) [documented](https://www.voxengo.com/files/userguides/VoxengoMSED_en.pdf/getbyname/Voxengo%20MSED%20User%20Guide%20en.pdf).
- La compatibilità mono è dichiarata quasi sempre senza numeri; PS22 è l'eccezione [documented](https://assets.wavescdn.com/pdf/plugins/ps22-stereo-maker.pdf).
- La latenza viene dichiarata raramente. Fanno eccezione Pro-Q 4, PHA-979, MSED e Bloom [documented](https://www.fabfilter.com/help/pro-q/using/processingmode).

### Lacune e opportunità

Tutte le righe della tabella sono [hypothesis]: proposte da validare con misure e ascolti. Le soglie indicate sono punti di partenza, da fissare dopo le misure (regola 8 della specifica: niente valori arbitrari senza motivazione).

| # | Lacuna osservata (evidenza) | Possibile approccio ZYGOTE STEREO | Come misurarla |
|---|---|---|---|
| 1 | "Mono compatibile" dichiarato senza numeri (Wider, StereoDelta, MStereoGenerator "quasi", StageOne, Ozone). Solo PS22 pubblica il ripple della somma mono. | Pubblicare per ogni modalità di width e pseudo-stereo la risposta della somma mono e la variazione di loudness in mono; meter "Mono Δ" in tempo reale. | Funzione di trasferimento di (L+R)/2 rispetto all'ingresso (o a M in bypass) con sweep e rumore rosa: deviazione massima in dB da 20 Hz a 20 kHz, con e senza smoothing a 1/3 d'ottava; ΔLUFS-I della somma mono rispetto al bypass; PS22 (±0.67 dB a Spread 0.6) come riferimento storico. |
| 2 | La decorrelazione nel Side rende esatta la somma mono ma colora ogni canale e crea "phasiness"; nessuno pubblica la colorazione per canale. Il compromesso è documentato da Gerzon. | Progettare decorrelatori che minimizzino insieme errore mono, ripple per canale, dispersione della fase tra i canali e smearing dei transienti; un controllo esplicito "mono-safe ↔ naturale" che mostra i numeri. | Ripple di L e R presi da soli con ingresso mono; coerenza tra i canali γ²(f); percentuale di bin con differenza di fase oltre 90° (indice di phasiness); differenza di loudness tra stereo e mono. |
| 3 | Width tramite Side: la somma mono non cambia ma il bilanciamento tra stereo e mono sì (documentato in S1); nessun prodotto lo segnala. | Meter "gap stereo-mono" per banda e una compensazione opzionale che tiene la differenza entro una tolleranza. | Energia o loudness per banda in stereo e in mono, prima e dopo; la tolleranza va decisa con test d'ascolto. |
| 4 | Diagnosi quasi solo a banda larga (MSED 500 ms, bx, barra di Ozone); la correlazione multibanda c'è solo in PHA-979; il riconoscimento della causa è manuale (test d'ascolto nel manuale S1). | Analizzatore che stima per banda correlazione, coerenza, ritardo tra canali (GCC-PHAT), polarità, bilanciamento in dB, indice di pan e larghezza, e classifica il problema (inversione di polarità, ritardo, rotazione di fase, larghezza eccessiva, sbilanciamento) con un grado di confidenza e una correzione proposta. | Banca di prova sintetica con difetti inseriti (ritardi da 0.02 a 5 ms, polarità invertita, rotazioni all-pass da 0 a 180°, sbilanciamenti da 0.5 a 6 dB, anche limitati in banda): tasso di rilevamento, falsi positivi su mix puliti, errore di stima del ritardo in campioni, errore di bilanciamento in dB. |
| 5 | Riparazione manuale (PHA-979, S1) o a scatola nera (Phase Recovery di StageOne, che secondo MusicRadar non funziona su tutto). | Catena "Stereo Repair" con passi spiegati: polarità automatica, allineamento con ritardo frazionario, coerenza di fase per banda tramite all-pass stimati, ricentratura tramite Rotation e Asymmetry (concetti pubblicati), ciascuno con i valori prima e dopo. | Errore residuo dopo la correzione sulla banca di difetti; null test su materiale senza difetti (il processo non deve intervenire; residuo sotto una soglia da definire, per esempio -100 dB). |
| 6 | Latenza raramente dichiarata (Ozone, Leapwing, Wider, Melda, Goodhertz, Halo, StereoDelta, S1, Center, Stereoizer). | Dichiarare la latenza di ogni modalità in campioni per ogni frequenza di campionamento, nell'interfaccia e nella documentazione; modalità a latenza zero per il tracking; fase lineare opzionale. | Test con impulso a 44.1, 48, 96 e 192 kHz: ritardo misurato identico a quello riportato all'host; null test con compensazione attiva nella DAW. |
| 7 | Crossover multibanda non documentati (Ozone, Melda) o approssimati (StageOne circa 12 dB/ottava secondo Mix); pre-ringing riportato ai valori estremi (StageOne). | Crossover a ricostruzione perfetta nel dominio M/S, documentati per tipo, pendenza e latenza; scelta tra fase minima con compensazione e fase lineare. | Null della somma delle bande rispetto all'ingresso a impostazioni neutre; planarità in ampiezza in dB; energia di pre-ringing prima di un impulso; deviazione del ritardo di gruppo. |
| 8 | Trasparenza a riposo non garantita: S1 cambia i picchi anche ai valori di default (servono 2-3 dB di margine); Center colora anche con i controlli neutri. | Tutte le modalità trasparenti a impostazioni neutre (identiche bit per bit, o null sotto -120 dBFS in virgola mobile) e gestione del true-peak. | Null test ai valori di default; variazione del true-peak (ITU-R BS.1770, sovracampionato 4x) a riposo e alle impostazioni tipiche. |
| 9 | Il basso mono si fa con somme, tagli o compensazioni a percentuale (Mono Maker, Bass Makeup, Low Bypass, Recover Sides); nessuno descrive come trattare un basso in antifase senza perdere energia. | "Fold" delle basse che tiene conto della fase: allineare la fase del Side in bassa frequenza prima di sommarlo al Mid; mostrare l'energia delle basse prima e dopo, in stereo e in mono. | Energia della banda bassa (per esempio 20-150 Hz) nella somma mono prima e dopo; rapporto S/M sotto il taglio; correlazione delle basse; integrità dei transienti della cassa (crest factor). |
| 10 | Pseudo-stereo poco attento alla sorgente: decorrelazione fissa; solo Ozone Mode II "preserva i transienti" e Stereoizer ha un'acuity manuale. | Separare transienti e parte stazionaria con DSP semplice (flusso spettrale o inviluppi) e decorrelare soprattutto la parte stazionaria; impostazioni specifiche per la voce. | Smearing dei transienti (energia di pre-eco, correlazione dell'inviluppo degli attacchi rispetto all'ingresso), colorazione per canale; test d'ascolto in stile MUSHRA, necessari perché l'effetto è percettivo. |
| 11 | Le visualizzazioni sono descrittive (vectorscope, spread per frequenza), raramente confrontano ingresso e uscita (StageOne, Stereoplacer) e nessuna mostra il rischio mono per frequenza. | Mappa spaziale (indice di pan × frequenza × tempo) con ingresso e uscita sovrapposti e una "mappa del rischio mono" che evidenzia i bin dove la somma mono perde oltre una soglia. | Errore di stima dell'indice di pan su toni sintetici panoramicati (gradi); accordo tra perdita mono prevista e misurata (dB) su mix di prova. |
| 12 | L'estrazione centro/lati è opaca e colora (Waves Center: funzionamento non spiegato; Halo: Dialog Iso solo per il parlato). | Estrazione del centro in tempo-frequenza documentata, basata su metodi pubblicati (maschere da indice di pan o coerenza), con ricostruzione perfetta a guadagni unitari e un meter di leakage. | SDR/SIR del centro estratto su mix sintetici con stem noti; null della ricostruzione a guadagni unitari; controllo d'ascolto per il rumore musicale. |
| 13 | La larghezza è un controllo statico; l'unica funzione "intelligente" documentata è Learn di Ozone per i crossover; Bloom è adattivo ma lavora sul tono. | "Width guard" adattivo: limitazione dinamica del Side per banda quando correlazione o perdita mono superano un obiettivo, con indicazione del perché interviene. | Percentuale di tempo fuori obiettivo prima e dopo; profondità di modulazione del guadagno del Side; pumping e altri artefatti valutati all'ascolto. |
| 14 | Strumenti classici poco diffusi oltre S1 e PS22 (Rotation, Asymmetry) e mai per banda. | Rotation, Asymmetry e Balance come operazioni di matrice, anche per banda. | Test unitari: con Asymmetry una sorgente centrale resta al centro; con Rotation i bilanciamenti interni restano invariati (come descritto nel manuale S1); verifica numerica su segnali sintetici. |
| 15 | Nessuno degli imager genera una seconda esecuzione: lo pseudo-stereo decorrela lo stesso segnale e non è un doubling. | Doubler e Voice Doubler come moduli separati (fuori dal perimetro di questa ricerca) che condividono le metriche di sicurezza mono delle righe 1-3. | Stesse metriche delle righe 1-3, più statistiche di variazione di timing e intonazione delle voci generate. |

### Avvertenze per lo sviluppo

- Non copiare interfacce o identità visive (per esempio il vector display di S1 o il plasma scope di MSED): usare i concetti, non l'aspetto [hypothesis].
- Prima di usare approcci vicini a PS22 verificare lo stato del brevetto US 5671287 [hypothesis].
- Le proposte della tabella non dimostrano alcuna superiorità: vanno misurate contro i prodotti di riferimento con le stesse procedure, ripetibili [hypothesis].

---

## 23. Fonti

Elenco di tutti gli URL usati, raggruppati per prodotto. Le note tra parentesi indicano limiti di accesso.

**FabFilter Pro-Q 4**
- https://www.fabfilter.com/products/pro-q-4-equalizer-plug-in
- https://www.fabfilter.com/help/pro-q/using/stereo
- https://www.fabfilter.com/help/pro-q/using/processingmode
- https://www.mixonline.com/technology/reviews/plug-ins/fabfilter-pro-q-4-a-mix-real-world-review

**iZotope Ozone Imager**
- https://docs.izotope.com/ozone11/en/imager/index.html
- https://s3.amazonaws.com/izotopedownloads/docs/ozone9/en/imager/index.html
- https://www.izotope.com/en/learn/6-tips-for-using-imager-in-ozone-9.html
- https://bedroomproducersblog.com/2019/12/12/izotope-ozone-imager-v2/
- https://docs.izotope.com/ozone12/en/imager/index.html (403, non letto)
- https://www.izotope.com/en/products/ozone-imager.html e https://www.izotope.com/en/products/ozone/features/imager (429, non letti)

**Waves S1, Center, PS22**
- https://www.waves.com/1lib/pdf/plugins/s1-stereo-imager.pdf (reindirizza a https://assets.wavescdn.com/pdf/plugins/s1-stereo-imager.pdf)
- https://assets.wavescdn.com/pdf/plugins/s1-stereo-imager.pdf
- https://www.waves.com/plugins/s1-stereo-imager
- https://en.audiofanzine.com/surround-sound-spacialization-software/waves/s1-stereo-imager/user_reviews
- https://www.waves.com/1lib/pdf/plugins/center.pdf (reindirizza a https://assets.wavescdn.com/pdf/plugins/center.pdf)
- https://assets.wavescdn.com/pdf/plugins/center.pdf
- https://www.waves.com/plugins/center
- https://musicradar.com/reviews/tech/waves-center-205496
- https://assets.wavescdn.com/pdf/plugins/ps22-stereo-maker.pdf
- https://josephnilo.com/blog/waves-ps22-stereo-maker-explained/ (fonte secondaria, superata dal manuale ufficiale)

**Brainworx**
- https://files.plugin-alliance.com/products/bx_digital_v3/bx_digital_v3_manual.pdf
- https://www.barryrudolph.com/recall/manuals/bx_control_v2_manual.pdf (copia del manuale ospitata da terzi)
- https://www.kvraudio.com/product/brainworx-bx_control-v2-by-plugin-alliance/review

**NUGEN Audio**
- https://nugenaudio.com/files/manuals/Stereoizer3%20Manual.pdf
- https://musicradar.com/reviews/tech/nugen-audio-stereoizer-3-258937
- https://nugenaudio.com/stereoplacer/
- https://nugenaudio.com/files/manuals/Stereoplacer3%20Manual.pdf
- https://nugenaudio.com/?p=5093
- https://nugenaudio.com/files/manuals/Halo%20Upmix%20Manual.pdf
- https://www.production-expert.com/home-page/2015/8/27/preview-nugen-halo-upmix-plug-in?rq=halo

**Leapwing Audio**
- https://www.leapwingaudio.com/product/stageone2/
- https://www.leapwingaudio.com/blog/how-to-create-a-wide-mix-without-affecting-phase/
- https://www.leapwingaudio.com/support/stageone-release-notes/
- https://www.musicradar.com/reviews/leapwing-audio-stageone-2-review
- https://www.mixonline.com/technology/reviews/plug-ins/leapwing-stageone2-a-mix-real-world-review
- https://gearspace.com/threads/leapwing-audio-stageone-2.1410165/ (403; visto solo lo snippet di ricerca)

**Mathew Lane**
- https://kvraudio.com/product/stereodelta-by-mathew-lane
- https://www.gearnews.com/mathew-lane-releases-stereodelta-plugin-3d-audio

**Goodhertz**
- https://goodhertz.com/midside/
- https://goodhertz.com/midside/manual/

**Oeksound**
- https://oeksound.com/plugins/bloom/
- https://oeksound.com/manuals/bloom

**Polyverse**
- https://polyversemusic.com/downloads/manuals/Wider%20Manual.pdf
- https://www.soundonsound.com/news/polyverse-launch-free-mono-compatible-wider-plug (visto il titolo nei risultati di ricerca)
- https://www.kvraudio.com/forum/viewtopic.php?p=7791953

**Voxengo**
- https://www.voxengo.com/product/msed/
- https://www.voxengo.com/files/userguides/VoxengoMSED_en.pdf/getbyname/Voxengo%20MSED%20User%20Guide%20en.pdf
- https://www.voxengo.com/files/userguides/VoxengoPHA979_en.pdf/getbyname/Voxengo%20PHA-979%20User%20Guide%20en.pdf

**MeldaProduction**
- https://meldaproduction.com/MStereoGenerator
- https://www.meldaproduction.com/MStereoGenerator/features
- https://www.kvraudio.com/product/mstereogenerator-by-meldaproduction
- https://www.meldaproduction.com/MMultiBandStereoProcessor (404)
- https://www.meldaproduction.com/MStereoProcessor
- https://www.meldaproduction.com/MStereoProcessor/features
- https://www.meldaproduction.com/MStereoSpread
- https://www.meldaproduction.com/download/documentation/MStereoSpread.pdf (oltre 10 MB; visto solo lo snippet di ricerca)
- https://www.meldaproduction.com/guides/stereo
