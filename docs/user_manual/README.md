# ZYGOTE STEREO — Manuale d'uso

Versione 0.1. Plug-in VST3 per Windows x64: imaging stereo, riparazione dell'immagine, modellazione del campo,
doppi strumentali e vocali, movimento, analisi. **Latenza zero** in ogni modalità. Con tutti i controlli a riposo
l'uscita è identica bit per bit all'ingresso.

> Il principio: non allargare per allargare. Prima si misura il campo stereo, poi si interviene, e il risultato
> (ingresso contro uscita) resta sempre visibile.

## 1. Installazione

1. Scarica `ZYGOTE-STEREO-v0.2.0-windows-x64-VST3.zip` dalla pagina delle release.
2. Copia la cartella `ZYGOTE STEREO.vst3` in `C:\Program Files\Common Files\VST3\` (servono i diritti di
   amministratore).
3. Fai rileggere i plug-in all'host. Configurazioni: stereo → stereo, mono → stereo (una sorgente mono allargata o
   raddoppiata), mono → mono (elaborata come coppia stereo e ripiegata in mono).

## 2. Panoramica dell'interfaccia

Dall'alto in basso: intestazione, area di analisi, riga dei controlli principali, schede e pagina del modulo.
La finestra si ridimensiona dall'angolo in basso a destra (da 1000×680 a 2000×1360).

### Intestazione

| Controllo | Funzione |
|---|---|
| Preset (`<` `>`, nome, stella, SAVE, `...`) | Sfoglia, carica, salva e importa preset; la stella segna i preferiti. Caricare un preset è un passo di undo. |
| UNDO / REDO | Annulla e ripristina (Ctrl+Z, Ctrl+Shift+Z o Ctrl+Y). Un preset, uno scambio A/B o un suggerimento applicato sono un solo passo. |
| A / B / A>B | Due impostazioni complete da confrontare; A>B (o B>A) copia quella attiva nell'altra. Salvate con la sessione. |
| Quality | Eco, Low Latency, Balanced, High, Ultra: interpolazione dei ritardi modulati e numero di sezioni dei decorrelatori. Tutte a latenza zero. Costi in `docs/benchmarks/CPU.md`. Non salvata nei preset. |
| Monitor | Ascolto: Stereo, Mono (fold-down), Mid, Side, Left, Right, Delta (quello che il plug-in aggiunge o toglie), Mono Delta. Non salvato nei preset. |
| BYPASS | Esclusione senza click (20 ms). |

### Area di analisi

- **Vectorscope** (a sinistra): mid in verticale, side in orizzontale. Mono = linea verticale, antifase = asse
  orizzontale. In grigio l'ingresso. Clic: congela; clic destro: mostra o nasconde l'ingresso.
- **CORR / BAL**: correlazione (barra veloce 0,3 s, tacca lenta 3 s) e bilanciamento in dB.
- **Vista centrale**, con quattro pulsanti in alto a destra:
  - **BANDS**: larghezza (S/M in dB) per sei bande, ingresso in grigio e uscita in azzurro; il punto è la
    correlazione (rosso se negativa); sotto, quanto cambia il fold-down mono di quella banda.
  - **M/S** e **L/R**: spettri di mid e side, o di sinistro e destro, uscita a colori e ingresso in grigio.
  - **PAN MAP**: per ogni frequenza dove si trova il suono (da L a R), quanto è decorrelato (larghezza della
    macchia) e se si perde in mono (rosso). Gli anelli grigi sono l'ingresso.
- **Storia**: correlazione e larghezza degli ultimi secondi, ingresso in grigio.
- **Meter L R M S**: livelli con tacche di picco.
- **SPATIAL INTEGRITY REPORT**: ogni riga è una misura, ingresso > uscita. Larghezza, correlazione, rapporto mono,
  bilanciamento, variazione di livello; loudness short-term stereo / mono; **mono gap** (quanto il fold-down mono è
  più piano dello stereo, all'ingresso e all'uscita: BS.1770 da solo non lo vede); loudness integrata stereo / mono;
  true peak d'uscita; cosa stanno facendo guardiano, bass mono (anche *fold*), riparazione, clip di sicurezza e
  ASCE Auto; rilevazioni attive con la loro confidenza. Nessun "punteggio" inventato.
- **ASSIST**: in modalità Assist, fino a tre suggerimenti, ciascuno con la misura che lo motiva e un pulsante APPLY
  (un passo di undo). In modalità Auto mostra le correzioni in corso.

### Riga principale

| Controllo | Funzione |
|---|---|
| Width | 0 % mono, 100 % invariato, 200 % il massimo della strategia scelta. |
| Center / Side | Guadagno di mid e side. |
| Integrity | Quanto il guardiano limita il side per tenere la correlazione d'uscita sopra il pavimento. |
| Corr Floor | Correlazione minima ammessa (con Integrity al 100 %). |
| Mono Below / Mono Amt | Bass mono: sotto questa frequenza il side viene tolto (Cut) o ripiegato nel centro (Fold, pagina GLOBAL). |
| Mix | Bilanciamento secco / elaborato di tutto il plug-in. |
| Output / Input | Guadagni d'uscita e d'ingresso. |
| Width Mode | Strategia dell'allargamento (vedi IMAGER). |
| Routing | Ordine dei moduli: doppi dopo l'imaging, prima, per primi o in parallelo dal secco. |
| AUTO GAIN | Pareggia lentamente il livello (fold-down mono, 3 s) per confrontare a parità di volume. |

## 3. Le pagine

Ogni pagina ha il suo interruttore nel titolo; spento, il modulo non elabora e non costa CPU.

### IMAGER

| Controllo | Funzione |
|---|---|
| Width Mode (riga principale) | **Classic**: guadagno del side (nessun effetto su una sorgente mono). **Decorrelate**: aggiunge al side una copia decorrelata del mid; allarga anche una sorgente mono e lascia **il fold-down mono identico all'ingresso**. **Spectral**: come Decorrelate, solo sopra 300 Hz e più forte negli acuti. **Haas**: ritardo tra i canali; il più largo e l'unico che cambia il fold-down mono (filtro a pettine). |
| Balance | Bilanciamento L/R (unitario al centro). |
| Rotation | Ruota l'immagine senza restringerla. |
| Attack Ctr | Tiene al centro gli attacchi: il side si abbassa durante i transienti del mid. |
| Tail Width | Allarga (+) o restringe (−) il side mentre il suono decade. |
| Decor Low | Decorrelate: l'allargamento decorrelato parte sopra questa frequenza. |
| Haas Max | Haas: ritardo tra i canali al 200 %. |
| Trans Guard | Decorrelate e Spectral: abbassa la copia decorrelata sugli attacchi, dove il decorrelatore li sbaverebbe; la larghezza va al suono sostenuto. Default 50 %. |
| Bands | Numero di bande dell'imager multibanda (pagina BANDS). |

### BANDS e PAN / SOLO

Fino a 8 bande, divise da crossover Linkwitz-Riley con compensazione di fase (le bande sommano piatte entro
0,02 dB). Per banda: **W** larghezza, **M** guadagno del mid, **S** guadagno del side, **Pan** posizione della banda
(legge a potenza costante: la banda spostata conserva la potenza stereo; in mono perde fino a 3 dB quando va tutta
da un lato), **SOLO** e **MUTE**. Il multibanda entra solo se qualche banda non è neutra; altrimenti non tocca il
segnale.

### REPAIR

| Controllo | Funzione |
|---|---|
| Rebalance | Riporta al centro l'immagine coerente, in tre bande. Non corregge dove la banda non è coerente (un basso in antifase, un pad decorrelato). L'ambiente distribuito in modo uguale non sposta il centro; un elemento non correlato forte su un solo lato invece sì. |
| Center Rec | Riporta al centro la parte del side coerente col mid (una sorgente fuori centro); l'ambiente resta. |
| Side Reduce / Side Ceiling | Compressione del side sopra il rapporto S/M scelto. |
| Polarity | Inverte un canale, oppure **Auto**: inverte il destro mentre la correlazione d'ingresso resta sotto −0,5 e la parte sopra 250 Hz lo conferma (un basso in antifase da solo non fa invertire il canale). |
| DELAY ALIGN | Stima il ritardo tra i canali (fino a 5 ms, GCC-PHAT) e lo toglie. |

### SHAPER

Focus (mid su e side giù nelle presenze, o il contrario), Side Tilt (side più brillante o più scuro attorno a
1 kHz), Depth (un primo schema decorrelato nel side: impressione di profondità, sicura in mono), Position (sposta il
centro mantenendo la larghezza attorno). È modellazione convenzionale: nessuna scena 3D.

### DOUBLER (ZVDA) e VOICES

Fino a 8 voci per strumenti e voci: ognuna con ritardo, pan, livello e detune propri (pagina VOICES), più variazione
naturale casuale ma ripetibile (Drift) di tempo, micro-intonazione e livello. Mix, Spread, Detune e Delay scalano i
valori delle voci. Mod Rate / Mod Depth aggiungono un vibrato periodico (spento di default: un LFO periodico suona da
chorus). HPF lascia il basso all'originale; Attack Keep abbassa i doppi sugli attacchi così l'originale guida; Seed
cambia la variazione (stesso seme, stessi doppi). Ritardi di default ≥ 10 ms: sotto, una copia suona come pettine o
flanger. Il detune ogni tanto deve saltare indietro nel tempo: il motore 0.2 lo fa dove la forma d'onda continua, anche
sugli accordi, e con quel motore tutti i controlli si possono muovere durante l'ascolto senza click.

### VOICE DOUBLER (ZVPI)

Esecuzioni vocali secondarie da una sola ripresa: il plug-in segue l'altezza della voce e ogni doppio canta le stesse
note sbagliandole a modo suo. **Style** sceglie un profilo (15).

| Controllo | Che cosa varia (50 % = la quantità dello stile) |
|---|---|
| Notes | Da una nota cantata alla successiva: intonazione, attacco, tempo, livello. A 0 % ogni frase ha un solo scarto. |
| Vibrato | Quanto il vibrato di ogni doppio è suo: profondità, fase, velocità. A 0 % è quello della voce guida (un raddoppio più "chorus"), a 100 % sono altri cantanti. Solo motore 0.2. |
| Pitch | Lo scarto per frase e la deriva lenta sulle vocali tenute. |
| Timing | Quanto i doppi arrivano in momenti diversi, per frase e per nota. |
| Timbre | Differenza di timbro tra le voci. |
| Consonants | Abbassa le consonanti nei doppi, in anticipo: niente "s" e "t" doppie. |
| Breaths | Tiene i respiri fuori dai doppi. |
| PHRASE AWARE | Nuova variazione a ogni frase, cambiata nella pausa. |

Intonazione delle copie entro ±50 cents, e su una nota tenuta mai più di pochi battimenti al secondo con la guida;
ritardi ≥ 10 ms. Spread al 100 % = larghezza propria dello stile. Sono variazioni simulate, non una seconda ripresa
vera.

### MOTION

Auto-pan, LFO di larghezza, rotazione, tremolo stereo. Libero (Rate) o a tempo (SYNC + Division). Forme con angoli
ammorbiditi (niente click). Tremolo e auto-pan abbassano il livello medio, anche in mono.

### GLOBAL

| Controllo | Funzione |
|---|---|
| Input | L/R, oppure M/S: il canale sinistro porta M, il destro S (microfoni M/S), decodificati con L = (M+S)/√2, R = (M−S)/√2. |
| Output | L/R, oppure M/S codificato (M a sinistra, S a destra). |
| SWAP L/R | Scambia i canali all'ingresso. |
| Bass Mono | **Cut**: toglie il side sotto Mono Below; il fold-down mono resta identico. **Fold**: ripiega la banda bassa nel centro conservando l'energia; se il basso è in antifase (side più forte del mid di 3 dB per 0,4 s) prende il side: un basso che Cut cancellerebbe torna nel mono. |
| SAFETY CLIP / Ceiling | Clip morbido verso il ceiling (lineare fino a 1,5 dB sotto), latenza zero. Protezione, non un limiter da mastering. |
| ASCE | **Assist**: suggerimenti da applicare. **Auto**: i difetti rilevati si correggono da soli finché durano (Fold dei bassi, guardiano, polarità, ribilanciamento, soffitto del side) e si sommano alle tue impostazioni senza indebolirle. |
| Doubling | Motore dei due doubler. **Engine 0.2**: giunzioni in fase, doppi vocali con note e vibrato propri. **Engine 0.1**: il suono della prima versione. Le sessioni e i preset salvati con la 0.1 si aprono con il motore 0.1 e suonano identici; scegli 0.2 per aggiornarli. Cambiarlo durante l'ascolto dissolve i doppi in 30 ms. |
| RESET LUFS | Riparte con la loudness integrata (ingresso e uscita). |

Input, Output, SWAP, SAFETY CLIP e Ceiling non sono salvati nei preset (dipendono dal collegamento e dalla
protezione della sessione); undo e A/B non toccano Input, Output e SWAP.

## 4. Flussi di lavoro

- **Allargare una voce mono senza rovinare il mono.** Width Mode *Spectral* o *Decorrelate*, Width 130–170 %, Trans
  Guard 50–100 %. Controlla MONITOR > Mono: deve suonare come il bypass.
- **Raddoppiare una voce.** VOICE DOUBLER acceso, stile *Natural Double*, Mix 40–50 %, Consonants ≥ 60 %. Usa AUTO
  GAIN per confrontare. Se i doppi suonano "chorus", alza Vibrato e Notes; se scappano troppo, passa a *Tight Double* o
  abbassa Timing.
- **Mastering.** Mono Below 80–120 Hz, Width 105–120 % Spectral, Integrity 50 % con Corr Floor 0,1–0,2. Guarda il
  *mono gap* nel report: non deve peggiorare rispetto all'ingresso.
- **Riparare una registrazione.** ASCE *Auto*, oppure guarda le rilevazioni nel report e applica i suggerimenti.
  Canale invertito: Polarity Auto; due microfoni sfasati: DELAY ALIGN; immagine storta: Rebalance; basso largo o in
  antifase: Mono Below 120 Hz con *Fold*.
- **Microfono M/S.** GLOBAL > Input *M/S*, poi Width per la larghezza della ripresa.

## 5. Preset

215 preset di fabbrica in 10 categorie (Vocal Imaging, Voice Doubling, Backing Vocals, Instrument Imaging, Stereo
Repair, Mastering, Creative Stereo, Doubling & Ensemble, Utility, Genre). Ognuno dichiara sorgente, risultato
atteso, intensità, limiti e come confrontarlo a parità di livello; ognuno è stato verificato in modo oggettivo
(`docs/validation/PRESETS.md`), e i preset di riparazione anche sul difetto che correggono. I preset utente sono file
JSON leggibili; il menu `...` importa ed esporta anche pacchetti `.zgbundle`.

## 6. Latenza e CPU

Latenza zero in ogni modalità e configurazione: il plug-in non dichiara ritardo all'host. Il costo di CPU dipende dai
moduli accesi e dalla qualità: tabella in `docs/benchmarks/CPU.md`.

## 7. Limiti noti

- Nessun test d'ascolto alla cieca è ancora stato fatto; i confronti con altri prodotti sono misure oggettive
  (`docs/benchmarks/COMPETITIVE.md`), non giudizi d'ascolto.
- Decorrelate e Spectral lasciano il fold-down mono identico, ma ogni canale preso da solo è colorato (il compromesso
  di ogni decorrelatore, documentato da Gerzon): con larghezze estreme può sentirsi un suono "phasey".
- Haas cambia sempre il fold-down mono.
- Rebalance non distingue un elemento non correlato forte su un solo lato da un'immagine spostata.
- I doppi sono simulati: passaggi molto veloci si impastano. Il Voice Doubler segue una voce sola (da 65 Hz a 1 kHz di
  fondamentale): su un coro o un accordo usa il DOUBLER.
- Crossover a fase minima (compensati); nessuna fase lineare, nessun lookahead: è il prezzo della latenza zero.
