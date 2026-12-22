# ZYGOTE STEREO: ricerca competitiva su doubler, ADT, micro-pitch, voice doubling e strumenti di analisi stereo

- Documento: `research/competitors/doublers_and_meters.md`
- Data: 2026-12-22
- Stato: ricerca documentale. Nessun prodotto è stato installato, ascoltato o misurato in questa fase.
- Uso previsto: input per le specifiche dei moduli DOUBLER, VOICE DOUBLER e ANALYZER di ZYGOTE STEREO.

## Legenda e metodo

- **[documented](URL)**: fatto tratto dalla fonte linkata (manuale ufficiale, pagina prodotto, documentazione tecnica, recensione o thread di forum). Quando la fonte è un forum o una recensione lo dico nel testo. Quando ho potuto leggere solo l'estratto restituito dal motore di ricerca (pagina bloccata con errore 403 o 429) lo segnalo con *(estratto)*.
- **[technical inference]**: deduzione tecnica mia, ricavata da principi DSP noti o dai fatti documentati. Non è una dichiarazione del produttore.
- **[hypothesis]**: ipotesi o proposta per ZYGOTE, da verificare con misure e ascolti.
- Un'etichetta in fondo a un punto elenco vale per tutto il punto. Quando un punto mescola fatti e deduzioni, le etichette sono separate.
- Nessun dettaglio proprietario è stato inventato. Dove una fonte tace (algoritmo, latenza, range) lo scrivo esplicitamente.
- Manuali letti per intero: Waves Doubler, Waves Reel ADT e Waves PAZ (CDN ufficiale Waves); Soundtoys MicroShift v5, Soundtoys EchoBoy v5 ed Eventide MicroPitch (PDF ufficiali distribuiti dal rivenditore Gear4music); Voxengo Correlometer e Voxengo SPAN; ITU-R BS.1770-5.
- Le citazioni testuali sono evitate: il contenuto è parafrasato e i nomi dei parametri restano in originale.

---

## 0. Sintesi esecutiva

1. I doubler real-time si dividono in tre famiglie tecniche: delay modulato o emulazione nastro (Reel ADT, Wobble di EchoBoy), micro pitch-shift più delay (H3000, MicroShift, MicroPitch, Waves Doubler, Detune di ValhallaDelay) e variazione "humanize" di pitch, timing e timbro (Antares Duo, Harmony Engine, Sonnox VoxDoubler, iZotope Vocal Doubler, Nectar 4 Voices). Gli strumenti che lavorano su take reali o su cloni analizzati (Revoice Pro, VocAlign Ultra, Waves Sync Vx) usano cattura o ARA, non un insert a latenza fissa. [technical inference] (classificazione mia, costruita sulle schede del §2)
2. La compatibilità mono è il difetto ricorrente. Recensori e utenti segnalano phasing, flanging o suono "chorusy" al fold-down [documented](https://en.audiofanzine.com/pitch-shifter-time-stretcher/soundtoys/microshift/editorial/reviews/depth-of-voice.html) [documented](https://www.kvraudio.com/forum/viewtopic.php?p=8564723). Reel ADT ha un Monitor mono proprio per controllare il phasing [documented](https://assets.wavescdn.com/pdf/plugins/reel-adt.pdf). Nessun doubler consultato misura o visualizza il danno al fold-down. [technical inference]
3. La latenza è dichiarata raramente. Waves Doubler la dichiara (7 ms con Range 80 Hz, 24 ms con Range 20 Hz) ma con un'incoerenza interna (14 ms in un'altra sezione) [documented](https://assets.wavescdn.com/pdf/plugins/doubler-1.pdf). Reel ADT spiega che usa latenza per anticipare l'ADT senza quantificarla [documented](https://assets.wavescdn.com/pdf/plugins/reel-adt.pdf). OVox dichiara 0 o 128 campioni [documented](https://www.waves.com/plugins/ovox-vocal-resynthesis). Le altre fonti consultate tacciono.
4. La "naturalezza" dei doppi è descritta solo a parole. Nessun produttore pubblica unità assolute e distribuzioni delle variazioni (deviazione standard in cents, ritardi in ms, periodicità della modulazione). MicroShift esprime Detune e Delay in percentuale rispetto allo stile [documented](https://r2.gear4music.com/media/69/699235/download_699235.pdf). [technical inference]
5. Esiste un'ancora percettiva numerica: secondo citazioni secondarie di Ternström (1993), una dispersione di pitch di 0–5 cents (deviazione standard) è preferita e circa 14 cents è il limite di tolleranza. [documented](https://doi.org/10.1016/S0892-1997(05)80342-X) *(numeri da fonti secondarie)*
6. Tra gli analizzatori esistono correlazione multibanda (Voxengo Correlometer da 4 a 64 bande, MAAT 2BC multiCORR a 31 bande, NUGEN Visualizer "correlation by frequency"), panorama per frequenza (Steinberg SuperVision Multipanorama) e display polari (iZotope, Waves PAZ). Nessuno degli strumenti consultati unisce correlazione per banda, perdita di loudness al fold-down e diagnosi specifica di un doppio (ritardo, differenza di pitch, consonanti). [technical inference] (dalle schede del §3)
7. ITU-R BS.1770, base di EBU R128, somma i canali come potenze ed è per costruzione indipendente da fase e correlazione tra i canali: un loudness meter stereo non vede le cancellazioni mono. [documented](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1770-5-202311-I!!PDF-E.pdf)
8. I tempi di integrazione della correlazione non sono uniformi: circa 600 ms secondo Sound On Sound, 500 ms in Voxengo SPAN, regolabili e definiti con precisione in Correlometer, non dichiarati altrove. [documented](https://www.soundonsound.com/sound-advice/q-what-are-my-phase-correlation-meters-telling-me) [documented](https://www.voxengo.com/files/userguides/VoxengoSPAN_en.pdf/getbyname/Voxengo%20SPAN%20User%20Guide%20en.pdf) [documented](https://www.voxengo.com/files/userguides/VoxengoCorrelometer_en.pdf/getbyname/Voxengo%20Correlometer%20User%20Guide%20en.pdf)

---

## 1. Fondamenti utili alla lettura

### 1.1 Famiglie di tecniche di doubling

| Famiglia | Principio | Prodotti di riferimento | Etichetta |
|---|---|---|---|
| A. ADT a nastro e delay modulato | copia ritardata con ritardo variabile (varispeed, wow, LFO) | Waves Reel ADT; Soundtoys EchoBoy (Wobble) | [documented](https://assets.wavescdn.com/pdf/plugins/reel-adt.pdf) [documented](https://r2.gear4music.com/media/70/702633/download_702633.pdf) |
| B. Micro pitch-shift più delay | copie leggermente stonate (pochi cents) e ritardate, spesso una sopra e una sotto | H3000 (preset #231, #519), AMS DMX 15-80, MicroShift, MicroPitch, Waves Doubler, ValhallaDelay Detune | [documented](https://r2.gear4music.com/media/69/699235/download_699235.pdf) [documented](https://www.eventideaudio.com/plug-ins/micropitch/) |
| C. Doubler "performance-aware" | variazioni di pitch, timing, vibrato e timbro rispetto alla traccia di origine | Antares Duo, Harmony Engine, Revoice Pro Doubler, Sonnox VoxDoubler, iZotope Vocal Doubler, Nectar 4 Voices | [documented](https://www.antarestech.com/products/creative-vocal-effects/duo) [documented](https://soundonsound.com/reviews/synchro-arts-revoice-pro-5) |
| D. Allineamento di take reali | il dub segue timing (e pitch) della guida | VocAlign Ultra, Revoice Pro Match (ex APT), Waves Sync Vx | [documented](https://www.soundonsound.com/reviews/synchro-arts-vocalign-ultra) [documented](https://www.soundonsound.com/reviews/waves-sync-vx) |
| E. Resintesi | estrazione di pitch, ampiezza e formanti e risintesi | Waves OVox | [documented](https://www.waves.com/plugins/ovox-vocal-resynthesis) |
| F. Ricette DAW | catene di plug-in nativi | Logic Pro (ricetta SOS), Cubase 15 (PitchShifter, VariAudio) | [documented](https://www.soundonsound.com/techniques/double-tracking-logic-pro) [documented](https://www.soundonsound.com/techniques/cubase-15-vocal-doubling-techniques) |

### 1.2 Fisica dei difetti più citati

- **Comb filtering al fold-down.** Dry più copia di pari livello ritardata di τ, sommati in mono: `|H(f)| = 2·|cos(π·f·τ)|`, notch a `f_k = (2k+1)/(2τ)`, spaziatura `1/τ`. Con τ = 10 ms i notch cadono a 50, 150, 250 Hz e così via; con τ = 25 ms a 20, 60, 100 Hz. [technical inference]
- **Battimento da detune.** Con rapporto `ρ = 2^(c/1200)` la fase relativa ruota a `|f·(ρ−1)|` Hz: 9 cents a 1 kHz danno circa 5,2 Hz; due voci a +9 e −9 cents distano 18 cents e battono tra loro a circa 10,4 Hz a 1 kHz. In mono i notch scorrono nel tempo e l'ascoltatore percepisce chorus o flanger. [technical inference]
- Il comb che cambia con la velocità al fold-down mono esisteva già nell'ADT a nastro originale. [documented](https://www.soundonsound.com/reviews/waves-reel-adt)
- **"Cycling" da LFO periodico.** Paul White (SOS, aprile 2009) suggerisce offset statici di 4–8 cents (originale verso l'alto, copia verso il basso) per evitare il ciclo udibile della modulazione LFO, oppure una modulazione molto lenta e poco profonda. [documented](https://www.soundonsound.com/techniques/double-tracking-vocals)
- **Consonanti che "flammano".** I finali duri (per esempio una T) nei doppi suonano disordinati. I rimedi sono ammorbidire le consonanti in esecuzione oppure tagliare e allineare parole o sillabe e accorciare le consonanti lunghe. [documented](https://www.soundonsound.com/techniques/double-tracking-vocals) Le esse non allineate tra lead e doppi, soprattutto se panoramicati, fanno suonare il mix trasandato. [documented](https://www.soundonsound.com/techniques/managing-sibilance) *(estratto)*
- **Tempi consigliati per l'ADT: nessun consenso.** Reel ADT consiglia ±10–15 ms [documented](https://assets.wavescdn.com/pdf/plugins/reel-adt.pdf); EchoBoy indica 10–50 ms per chorus e doubling [documented](https://r2.gear4music.com/media/70/702633/download_702633.pdf); la ricetta SOS per Logic usa circa 25 ms [documented](https://www.soundonsound.com/techniques/double-tracking-logic-pro); l'articolo SOS del 2009 propone 80–120 ms per l'ADT finto con delay digitale [documented](https://www.soundonsound.com/techniques/double-tracking-vocals). Il range dipende dal materiale e dal genere: va esposto come scelta percettiva, non come numero magico. [technical inference]
- **Dispersione di pitch tollerata.** Secondo citazioni secondarie dello studio di Ternström (1993) su stimoli sintetici, gli ascoltatori preferiscono 0–5 cents di deviazione standard e tollerano fino a circa 14 cents; nei cori reali la dispersione misurata è tipicamente 20–30 cents. [documented](https://doi.org/10.1016/S0892-1997(05)80342-X) [documented](https://www.frontiersin.org/journals/psychology/articles/10.3389/fpsyg.2023.1220904/pdf) *(estratto; originale non letto)*
- **Perdita al fold-down in funzione della correlazione.** Con canali di pari energia e fold-down `(L+R)/2` riprodotto su entrambi i canali, la variazione di energia (e quindi di loudness BS.1770) vale `ΔL = 10·log10((1+r)/2)`: 0 dB per r = 1, −3,0 dB per r = 0, −6,0 dB per r = −0,5, tende a −∞ per r → −1. [technical inference]
- **Correlazione e M/S.** Con canali di pari energia, `r = (E_M − E_S)/(E_M + E_S)`, con `M = (L+R)/√2` e `S = (L−R)/√2`. [technical inference]

---

## 2. Schede prodotto: doubling, ADT, micro-pitch, voice doubling

Struttura di ogni scheda: approccio e funzioni, parametri, modi, fatti algoritmici documentati, latenza, limiti e lamentele, cosa può fare meglio ZYGOTE.

### 2.1 Waves Doubler (Doubler2 e Doubler4)

Fonte principale: Waves Doubler User Guide, PDF ufficiale.

- **Approccio.** Replica il segnale in ingresso su 2 o 4 voci, ognuna con Gain, Pan, Delay e Tune; si richiama al suono degli harmonizer digitali anni '80, nati per le armonie ma usati soprattutto per il doubling. [documented](https://assets.wavescdn.com/pdf/plugins/doubler-1.pdf)
- **Fatto algoritmico dichiarato.** La differenza rispetto a phaser e flanger è un detune che preserva la durata dell'audio: la decorrelazione nasce dal detune iniziale, che si può poi modulare, e il risultato vuole assomigliare a una seconda take più che a una copia modulata. [documented](https://assets.wavescdn.com/pdf/plugins/doubler-1.pdf)
- **Componenti.** Two-Voice e Four-Voice, in Mono, Mono-to-Stereo e Stereo; i parametri base si possono editare anche dai grafici. [documented](https://assets.wavescdn.com/pdf/plugins/doubler-1.pdf)
- **Parametri per voce.** On/Off; Gain da 0 a −48 dB (default Doubler2 −6/−6 dB, Doubler4 −6/−12/−6/−12 dB); Pan da −45° a +45°; Delay da 0 a 100 ms; Feedback da 0 a 100% (avviso oltre il 25%); Octaver (un'ottava sotto); Detune da −100 a +100 cents (2–12 cents suonano ancora relativamente intonati); Mod Depth da −200 a +200 cents (il segno indica la direzione iniziale, la modulazione oscilla attorno al detune nominale); Mod Rate da 0,1 a 400 Hz (default 1 Hz); Routing degli ingressi stereo (solo componenti stereo). [documented](https://assets.wavescdn.com/pdf/plugins/doubler-1.pdf)
- **Direct e master.** Direct On/Off, Gain, Pan; Align Direct; filtro passa-alto sul feedback da 16 Hz a 21,357 kHz; Range 20 o 80 Hz; Modulation Reset (automatizzabile, per far ripartire in sincronia i modulatori e ottenere lo stesso suono a ogni passaggio); EQ low shelf e high shelf solo sulle voci (+12 / −88 dB, default 101 Hz e 1306 Hz); Master Output da 0 a −24 dB; contatori di picco e indicatore di clip. [documented](https://assets.wavescdn.com/pdf/plugins/doubler-1.pdf)
- **Latenza.** Range definisce la frequenza più bassa detunabile senza artefatti e la latenza intrinseca delle voci: 7 ms a 80 Hz, 24 ms a 20 Hz. Align Direct ritarda il dry per allinearlo alle voci; senza Align il ritardo relativo minimo è limitato da quella latenza. Nella sezione Delay lo stesso manuale indica come minimi 8 ms (80 Hz) e 14 ms (20 Hz): 14 ms contro 24 ms è un'incoerenza interna. [documented](https://assets.wavescdn.com/pdf/plugins/doubler-1.pdf)
- Il legame tra frequenza minima e latenza è coerente con un pitch shifter a finestre di analisi che devono contenere qualche periodo della frequenza più bassa; il metodo concreto non è dichiarato. [technical inference]
- **Limiti e lamentele.** Non ho trovato thread dedicati. In un thread KVR sul doubling naturale un utente riferisce che i plug-in Waves e ADT provati non gli suonavano giusti. [documented](https://www.kvraudio.com/forum/viewtopic.php?p=8564723)
- **Cosa può fare meglio ZYGOTE.**
  - Una sola latenza per modalità, riportata all'host e verificata con test a impulso, senza valori discordanti nella documentazione. [hypothesis]
  - Mostrare in GUI la previsione dei notch e dei battimenti al fold-down calcolata da delay e detune impostati (§1.2), poi confrontarla con la misura reale. [hypothesis]
  - Modulazione non periodica con seed deterministico, oltre a un reset in stile Modulation Reset. [hypothesis]

### 2.2 Waves Abbey Road Reel ADT

Fonti: Reel ADT User Guide (PDF ufficiale), recensione Sound On Sound.

- **Approccio.** Emula il processo ADT inventato ad Abbey Road a metà anni '60 da Ken Townsend: una macchina Source a valvole con due amplificatori d'uscita (testina sync e testina play) e una macchina ADT con varispeed pilotato da un VCO. Variare la velocità del nastro cambia insieme tempo, pitch e timbro; ogni macchina ha il suo wow e flutter e la sua saturazione. Nell'originale l'operatore muoveva il varispeed a mano, perfino parola per parola. [documented](https://assets.wavescdn.com/pdf/plugins/reel-adt.pdf)
- **Display.** Mostra la modulazione complessiva del canale ADT: varispeed, LFO e uno smoothing che modella l'accelerazione fisica del motore. [documented](https://assets.wavescdn.com/pdf/plugins/reel-adt.pdf)
- **Componenti.** Mono, Mono-to-Stereo, Stereo, 2V (seconda modulazione ADT indipendente) e le rispettive versioni Live a bassa latenza. Nelle versioni stereo l'ingresso può essere L, R oppure L+R diviso due. [documented](https://assets.wavescdn.com/pdf/plugins/reel-adt.pdf)
- **Parametri.** ADT Position (ADT prima, attorno o dopo la sorgente); Varispeed con range da ±1 a ±20 ms a passi di 1 ms, modalità Latch o Touch, assegnabile via MIDI; LFO On/Off, Range da ±1 a ±20 ms, forme sine, triangolare, sine inversa, triangolare inversa e random, Rate in Hz oppure in battute (da ¼ a 16) con Sync; per SRC e ADT: Pan 100L–100R, Drive 0–30, Mute, Phase (inversione), Level da +12 dB a −∞ (risoluzione 0,1 dB); uscita normalizzata per gain costante con SRC e ADT panoramicati agli estremi; Monitor mono per valutare il phasing. [documented](https://assets.wavescdn.com/pdf/plugins/reel-adt.pdf)
- **Valori consigliati dal manuale.** ADT statico tra −10 e −15 ms (in anticipo) o tra +10 e +15 ms; LFO random con range 3–8 ms; circa 15 ms è il suono ADT classico; 0–5 ms produce flanging; con fase invertita si ottiene phasing. [documented](https://assets.wavescdn.com/pdf/plugins/reel-adt.pdf)
- **Latenza.** I componenti normali usano latenza per poter anticipare l'ADT; i componenti Live non anticipano e convertono i valori negativi in positivi. Il valore numerico non è dichiarato. [documented](https://assets.wavescdn.com/pdf/plugins/reel-adt.pdf) Per anticipare fino a 20 ms la latenza deve essere almeno pari all'anticipo massimo più l'escursione di modulazione. [technical inference]
- **Limiti e lamentele.** Per SOS l'unico difetto è che non arriva ai phasing e flanging estremi di altri processori; il varispeed funziona in pratica come offset temporale; la forma random è la più realistica; il comb al fold-down mono cambia con la velocità, come nell'originale. [documented](https://www.soundonsound.com/reviews/waves-reel-adt)
- **Cosa può fare meglio ZYGOTE.**
  - Affiancare al monitor mono una misura numerica della perdita al fold-down (ΔLUFS e profondità dei notch per banda). [hypothesis]
  - Riprodurre l'idea documentata del trattamento parola per parola con una modulazione segmentata su frasi e sillabe invece di un LFO continuo. [hypothesis]
  - Dichiarare la latenza di ciascuna modalità (con anticipo e live). [hypothesis]

### 2.3 Soundtoys MicroShift (e Little MicroShift)

Fonti: MicroShift User's Guide v5 (2015), pagina prodotto (versione 5.5), recensioni Sound On Sound e Audiofanzine, Gearspace *(estratto)*.

- **Approccio.** Widening classico tramite micro pitch-shift e delay tempo-variante; il trucco di base è qualche cents in su a sinistra, qualche cents in giù a destra e un po' di delay. Il prodotto emula anche la saturazione e il de-glitching dell'hardware. [documented](https://r2.gear4music.com/media/69/699235/download_699235.pdf) [documented](https://www.soundtoys.com/product/microshift/)
- **Stili.** I: modellato sul preset #231 dell'H3000 (delay e variazione di pitch replicati, saturazione analogica emulata). II: preset #519 dell'H3000, con un altro algoritmo di pitch-shift, diversa variazione di delay e diversa risposta in frequenza. III: un'impostazione dell'AMS/Neve DMX 15-80, con variazione di delay più ampia, saturazione diversa e de-glitching più duro. [documented](https://r2.gear4music.com/media/69/699235/download_699235.pdf)
- **Controlli.** Mix (100% wet dà il suono più chiaro e largo; mescolando il dry si va verso il chorus); Detune e Delay in percentuale (50% dimezza, 200% raddoppia) perché la variazione di ogni stile è continua; Focus: punto di crossover di un filtro a due bande, con effetto solo sulla banda alta, da 20 Hz (default) a 10 kHz. [documented](https://r2.gear4music.com/media/69/699235/download_699235.pdf)
- **Little MicroShift.** Solo i tre stili e il mix, senza Delay, Detune e Focus. [documented](https://www.soundonsound.com/reviews/soundtoys-microshift)
- **Latenza.** Né la guida né la pagina prodotto la dichiarano. [documented](https://r2.gear4music.com/media/69/699235/download_699235.pdf)
- **Limiti e lamentele.**
  - Audiofanzine invita a fare attenzione alla compatibilità mono; su chitarra acustica con Focus a 20 Hz l'immagine diventa impastata, e alzare Focus a 200 Hz risolve; sul basso consiglia 120 Hz; CPU circa 0,8% su un Core i7 a 2 GHz; non c'è un bypass interno. [documented](https://en.audiofanzine.com/pitch-shifter-time-stretcher/soundtoys/microshift/editorial/reviews/depth-of-voice.html)
  - Su Gearspace utenti riferiscono che al 100% wet l'effetto non regge il mono, con flanging e phasing, e che senza lo stereo risulta fangoso e chorusy. [documented](https://gearspace.com/threads/soundtoys-microshift.907943/) *(estratto)*
  - Detune e Delay in percentuale, senza unità assolute, impediscono di sapere quanti cents o ms si stanno applicando e di confrontare stili e sessioni. [technical inference]
- **Cosa può fare meglio ZYGOTE.**
  - Unità assolute (cents, ms) e visualizzazione della variazione effettiva istante per istante. [hypothesis]
  - Un Focus con crossover a fase compensata e misura della correlazione sotto il crossover. [hypothesis]
  - Una guardia mono opzionale che limita il livello del doppio o lo sposta nel Side quando la perdita al fold-down supera una soglia scelta dall'utente. [hypothesis]

### 2.4 Soundtoys EchoBoy (usi per il doubling)

Fonte: EchoBoy User's Guide v5.

- **Tempi.** Da 0 a 10 ms flanging; da 10 a 50 ms chorus e doubling; da 100 a 200 ms slapback. [documented](https://r2.gear4music.com/media/70/702633/download_702633.pdf)
- **Immagine stereo.** In Single Echo, Width oltre la posizione delle ore 3 usa informazione fuori fase (spazio pseudo-super-stereo). L/R Offset arriva a 25 ms (default 8 ms): valori piccoli danno un feel più stretto ma possono introdurre phasing, valori grandi meno phasing e un feel più sciolto. [documented](https://r2.gear4music.com/media/70/702633/download_702633.pdf)
- **Wobble.** Effetto varispeed simile al wow dei nastri, con forme Triangle, Sine, Square, Random Walk e Random S/H; Sync stabilisce se le modulazioni dei vari percorsi d'eco sono allineate; due interruttori scelgono se modulare il feedback, l'uscita o entrambi. [documented](https://r2.gear4music.com/media/70/702633/download_702633.pdf)
- **Modi.** Single, Dual (true stereo con ingresso stereo), Ping-Pong (ingresso sempre mono), Rhythm. [documented](https://r2.gear4music.com/media/70/702633/download_702633.pdf)
- **Latenza.** Non dichiarata nelle sezioni consultate. [documented](https://r2.gear4music.com/media/70/702633/download_702633.pdf)
- **Limiti.** Il manuale stesso segnala phasing con offset piccoli e contenuto fuori fase con Width alta: sono rischi diretti per il fold-down. [documented](https://r2.gear4music.com/media/70/702633/download_702633.pdf) [technical inference]
- **Cosa può fare meglio ZYGOTE.** Il Random Walk lento a bassa profondità è un buon riferimento per la famiglia A. ZYGOTE può aggiungere un indicatore della quota di energia anti-fase generata e un vincolo di compatibilità mono attivabile. [hypothesis]

### 2.5 Eventide H3000 Factory (ed eredità H910, H949, Dual H910)

- **H3000 Factory.** Ricrea algoritmi chiave dell'H3000 Ultra-Harmonizer con un'interfaccia modulare fino a 18 blocchi: coppie di delay, pitch shifter, filtri, mixer e VCA, più LFO, inviluppi e un function generator a 19 forme. Più di 450 preset, di cui oltre 100 originali dell'H3000. Esiste una versione Mk II. [documented](https://www.eventideaudio.com/plug-ins/h3000-factory/)
- **Preset Micro Pitch Shift.** Sinistra +9 cents, destra −9 cents, leggero delay a destra. Da solo suona come un doubler stereo; mescolato allarga e ispessisce voce e chitarre. [documented](https://www.mixonline.com/technology/eventide-h3000-factory-plug-in-a-real-world-review)
- **Eredità.** L'H910 (primi anni '70) aveva un clock instabile che faceva derivare il rapporto di pitch e produceva per caso uno spread micropitch. L'H949 introdusse un oscillatore al quarzo e la modulazione a banda laterale singola per le piccole deviazioni di pitch. L'H3000 portò l'effetto in DSP. [documented](https://www.eventideaudio.com/plug-ins/micropitch/) Il plug-in H910 offre glitch opzionali (l'H949 aggiunse il de-glitching); Dual H910 ricrea due unità in parallelo per il doubling con rapporti di pitch opposti e feedback incrociato in modalità Stereo. [documented](https://www.eventideaudio.com/plug-ins/h910-harmonizer/)
- La modulazione a banda laterale singola è uno spostamento di frequenza e non conserva i rapporti armonici; per spostamenti di pochi hertz viene percepita come una lieve stonatura. [technical inference]
- **Latenza.** Non dichiarata nelle pagine consultate. [documented](https://www.eventideaudio.com/plug-ins/h3000-factory/)
- **Limiti.** Nessuna lamentela specifica trovata. Restano i limiti generici del micro-pitch al fold-down (§1.2). [technical inference]
- **Cosa può fare meglio ZYGOTE.** Una modalità "vintage micro-pitch" con derive lente e casuali del rapporto (ispirata al comportamento documentato dell'H910) come sorgente di decorrelazione non periodica, da confrontare per artefatti e stabilità di fase con un pitch-shift convenzionale sotto i 10 cents. [hypothesis]

### 2.6 Eventide MicroPitch (e MicroPitch Immersive)

Fonti: MicroPitch User Guide (2020), pagina prodotto, recensione Sound On Sound.

- **Approccio.** Pitch shifter a due voci ad alta risoluzione con un delay per voce, pensato per vocal doubling, ispessimento e delay; algoritmi portati dal pedale H9. [documented](https://r2.gear4music.com/media/69/698318/download_698318.pdf) [documented](https://www.soundonsound.com/reviews/eventide-micropitch)
- **Parametri.** Mix; Pitch Mix (rapporto tra le voci A e B); Pitch A da unisono a +50 cents; Pitch B da unisono a −50 cents; Delay A e B in ms o in valori di nota (fino a 2 s); Mod Depth da 0 a 2 volte il pitch, attorno al pitch corrente di ogni voce; Mod Rate (velocità relativa); Feedback sui due delay; Tone (filtro sulle voci); Tempo Sync Off, Sync o Manual; In e Out da −60 a +12 dBFS. Controlli di performance: Ribbon (morph tra due impostazioni, segue il MIDI CC1), Active (CC2), Flex (raddoppia lo shift delle due voci finché premuto, CC3), Tap (CC4); MixLock. Funziona Mono-Mono, Mono-Stereo e Stereo-Stereo; tutti i controlli cambiano senza glitch. [documented](https://r2.gear4music.com/media/69/698318/download_698318.pdf) [documented](https://www.eventideaudio.com/plug-ins/micropitch/)
- Secondo SOS il feedback passa attraverso il pitch shifter, da cui le salite e discese di pitch. [documented](https://www.soundonsound.com/reviews/eventide-micropitch)
- **MicroPitch Immersive.** Fino a 16 canali (formati da mono a 9.1.6), detune inclinabile su sinistra/destra, fronte/retro e top/main, crossfeed, loop delay, freeze, EQ per gruppi di altoparlanti, morph tra due impostazioni. [documented](https://www.eventideaudio.com/plug-ins/micropitch-immersive/)
- **Latenza.** Non dichiarata. [documented](https://www.eventideaudio.com/plug-ins/micropitch/)
- **Limiti.** SOS giudica il suono esemplare; i limiti sono il range di ±50 cents (niente intervalli o ottave) e la funzione Flex poco intuitiva. [documented](https://www.soundonsound.com/reviews/eventide-micropitch)
- **Cosa può fare meglio ZYGOTE.** Mostrare come le due voci si sommano al fold-down (in mono battono alla differenza dei rispettivi detune) e proporre detune asimmetrici scelti per ridurre i battimenti udibili nella banda dove c'è più energia. [hypothesis]

### 2.7 Antares (AutoTune) Duo

- **Stato.** Disponibile solo nell'abbonamento AutoTune Unlimited; la pagina prodotto usa ora il marchio AutoTune. [documented](https://www.antarestech.com/products/creative-vocal-effects/duo)
- **Approccio.** Genera automaticamente una parte raddoppiata da una sola traccia; il timbro vocale del doppio è modellabile per somigliare al cantante o a un'altra voce; variazioni programmabili di pitch, timing e profondità del vibrato. [documented](https://www.antarestech.com/products/creative-vocal-effects/duo) Il controllo di timbro è descritto come simile ai controlli Throat di altri plug-in Antares; le impostazioni possono restare fisse o cambiare nel tempo. [documented](https://www.antarestech.com/blog/doubled-vocals-plugin-blog)
- **Parametri.** Sorgente d'ingresso (range vocale o strumento), pitch variation, timing variation, vocal timbre, vibrato; Level e Pan indipendenti per originale e doppio; Stereo Mix. Nessun range numerico pubblicato. [documented](https://www.antarestech.com/blog/pro-tools-users-are-hearing-double-with-duo) [documented](https://www.antarestech.com/products/creative-vocal-effects/duo)
- **Latenza.** Non dichiarata; formati AAX Native, VST3 e AU. [documented](https://www.antarestech.com/products/creative-vocal-effects/duo)
- **Limiti e lamentele.** Non ho trovato test indipendenti recenti sugli artefatti. Una recensione utente del 2010 del vecchio AVOX Duo (prodotto precedente) lo giudica poco realistico, con un tracking non ottimale. [documented](https://en.audiofanzine.com/pitch-shifter-time-stretcher/antares-audio-technology/avox-duo/user_reviews/) Il blog Antares suggerisce di automatizzare i parametri per far entrare e uscire il suono di fase. [documented](https://www.antarestech.com/blog/doubled-vocals-plugin-blog) Questo conferma che il doppio interagisce in fase con il lead quando i due si sommano. [technical inference]
- **Cosa può fare meglio ZYGOTE.** Pubblicare unità e distribuzioni (cents di deviazione standard, ms), separare la variazione sulle vocali da quella sulle consonanti e misurare l'offset di timbro come distanza spettrale. [hypothesis]

### 2.8 Antares (AutoTune) Harmony Engine

- **Funzioni.** Quattro voci armoniche indipendenti, ciascuna con timbro, vibrato, pan e ottava; armonie manuali, suonate via MIDI o generate da accordi; Choir moltiplica ogni armonia per 2, 4, 8 o 16 voci con controlli di timbro, vibrato e spread stereo; Humanize; integrazione con AutoKey. [documented](https://www.antarestech.com/products/creative-vocal-effects/harmony-engine)
- Humanize è un controllo globale che aggiunge lievi variazioni di pitch e timing; Throat è modellato sul tratto vocale e caratterizza ogni voce. [documented](https://www.musicradar.com/reviews/tech/antares-harmony-engine-78547) Copie di terze parti della guida descrivono un Choir fino a 16 voci all'unisono per armonia, ciascuna con proprie variazioni di pitch e timing, e un Throat Length per voce. [documented](https://www.scribd.com/document/657457240/Harmony-Engine-User-Guide) *(estratto)*
- **Latenza.** Non dichiarata. [documented](https://www.antarestech.com/products/creative-vocal-effects/harmony-engine)
- **Limiti.** MusicRadar osserva che le armonie possono suonare artificiali, più virtuali che reali. [documented](https://www.musicradar.com/reviews/tech/antares-harmony-engine-78547)
- **Cosa può fare meglio ZYGOTE.** Per gli ensemble, una dispersione di pitch calibrata in cents (0–14 cents di deviazione standard, §1.2) e asincronie per voce, verificando con lo spettro di modulazione che le voci non battano periodicamente insieme. [hypothesis]

### 2.9 Synchro Arts Revoice Pro 5 (Doubler e Match, ex APT)

- **Doubler.** Crea doppi da tracce vocali o strumentali monofoniche, con controlli di variazione di timing, formanti e vibrato, impostazioni estreme per effetti e un sistema di preset. [documented](https://synchroarts.com/manuals/RevoiceProV5/Manual/HTML/doubler.html) Secondo SOS clona la parte e applica una quantità specificata di casualità a timing, pitch e livello; le modifiche alla guida si propagano a dub e doppi; SmartPitch porta le doppie armonizzate alla nota della guida; nel plug-in ARA2 cattura e creazione dei doppi sono un solo passo. [documented](https://soundonsound.com/reviews/synchro-arts-revoice-pro-5)
- **Canali.** Un ingresso mono produce 1 o 2 canali, uno stereo 1 o 2; Lock Phase applica le stesse impostazioni ai due canali ed è consigliato quando sinistro e destro sono simili; un nuovo canale si genera solo rilanciando il processo. [documented](https://synchroarts.com/manuals/RevoiceProV5/Manual/HTML/adjusting-doubler-settings.html)
- **Storia.** In v3.0 qualità migliorata, una modalità ad alta risoluzione e un offset temporale negativo fino a ±200 ms; in v3.2 range dei formanti da 10 a 15 e automazione dei parametri. [documented](https://www.synchroarts.com/manuals/legacy/RevoiceProV3.3/Manual/Doubler_Process.html) La prima recensione SOS cita come controlli l'aderenza del timing alla guida, lo shift dei formanti e la quantità di vibrato, con uscita mono o stereo. [documented](https://www.soundonsound.com/reviews/synchro-arts-revoice-pro)
- **Match Timing, Pitch e Level (ex APT).** Trasferisce timing, pitch ed energia dalla guida al dub con una Transfer Strength per elemento; se le esecuzioni sono molto diverse compaiono artefatti. [documented](https://www.soundonsound.com/reviews/synchro-arts-revoice-pro)
- **Flusso e latenza.** ARA2 (cattura e render), AU e VST3 (registrazione durante il playback, solo cattura e monitoraggio), AudioSuite. [documented](https://soundonsound.com/reviews/synchro-arts-revoice-pro-5) Non è un doubler real-time a latenza fissa: elabora audio già catturato. [technical inference]
- **Limiti e lamentele.** SOS segnala piccoli bug, un flusso AU/VST3 più lento, un prezzo non da home studio e doppi intermittenti difficili da allineare in v4. [documented](https://soundonsound.com/reviews/synchro-arts-revoice-pro-5) Su Gearspace un utente dice che i doppi hanno qualche artefatto che nel mix con la guida non si sente. [documented](https://gearspace.com/threads/revoice-pro.1040692/) *(estratto)*
- **Cosa può fare meglio ZYGOTE.** Come VST3 real-time ZYGOTE non conosce il futuro del segnale; può però usare un lookahead dichiarato per individuare consonanti e confini di nota. [technical inference] Un ingresso sidechain "guida" può servire a misurare (non a correggere) sincronia e pitch tra una doppia reale e il lead. [hypothesis]

### 2.10 Synchro Arts VocAlign Ultra (e Waves Sync Vx)

- **VocAlign Ultra.** Allinea il timing del Dub alla Guide. Funziona in ARA, come AudioSuite offline e come insert VST3/AU con sidechain dalla guida e cattura in tempo reale. Modalità Basic e Advanced. Parametri: Max Difference (quanta variazione naturale tollerare), Movement limit, Alignment Rules, Match Pitch (fa combaciare la variazione di pitch conservando i centri delle note), trasposizione e formant shift per variare artificialmente gli stack; Sync Points e Protected Areas; display di energia, traccia del pitch e intensità del processing. [documented](https://www.soundonsound.com/reviews/synchro-arts-vocalign-ultra)
- **Limiti.** Ottimo su voce cantata e parlata; su strumenti o materiale polifonico possono servire Sync Points manuali; difetto dichiarato: cattura in tempo reale nelle versioni non ARA2. [documented](https://www.soundonsound.com/reviews/synchro-arts-vocalign-ultra)
- **Waves Sync Vx.** Solo ARA2; fino a 16 tracce mono di cui 4 di riferimento; Time Tightness (default 100%, globale e per traccia si moltiplicano), TimeWarp A e B, Pitch Tightness (Absolute e Absolute Ignore Vibrato), DeNoise sul sidechain di riferimento, trasposizione fino a ±12 semitoni, formant shift. In prova alcuni glitch sono stati risolti passando a TimeWarp B; il limite di 16 tracce è l'unico difetto citato. [documented](https://www.soundonsound.com/reviews/waves-sync-vx)
- **Cosa può fare meglio ZYGOTE.** L'allineamento offline è fuori scopo per un insert real-time. ZYGOTE può offrire un misuratore di sincronia tra doppia reale e lead (ritardo per evento, differenza di pitch in cents, differenza di livello, percentuale di consonanti fuori tolleranza) come diagnosi prima del passaggio a strumenti di allineamento. [hypothesis]

### 2.11 Funzioni native DAW: Logic Pro e Cubase 15

- **Logic Pro.** Nelle fonti consultate non è emerso un modulo ADT dedicato né una funzione chiamata "Studio Double"; va verificato sulla Logic Pro Effects User Guide. [hypothesis] SOS propone una ricetta con plug-in nativi: Direction Mixer con Spread a 0, poi Pitch Shifter dual-mono con +3/+4 cents su un lato e −3/−4 cents sull'altro, circa 25 ms di ritardo su un lato; 100% wet per un doppio agli estremi, oppure un po' di dry per tre voci. [documented](https://www.soundonsound.com/techniques/double-tracking-logic-pro)
- **Cubase 15.** Nuovo PitchShifter (±2 ottave, preset come Lead Thickener e Tape Manipulator); per il doubling 0,1–0,3 semitoni con canali sganciati, uno positivo e uno negativo; il PitchShifter non sposta nel tempo, quindi il doppio resta "tight". In alternativa VariAudio con AudioWarp Quantize morbido (10%) e formant shift. Nessun doubler dedicato. [documented](https://www.soundonsound.com/techniques/cubase-15-vocal-doubling-techniques)
- **Cosa può fare meglio ZYGOTE.** Le ricette DAW non misurano la compatibilità mono e non introducono variazione temporale "umana". [technical inference] ZYGOTE può offrire preset di ricetta con valori assoluti e verifiche automatiche delle metriche del §4.5. [hypothesis]

### 2.12 iZotope Nectar 4 (Voices, Backer, Dimension) e iZotope Vocal Doubler

- **Nectar 4.** Voices genera armonie artificiali sopra o sotto il lead (unisono, ottave, terze e preset di stile), con controlli di tono, correzione del pitch e variazione di pitch e timing, un mixer per posizione stereo e livello e un ingresso MIDI. Backer ri-canta la linea all'unisono o un'ottava sopra o sotto con un'altra "persona" (8 preset, formant shift, blend; persone personalizzate da file audio, che però applicano solo un colore tonale). Dimension è un effetto basato su modulazione. [documented](https://soundonsound.com/reviews/izotope-nectar-4-advanced)
- **Dimension in Nectar 3.** Modi Chorus (copia con delay modulato da LFO, per simulare più cantanti all'unisono), Flanger e Phaser; Rate da 0,01 a 4 Hz o in sync, Depth e Width da 0 a 100%. [documented](https://s3.amazonaws.com/izotopedownloads/docs/nectar300/en/dimension/index.html)
- **Vocal Doubler (gratuito).** Tre controlli: Separation (quanto il doppio è allineato nel tempo all'originale), Variation (quanta fluttuazione di pitch), Amount (quanto doppio si aggiunge); opzione Effect Only per usarlo su un bus; da usare su voce asciutta. [documented](https://www.izotope.com/en/learn/vocal-doubler-and-tips-for-mixing-vocals.html)
- **Latenza.** Non dichiarata nelle fonti consultate. [documented](https://www.izotope.com/en/learn/vocal-doubler-and-tips-for-mixing-vocals.html)
- **Limiti.** Nessun difetto specifico documentato; SOS non elenca contro per Nectar 4. [documented](https://soundonsound.com/reviews/izotope-nectar-4-advanced)
- **Cosa può fare meglio ZYGOTE.** Tenere separati il chorus come effetto (famiglia A) e il doubling naturale (famiglia C), con nomi e metriche diversi; offrire un offset di timbro leggero e misurabile invece di una "persona". [hypothesis]

### 2.13 Sonnox VoxDoubler

- **Funzioni.** Sono due plug-in: Widen crea due nuove voci mono panoramiche ai lati della sorgente; Thicken sovrappone una voce stereo. Controlli: Width (Widen, dal centro fino agli estremi) o Stereo Spread (Thicken: 0% immagine invertita, 50% mono, 100% immagine originale); Mix (dal silenzio fino a pari livello del dry, non un classico dry/wet); modo Aux (100% wet); Humanise Timing (verso il 20% suona autentico, verso il 70% diventa un delay) e Pitch; Depth (shelf sugli alti più delay fisso per suggerire distanza); Tone (EQ tilt). CPU molto alta. [documented](https://musicradar.com/reviews/sonnox-voxdoubler)
- **Latenza.** In un thread KVR un utente riferisce che i plug-in Sonnox in questione hanno una latenza molto alta, da disattivare quando si registrano altre take (affermazione non quantificata). [documented](https://www.kvraudio.com/forum/viewtopic.php?p=8564723)
- **Cosa può fare meglio ZYGOTE.** Depth come "distanza" (shelf più delay) è un'idea utile e misurabile, per esempio come inclinazione HF e ritardo; ZYGOTE dovrebbe pubblicare latenza e costo CPU per voce. [hypothesis]

### 2.14 Waves OVox

- **Funzioni.** Resintesi ORS che estrae pitch, ampiezza e formanti e li trasforma separatamente; synth controllato dalla voce con 8 voci, note mapper (accordi, armonie, scale), chorus interno; latenza dichiarata di 0 campioni a 44,1 e 48 kHz e di 128 campioni a 88,2 e 96 kHz. Nessuna funzione di doubling naturale documentata. [documented](https://www.waves.com/plugins/ovox-vocal-resynthesis)
- **Rilevanza per ZYGOTE.** Solo come riferimento per la manipolazione separata di pitch e formanti; non è un concorrente diretto del doubler. [technical inference]

### 2.15 Altri strumenti segnalati

- **ValhallaDelay.** Nei modi Pitch e RevPitch il controllo Detune aggiunge un offset in cents tra sinistra e destra, indicato dal produttore per micropitch e doubling. [documented](https://valhalladsp.com/2019/04/16/valhalladelay-the-controls/) *(estratto)*
- **Cymatics Voxity.** Il modulo Multiply allarga la voce e aggiunge movimento con spread stereo, moltiplicazione delle voci e controlli di pitch; i parametri non sono descritti nelle fonti lette. [documented](https://cymatics.fm/products/voxity-vocal-mixing-plugin) *(estratto)*
- **Nembrini Doubler, Melodyne.** In un thread KVR un utente trova il Doubler di Nembrini il meno phasey e il meno simile a un chorus; un altro suggerisce le deviazioni casuali di Melodyne come alternativa manuale. [documented](https://www.kvraudio.com/forum/viewtopic.php?p=8564723)
- **PSP Lexicon PSP42 (preset Doubler) e Drawmer Double Tracker** (ADT analogico fuori produzione): citati da SOS come strumenti di doubling. [documented](https://www.soundonsound.com/techniques/double-tracking-vocals)
- **Opinione ricorrente nei forum.** Nello stesso thread KVR più utenti sostengono che gli effetti di doubling suonano tutti come un chorus e non emulano il timing casuale di una seconda esecuzione; un altro avverte che un chorus inserito direttamente sul lead cambia il carattere del cantante. [documented](https://www.kvraudio.com/forum/viewtopic.php?p=8564723)

### 2.16 Tabella comparativa dei doubler

I fatti della tabella vengono dalle schede sopra, dove sono linkati; le celle marcate † sono deduzioni mie [technical inference].

| Prodotto | Famiglia | Voci | Variazione dichiarata | Real-time od offline | Latenza dichiarata | Aiuti per il mono |
|---|---|---|---|---|---|---|
| Waves Doubler | B | 2 o 4 | detune fisso più LFO per voce (cents, Hz) | real-time | 7 ms (80 Hz), 24 ms (20 Hz), incoerenza 14/24 ms | Range LF, shelf EQ sulle voci |
| Waves Reel ADT | A | 1 o 2 ADT | varispeed manuale più LFO, anche random (ms) | real-time | usa latenza per l'anticipo, non quantificata | Monitor mono, inversione di fase |
| Soundtoys MicroShift | B | stereo (2 lati)† | variazione interna allo stile (%) | real-time | non dichiarata | Focus (crossover) |
| Soundtoys EchoBoy | A | 1–2 percorsi | Wobble (anche random walk) | real-time | non dichiarata | nessuno dedicato |
| Eventide H3000 Factory | B | preset a 2 lati | preset statici (per esempio ±9 cents) | real-time | non dichiarata | nessuno dedicato |
| Eventide MicroPitch | B | 2 | pitch fisso ±50 cents più LFO | real-time | non dichiarata | Tone |
| AutoTune Duo | C | 1 doppio | pitch, timing, vibrato, timbro (unità non pubblicate) | insert† | non dichiarata | nessuno documentato |
| AutoTune Harmony Engine | C | 4 × Choir fino a 16 | Humanize pitch e timing | insert con MIDI† | non dichiarata | nessuno documentato |
| Revoice Pro 5 | C e D | 1–2 canali | casualità di timing, pitch, livello; formanti, vibrato | cattura e render (ARA2) | non applicabile† | Lock Phase (ingressi stereo) |
| VocAlign Ultra / Sync Vx | D | fino a 16 (Sync Vx) | allineamento, non generazione | cattura o ARA2 | non applicabile† | non applicabile |
| Nectar 4 / Vocal Doubler | C | più voci (Voices) / numero non dichiarato (Vocal Doubler) | variazione di pitch e timing; Separation e Variation | real-time† | non dichiarata | nessuno documentato |
| Sonnox VoxDoubler | C | 2 mono o 1 stereo | Humanise Timing e Pitch, Depth | real-time | alta secondo un utente, non quantificata | Stereo Spread fino al mono |
| Waves OVox | E | 8 voci di synth | non è un doubler | real-time | 0 o 128 campioni | non applicabile |

---

## 3. Strumenti di analisi e monitoraggio stereo

### 3.1 Convenzioni di lettura

- **Scala della correlazione.** Va da −1 a +1. +1 indica canali identici (coseno di 0°); 0 indica canali non correlati (in media 90°), cioè l'immagine più larga; −1 indica polarità invertita, che cancella al fold-down. Il materiale stereo normale oscilla tra 0 e +1; brevi escursioni negative sono di solito innocue, una lettura negativa stabile segnala perdita al fold-down. [documented](https://www.soundonsound.com/sound-advice/q-what-are-my-phase-correlation-meters-telling-me) [documented](https://s3.amazonaws.com/izotopedownloads/docs/insight200/en/sound-field/index.html)
- **Correlazione e fase.** Tra due sinusoidi la correlazione è il coseno della differenza di fase; con segnali musicali complessi può servire un allineamento temporale oltre alla rotazione di fase; la correlazione tra un segnale e un rumore indipendente è sempre 0 e non cambia con fase o tempo. [documented](https://www.voxengo.com/files/userguides/VoxengoCorrelometer_en.pdf/getbyname/Voxengo%20Correlometer%20User%20Guide%20en.pdf)
- **Definizione operativa.** `r = Σ L·R / √(Σ L² · Σ R²)` su una finestra o con media esponenziale; la scelta della finestra determina il tempo di risposta. [technical inference]
- **Tempi di integrazione.** Tipicamente circa 600 ms secondo SOS [documented](https://www.soundonsound.com/sound-advice/q-what-are-my-phase-correlation-meters-telling-me); 500 ms in SPAN [documented](https://www.voxengo.com/files/userguides/VoxengoSPAN_en.pdf/getbyname/Voxengo%20SPAN%20User%20Guide%20en.pdf); in Correlometer Avg Time è il tempo totale per passare da un valore stazionario a un altro, e l'80% della variazione avviene in metà di quel tempo [documented](https://www.voxengo.com/files/userguides/VoxengoCorrelometer_en.pdf/getbyname/Voxengo%20Correlometer%20User%20Guide%20en.pdf). Probabilmente nessuno standard IEC o DIN fissa questo tempo per i correlatori: nelle fonti consultate non compare, ma va verificato sui testi delle norme. [hypothesis]
- **Goniometro (Lissajous).** Il display è ruotato di 45° rispetto alla disposizione X/Y dei primi oscilloscopi a due canali; i problemi di fase compaiono come cancellazioni lungo l'asse centrale M. [documented](https://help.apple.com/logicpro/mac/9.1.6/en/logicpro/effects/chapter_8_section_4.html) Figure verticali indicano canali simili (quasi mono), figure orizzontali canali molto diversi con possibili problemi di compatibilità mono. [documented](https://s3.amazonaws.com/izotopedownloads/docs/ozone9/en/imager/index.html)
- **Display polari.** Polar Sample traccia un punto per campione in coordinate polari; Polar Level traccia raggi (lunghezza uguale ampiezza, angolo uguale posizione stereo) con rivelatore Peak, RMS o Envelope; ciò che sta dentro le linee di sicurezza a 45° è in fase, fuori è in controfase. [documented](https://s3.amazonaws.com/izotopedownloads/docs/insight200/en/sound-field/index.html) Nel Stereo Position Display di Waves PAZ il mono punta in verticale, un suono tutto a sinistra o a destra va a 45°, il contenuto fuori fase sta tra 45° e 90° (sfondo rosso oltre 60°) e i cerchi concentrici sono a passi di 20 dB. [documented](https://assets.wavescdn.com/pdf/plugins/paz-analyzer.pdf)
- **Geometria dei display polari.** Con `M = (L+R)/√2` e `S = (L−R)/√2`, l'angolo dalla verticale `θ = atan2(S, M)`, ripiegato sul semipiano `M ≥ 0`, dà 0° per il mono, ±45° per un solo canale e ±90° per la controfase pura. È coerente con le convenzioni documentate di iZotope e PAZ; il segno di sinistra e destra dipende dall'implementazione. [technical inference]
- **Consistenza nel tempo.** PAZ distingue la polarità opposta istantanea, statistica e innocua (strumenti diversi su lati diversi, delay o riverberi stereo), dalla controfase consistente nel tempo, che è il vero problema, e ne tiene conto nell'analisi. [documented](https://assets.wavescdn.com/pdf/plugins/paz-analyzer.pdf)
- **Bilanciamento.** Insight ha un balance meter che mostra la posizione media dell'ingresso [documented](https://s3.amazonaws.com/izotopedownloads/docs/insight200/en/sound-field/index.html); SPAN mostra il bilanciamento medio in dB sugli ultimi 3 secondi [documented](https://www.voxengo.com/files/userguides/VoxengoSPAN_en.pdf/getbyname/Voxengo%20SPAN%20User%20Guide%20en.pdf).

### 3.2 Schede degli strumenti

#### iZotope Insight 2 (modulo Sound Field)
- Vettorscopio con modi Polar Sample, Polar Level e Lissajous; campioni in clip in rosso; balance meter; correlation meter verticale da +1 a −1; Surround Scope che segnala la controfase tra canali adiacenti (sotto −60 dB RMS non visualizza). [documented](https://s3.amazonaws.com/izotopedownloads/docs/insight200/en/sound-field/index.html)
- Nella pagina non sono documentati tempo di integrazione della correlazione, durata della storia, auto-gain o correlazione per banda. [documented](https://s3.amazonaws.com/izotopedownloads/docs/insight200/en/sound-field/index.html)
- Lacuna per ZYGOTE: la diagnosi resta a banda larga. [technical inference]

#### iZotope Ozone Imager (documentazione Ozone 9)
- Fino a 4 bande; Width agisce sul guadagno del Side (−100 rende la banda mono); Stereoize I inietta nel Side una copia ritardata del Mid (decorrelazione tipo Haas), Stereoize II preserva meglio i transienti, ed entrambi sono dichiarati compatibili con il mono; viste Correlation Trace (correlazione nel tempo) e Stereo Width Spectrum; vettorscopio a tre modi; nessuna correlazione per banda documentata; latenza e tipo di crossover non dichiarati. [documented](https://s3.amazonaws.com/izotopedownloads/docs/ozone9/en/imager/index.html)
- Iniettare un segnale solo nel Side lo fa sparire al fold-down: è il principio che rende compatibile la decorrelazione e che ZYGOTE può applicare al doppio (§4.1). [technical inference]

#### NUGEN Visualizer 2
- Funzioni stereo elencate: stereo spectrogram, vettorscopio, stereo bias meter, correlazione per frequenza, storia della correlazione, correlazione complessiva; analisi della distribuzione dell'energia e della stabilità dell'immagine; modalità di confronto tra due sorgenti (sovrapposizione, affiancamento, differenza). [documented](https://nugenaudio.com/visualizer)
- La pagina non definisce come sono calcolati stereo bias e correlazione per frequenza. [documented](https://nugenaudio.com/visualizer)
- Lacuna per ZYGOTE: le definizioni non sono pubbliche; ZYGOTE può pubblicare formule e costanti di tempo. [hypothesis]

#### Voxengo SPAN
- Analisi stereo, multicanale e mid/side tramite routing interno e gruppi di canali; correlation meter medio su 500 ms tra i primi due canali; bilanciamento sugli ultimi 3 secondi; misura LUFS secondo BS.1770-4 e Tech 3341-2016 (senza scala EBU +18 e senza valore riassuntivo); il loudness integrato si aggiorna due volte al secondo e considera solo gli ultimi 5 minuti dal reset, per limiti di CPU in tempo reale. [documented](https://www.voxengo.com/files/userguides/VoxengoSPAN_en.pdf/getbyname/Voxengo%20SPAN%20User%20Guide%20en.pdf)
- Lacuna per ZYGOTE: un integrato limitato a 5 minuti non copre un brano lungo o un master intero. [technical inference] Un gating con istogramma dei blocchi permette l'integrazione su tutto il programma con memoria costante. [technical inference]

#### Voxengo Correlometer (gratuito)
- Correlation meter multibanda in stile analogico derivato dal meter del plug-in PHA-979; da 4 a 64 bande ottenute con un banco di filtri passa-banda (Q dipendente da numero di bande e B/width, da Wide a Minimal); Avg Time definito come sopra; sorgenti Pri e Sec selezionabili, anche da sidechain; scale Full, Pos, Neg e Null (da −0,25 a +0,25); latenza di elaborazione nulla. [documented](https://www.voxengo.com/files/userguides/VoxengoCorrelometer_en.pdf/getbyname/Voxengo%20Correlometer%20User%20Guide%20en.pdf)
- Il manuale spiega che la correlazione a banda larga può nascondere problemi presenti solo in alcune bande, specie tra medie e alte frequenze, e cita l'allineamento di coppie come basso e cassa o microfono e D.I. [documented](https://www.voxengo.com/files/userguides/VoxengoCorrelometer_en.pdf/getbyname/Voxengo%20Correlometer%20User%20Guide%20en.pdf)
- Lacuna per ZYGOTE: mostra il problema ma non stima il ritardo o la fase che lo causa. Una stima del ritardo per banda (per esempio dal picco della cross-correlazione generalizzata) renderebbe la diagnosi azionabile. [hypothesis]

#### MAAT 2BC multiCORR
- Correlazione e compatibilità mono su 31 bande; meter tradizionale a banda singola in alto; scala multibanda lineare invece che a coseno, scelta dal produttore per una lettura più vicina alla percezione; balance meter; ascolto di solo sinistro, solo destro, mono (L+R), differenza (L−R) e scambio dei canali. [documented](https://www.gearnews.com/maat-releases-the-2bc-multicorr-multiband-correlation-meter)
- Lacuna per ZYGOTE: tempo di integrazione e tipo di filtri non dichiarati nella fonte. [documented](https://www.gearnews.com/maat-releases-the-2bc-multicorr-multiband-correlation-meter)

#### Steinberg SuperVision (Cubase, Nuendo, WaveLab)
- Il modulo Multipanorama mostra l'intensità dell'audio sulla posizione stereo (asse orizzontale) e sulla frequenza (asse verticale); assi invertibili; selezione tra canale principale e sidechain; utile per vedere se due sorgenti si scontrano in frequenza e nella stessa posizione e per valutare un imager multibanda. Limite: un solo segnale alla volta, nessuna sovrapposizione principale e sidechain. [documented](https://www.soundonsound.com/node/4923921)
- Il riferimento plug-in Steinberg ha una pagina dedicata ai moduli della categoria Phase (tra cui Phasescope e Multicorrelation) [documented](https://archive.steinberg.help/nuendo_plugin_reference/v11/en/_shared/topics/plug_ref/supervision/supervision_modules_phase_category_r.html), ma il server ha negato l'accesso: il funzionamento di quei moduli non è descritto in questo documento.
- Lacuna per ZYGOTE: sovrapporre due segnali (lead e doppio, prima e dopo) nella stessa mappa frequenza-posizione. [hypothesis]

#### Waves PAZ Analyzer
- Stereo Position Display polare (§3.1) con analisi della controfase consistente; analizzatore di frequenza a bande quasi a Q costante (52 bande di default, fino a 68) ottenuto con tecniche wavelet invece che FFT; modalità L/R (canali indipendenti) oppure L+R, che somma le energie e non i segnali; loudness meter L+R−6 dB, Peak o RMS, pesature A, B, C. [documented](https://assets.wavescdn.com/pdf/plugins/paz-analyzer.pdf)
- La vista di frequenza in modalità L+R è per costruzione cieca alla fase, come BS.1770: la cancellazione mono si vede solo nel display di posizione, che è a banda larga. [technical inference]

#### Logic Pro MultiMeter (Goniometer, Correlation Meter)
- Goniometro ruotato di 45° con traccia che sfuma; Auto Gain a passi del 10% che agisce solo sulla visualizzazione; Decay regolabile. Correlation Meter: zona blu da +1 al centro = compatibile mono; centro = massima divergenza ammessa, effetto stereo molto largo; zona rossa a sinistra del centro = contenuto fuori fase che cancella al fold-down; tenuta del picco negativo con linea rossa azzerabile. Fonte: aiuto di Logic Pro 9.1.6, l'interfaccia attuale può differire. [documented](https://help.apple.com/logicpro/mac/9.1.6/en/logicpro/effects/chapter_8_section_4.html)

#### FabFilter Pro-Q 4
- Ogni banda può lavorare su Stereo, Left, Right, Mid o Side, con curve colorate per canale (bianco sinistro, rosso destro, verde mid, blu side, giallo tutti i canali); split di una banda in coppia sinistra e destra. [documented](https://www.fabfilter.com/help/pro-q/using/stereo)
- L'analizzatore documenta Show Collisions rispetto a uno spettro esterno, Spectrum Grab e spettro esterno da sidechain o da un'altra istanza; nelle pagine consultate non è documentata una vista di spettri separati Mid e Side o sinistro e destro. [documented](https://www.fabfilter.com/help/pro-q/using/analyzer)
- Lacuna per ZYGOTE: uno spettro M/S con indicazione del rapporto S/M per banda accanto agli strumenti di correzione. [hypothesis]

#### SSL Meter Pro
- Phase scope Lissajous con velocità di dissolvenza regolabile, correlation meter, barra di bilanciamento L−R, loudness momentary, storia short-term e istogramma con preset ITU, EBU, ATSC, YouTube, Netflix, Spotify e altri, RTA a 31 bande, supporto fino a 7.1.4. [documented](https://store.solidstatelogic.com/plug-ins/meter-pro) *(estratto)*

#### Mastering The Mix LEVELS
- L'icona STEREO FIELD diventa rossa quando si supera una soglia di correlazione; il pulsante Low Pass del vettorscopio isola le basse frequenze (sotto 300 Hz secondo la pagina prodotto) per controllarne la larghezza. [documented](https://www.masteringthemix.com/products/LEVELS) *(estratto)*

### 3.3 Loudness (EBU R128, ITU-R BS.1770) e fase

- BS.1770-5 applica la pesatura K, calcola il valore quadratico medio di ogni canale, somma i canali con pesi (sinistro, destro e centro 1,0; surround 1,41) e applica il gating su blocchi di 400 ms con sovrapposizione del 75%, soglia assoluta −70 LKFS e soglia relativa −10 LU. Il documento stesso osserva che, siccome i contributi dei canali si sommano come loudness e non a livello di segnale, l'algoritmo non dipende dalla fase o dalla correlazione tra i canali. [documented](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1770-5-202311-I!!PDF-E.pdf)
- Conseguenza: un mix con molto contenuto in controfase ha lo stesso loudness stereo di uno in fase; la differenza compare solo misurando il fold-down. [technical inference]
- Anche PAZ, in modalità L+R, somma energie e non segnali. [documented](https://assets.wavescdn.com/pdf/plugins/paz-analyzer.pdf)
- La convenzione del fold-down va dichiarata: `(L+R)/2` oppure `(L+R)/√2`, su un altoparlante o su entrambi. Spostano il livello assoluto del risultato, non la perdita relativa dovuta alla fase. [technical inference]

### 3.4 Lacune trasversali negli strumenti di analisi

- La correlazione per banda esiste (Correlometer, multiCORR, NUGEN), ma nessuno strumento consultato la affianca alla perdita di energia o loudness al fold-down per banda. [technical inference]
- I tempi di integrazione e le definizioni (finestra, costante di tempo, scala) sono dichiarati solo da Voxengo e, come valore tipico, da SOS. [documented](https://www.voxengo.com/files/userguides/VoxengoCorrelometer_en.pdf/getbyname/Voxengo%20Correlometer%20User%20Guide%20en.pdf) [documented](https://www.soundonsound.com/sound-advice/q-what-are-my-phase-correlation-meters-telling-me)
- Solo PAZ descrive esplicitamente la distinzione tra controfase istantanea e controfase persistente, e solo a banda larga. [documented](https://assets.wavescdn.com/pdf/plugins/paz-analyzer.pdf)
- Nessuno strumento offre diagnosi specifiche del doubling (ritardo tra lead e doppio per evento, differenza di pitch in cents, consonanti fuori sincrono, notch previsti dal doppio). [technical inference]
- I risultati sono quasi sempre solo visivi: nessuna delle fonti documenta l'esportazione numerica per test ripetibili. [technical inference]

---

## 4. Implicazioni per ZYGOTE STEREO (proposte da verificare)

Le proposte non implicano superiorità: ognuna va dimostrata con le misure del §4.5 e con ascolti controllati, come richiedono le regole del progetto.

### 4.1 DOUBLER (generico, strumenti)

- **Politica di fold-down esplicita.** Un controllo con tre riferimenti: "Preserve" (il doppio sopravvive al mono con perdita misurata e limitata), "Balanced" e "Vanish" (il doppio va solo nel Side: `L = M + d`, `R = M − d`, quindi il fold-down `(L+R)/2` coincide con il segnale senza doppio). È lo stesso principio che rende compatibile Stereoize di Ozone. [documented](https://s3.amazonaws.com/izotopedownloads/docs/ozone9/en/imager/index.html) [technical inference] Utilità musicale da verificare. [hypothesis]
- **Unità assolute.** Detune in cents, ritardo in ms, variazione in cents di deviazione standard, con lettura in tempo reale del valore effettivo. [hypothesis]
- **Protezione delle basse frequenze.** Crossover con fase compensata; sotto il crossover nessuna decorrelazione, verificata con la correlazione per banda. [hypothesis]
- **Previsione dei difetti.** Dai parametri correnti calcolare notch e battimenti attesi al fold-down (§1.2) e mostrarli; poi confrontarli con la misura. [hypothesis]
- **Modulazione non periodica.** Random walk a banda limitata o rumore 1/f per ritardo e pitch, con seed deterministico e reset legato al trasporto, per evitare il "cycling" documentato da SOS. [documented](https://www.soundonsound.com/techniques/double-tracking-vocals) [hypothesis]

### 4.2 VOICE DOUBLER (voce)

- **Timing consapevole delle consonanti.** Con un lookahead dichiarato, individuare onset consonantici e sibilanti; sulle vocali lasciare il ritardo e la deriva del doppio, sulle consonanti stringere l'allineamento o attenuare il doppio, sulle sibilanti attenuarlo. Risponde ai problemi documentati di consonanti e esse non allineate. [documented](https://www.soundonsound.com/techniques/double-tracking-vocals) [hypothesis]
- **Variazione segmentata.** Deviazioni di pitch e timing che cambiano a confini di nota o sillaba, come l'operatore ADT che trattava parole diverse in modo diverso, invece di un LFO continuo. [documented](https://assets.wavescdn.com/pdf/plugins/reel-adt.pdf) [hypothesis]
- **Calibrazione percettiva.** Zone del controllo Variation espresse in cents di deviazione standard: naturale 0–5, largo 5–14, effetto oltre 14, sulla base di Ternström (fonti secondarie). [documented](https://doi.org/10.1016/S0892-1997(05)80342-X) [hypothesis]
- **Vibrato e timbro separati.** Profondità del vibrato del doppio indipendente dal pitch medio (come in Duo, Revoice e nella tecnica SOS) e offset di formante leggero e misurabile. [documented](https://www.antarestech.com/products/creative-vocal-effects/duo) [documented](https://www.soundonsound.com/techniques/double-tracking-vocals) [hypothesis]
- **Profondità.** Shelf sugli alti più ritardo fisso come in VoxDoubler, espressi in dB e ms. [documented](https://musicradar.com/reviews/sonnox-voxdoubler) [hypothesis]

### 4.3 ANALYZER

- Correlazione per banda con costante di tempo selezionabile e definita (tempo al 63% e all'80%), più correlazione a banda larga. [hypothesis]
- Perdita al fold-down per banda e loudness BS.1770 del fold-down affiancato al loudness stereo, con la differenza in evidenza. [hypothesis]
- Indice di controfase persistente per banda: frazione di tempo con r < 0 oltre una durata minima, per separare i transitori innocui dai problemi reali, sul modello della distinzione documentata da PAZ. [documented](https://assets.wavescdn.com/pdf/plugins/paz-analyzer.pdf) [hypothesis]
- Display polare per banda e mappa frequenza-posizione con sovrapposizione di due segnali (lead e doppio, prima e dopo), che manca in Multipanorama. [documented](https://www.soundonsound.com/node/4923921) [hypothesis]
- Misuratore di sincronia del doppio via sidechain: ritardo per evento, differenza di pitch in cents, differenza di livello, consonanti fuori tolleranza. [hypothesis]
- Esportazione numerica (CSV o JSON) di tutte le metriche, per benchmark ripetibili. [hypothesis]

### 4.4 Latenza e ripetibilità

- Una tabella di latenza per modalità (zero-latency senza anticipo; lookahead per consonanti; finestra lunga per le basse frequenze), riportata all'host e verificata. Gli esempi dei concorrenti mostrano sia l'utilità dell'anticipo (Reel ADT) sia il rischio di valori discordanti nella documentazione (Waves Doubler). [documented](https://assets.wavescdn.com/pdf/plugins/reel-adt.pdf) [documented](https://assets.wavescdn.com/pdf/plugins/doubler-1.pdf) [hypothesis]
- Render deterministici: stesso seed e stesso punto di partenza devono dare lo stesso risultato in offline e in tempo reale. [hypothesis]

### 4.5 Protocollo di misura proposto

| Metrica | Definizione | Prova |
|---|---|---|
| ΔLUFS_fold | LUFS BS.1770 del fold-down meno LUFS dello stereo | segnali con r = 1, 0, −1 a pari energia: attesi 0, −3, −∞ dB (§1.2) |
| ΔE per banda | `10·log10(E_fold / E_stereo)` per banda di terzo d'ottava | rumore rosa più doppio; confronto con `(1+r_banda)/2` |
| Profondità dei notch | massima deviazione per banda tra fold-down dell'uscita e somma attesa delle energie | doppi a delay e detune noti; frequenze dei notch previste e misurate |
| Indice di periodicità | massimo dell'autocorrelazione normalizzata della deviazione di pitch (cents) tra 0,2 e 5 s di lag | tracciamento f0 di ingresso e doppio; valori bassi = modulazione non periodica |
| Dispersione di pitch | deviazione standard in cents del doppio rispetto al lead, per nota | confronto tra valore impostato e misurato |
| Ritardo sulle consonanti | distribuzione del ritardo tra onset ad alta frequenza di lead e doppio; quota oltre soglia | corpus vocale; soglie da ascolti (hypothesis) |
| Distanza di timbro | distanza log-spettrale tra inviluppi lisciati di lead e doppio, in dB | verifica dell'offset di formante impostato |
| Latenza | ritardo misurato con impulso meno latenza riportata, in campioni | deve essere 0 in ogni modalità |
| Determinismo | residuo tra due render offline e tra offline e tempo reale | atteso nullo o sotto −120 dBFS |
| Accuratezza del meter | sinusoidi con fase nota (r = cos Δφ), rumori indipendenti (r vicino a 0), inversione di polarità (r = −1), risposta al gradino | errori e tempi entro tolleranze dichiarate |

Le definizioni sono mie [technical inference]; soglie e tolleranze vanno fissate con dati e ascolti [hypothesis].

---

## 5. Sintesi: lacune e opportunità misurabili

| Lacuna osservata | Approccio ZYGOTE | Misura |
|---|---|---|
| Doppi micro-pitch e a delay che diventano phasey o chorusy al fold-down (MicroShift, KVR, Reel ADT) [documented](https://en.audiofanzine.com/pitch-shifter-time-stretcher/soundtoys/microshift/editorial/reviews/depth-of-voice.html) | Politica di fold-down Preserve, Balanced, Vanish (doppio nel Side) [hypothesis] | ΔLUFS_fold, ΔE per banda, profondità dei notch |
| Nessun doubler mostra il danno al fold-down, al massimo un monitor mono (Reel ADT) [documented](https://assets.wavescdn.com/pdf/plugins/reel-adt.pdf) | Previsione dei notch e battimenti dai parametri e misura dal vivo [hypothesis] | errore tra notch previsti e misurati in Hz; ΔLUFS_fold visualizzato |
| Modulazione LFO periodica percepita come ciclo o chorus [documented](https://www.soundonsound.com/techniques/double-tracking-vocals) | Variazione non periodica e segmentata per nota o sillaba, con seed [hypothesis] | indice di periodicità, test di ascolto ABX |
| Consonanti e esse dei doppi fuori sincrono [documented](https://www.soundonsound.com/techniques/double-tracking-vocals) | Timing consapevole delle consonanti con lookahead dichiarato [hypothesis] | distribuzione del ritardo sulle consonanti, energia sibilante del doppio rispetto al lead |
| Variazioni descritte solo a parole o in percentuale [documented](https://r2.gear4music.com/media/69/699235/download_699235.pdf) | Unità assolute (cents di deviazione standard, ms) calibrate su Ternström [hypothesis] | dispersione misurata contro valore impostato |
| Doppi che suonano artificiali o con lo stesso timbro (Harmony Engine, vecchio AVOX Duo) [documented](https://www.musicradar.com/reviews/tech/antares-harmony-engine-78547) | Offset di formante e vibrato indipendenti e misurabili [hypothesis] | distanza di timbro in dB, estensione e velocità del vibrato, test MUSHRA |
| Latenza non dichiarata o incoerente (Waves Doubler 14 contro 24 ms; quasi tutti gli altri tacciono) [documented](https://assets.wavescdn.com/pdf/plugins/doubler-1.pdf) | Tabella di latenza per modalità riportata all'host [hypothesis] | impulso: latenza misurata meno latenza riportata = 0 campioni |
| Allargamento che impasta le basse (MicroShift con Focus a 20 Hz) [documented](https://en.audiofanzine.com/pitch-shifter-time-stretcher/soundtoys/microshift/editorial/reviews/depth-of-voice.html) | Crossover con fase compensata e niente decorrelazione sotto il taglio [hypothesis] | correlazione per banda sotto il crossover, somma piatta delle bande |
| Strumenti di allineamento solo offline o ARA (Revoice, VocAlign, Sync Vx) [documented](https://www.soundonsound.com/reviews/synchro-arts-vocalign-ultra) | Misuratore di sincronia del doppio via sidechain, senza correzione [hypothesis] | accuratezza su ritardi noti (±0,1 ms) e detune noti (±1 cent) |
| La correlazione a banda larga nasconde problemi di banda [documented](https://www.voxengo.com/files/userguides/VoxengoCorrelometer_en.pdf/getbyname/Voxengo%20Correlometer%20User%20Guide%20en.pdf) | Correlazione per banda unita alla perdita al fold-down per banda [hypothesis] | test con rumori e coppie ritardate: correlazione prevista contro misurata |
| Tempi di integrazione non standard e spesso non dichiarati [documented](https://www.soundonsound.com/sound-advice/q-what-are-my-phase-correlation-meters-telling-me) | Costante di tempo selezionabile e documentata [hypothesis] | risposta al gradino: tempo al 63% e all'80% |
| Il loudness BS.1770 è cieco alla fase [documented](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1770-5-202311-I!!PDF-E.pdf) | LUFS stereo, LUFS del fold-down e differenza [hypothesis] | segnali di riferimento EBU più casi r = 1, 0, −1 |
| Controfase istantanea e persistente confuse (distinte solo da PAZ, a banda larga) [documented](https://assets.wavescdn.com/pdf/plugins/paz-analyzer.pdf) | Indice di controfase persistente per banda [hypothesis] | falsi positivi su riverberi e delay stereo; rilevazione su bande invertite |
| Mappe frequenza-posizione con un solo segnale (Multipanorama) [documented](https://www.soundonsound.com/node/4923921) | Sovrapposizione di lead e doppio, prima e dopo [hypothesis] | verifica visiva su segnali sintetici a posizione nota |
| Integrato limitato agli ultimi 5 minuti (SPAN) [documented](https://www.voxengo.com/files/userguides/VoxengoSPAN_en.pdf/getbyname/Voxengo%20SPAN%20User%20Guide%20en.pdf) | Gating con istogramma su tutto il programma [technical inference] | confronto con implementazione di riferimento BS.1770 su file lunghi |
| Risultati solo visivi, non ripetibili | Esportazione numerica e render deterministici [hypothesis] | residuo nullo tra render, CSV confrontabili tra versioni |
| Stereo in ingresso sommato a mono (Reel ADT L+R/2) o trattato per canale (Revoice Lock Phase) [documented](https://assets.wavescdn.com/pdf/plugins/reel-adt.pdf) | Doubling consapevole di M/S: raddoppiare il Mid lasciando intatto il Side originale [hypothesis] | variazione della correlazione e del rapporto S/M dell'immagine originale |

---

## 6. Fonti

### Doubling, ADT, micro-pitch, voice doubling
- Waves Doubler User Guide (PDF ufficiale): https://assets.wavescdn.com/pdf/plugins/doubler-1.pdf (raggiunto da https://www.waves.com/1lib/pdf/plugins/doubler.pdf)
- Waves Abbey Road Reel ADT User Guide (PDF ufficiale): https://assets.wavescdn.com/pdf/plugins/reel-adt.pdf
- Sound On Sound, recensione Waves Reel ADT: https://www.soundonsound.com/reviews/waves-reel-adt
- Soundtoys MicroShift User's Guide v5 (PDF ufficiale distribuito da Gear4music): https://r2.gear4music.com/media/69/699235/download_699235.pdf
- Soundtoys, pagina prodotto MicroShift: https://www.soundtoys.com/product/microshift/
- Sound On Sound, recensione Soundtoys MicroShift: https://www.soundonsound.com/reviews/soundtoys-microshift
- Audiofanzine, recensione MicroShift: https://en.audiofanzine.com/pitch-shifter-time-stretcher/soundtoys/microshift/editorial/reviews/depth-of-voice.html
- Gearspace, thread MicroShift *(estratto)*: https://gearspace.com/threads/soundtoys-microshift.907943/
- Soundtoys EchoBoy User's Guide v5 (PDF ufficiale distribuito da Gear4music): https://r2.gear4music.com/media/70/702633/download_702633.pdf
- Eventide MicroPitch User Guide (PDF ufficiale distribuito da Gear4music): https://r2.gear4music.com/media/69/698318/download_698318.pdf
- Eventide, pagina prodotto MicroPitch: https://www.eventideaudio.com/plug-ins/micropitch/
- Sound On Sound, recensione Eventide MicroPitch: https://www.soundonsound.com/reviews/eventide-micropitch
- Eventide, pagina prodotto MicroPitch Immersive: https://www.eventideaudio.com/plug-ins/micropitch-immersive/
- Eventide, pagina prodotto H3000 Factory: https://www.eventideaudio.com/plug-ins/h3000-factory/
- Mix, recensione H3000 Factory: https://www.mixonline.com/technology/eventide-h3000-factory-plug-in-a-real-world-review
- Eventide, pagina prodotto H910 Harmonizer: https://www.eventideaudio.com/plug-ins/h910-harmonizer/
- AutoTune (Antares), pagina prodotto Duo: https://www.antarestech.com/products/creative-vocal-effects/duo
- AutoTune (Antares), blog sui doppi vocali: https://www.antarestech.com/blog/doubled-vocals-plugin-blog
- AutoTune (Antares), blog Duo per Pro Tools: https://www.antarestech.com/blog/pro-tools-users-are-hearing-double-with-duo
- Audiofanzine, recensioni utenti AVOX Duo: https://en.audiofanzine.com/pitch-shifter-time-stretcher/antares-audio-technology/avox-duo/user_reviews/
- AutoTune (Antares), pagina prodotto Harmony Engine: https://www.antarestech.com/products/creative-vocal-effects/harmony-engine
- MusicRadar, recensione Antares Harmony Engine: https://www.musicradar.com/reviews/tech/antares-harmony-engine-78547
- Scribd, copia della Harmony Engine User Guide *(estratto)*: https://www.scribd.com/document/657457240/Harmony-Engine-User-Guide
- Synchro Arts, manuale Revoice Pro 5.1, Doubler: https://synchroarts.com/manuals/RevoiceProV5/Manual/HTML/doubler.html
- Synchro Arts, manuale Revoice Pro 5.1, impostazioni del Doubler: https://synchroarts.com/manuals/RevoiceProV5/Manual/HTML/adjusting-doubler-settings.html
- Synchro Arts, manuale Revoice Pro 5.1, funzionamento dettagliato del Doubler: https://synchroarts.com/manuals/RevoiceProV5/Manual/HTML/doubler-detailed-operation.html
- Synchro Arts, manuale legacy Revoice Pro 3.3, Doubler Process: https://www.synchroarts.com/manuals/legacy/RevoiceProV3.3/Manual/Doubler_Process.html
- Sound On Sound, recensione Synchro Arts Revoice Pro: https://www.soundonsound.com/reviews/synchro-arts-revoice-pro
- Sound On Sound, recensione Synchro Arts Revoice Pro 5: https://soundonsound.com/reviews/synchro-arts-revoice-pro-5
- Gearspace, thread Revoice Pro *(estratto)*: https://gearspace.com/threads/revoice-pro.1040692/
- Sound On Sound, recensione Synchro Arts VocAlign Ultra: https://www.soundonsound.com/reviews/synchro-arts-vocalign-ultra
- Sound On Sound, recensione Waves Sync Vx: https://www.soundonsound.com/reviews/waves-sync-vx
- Sound On Sound, Double-tracking in Logic Pro: https://www.soundonsound.com/techniques/double-tracking-logic-pro
- Sound On Sound, Cubase 15 vocal doubling techniques: https://www.soundonsound.com/techniques/cubase-15-vocal-doubling-techniques
- Sound On Sound, Paul White, Double-tracking vocals (aprile 2009): https://www.soundonsound.com/techniques/double-tracking-vocals
- Sound On Sound, Managing sibilance *(estratto)*: https://www.soundonsound.com/techniques/managing-sibilance
- Sound On Sound, recensione iZotope Nectar 4 Advanced: https://soundonsound.com/reviews/izotope-nectar-4-advanced
- iZotope, documentazione Nectar 3, modulo Dimension: https://s3.amazonaws.com/izotopedownloads/docs/nectar300/en/dimension/index.html
- iZotope, articolo su Vocal Doubler: https://www.izotope.com/en/learn/vocal-doubler-and-tips-for-mixing-vocals.html
- MusicRadar, recensione Sonnox VoxDoubler: https://musicradar.com/reviews/sonnox-voxdoubler
- KVR Audio, thread "Double tracking - natural sounding options?": https://www.kvraudio.com/forum/viewtopic.php?p=8564723
- Waves, pagina prodotto OVox: https://www.waves.com/plugins/ovox-vocal-resynthesis
- Valhalla DSP, ValhallaDelay: The Controls *(estratto)*: https://valhalladsp.com/2019/04/16/valhalladelay-the-controls/
- Cymatics, pagina prodotto Voxity *(estratto)*: https://cymatics.fm/products/voxity-vocal-mixing-plugin

### Percezione
- Ternström S., Perceptual evaluations of voice scatter in unison choir sounds, Journal of Voice, 1993 *(numeri da fonti secondarie)*: https://doi.org/10.1016/S0892-1997(05)80342-X
- Frontiers in Psychology 2023, articolo che cita Ternström *(estratto)*: https://www.frontiersin.org/journals/psychology/articles/10.3389/fpsyg.2023.1220904/pdf

### Analisi, monitoraggio e loudness
- iZotope, documentazione Insight 2, Sound Field: https://s3.amazonaws.com/izotopedownloads/docs/insight200/en/sound-field/index.html
- iZotope, documentazione Ozone 9, Imager: https://s3.amazonaws.com/izotopedownloads/docs/ozone9/en/imager/index.html
- NUGEN Audio, pagina prodotto Visualizer: https://nugenaudio.com/visualizer
- Voxengo SPAN User Guide: https://www.voxengo.com/files/userguides/VoxengoSPAN_en.pdf/getbyname/Voxengo%20SPAN%20User%20Guide%20en.pdf
- Voxengo Correlometer User Guide: https://www.voxengo.com/files/userguides/VoxengoCorrelometer_en.pdf/getbyname/Voxengo%20Correlometer%20User%20Guide%20en.pdf
- Gearnews, MAAT 2BC multiCORR: https://www.gearnews.com/maat-releases-the-2bc-multicorr-multiband-correlation-meter
- Sound On Sound, articolo su SuperVision (Multipanorama): https://www.soundonsound.com/node/4923921
- Steinberg, riferimento ai moduli di fase di SuperVision *(accesso negato)*: https://archive.steinberg.help/nuendo_plugin_reference/v11/en/_shared/topics/plug_ref/supervision/supervision_modules_phase_category_r.html
- Waves PAZ Analyzer User Guide (PDF ufficiale): https://assets.wavescdn.com/pdf/plugins/paz-analyzer.pdf
- Apple, aiuto di Logic Pro 9.1.6, MultiMeter: https://help.apple.com/logicpro/mac/9.1.6/en/logicpro/effects/chapter_8_section_4.html
- FabFilter, aiuto Pro-Q 4, stereo: https://www.fabfilter.com/help/pro-q/using/stereo
- FabFilter, aiuto Pro-Q 4, analizzatore: https://www.fabfilter.com/help/pro-q/using/analyzer
- Solid State Logic, Meter Pro *(estratto)*: https://store.solidstatelogic.com/plug-ins/meter-pro
- Mastering The Mix, LEVELS *(estratto)*: https://www.masteringthemix.com/products/LEVELS
- Sound On Sound, Q&A sui correlation meter: https://www.soundonsound.com/sound-advice/q-what-are-my-phase-correlation-meters-telling-me
- ITU-R BS.1770-5 (PDF): https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1770-5-202311-I!!PDF-E.pdf
