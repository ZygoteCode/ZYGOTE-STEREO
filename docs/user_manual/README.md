# ZYGOTE STEREO — Manuale d'uso

Versione 0.4. Plug-in VST3 per Windows x64: un assistente che prova le impostazioni sul tuo suono, imaging stereo, riparazione
dell'immagine, modellazione del campo, doppi strumentali e vocali, movimento, analisi. **Latenza zero**, salvo che tu accenda uno dei tre stadi della pagina
LOOKAHEAD. Con tutti i controlli a riposo l'uscita è identica bit per bit all'ingresso.

> Il principio: non allargare per allargare. Prima si misura il campo stereo, poi si interviene, e il risultato
> (ingresso contro uscita) resta sempre visibile.

## 1. Installazione

1. Scarica `ZYGOTE-STEREO-v0.4.0-windows-x64-VST3.zip` dalla pagina delle release.
2. Copia la cartella `ZYGOTE STEREO.vst3` in `C:\Program Files\Common Files\VST3\` (servono i diritti di
   amministratore).
3. Fai rileggere i plug-in all'host. Configurazioni: stereo → stereo, mono → stereo (una sorgente mono allargata o
   raddoppiata), mono → mono (elaborata come coppia stereo e ripiegata in mono).

**Sessioni e preset delle versioni precedenti** suonano come prima, campione per campione: si aprono con il motore della versione
che li ha salvati (GLOBAL > *Engine*). Per portarli alla 0.3 scegli *Engine 0.3*. La 0.4 non cambia il suono: usa lo stesso motore
della 0.3.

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
| Monitor | Ascolto: Stereo, Mono (fold-down), Mid, Side, Left, Right, Delta (quello che il plug-in aggiunge o toglie), Mono Delta. In fondo due altoparlanti: **Phone** (mono, niente bassi) e **Club** (un solo segnale ai subwoofer sotto 100 Hz, stereo sopra). Non salvato nei preset. |
| BYPASS | Esclusione senza click (20 ms). Con GLOBAL > MATCHED BYPASS il segnale escluso suona alto quanto quello elaborato. |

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
  true peak d'uscita; latenza, auto gain, limiter; cosa stanno facendo guardiano (banda per banda se è acceso GUARD PER
  BAND), bass mono (anche *fold*), riparazione e allineamento di fase, clip di sicurezza e ASCE Auto; rilevazioni attive con la loro confidenza. Nessun "punteggio" inventato.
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
| AUTO GAIN | Tiene l'uscita forte quanto l'ingresso (loudness come nei meter LUFS, 3 s), per confrontare a parità di volume. |

## 3. Le pagine

Ogni pagina di un modulo ha il suo interruttore nel titolo; spento, il modulo non elabora e non costa CPU.

### ASSISTANT

Ascolta il tuo suono, prova impostazioni con il vero motore, ne propone **due a pari volume** con le misure accanto e impara quale ti piace. Muove
soltanto i controlli del plug-in, e solo quando chiedi di sentire. Non è una rete neurale e niente esce dal tuo computer.

**In breve**

1. Fai partire il ritornello (la parte più larga e più forte) e premi **LISTEN**. Dopo 10 s puoi premere **PROPOSE NOW**; a 30 s va avanti da solo.
   Le pause non contano.
2. Dopo qualche secondo compaiono tre riquadri: **BEFORE** (com'era), **1** e **2**. Cliccali mentre la musica va: suonano tutti alla stessa loudness.
3. Premi **KEEP** su quella che preferisci. Ctrl+Z riporta com'era prima, in un passo solo.

| Controllo | Funzione |
|---|---|
| IT IS | Che cosa suona: voce, strumento, batteria, mix. *Auto* lo decide da ciò che sente e lo scrive in alto: se sbaglia, correggilo e la ricerca riparte sullo stesso pezzo. Da qui dipendono i limiti e i mezzi. |
| I WANT IT | **Wider**: più largo, fin dove permettono i limiti. **More solid**: più fermo, regge in mono. **Only what is wrong**: corregge solo ciò che si misura come difetto (canale capovolto, fase, centro spostato, bassi larghi, bande instabili). **Like another track**: la larghezza di un tuo brano, banda per banda. |
| CHOOSE FILE… | Il brano da imitare (WAV, AIFF, FLAC, Ogg, MP3, WMA). Puoi anche trascinarlo sulla pagina. Viene solo letto; nella sessione restano 24 numeri. |
| Riquadri | Larghezza prima e dopo; **In mono**: quanto si perde nel fold-down, nei 3 secondi peggiori, e il limite; colore; side negli attacchi; picco. Le barre sono la larghezza per banda, la tacca bianca è l'ingresso. Sotto, che cosa è stato mosso. Il segno di spunta dice che l'hai ascoltata. |
| KEEP | Quella proposta resta. Se le hai ascoltate entrambe, l'assistente ricorda la scelta. |
| BETTER: NEXT | Questa è la migliore delle due: resta, e l'altra viene sostituita da una nuova. Fino a dieci giri. |
| Mappa | A sinistra *com'era*, a destra *fino ai limiti*; in verticale il carattere (per una voce: *CLEAN* o *DOUBLED*). Trascina 1 o 2 dove vuoi: ogni punto rispetta i limiti ed è a pari volume. La nuvola viola è dove le tue scelte dicono che ti piacerà. |
| YOUR TASTE / FORGET | Quante scelte hai fatto finora, e come cancellarle. Stanno in `Documenti\ZYGOTE STEREO\Assistant taste.json`: posti sulla mappa, niente audio. |
| WATCH | Si accende con KEEP. Mentre il brano va, anche a finestra chiusa, controlla che il fold-down mono non perda più di quanto promesso, e ti dice **a che punto del brano** succede. **HEAR THIS TOO**: suona quel passaggio e premi, viene aggiunto a ciò che era stato ascoltato (in una sessione riaperta la registrazione non c'è più: il pulsante dice *HEAR THIS* e cerca solo su quel passaggio). **OK**: ho capito, ricomincia a contare. Avvisa soltanto, non corregge. |

**Che cosa garantisce.** Sul pezzo ascoltato, che nessun limite è superato: è misurato, non previsto. Sul resto del brano non può: per questo c'è WATCH. Se
il suono è già ai limiti, o non c'è niente di sbagliato, lo dice e non propone nulla. Non può sapere che cosa è bello: per quello ci sei tu.

Le proposte rimettono a riposo ciò che non serve e lasciano stare guadagno d'ingresso, qualità, Linear Phase, Limiter, Safety Clip e monitor. Non aggiungono
latenza (se hai acceso LINEAR PHASE, anche i crossover che usano sono a fase lineare, con i loro 48 ms).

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
| Trans Guard | Decorrelate e Spectral: chiude la copia decorrelata un attimo prima di ogni attacco, che così resta secco e al centro; la larghezza va al suono sostenuto. Default 50 %. |
| Bands | Numero di bande dell'imager multibanda (pagina BANDS). |

### BANDS e PAN / SOLO

Fino a 8 bande, divise da crossover Linkwitz-Riley con compensazione di fase (le bande sommano piatte entro
0,02 dB), oppure a fase lineare (pagina LOOKAHEAD). Per banda: **W** larghezza, **M** guadagno del mid, **S** guadagno del side, **Pan** posizione della banda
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
| PHASE ALIGN | Per due microfoni, o una presa diretta e il suo amplificatore: trova ritardo, polarità e rotazioni di fase tra i canali e le annulla, senza cambiare il timbro di nessuno dei due. Vuole qualche secondo di suono. Se i canali non hanno nulla in comune non fa niente. Sostituisce DELAY ALIGN. |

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
flanger. **Vanish** toglie i doppi dal fold-down mono: al 100 % in mono resta solo l'originale, senza filtro a pettine, e in stereo i
doppi stanno ai lati qualunque sia il loro pan. Il detune ogni tanto deve saltare indietro nel tempo: dal motore 0.2 lo fa dove
la forma d'onda continua, anche sugli accordi, e tutti i controlli si possono muovere durante l'ascolto senza click.

### VOICE DOUBLER (ZVPI)

Esecuzioni vocali secondarie da una sola ripresa: il plug-in segue l'altezza della voce e ogni doppio canta le stesse
note sbagliandole a modo suo. **Style** sceglie un profilo (15).

| Controllo | Che cosa varia (50 % = la quantità dello stile) |
|---|---|
| Notes | Da una nota cantata alla successiva: intonazione, attacco, tempo, livello. A 0 % ogni frase ha un solo scarto. |
| Vibrato | Quanto il vibrato di ogni doppio è suo: profondità, fase, velocità. A 0 % è quello della voce guida (un raddoppio più "chorus"), a 100 % sono altri cantanti. Non con il motore dei doppi 0.1. |
| Pitch | Lo scarto per frase e la deriva lenta sulle vocali tenute. |
| Timing | Quanto i doppi arrivano in momenti diversi, per frase e per nota. |
| Timbre | Differenza di timbro tra le voci. |
| Consonants | Abbassa le consonanti nei doppi, in anticipo: niente "s" e "t" doppie. |
| Breaths | Tiene i respiri fuori dai doppi. |
| PHRASE AWARE | Nuova variazione a ogni frase, cambiata nella pausa. |
| Vanish | Quanto i doppi escono dal mono: al 100 % in mono si sente solo la voce guida, intatta. |

Intonazione delle copie entro pochi cents dalla nota, con movimenti propri (vibrato, tremolio) fino a 90 cents per istanti; su una
nota tenuta mai più di pochi battimenti al secondo con la guida;
ritardi ≥ 10 ms. Spread al 100 % = larghezza propria dello stile. Sono variazioni simulate, non una seconda ripresa
vera.

### MOTION

Auto-pan, LFO di larghezza, rotazione, tremolo stereo. Libero (Rate) o a tempo (SYNC + Division). Forme con angoli
ammorbiditi (niente click). Tremolo e auto-pan abbassano il livello medio, anche in mono.

### LOOKAHEAD

Gli unici stadi che hanno bisogno di sentire in anticipo, e quindi gli unici con **latenza**: a destra quanto costa in tutto ciò che
hai acceso. L'host lo sa e riallinea le tracce. Meglio accenderli e spegnerli a riproduzione ferma.

| Controllo | Funzione | Latenza a 48 kHz |
|---|---|---|
| LINEAR PHASE | Crossover delle bande e del bass mono senza rotazione di fase. Più trasparente su un mix; su attacchi secchi molto elaborati può sentirsi un'anticipazione. | 48 ms ciascuno |
| CENTER EXTRACT | Separa ciò che i due canali hanno in comune da tutto il resto: **Center** e **Sides** ne regolano i livelli (tutto a sinistra: spento), **Focus** quanto è severa la separazione (50 % è il valore misurato migliore). Alza o abbassa la voce di un mix finito, o la toglie. | 21 ms (11 in Eco e Low Latency) |
| LIMITER | Tiene il true peak d'uscita sotto **Ceiling**, con un guadagno solo per i due canali; **Release** è il tempo di ritorno. | 2 ms |

LINEAR PHASE e LIMITER non sono salvati nei preset; l'estrazione del centro sì.

### GLOBAL

| Controllo | Funzione |
|---|---|
| Input | L/R, oppure M/S: il canale sinistro porta M, il destro S (microfoni M/S), decodificati con L = (M+S)/√2, R = (M−S)/√2. |
| Output | L/R, oppure M/S codificato (M a sinistra, S a destra). |
| SWAP L/R | Scambia i canali all'ingresso. |
| Bass Mono | **Cut**: toglie il side sotto Mono Below; il fold-down mono resta identico. **Fold**: ripiega la banda bassa nel centro conservando l'energia; se il basso è in antifase (side più forte del mid di 3 dB per 0,4 s) prende il side: un basso che Cut cancellerebbe torna nel mono. |
| Slope | Pendenza del crossover del bass mono: 12, 24 o 48 dB per ottava. |
| GUARD PER BAND | Il guardiano d'integrità lavora in sei bande: dove una banda si perderebbe in mono il side scende lì e solo lì. |
| MATCHED BYPASS | In BYPASS il segnale originale suona alto quanto quello elaborato: si confronta il suono, non il volume. |
| SAFETY CLIP / Clip Ceiling | Clip morbido verso il ceiling (lineare fino a 1,5 dB sotto), latenza zero. Per i true peak c'è il LIMITER (pagina LOOKAHEAD). |
| ASCE | **Assist**: suggerimenti da applicare. **Auto**: i difetti rilevati si correggono da soli finché durano (Fold dei bassi, guardiano, polarità, ribilanciamento, soffitto del side) e si sommano alle tue impostazioni senza indebolirle. |
| Engine | Quale versione dell'elaborazione suona. **0.3**: allargamento meno colorato e con attacchi secchi, crossover che si accendono senza buchi, doppi vocali con un movimento proprio, Shaper senza sfasamento. **0.2**: per ciò che è stato salvato con la 0.1 o la 0.2, che si apre così e suona identico. |
| Doubling | Solo con Engine 0.2: il suono dei suoi due doubler. **Engine 0.1** per ciò che è stato salvato con la prima versione. |
| RESET LUFS | Riparte con la loudness integrata (ingresso e uscita). |

Input, Output, SWAP, MATCHED BYPASS, SAFETY CLIP e Clip Ceiling non sono salvati nei preset (dipendono dal collegamento,
dall'ascolto e dalla protezione della sessione); undo e A/B non toccano Input, Output, SWAP e MATCHED BYPASS.

## 4. Flussi di lavoro

- **Non sai da dove cominciare.** ASSISTANT > LISTEN sul ritornello, ascolta 1 e 2, KEEP. Poi rifinisci a mano: ogni controllo è al suo posto.
- **Portare un mix alla larghezza di un disco che ti piace.** ASSISTANT > *Like another track*, scegli il file, LISTEN. Il punto più in alto sulla mappa lavora
  banda per banda.
- **Allargare una voce mono senza rovinare il mono.** Width Mode *Spectral* o *Decorrelate*, Width 130–170 %, Trans
  Guard 50–100 %. Controlla MONITOR > Mono: deve suonare come il bypass.
- **Raddoppiare una voce.** VOICE DOUBLER acceso, stile *Natural Double*, Mix 40–50 %, Consonants ≥ 60 %. Usa AUTO
  GAIN per confrontare. Se i doppi suonano "chorus", alza Vibrato e Notes; se scappano troppo, passa a *Tight Double* o
  abbassa Timing. Per radio, telefoni e club: Vanish al 100 %, e in mono resta la voce da sola.
- **La voce di un mix finito è troppo bassa.** LOOKAHEAD > CENTER EXTRACT, Center +2 o +3 dB. Preset *Lead Lift*.
- **Mastering.** Mono Below 80–120 Hz, Width 105–120 % Spectral, Integrity 50 % con Corr Floor 0,1–0,2 e GUARD PER BAND. Guarda il
  *mono gap* nel report: non deve peggiorare rispetto all'ingresso. Ascolta MONITOR > Phone e Club. LIMITER a −1 dBTP in fondo.
- **Riparare una registrazione.** ASSISTANT > *Only what is wrong*: trova i difetti, li corregge e dimostra di quanto. Oppure ASCE *Auto*, o guarda le rilevazioni nel report e applica i suggerimenti.
  Canale invertito: Polarity Auto; due microfoni sfasati: PHASE ALIGN; immagine storta: Rebalance; basso largo o in
  antifase: Mono Below 120 Hz con *Fold*.
- **Microfono M/S.** GLOBAL > Input *M/S*, poi Width per la larghezza della ripresa.

## 5. Preset

229 preset di fabbrica in 10 categorie (Vocal Imaging, Voice Doubling, Backing Vocals, Instrument Imaging, Stereo
Repair, Mastering, Creative Stereo, Doubling & Ensemble, Utility, Genre). Ognuno dichiara sorgente, risultato
atteso, intensità, limiti e come confrontarlo a parità di livello; ognuno è stato verificato in modo oggettivo
(`docs/validation/PRESETS.md`), e i preset di riparazione anche sul difetto che correggono. I preset utente sono file
JSON leggibili; il menu `...` importa ed esporta anche pacchetti `.zgbundle`.

## 6. Latenza e CPU

Latenza zero, salvo gli stadi della pagina LOOKAHEAD: allora il plug-in dichiara all'host esattamente quanto ritarda, e anche il
segnale in bypass e il secco del Mix restano allineati. Il costo di CPU dipende dai moduli accesi e dalla qualità: tabelle in
`docs/benchmarks/CPU.md`.

L'assistente cerca per uno o pochi secondi in thread suoi, usando solo i core liberi: se il computer è occupato ne usa uno e ci mette di più. Mentre ascolta, cerca o controlla, il suono resta identico.

## 7. Limiti noti

- L'assistente giudica con misure: garantisce i limiti sul pezzo che ha ascoltato, non che la proposta piaccia. L'ascolto alla cieca è ancora da fare.
- Nessun test d'ascolto alla cieca è ancora stato fatto; i confronti con altri prodotti sono misure oggettive
  (`docs/benchmarks/COMPETITIVE.md`), non giudizi d'ascolto.
- Decorrelate e Spectral lasciano il fold-down mono identico, ma ogni canale preso da solo è colorato (il compromesso
  di ogni decorrelatore, documentato da Gerzon): con larghezze estreme può sentirsi un suono "phasey".
- Haas cambia sempre il fold-down mono.
- Rebalance non distingue un elemento non correlato forte su un solo lato da un'immagine spostata.
- I doppi sono simulati: passaggi molto veloci si impastano. Il Voice Doubler segue una voce sola (da 65 Hz a 1 kHz di
  fondamentale): su un coro o un accordo usa il DOUBLER.
- L'estrazione del centro è una separazione parziale, non uno stem: con impostazioni estreme si sente il lavoro, e ciò che sta al
  centro con la voce la segue.
- Phone e Club sono semplificazioni utili a decidere, non modelli di un apparecchio.
