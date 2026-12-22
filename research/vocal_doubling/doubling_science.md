# ZYGOTE STEREO: la scienza del doubling per ZVDA e ZVPI

Documento di ricerca, 2026-12-22.
Motori interessati: **ZVDA** (doubling per strumenti) e **ZVPI**, *Vocal Performance Independence* (doubling per voce).
Obiettivo: generare da una sola take una seconda esecuzione credibile, in modo **deterministico**, con latenza dichiarata e CPU ragionevole.

## Legenda delle etichette

- **[established]**: misura pubblicata e coerente con altre fonti, fisica o matematica standard, oppure fatto storico documentato da una fonte primaria.
- **[debated]**: studio singolo o con campione piccolo, fonti in disaccordo, oppure pratica di settore (riviste, manuali) non verificata con esperimenti.
- **[our inference]**: deduzione o scelta progettuale nostra. Va validata con misure e test d'ascolto prima di qualsiasi dichiarazione pubblica.

## Limiti di questa ricerca (leggere prima)

1. **Non ho trovato studi peer-reviewed che misurino direttamente le differenze tra due take dello stesso cantante in sovraincisione**, cioè il double-tracking pop. Uso dei proxy: unisono corale, duo vocali, accuratezza e deriva del singolo cantante, sincronia negli ensemble strumentali, più la pratica di studio documentata. Il primo compito sperimentale del progetto dovrebbe essere misurare questa distribuzione su doppi reali (vedi §6).
2. Vari numeri di "pratica" (cents, ms) vengono da riviste di settore (Sound On Sound, Mix) o da produttori. Sono indicazioni d'uso, non soglie percettive misurate.
3. Il budget di ricerca web si è esaurito verso la fine del lavoro. Alcuni punti sono riportati solo da fonti secondarie e sono marcati come tali: gli autori e i valori numerici dello studio DAFx-06 sulle categorie percettive di vibrato, flanger e chorus; le percentuali di errore di Atal e Rabiner (1976); i valori di vibrato di Prame (1994).
4. Alcuni metadati e abstract (Ternström 1993, D'Amario 2018-2019, Grell 2009, Moore 1986, Litovsky 1999, Rossing 1987, Bretos e Sundberg 2003) sono stati recuperati tramite PubMed. I DOI sono nelle Fonti.

---

## 0. Numeri chiave

| Grandezza | Valore | Fonte | Stato |
|---|---|---|---|
| Ritardo dell'ADT originale (Abbey Road, 1966) | normalmente 8-12 ms; la seconda voce poteva stare **prima o dopo** l'originale | Abbey Road | [established] |
| Fascia "doubling" in un circuito tipo chorus | 10-100 ms; si parla di doubling quando il centro del ritardo arriva a circa 20 ms; la modulazione del ritardo "va randomizzata" | Dattorro 1997 | [established] (pratica industriale) |
| Fasce chorus e flanger | chorus 1/5/30 ms (inizio/nominale/fine); flanger 0/1/10 ms; zona di flanging forte nel primo ms circa | Dattorro 1997 | [established] |
| Slapback (ADT "a eco") | 80-120 ms | White 2009 | [established] (pratica) |
| Detune nella pratica | ±4-8 cents per lato (White 2009); +9/-9 cents L/R nel preset "Micro Pitch Shift" dell'H3000 (Tozzoli 2020); 0.1-0.3 semitoni in una guida del 2026 (Walden) | riviste di settore | [debated] (pratica, non soglie) |
| Scatter di F0 in un unisono corale sintetico | deviazione standard **preferita 0 o 5 cents**, **massimo tollerabile 14 cents** | Ternström 1993 | [established] (studio singolo, molto citato) |
| Dispersione di F0 in un coro semi-professionale reale | 16-30 cents per sezione; deviazione tra cantanti 0-50 cents, media circa 20 | Cuesta et al. 2018; Chandna et al. 2020 | [established] |
| Differenza d'intonazione tra due cantanti amatoriali all'unisono | circa 34 cents medi assoluti per nota (in duetto circa 52) | Dai e Dixon 2019 | [established] |
| Asincronia in un duo vocale | 56-60 ms assoluti medi; alla prima nota 52-83 ms | D'Amario et al. 2018 | [established] |
| Differenze di asincronia percepibili nel canto d'insieme | solo oltre una soglia tra 10 e 38 ms (stima degli autori) | D'Amario et al. 2019a | [debated] |
| Fusione per effetto di precedenza | fino a circa 5 ms per i click, circa 40 ms per parlato e musica | Wallach et al. 1949 (citato in D'Amario 2019a); Litovsky et al. 1999 | [established] |
| Unisono sintetizzato da una voce sola | deviazioni di timing con SD 40 ms come limite pratico; servono pitch **e** timing insieme | Chandna et al. 2020 | [debated] |
| "Più simile a un double vero" | variazione casuale di pitch modellata sullo spettro di modulazione (NDT) preferita nel 72-74% dei casi contro un ADT a LFO | Tamaru et al. 2019 | [debated] |
| Tempo di correzione dell'intonazione di un cantante | 197-259 ms | Grell et al. 2009 | [established] |
| Mistuning a cui un'armonica "si stacca" dal complesso | 1-3% della frequenza (circa 17-51 cents) | Moore et al. 1986 | [established] |
| Soglia differenziale di formante | circa 14 Hz nella regione di F1 (circa 1-3%) | Kewley-Port e Watson 1994 | [established] |
| YIN | errore grossolano 0.50%; soglia 0.1; finestra 25 ms | de Cheveigné e Kawahara 2002 | [established] |
| Onset online con spectral flux | F-measure 74.5% (SF), 76.1% (log), 80.3% (log filtrato), tolleranza ±25 ms | Böck et al. 2012 | [established] |
| Onset nel canto | 78% con elettroglottografo più audio entro 50 ms, contro circa 60% delle tecniche MIREX 2016 citate come confronto; circa 75% con CNN più HMM entro 25 ms | D'Amario et al. 2019b; Gong e Serra 2018 | [established] (dipende molto dalla tolleranza) |

---

## 1. Il double naturale: cosa cambia davvero tra due esecuzioni

### 1.1 Timing

| Contesto | Misura | Valore | Fonte | Stato |
|---|---|---|---|---|
| 12 duo vocali, brano omofonico, 4 condizioni | asincronia assoluta media | 56.0 ms con contatto visivo, 60.1 ms senza; SD dell'asincronia 38-42 ms | D'Amario et al. 2018 | [established] |
| stessi duo, attacco della prima nota | asincronia assoluta media | 51.7 ms con contatto visivo, 83.2 ms senza | D'Amario et al. 2018 | [established] |
| quintetto vocale lungo 5 prove | asincronia media | oltre 49 ms; varia di circa 10 ms tra le prove (differenza non percepita dagli ascoltatori) | D'Amario et al. 2019a | [established] |
| coro semi-professionale (Choral Singing Dataset, 4 cantanti per sezione) | arco di tempo in cui tutti i cantanti passano da voiced a unvoiced e viceversa | 93-134 ms, circa 0.1 s in media | Chandna et al. 2020 | [debated] (misura indiretta) |
| ensemble professionali, 40-130 bpm | asincronie tra esecutori | "decine di ms", calano al crescere del tempo | Rasch 1979, citato in D'Amario 2018 | [established] |
| quartetti d'archi a 157 bpm | SD dell'asincronia | 24 e 28 ms | Wing et al. 2014, citato in D'Amario 2018 | [established] |
| trio jazz | preferenza d'ascolto | versioni con asincronie ridotte sotto 19 ms preferite all'originale (fino a 26 ms) e alla versione quantizzata | Hofmann et al. 2017 | [established] |
| ADT di Abbey Road | ritardo di lavoro | 8-12 ms, voce doppia prima o dopo l'originale | Abbey Road | [established] |

Soglie percettive raccolte da D'Amario et al. (2019a), che citano la letteratura classica [established]: fusione per precedenza fino a circa 5 ms per i click e circa 40 ms per suoni complessi come parlato e musica (Wallach et al.); ordine temporale di due toni percepito da circa 15-20 ms per ascoltatori allenati (Hirsh); toni di 5 ms separati da 30 ms o più tendono a formare flussi separati (Bregman e Pinker); circa 20 ms per toni puri e circa 30 ms per toni di pianoforte reali (Goebl e Parncutt).

**Lettura dei dati [our inference].**
- Per due esecutori indipendenti con errori gaussiani di deviazione σ, la differenza media assoluta vale 2σ/√π ≈ 1.13σ; l'escursione attesa tra 4 esecutori vale circa 2.06σ. Entrambe le misure sul canto d'insieme (56-60 ms nel duo, circa 100 ms di escursione tra 4 cantanti nel CSD) sono compatibili con **σ ≈ 50 ms per cantante** in contesti amatoriali o semi-professionali.
- Una sovraincisione professionale è più stretta: il cantante ascolta la guida, può ripetere la take, e i doppi vengono spesso riallineati in editing (§3.6). Gli ascoltatori preferiscono asincronie sotto circa 19 ms in una sezione ritmica (Hofmann 2017) e distinguono differenze di asincronia solo oltre 10-38 ms (D'Amario 2019a). Per un double "da disco" un punto di partenza ragionevole è un ritardo medio di 10-25 ms con σ di 6-15 ms tra sillabe. Un σ di 30-50 ms corrisponde a un unisono di gruppo sciolto.
- L'attacco di frase è il punto meno sincronizzato (prima nota del duo: 52-83 ms contro circa 56 ms medi). La variabilità del timing dovrebbe essere **più ampia agli attacchi di frase e più stretta dentro la frase**.

### 1.2 Intonazione

| Contesto | Valore | Fonte | Stato |
|---|---|---|---|
| sezione corale sintetica di 5 voci, ascoltatori esperti | scatter di F0 medio: SD preferita 0 o 5 cents, massimo tollerabile 14 cents; tolleranza individuale molto variabile; la dispersione più ampia è stata accettata per la vocale [u] su un tono di basso | Ternström 1993 (versione STL-QPSR 1991: 0-5 preferito, 5-14 limite di tolleranza) | [established] |
| coro semi-professionale reale (16 cantanti, 3 brani) | dispersione di F0 16-30 cents per sezione, maggiore nei bassi; correlazione d'intonazione tra cantanti circa 0.32 | Cuesta et al. 2018 | [established] |
| stesso dataset, rianalisi | deviazione tra coppie di cantanti 0-50 cents, media circa 20 | Chandna et al. 2020 | [established] |
| 8 coppie di cantanti con esperienza corale, senza accompagnamento | errore assoluto medio di pitch 35 cents all'unisono; differenza assoluta media tra i due cantanti, per nota, circa 34 cents all'unisono e 52 in duetto; deriva di circa 10 cents durante una prova | Dai e Dixon 2019 | [established] |
| 24 cantanti, canto non accompagnato | errore mediano per nota 19 cents; deriva mediana 11 cents in circa 50 s; deriva significativa nel 22% delle registrazioni | Mauch et al. 2014 | [established] |
| cantanti di coro, riferimento che cambia altezza all'improvviso | tempo medio di risposta 197-259 ms, spesso in due fasi (scatto rapido più aggiustamento fine) | Grell et al. 2009 | [established] |
| pratica di studio | correggere i doppi con Auto-Tune o Melodyne "con delicatezza", per non cancellare le piccole differenze naturali | White 2009 | [debated] (pratica) |

**Lettura dei dati [our inference].**
- Un unisono amatoriale naturale (20-35 cents tra cantanti) sta oltre la zona che gli ascoltatori preferiscono (≤ 5 cents di SD) e vicino o oltre quella tollerata (14 cents). Un double pop professionale sta quindi più vicino a 3-10 cents di differenza tipica per nota.
- La correzione dell'intonazione arriva dopo circa 200 ms (Grell 2009). In un double naturale le differenze di pitch si concentrano **all'attacco delle note** (scoop, assestamento) e si riducono nei 200-300 ms successivi. Un offset costante per tutta la nota è meno naturale di un offset che parte più grande e si assesta.
- La deriva lenta (10-11 cents su decine di secondi) esiste ma è piccola: va modellata come rumore lento e limitato, non come offset fisso.
- Ternström osserva la massima tolleranza su vocale scura e tono grave. Questo è coerente con il fatto che la velocità dei battimenti scala con la frequenza (§2.6). Proposta: **limitare il detune in funzione di f0** (§1.6).

### 1.3 Vibrato

- Frequenza del vibrato nei cantanti lirici: circa 5.5-6.7 Hz in 10 cantanti celebri (Prame 1994, come riportato da fonte secondaria); 5-7 Hz secondo una rassegna [debated: numeri da fonte secondaria].
- La frequenza del vibrato **aumenta verso la fine della nota**: circa +15% (Prame, citato da Desain et al. 1999), confermato da Bretos e Sundberg (2003) su 10 soprano. Estensione del vibrato e F0 medio variano con il livello sonoro [established].
- I cantanti usano **un po' più vibrato da solisti che in coro** (Rossing, Sundberg e Ternström 1987) [established]. Chi canta un doppio tende quindi a un vibrato meno marcato [our inference].
- Pratica di studio: nel doppio artificiale, ridurre o aumentare la profondità del vibrato della copia senza cambiarne l'altezza nominale (White 2009) [debated: pratica].
- **Una copia ritardata eredita il vibrato con la stessa frequenza e una fase fissa** [established: matematica]. Con vibrato v(t) = A·sin(2π f_v t) e ritardo τ, la differenza istantanea di altezza tra originale e copia è:

```
Δc(t) = 2A·sin(π f_v τ)·cos(2π f_v (t − τ/2))
```

  Con f_v = 5.5 Hz e τ = 20 ms, l'ampiezza vale circa 0.68·A: un vibrato pop di ±30 cents produce una differenza di ±20 cents che oscilla **periodicamente** a 5.5 Hz. Una differenza periodica e regolare si sente come chorus, non come un altro cantante [our inference]. Il doppio deve avere un vibrato con profondità propria (fattore k ≠ 1) e non solo una fase spostata.
- Costo della scalatura del vibrato con un ritardo modulato [our inference, calcolo]: cambiare la profondità di 20 cents a 6 Hz richiede un'escursione del ritardo di (0.0116)/(2π·6) ≈ 0.31 ms. È piccola, quindi non serve alcun "salto" del ritardo (§3.2).

### 1.4 Dinamica e timbro

- **Non ho trovato misure delle differenze di livello tra due take dello stesso cantante.** Lacuna aperta.
- Tra voci diverse, Ternström (1993) misura le preferenze sullo "smear" spettrale (dispersione delle formanti 3-5 dovuta a tratti vocali diversi): 7% preferito, 12% tollerabile [established]. Per un doppio dello **stesso** cantante questa dispersione non esiste: lo spostamento di formanti non serve e rischia di far sembrare un'altra persona [our inference].
- Chandna et al. (2020): le variazioni di timbro contano meno di quelle di pitch e timing per la percezione dell'unisono (17 ascoltatori) [debated: studio piccolo].
- Pratica: nell'ADT "usuale" la copia sta 3 dB sotto l'originale con 20 ms di ritardo (Izhaki, citato da Tamaru 2019); nel chorus "standard di settore" la copia ha coefficiente 0.7071 (-3 dB) per limitare la profondità delle valli del filtro a pettine (Dattorro 1997); attenuare gli acuti della copia imita i vecchi chip di ritardo analogico (White 2009) [debated: pratica].

### 1.5 Cosa fa sembrare un double "un'altra esecuzione"

Evidenze:

1. **Pitch e timing insieme.** Nei test di Chandna et al. (2020) le variazioni solo di timing o solo di pitch sono state preferite meno della loro combinazione; il timbro ha contato meno. Nella versione arXiv la tabella dei punteggi è di lettura ambigua, quindi vale soprattutto la conclusione degli autori [debated].
2. **Variazione casuale e lenta, non periodica.** Una variazione di pitch generata secondo lo spettro di modulazione dei contorni F0 naturali (solo le componenti di modulazione lente: quelle veloci rendevano il contorno innaturale) è stata giudicata più simile a un double vero dell'ADT a LFO nel 72.4-73.6% dei confronti (25 ascoltatori, p < 10⁻¹⁰). L'ADT di confronto era: LFO sinusoidale a 0.775 Hz, profondità 10 cents, copia ritardata di 20 ms e 3 dB sotto (Tamaru et al. 2019) [debated: studio singolo, crowdsourcing, voce cantata sintetizzata con DNN; una versione successiva dello stesso gruppo estende il metodo alla voce naturale]. Anche Dattorro (1997) scrive che per il doubling la modulazione del ritardo va randomizzata [established: pratica].
3. **Dispersione moderata.** Oltre circa 14 cents di scatter gli ascoltatori sentono stonatura (Ternström 1993) [established].
4. **Fusione.** Con un mistuning dell'1-3% un'armonica si stacca e viene sentita come tono separato (Moore et al. 1986) [established]. Applicato al doubling [our inference]: fino a circa ±10 cents (0.6%) lead e doppio si fondono in una voce "spessa"; verso ±30-50 cents (1.7-2.9%) si sentono due voci, una stonata.
5. **Decorrelazione.** Due esecuzioni indipendenti hanno fasi relative che cambiano di continuo: i livelli si sommano in potenza (+3 dB a pari livello) senza un filtro a pettine stabile. Una copia correlata con ritardo fisso si somma in ampiezza e crea un filtro a pettine (§2.4) [established: fisica].
6. **Esempi di sintesi d'unisono già pubblicati.** Schnell et al. (2000) generano un coro in tempo reale da un singolo cantante con PSOLA e trattano separatamente le parti armoniche, non armoniche e transitorie; Bonada (2005) fonde la voce solista con una vocale di coro registrata tramite un vocoder a fase bloccata (metodo limitato a tempi lenti secondo Chandna 2020) [established come esistenza dei metodi].

Sintesi [our inference]. Un doppio convincente richiede:
1. decorrelazione nel tempo (nessuna relazione fissa di ritardo o di pitch);
2. cambi di timing per segmento (sillaba o frase), applicati ai confini, invece di una deriva periodica continua;
3. offset di pitch piccoli e lenti più un vibrato con profondità propria;
4. consonanti allineate o attenuate (§3.6);
5. lievi differenze di livello.

**Limite invalicabile:** fraseggio, respiri, pronuncia e testo restano quelli della take originale. Un ascoltatore attento può riconoscerlo. Non si sta creando una nuova interpretazione, ma una variante plausibile della stessa.

### 1.6 Regole per ZVDA e ZVPI: cosa variare, quanto, dove no

Tutti i valori di questa tabella sono **[our inference]**, ancorati alle fonti indicate. Vanno sostituiti con misure su doppi reali appena disponibili (§6).

| Dimensione | Come | Tight | Natural | Loose | Dove NON variare | Basi |
|---|---|---|---|---|---|---|
| Offset temporale per segmento | un valore per sillaba o frase, cambiato solo ai confini (silenzio, onset) | media 12 ms, σ 6 ms, limiti 5-25 ms | media 18 ms, σ 12, limiti 0-40 | media 25 ms, σ 25, limiti da -20 a 60 (i valori negativi richiedono lookahead e latenza dichiarata) | niente salti dentro una vocale tenuta; consonanti gestite a parte (§3.6) | D'Amario 2018 e 2019a; Hofmann 2017; Abbey Road; Dattorro |
| Ampiezza extra all'attacco di frase | σ moltiplicato 1.5-2 sul primo segmento dopo un silenzio | ×1.5 | ×1.75 | ×2 | | D'Amario 2018 (prima nota) |
| Deriva lenta del ritardo dentro il segmento | rumore liscio 0.05-0.3 Hz, slew ≤ 3 ms/s (≤ circa 5 cents di Doppler) | ±2 ms | ±4 ms | ±8 ms | | Dattorro; §2.5 |
| Offset di pitch per nota o frase | gaussiano; parte all'attacco e si assesta in 150-300 ms verso un residuo | σ 4 cents, limiti ±10 | σ 7, limiti ±15 | σ 12, limiti ±25 | sui tratti unvoiced (non ha senso); mai oltre ±25 tenuti a lungo | Ternström 1993; Dai e Dixon 2019; Grell 2009; White 2009 |
| Tetto del detune in funzione di f0 | c_max = 1731·Δf_max/f0, con Δf_max 1.5-3 Hz di battimento sulla fondamentale; vale il più piccolo tra questo tetto e i limiti della riga precedente | Δf_max 1.5 Hz | 2 Hz | 3 Hz | | Ternström (più tolleranza sul grave); §2.6 |
| Coppia stereo L/R | segni opposti del detune (+x / -x) e offset temporali diversi | | | | | H3000 Micro Pitch; White 2009 |
| Vibrato | fattore di profondità k e fase indipendente | k 0.8-1.0 | 0.6-1.0 | 0.4-1.1 | non clonare il vibrato identico | Rossing 1987; White 2009; §1.3 |
| Livello | offset per frase N(0, σ), lento | σ 0.5 dB | 1 dB | 2 dB | niente modulazione d'ampiezza veloce (suona come tremolo) | lacuna di dati |
| Timbro | leggero calo degli acuti | 0 dB | -1 dB sopra 8 kHz | -2 dB | niente spostamento di formanti nel doppio "stesso cantante" | White 2009; Ternström 1993 |
| Consonanti (sibilanti, occlusive) | attenuazione nel doppio, oppure offset riportato verso 0-5 ms | -12 dB | -9 dB | -6 dB | | Houghton 2020; White 2009; §3.6 |
| ZVDA, banda bassa | il doppio non contiene il registro grave (crossover verso 120-200 Hz) | sì | sì | opzionale | non raddoppiare il basso (filtro a pettine nel mono) | §2.4 |

Per ZVDA (strumenti) valgono differenze specifiche [our inference]:
- Gli attacchi percussivi (plettro, martelletti) si comportano come click: la fusione regge fino a circa 5 ms invece di circa 40. A parità di offset il "flam" si sente prima che sulla voce. Conviene tenere i transienti più stretti (offset 3-10 ms all'attacco) e allargare solo il sustain.
- Gli strumenti polifonici (accordi di chitarra, pianoforte) escludono i metodi basati su una sola f0 (YIN, PSOLA). Servono metodi agnostici alla polifonia: ritardo modulato (Doppler) o phase vocoder a picchi (§3).
- Strumenti a intonazione fissa (tasti, tastiere): le differenze d'intonazione tra take sono piccole tranne bending e vibrato. Il detune di default va tenuto più basso che sulla voce (2-6 cents).

---

## 2. ADT, doubling modulato, micro-pitch, chorus ed ensemble

### 2.1 L'ADT di Abbey Road

- Inventato da **Ken Townsend**, ingegnere EMI di Abbey Road, nella primavera del **1966** per i Beatles, in gran parte su richiesta di John Lennon. Usato per la prima volta su *Revolver* (1966) (Wikipedia, che cita Lewisohn 1988 e Martin 1979). La pagina nota che la prima metà della voce di "Tomorrow Never Knows" è un double manuale, non ADT [established come storia; Wikipedia segnala citazioni mancanti su alcuni dettagli].
- Funzionamento secondo Abbey Road [established]: un registratore **Studer** a quattro piste aveva per ogni pista due uscite di lettura, quella di sincronizzazione dalla testina di registrazione e quella della testina di riproduzione, distanti circa 1.5 pollici. L'uscita di sync alimentava un registratore mono **EMI BTR 2**, la cui velocità era controllata in frequenza da un oscillatore (nella foto un Levell TG-150m) che permetteva di regolare a mano la differenza di tempo. Il ritardo di lavoro era **normalmente 8-12 ms**, con la seconda voce **prima o dopo** l'originale. Ruotando di 180° la fase di un'uscita e "muovendo" la manopola dell'oscillatore si otteneva il phasing.
- Ricostruzione [our inference]: a 30 pollici al secondo, 1.5 pollici corrispondono a 50 ms. Il BTR aggiungeva il proprio ritardo da testina a testina, variabile con la velocità. La differenza netta rispetto alla riproduzione dello Studer poteva quindi passare per lo zero ed essere positiva o negativa: per questo il doppio poteva anticipare l'originale. Muovere l'oscillatore cambiava ritardo e velocità, quindi anche l'altezza (Doppler, §2.5). L'ADT originale produceva insieme variazioni di timing e di pitch, legate tra loro.
- Il nome "flanging" (Lennon, da una battuta di George Martin) ha più versioni concorrenti [debated]. Martin ed Emerick tornarono all'ADT analogico per gli album *Anthology*, considerandolo più caldo e meno sintetico del ritardo digitale (Wikipedia) [debated: opinione].

### 2.2 Harmonizer Eventide e micro-pitch

- **H910 (1975)**: primo effetto audio digitale in commercio secondo la cronologia aziendale. Combinava cambio d'altezza, ritardo fino a 112.5 ms e feedback. Il cambio d'altezza per "giunzione" (splice) del buffer di ritardo produceva un "glitch" udibile. Risoluzione d'altezza dell'1% su display a tre cifre. Gli ingegneri lo usavano per il double-tracking impostando **piccolissimi cambi d'altezza** (Eventide) [established]. Nota [our inference]: l'1% corrisponde a circa 17.2 cents, quindi un doubling impostato da display aveva almeno circa ±17 cents.
- **H949**: cronologia Eventide 1979, altre fonti 1977 [debated sulla data]. Primo cambio d'altezza "deglitched": usava l'**autocorrelazione** per scegliere punti di giunzione inudibili [established]. Risoluzione 0.1% (circa 1.7 cents) e modalità dedicata **MicroPitch (µPC)**, introdotta proprio perché l'H910 veniva usato per il doubling (Eventide) [established].
- **H3000, preset "Micro Pitch Shift"**: canale sinistro +9 cents, destro -9 cents, un po' di ritardo a destra. Da solo funziona come doubler stereo, mescolato con il segnale originale ispessisce la voce (Tozzoli 2020, recensione della versione plug-in) [debated: fonte di settore].
- L'algoritmo MicroPitch attuale offre due voci da -50 a +50 cents con ritardi fino a 2 s (scheda dell'app Eventide, vista solo come estratto di ricerca) [debated: fonte non aperta]. ±50 cents è quindi il range di riferimento del mercato per il micro-pitch.

### 2.3 Chorus ed ensemble: da Hammond ai BBD

- Bode (1984) ricostruisce le origini: una linea di ritardo a induttore variabile (Hanert) e poi un progetto Hammond con **più prese di ritardo e uno scanner capacitivo**. Mescolando il segnale diretto con quello modulato in frequenza si otteneva un "effetto corale" (Hanert 1950), descritto come base dei phaser successivi. Bode documenta anche i frequency shifter (Heck e Buerck 1956; modello Bode-Moog), che spostano tutte le parziali dello stesso numero di Hz [established].
- Differenza fisica [established: matematica]: un frequency shifter di Δf Hz produce battimenti alla stessa velocità su tutte le armoniche e rende il suono inarmonico. Un detune (cambio di rapporto) produce battimenti proporzionali al numero d'armonica (§2.6). Laroche e Dolson (1999a) ottengono un chorus nel dominio della frequenza spostando e copiando ogni picco spettrale di "pochi Hz".
- Dolson (1983, tesi) analizzò i suoni d'ensemble con un phase vocoder a inseguimento. Chandna et al. (2020) riassumono che la modulazione casuale delle parziali che battono è stata usata per creare l'effetto corale [established come esistenza].
- Ensemble a BBD [debated: fonti secondarie]: nel Roland CE-1, in modo chorus, la copia è ritardata di circa 1.5-4 ms (Universal Audio WebZine). Le macchine string ensemble tipo Solina sono descritte con 3 linee BBD modulate con fasi sfasate di 120° e una modulazione lenta poco sotto 1 Hz (recensione SOS e forum). Per la modellazione dei BBD: Huovilainen (2005), Raffel e Smith (2010).
- **Chorus "standard di settore"** (Dattorro 1997) [established]: originale più una copia con ritardo **sempre in movimento**; il risultato è un pettine di valli mobili. Nel chorus le valli sono indesiderate e se ne limita la profondità sommando quantità diverse di originale e copia (blend 1.0, copia 0.7071). Il chorus si distingue dal flanger soprattutto per il **ritardo minimo più alto**, per evitare il flanging, più marcato con ritardi piccoli.
- **"White chorus"** di Dattorro: centro del ritardo 400 campioni a 44.1 kHz (9.1 ms), escursione di picco 350 campioni (7.9 ms), velocità tipica 0.15 Hz, feedback negativo e interpolazione all-pass per un'approssimazione all-pass. In stereo due circuiti con LFO in quadratura (90°). Dattorro segnala l'effetto Haas come "fonte persistente di irritazione" e raccomanda un controllo del campo stereo all'uscita [established].

### 2.4 Perché un ritardo statico breve crea un filtro a pettine

```
y(t) = x(t) + g·x(t − τ)
|H(f)|² = 1 + g² + 2g·cos(2π f τ)
valli:  f_k = (2k + 1) / (2τ),   k = 0, 1, 2, …    (spaziatura 1/τ)
picco/valle = 20·log10[(1 + g) / (1 − g)]  dB
```
[established: matematica]

| τ | prima valle | spaziatura |
|---|---|---|
| 1 ms | 500 Hz | 1000 Hz |
| 5 ms | 100 Hz | 200 Hz |
| 10 ms | 50 Hz | 100 Hz |
| 20 ms | 25 Hz | 50 Hz |
| 30 ms | 16.7 Hz | 33 Hz |

| livello della copia | g | profondità picco/valle |
|---|---|---|
| 0 dB | 1.0 | infinita (cancellazione totale) |
| -3 dB | 0.707 | 15.3 dB |
| -6 dB | 0.5 | 9.5 dB |
| -9 dB | 0.354 | 6.4 dB |
| -12 dB | 0.25 | 4.4 dB |

Conseguenze:
- **Segnale periodico** (vocale cantata) [established: matematica]: l'armonica h ha fase relativa φ_h = 2π·h·f0·τ. Se f0·τ è intero, tutte le armoniche sono in fase (+6 dB a g = 1). Se f0·τ = n + ½, con g = 1 le armoniche dispari si cancellano. Esempio: f0 = 200 Hz e τ = 12.5 ms danno f0·τ = 2.5, quindi armoniche dispari cancellate; un semitono sopra (212 Hz) f0·τ = 2.65. **Con un ritardo fisso il timbro cambia a ogni nota**: è il suono "phasey" del doppio a ritardo statico [our inference sull'udibilità].
- **Rumore** (sibilanti, fricative, respiri): lo spettro piatto rende visibili tutte le valli, quindi il pettine si sente di più sulle consonanti che sulle vocali [our inference, coerente con la fisica].
- **Mono**: con l'originale a destra e la copia correlata a sinistra, all'ascolto stereo il pettine è debole, perché la somma avviene in aria e alle orecchie lungo percorsi diversi. Ricompare intero quando i canali vengono sommati elettricamente in mono. Dattorro descrive lo stesso fenomeno al contrario per il flanger stereo: se la modulazione dei due canali non è in fase, il pettine si attenua nella somma acustica in aria, quindi per il flanger raccomanda la stessa fase. Il sistema di protezione mono di ZYGOTE STEREO deve quindi misurare il doppio sommato in mono [established + our inference].
- Il **registro grave** è il più esposto: con τ = 10-20 ms le prime valli cadono a 25-50 Hz, dentro la fondamentale di basso e grancassa. Per questo ZVDA non deve raddoppiare il grave (§1.6) [our inference].

### 2.5 Ritardo che varia: il Doppler e il legame timing-pitch

Leggere una linea di ritardo con ritardo τ(t) variabile cambia l'altezza [established: Dattorro 1997, sez. 4.4]:

```
r(t) = 1 − dτ/dt                         (rapporto d'altezza istantaneo, τ in secondi)
cents(t) = 1200·log2 r(t) ≈ −1731·dτ/dt
τ(t) = τ0 + A·sin(2π f_m t)   →   rapporto estremo = 1 ∓ 2π·f_m·A   →   cents di picco ≈ 1731·2π·f_m·A
pitch costante: τ(t) = τ0 + (1 − r)·t, che prima o poi esce dalla linea (serve un "salto", §3.2)
```

| escursione A | velocità f_m | detune di picco |
|---|---|---|
| 0.5 ms | 1 Hz | 5.4 cents |
| 1 ms | 0.5 Hz | 5.4 cents |
| 1 ms | 1 Hz | 10.8 cents |
| 2 ms | 1 Hz | 21.6 cents |
| 7.9 ms | 0.15 Hz | 12.9 cents (white chorus di Dattorro) |

Limiti di pendenza: 1 cent equivale a 0.58 ms/s di variazione del ritardo, 5 cents a 2.9 ms/s, 10 cents a 5.8 ms/s.

Conseguenze [our inference]:
- Qualsiasi variazione continua del ritardo **è anche** un detune. Per spostare il timing senza un detune udibile bisogna limitare la pendenza: per restare sotto circa 5 cents serve una pendenza ≤ circa 3 ms/s. Spostare un segmento di 15 ms richiede quindi circa 5 s di rampa, oppure un **cambio di offset nei silenzi**, dove il "salto" non si sente.
- Viceversa un detune ottenuto con il Doppler sposta lentamente il timing: 10 cents per 4 s accumulano 23 ms. Serve un motore di pitch separato (§3) oppure un detune a media nulla, la cui integrale (il ritardo) resti limitata.
- Si può generare direttamente una traiettoria di ritardo casuale, liscia e limitata (per esempio 10-40 ms con rumore a 0.1 Hz) e ricavarne il detune. È l'ADT "randomizzato" alla Dattorro: timing e pitch variano insieme come nel nastro di Townsend. Con escursione di 15 ms e banda di 0.1 Hz si ha un detune di picco di circa 16 cents.
- L'interpolazione lineare di una linea modulata è un passa-basso variabile nel tempo, con "flutter" udibile o un "velo" sul suono. Dattorro raccomanda l'interpolazione all-pass, che per un chorus multivoce diventa critica [established]. Per ZYGOTE: interpolazione di Lagrange di 3° ordine o polifase, misurata in THD+N.

### 2.6 Battimenti da detune: perché "double", "chorus" o "stonato"

```
Δf_h = h·f0·(2^(c/1200) − 1) ≈ h·f0·c/1731        (battimento sull'armonica h)
```
[established: matematica]

| f0 | 5 cents | 10 cents | 20 cents | 50 cents |
|---|---|---|---|---|
| 110 Hz (fondamentale) | 0.32 Hz | 0.64 Hz | 1.28 Hz | 3.2 Hz |
| 220 Hz | 0.64 Hz | 1.27 Hz | 2.56 Hz | 6.4 Hz |
| 440 Hz | 1.27 Hz | 2.55 Hz | 5.1 Hz | 12.9 Hz |
| armonica intorno a 3 kHz (zona di presenza) | 8.7 Hz | 17.4 Hz | 34.9 Hz | 87.9 Hz |

Riferimenti percettivi (Fastl e Zwicker) [established]: la "fluctuation strength" ha un massimo con modulazioni intorno a 4 Hz e si estende fino a circa 20 Hz; la "roughness" inizia intorno a 15 Hz e ha un massimo intorno a 70 Hz per portanti di 1 kHz o più.

Lettura [our inference]:
- Con 5-10 cents i battimenti sulla fondamentale sono lenti (0.3-2.5 Hz): è lo "spessore" del double. Nella zona di presenza (2-4 kHz) però 10 cents producono già battimenti di 10-20 Hz, al confine della ruvidità.
- Con 20-50 cents la zona di presenza entra nella ruvidità (35-90 Hz): suono "chorus" o "stonato". Va bene per un effetto dichiarato, non per un double credibile.
- Il detune **statico** rende i battimenti regolari e quindi riconoscibili. Un detune che cambia lentamente e per segmento li rende irregolari.
- Questa è la base del tetto del detune in funzione di f0 (§1.6): fissando un battimento massimo di 2 Hz sulla fondamentale si ottengono circa 31 cents a 110 Hz, circa 16 a 220 Hz e circa 8 a 440 Hz.

### 2.7 Dove finisce il double e iniziano chorus e flanger

| Effetto | Ritardo | Modulazione | Detune risultante | Fonte |
|---|---|---|---|---|
| Vibrato (solo copia) | 0 / minimo / 5 ms | sinusoidale | periodico | Dattorro 1997 [established] |
| Flanger | 0 / 1 / 10 ms | sweep lento, valli profonde (blend = copia), feedback per accentuarle | piccolo | Dattorro 1997 [established] |
| Chorus | 1 / 5 / 30 ms | LFO periodico; white chorus 0.15 Hz con escursione di 7.9 ms | circa ±13 cents di picco nel white chorus (§2.5) | Dattorro 1997 [established] |
| Doubling | da 10 a 100 ms, nominale circa 20 | **randomizzata** | piccolo | Dattorro 1997 [established] |
| ADT storico | 8-12 ms, anche negativo | oscillatore mosso a mano | variabile | Abbey Road [established] |
| ADT "usuale" nei manuali di mix | 20 ms, copia a -3 dB | LFO 0.775 Hz | ±10 cents | Izhaki via Tamaru 2019 [debated] |
| Micro-pitch stereo | ritardo breve su un lato | nessuna | ±9 cents L/R | H3000 (Tozzoli 2020) [debated] |
| Slapback | 80-120 ms (circa 80 ms: "eco di Elvis" secondo una nota di Dattorro) | nessuna | 0 | White 2009; Dattorro [established] |

Dati d'ascolto disponibili:
- Tamaru et al. 2019: un doppio con variazione casuale modellata è preferito (72-74%) a un ADT a LFO [debated].
- Chandna et al. 2020: per l'unisono servono pitch e timing insieme [debated].
- Ternström 1993: preferito ≤ 5 cents di SD, tollerato fino a 14 [established].
- D'Amario 2019a e Hofmann 2017: soglie di asincronia [established].
- Uno studio DAFx-06 (*Categories of Perception for Vibrato, Flange, and Stereo Chorus: Mapping Out the Musically Useful Ranges of Modulation Rate and Depth for Delay-Based Effects*) ha fatto dare a 25 ascoltatori giudizi per categorie. Ha trovato tre regioni (troppo sottile, musicalmente utile, troppo estrema) simili per i tre effetti. **Non ho potuto leggere i valori numerici**: vanno recuperati prima di fissare i range dei controlli di modulazione [debated: non letto].

### 2.8 Regole

1. Il motore "double" usa **modulazione casuale e liscia**, non un LFO periodico. L'LFO periodico si tiene solo per un'eventuale modalità chorus esplicita [established + our inference].
2. Il ritardo nominale del doppio sta tra 10 e 40 ms; sotto 10 ms si entra nella zona flanger (0-10 ms), con un flanging forte nel primo ms [established].
3. La pendenza del ritardo è limitata dal detune che si accetta: ≤ 3 ms/s per restare sotto circa 5 cents (§2.5) [established: matematica].
4. Il detune statico non supera il tetto in funzione di f0 (§1.6) e cambia per segmento [our inference].
5. In stereo il doppio sinistro e quello destro hanno detune di segno opposto e offset temporali diversi, così il centro tonale resta fermo e l'immagine non scivola per effetto Haas [established come pratica; our inference per la regola].
6. A pari livello una copia correlata può cancellarsi del tutto nel mono. Di default il doppio sta da -3 a -9 dB e si misura sempre il mono (§2.4) [established: matematica].

---

## 3. Pitch shifting per micro-pitch (0-50 cents)

### 3.1 Requisiti

- Rapporto da 1 a 1.0293 (±50 cents), variabile campione per campione e senza scatti.
- CPU bassa: più voci, più istanze.
- Latenza del motore **≤ ritardo del doppio** (10-40 ms), così da non doverla dichiarare all'host; i ritardi negativi la richiedono comunque (§4.5).
- Spostamento di formanti trascurabile nel range "stesso cantante" (§3.5).
- Consonanti gestite a parte (§3.6).

### 3.2 Linea di ritardo (Doppler) con due prese e dissolvenza

Algoritmo [established nella forma generale: Dattorro 1997; manuale DAFX; H910/H949]:

```
// rapporto voluto r[n] = 2^(c[n]/1200); ritardo in campioni
dA[n+1] = dA[n] + (1 − r[n])               // con r > 1 il ritardo diminuisce
dB      = dA ± J                           // seconda presa, sfasata di un "salto" J
y[n]    = gA[n]·x(n − dA) + gB[n]·x(n − dB)
quando dA esce da [dmin, dmin + W]: dissolvenza verso B, poi A ← B (e si prepara una nuova B)
tempo fra due salti: T = W / |r − 1|
```

| finestra W | 10 cents | 25 cents | 50 cents |
|---|---|---|---|
| 20 ms | 3.45 s | 1.37 s | 0.68 s |
| 40 ms | 6.9 s | 2.75 s | 1.37 s |

Lettura [our inference]:
- Nel micro-pitch **i salti sono rari** (da uno ogni 0.7 s a uno ogni 7 s), a differenza dei grandi intervalli dove la finestra si attraversa di continuo. Gli artefatti tipici dei pitch shifter a ritardo sono quindi rari.
- Durante la dissolvenza escono due prese distanti J: per qualche decina di ms c'è un filtro a pettine con spaziatura 1/J.
- **Scelta del salto alla H949**: invece di un J fisso, si cerca J vicino a W che massimizzi la correlazione normalizzata tra le due prese su 10-20 ms. Per un segnale voiced questo J tende a un multiplo intero del periodo, e la giunzione diventa quasi invisibile. Eventide indica l'autocorrelazione per i punti di giunzione inudibili nell'H949 [established]; i dettagli sono nostri.
- **Salti programmati**: si eseguono di preferenza nei silenzi e nei tratti unvoiced, dove il doppio è comunque attenuato (§3.6). Così il salto si sente pochissimo.
- Proprietà utile: lo stesso meccanismo produce timing e pitch. La scalatura del vibrato richiede solo ±0.3 ms (§1.3).
- Costo O(1) per campione e per voce. Funziona anche su materiale polifonico (ZVDA).
- Difetti: le formanti si spostano del rapporto r (§3.5); l'interpolazione deve essere di buona qualità (§2.5).

### 3.3 TD-PSOLA

Algoritmo [established: Moulines e Charpentier 1990; rassegna in Moulines e Laroche 1995]:

```
analisi:  marche ta_i sincrone con il periodo P_i (epoche glottali)
grani:    s_i(n) = w_i(n)·x(n − ta_i),  w_i = finestra di Hann lunga circa 2·P_i
sintesi:  ts_{k+1} = ts_k + P(ts_k)/r ; ogni grano di sintesi usa il grano di analisi più vicino nel tempo
durata:   con r > 1 si duplica un periodo ogni 1/((r − 1)·f0) secondi per conservare la durata
```

Esempio [our inference, calcolo]: con 10 cents e f0 = 200 Hz si duplica un periodo ogni 0.86 s. È un salto di 5 ms nel timing, quasi impercettibile.

- Pro: le formanti restano dove sono, perché i grani non vengono ricampionati; qualità molto alta per piccole modifiche su voce monofonica [established].
- Contro: servono marche di periodo affidabili. Gli errori di marcatura producono ruvidità e glitch [established come principio]. Non funziona su materiale polifonico. Sui tratti unvoiced non c'è altezza da cambiare: lì si fa passare il segnale.
- Precedenti: Schnell et al. (2000) per un coro in tempo reale; Bristow-Johnson (1995) per l'analisi di uno shifter nel dominio del tempo con correzione delle formanti.
- Nota [our inference]: un ritardo che salta di un numero intero di periodi (§3.2) converge di fatto verso la logica di PSOLA. La differenza principale è che il Doppler ricampiona, quindi sposta le formanti, mentre PSOLA no.

### 3.4 Phase vocoder

- Il phase vocoder risale a Flanagan e Golden (1966). Il pitch shift classico combina allungamento temporale e ricampionamento, con un costo che dipende dal fattore (Laroche e Dolson 1999a) [established].
- Artefatto tipico, la "phasiness": viene dalla perdita di coerenza di fase verticale. Si riduce con il phase locking (identity, scaled), che dimezza anche il costo dell'algoritmo modificato (Laroche e Dolson 1999b) [established].
- **Spostamento dei picchi** (Laroche e Dolson 1999a) [established]. Si individuano i picchi (un bin più grande dei due vicini a sinistra e dei due a destra), si dividono le "regioni d'influenza" e si traslano:

```
Δω_p = (r − 1)·ω_p                      // spostamento del picco p
Z_u  = Z_{u−1}·exp(j·Δω_p·R)            // rotazione di fase cumulata, R = hop
```

  Con spostamenti di un numero intero di bin basta una sovrapposizione del 50%. Con spostamenti frazionari e interpolazione lineare serve il 75%: le bande laterali scendono da -21 dB a -51 dB. Il chorus si ottiene copiando ogni picco spostato di "pochi Hz".
- Problema specifico del micro-pitch [our inference]: 10 cents su 200 Hz equivalgono a 1.16 Hz, mentre un bin vale 23.4 Hz (N = 2048 a 48 kHz) o 46.9 Hz (N = 1024). Gli spostamenti sono quindi sempre frazionari: serve il 75% di sovrapposizione e un'interpolazione accurata. La latenza vale circa N campioni (21-43 ms) e i transitori vengono "spalmati".
- Per ZVDA su materiale polifonico denso è l'alternativa al Doppler, da adottare solo se le misure ne mostrano il vantaggio. Per la voce costa più del Doppler e di PSOLA senza un beneficio evidente nel range ±50 cents.

### 3.5 Formanti: quando serve preservarle

Spostamento d'inviluppo con un metodo che ricampiona (Doppler, resampling) [established: matematica]:

| detune | spostamento | su F1 = 500 Hz | su F2 = 1500 Hz |
|---|---|---|---|
| 5 cents | 0.29% | 1.4 Hz | 4.3 Hz |
| 10 cents | 0.58% | 2.9 Hz | 8.7 Hz |
| 20 cents | 1.16% | 5.8 Hz | 17.4 Hz |
| 50 cents | 2.93% | 14.7 Hz | 44 Hz |

La soglia differenziale per vocali isolate e in condizioni ideali vale circa 14 Hz nella regione di F1 (Kewley-Port e Watson 1994). Le fonti secondarie riportano percentuali diverse, circa 1-3% [established, con incertezza sulle percentuali].

Lettura [our inference]:
- Fino a ±15-20 cents lo spostamento di formante è sotto soglia o al limite, e per di più in un mix dove il doppio è mascherato dalla voce principale. **Non serve correggerlo.**
- Verso ±50 cents lo spostamento può superare la soglia su F2: la correzione diventa un'opzione delle modalità "wide", da misurare.
- Uno spostamento di formanti voluto (diverso tratto vocale, smear del 7% come in Ternström 1993) è un altro effetto ("altro cantante"), da non mescolare con il doppio "stesso cantante".

### 3.6 Consonanti e sibilanti nei doppi

Perché le "s" e le "t" doppiate fanno "flam":
1. **Transitori.** Esplosioni di occlusive e attacchi di consonante sono eventi brevi, simili a click. La fusione per precedenza vale fino a circa 5 ms per i click contro circa 40 ms per i suoni continui, e l'ordine temporale si percepisce da 15-20 ms (citati in D'Amario 2019a) [established]. Un secondo evento 15-30 ms dopo si sente quindi come raddoppio: la "t-t" [our inference].
2. **Sibilanti.** Sono rumore a banda larga. Con due take indipendenti, una "s" non allineata si sente più lunga o doppia. Con una copia correlata (ADT) a ritardo fisso, il pettine diventa udibile proprio sullo spettro piatto del rumore (§2.4) [our inference sull'udibilità].
3. **Energia.** La sibilanza ha la massima energia intorno a 3-6 kHz, in alcune voci più in alto; nell'esempio di Houghton 4-6 kHz con contenuto sopra 10 kHz. Due sibilanti sommate fanno salire il livello proprio dove l'udito è sensibile (Houghton 2020) [established come pratica].

Pratica di studio documentata:
- Se le "s" dei doppi e dei cori non sono allineate il risultato suona sciatto, soprattutto se le parti sono distribuite nel panorama. Le "s" si possono anche spostare su una traccia separata e attenuarle (Houghton 2020) [established come pratica].
- Le finali dure come la "T" possono suonare confuse: si chiede al cantante di ammorbidirle nella seconda take, si accorciano le consonanti con un inviluppo di volume, si dividono le parole in sillabe e si allungano o comprimono (White 2009) [established come pratica].
- **VocAlign** analizza "Guide" e "Dub" con analizzatori di spettro, ricava un percorso di "time warping" e allunga o comprime il Dub lungo quel percorso (manuale Synchro Arts). Le recensioni lo indicano per eliminare il "flutter" delle "s" multiple nei doppi (MusicRadar) [established come pratica].
- Lasciare le "s" su un solo strato e toglierle dagli altri è una pratica diffusa, ma non l'ho trovata documentata nelle fonti consultate [debated].

Regole per ZVPI (**Consonant Guard**) [our inference]:
1. Nei frame classificati come sibilante, fricativa o esplosione occlusiva (§4), il doppio viene **attenuato** (default -12 dB "tight", -6 dB "loose"; attacco 2-5 ms, rilascio 20-40 ms). È più sicuro che spostarlo nel tempo, perché non crea salti di ritardo.
2. In alternativa, l'offset temporale viene portato verso 0-5 ms durante la consonante. Con ritardo quasi zero la copia correlata non produce un pettine nella banda utile, solo una somma di livello.
3. Il detune non si applica ai tratti unvoiced: non c'è altezza da spostare, e il Doppler aggiungerebbe solo pettini.
4. I salti del motore (§3.2) si spostano nei tratti attenuati.
5. Su ZVDA vale lo stesso principio per i transitori percussivi: tenerli stretti (3-10 ms) o attenuare l'attacco del doppio.

### 3.7 Scelte consigliate

- **ZVPI**: Doppler a due prese con salti ottimizzati per correlazione e programmati nei silenzi o nei tratti unvoiced; offset di pitch per nota o frase guidati da YIN; scalatura del vibrato; Consonant Guard. In seguito, una modalità "HQ" PSOLA da valutare con test A/B [our inference].
- **ZVDA**: Doppler con traiettorie di ritardo casuali e limitate, crossover sul grave, transitori stretti. Phase vocoder a picchi solo se misurato migliore su materiale polifonico denso [our inference].
- Qualsiasi scelta va misurata: CPU per voce, latenza, THD+N dell'interpolazione, deviazione spettrale del mono e test d'ascolto (§6).

---

## 4. Voiced/unvoiced, onset, consonanti e frasi in tempo reale

### 4.1 Feature economiche e causali

```
E[m]     = 10·log10( (1/N)·Σ x²[n] + ε )                                     energia del frame
ZCR[m]   = (fs/N)·½·Σ |sgn(x[n]) − sgn(x[n−1])|                              incroci per secondo (frame a media nulla)
ρ1[m]    = Σ x[n]·x[n−1] / Σ x²[n]                                           autocorrelazione a passo 1
HFR[m]   = E_HP(> circa 4 kHz) / E_tot                                       rapporto di energia in alta frequenza
d(τ)     = Σ (x[n] − x[n+τ])² ;  d'(τ) = d(τ) / [(1/τ)·Σ_{j=1..τ} d(j)]       YIN, passi 2-3
SFlog[m] = Σ_k H( log(1 + λ|X_m(k)|) − log(1 + λ|X_{m−1}(k)|) ),  H(x) = (x + |x|)/2   spectral flux logaritmico
```

- **ZCR**: i suoni voiced sono più "lisci" e oscillano lentamente, mentre le fricative non sonore arrivano a circa 3000 incroci al secondo. È un conteggio intero, quindi richiede segmenti non troppo brevi e un segnale a media nulla. Il libro suggerisce ρ1 come alternativa continua, stimabile anche su segmenti brevi, con lo stesso costo O(N) (Bäckström et al., libro Aalto) [established]. Una sinusoide pura ha 2·f0 incroci al secondo; una vocale cantata, dominata dalla parte grave dello spettro, sta di solito tra alcune centinaia e poco più di mille incroci al secondo [our inference, da verificare sul nostro set].
- Atal e Rabiner (1976) classificavano voiced, unvoiced e silenzio con 5 misure su blocchi di 10 ms: incroci per lo zero, energia, correlazione tra campioni adiacenti, primo coefficiente LPC e energia dell'errore di predizione. Non ho recuperato le loro percentuali d'errore [established per le feature].
- HFR con un semplice filtro passa-alto (biquad) non richiede FFT ed è il rivelatore più diretto delle sibilanti (energia a 3-6 kHz e oltre, §3.6) [our inference].

### 4.2 YIN: periodicità e altezza

de Cheveigné e Kawahara (2002) [established]:
- Errore grossolano (stima più del 20% lontana dal riferimento laringografico), passo per passo: autocorrelazione 10.0%, funzione differenza 1.95%, differenza media cumulativa normalizzata 1.69%, soglia assoluta 0.78%, interpolazione parabolica 0.77%, miglior stima locale **0.50%**. Valori ottenuti con finestra di integrazione di 25 ms, ricerca 40-800 Hz e soglia 0.1.
- Circa il 99% delle stime entro il 20%, il 94% entro il 5%, circa il 60% entro l'1%. La soglia "non richiede taratura fine".
- La finestra di integrazione non deve essere più corta del periodo più lungo previsto: vale la regola pratica di "due periodi massimi" di segnale.
- **Voicing**: il valore minimo di d' è una misura di aperiodicità e "sembra una buona base" per decidere voiced/unvoiced, magari combinato con l'energia. Gli autori avvertono però che identificare il voicing con la periodicità non è soddisfacente, perché alcune forme di voicing sono intrinsecamente irregolari: creaky, diplofonia, falsetto [established come avvertenza].
- Il paper valuta il parlato con riferimento laringografico, non il canto. L'accuratezza sul canto va misurata [our inference].

### 4.3 Onset e consonanti

- **Spectral flux online** (Böck, Krebs e Schedl 2012) [established]. Dataset di 321 brani con 25 966 onset combinati, di cui solo 306 vocali; frame di 2048 campioni a 44.1 kHz, hop 10 ms, tolleranza ±25 ms.
  - Risultati online (F / precisione / richiamo): SF 74.5/76.3/72.8%; SF log 76.1%; SF log filtrato **80.3**/88.3/73.5%; rete neurale online 81.7%.
  - Con parametri ben scelti, i risultati online sono nello stesso ordine di quelli offline (guadagno medio offline dello 0.25%). Logaritmo e sbiancamento adattivo migliorano tutti i metodi.
- **Il canto è più difficile** [established]:
  - D'Amario et al. (2019b), su registrazioni di duo vocali, ottengono il 78% entro 50 ms con un metodo che usa anche l'elettroglottografo, e lo confrontano con circa il 60% delle tecniche dello stato dell'arte presentate al MIREX 2016.
  - Gong e Serra (2018), su canto jingju, riportano F1 di circa 75% per gli onset di fonema e sillaba (CNN più HMM, tolleranza 25 ms) contro circa 41-45% della baseline (numeri da estratto).
  - La F-measure dipende molto dalla finestra di tolleranza: non si confrontano numeri con tolleranze diverse.
- Per ZVPI non serve trovare tutti gli onset musicali: servono **confini di segmento** e **consonanti** [our inference]. Le consonanti si rilevano bene con HFR, ZCR e aperiodicità, molto più facili delle note legate. Gli onset tra vocali legate (cambio di nota senza consonante) si possono ricavare dai salti di f0 di YIN.

### 4.4 Segmentazione in frasi

- Precedente: Chandna et al. (2020) spostano nel tempo le porzioni voiced, oppure i tratti tra due silenzi più lunghi di **80 ms**, per creare cloni d'unisono [established come metodo].
- Proposta [our inference]:
  - **silenzio** quando E scende sotto il rumore di fondo stimato più 12 dB, con mantenimento di 60 ms;
  - **confine di frase** con un silenzio ≥ 120 ms, oppure con un respiro (rumore a banda larga, basso livello, ≥ 150 ms, HFR medio, ZCR alto, aperiodico);
  - **confine di sillaba** con un picco di SFlog, una consonante rilevata, o un salto di f0 di almeno 80 cents tra note stabili.

### 4.5 Pipeline proposta, latenza e determinismo

Pipeline [our inference]:

```
VELOCE   (finestre 5 ms, hop 1-2.5 ms):  E, ZCR, ρ1, HFR        → silenzio / sibilante / esplosione   latenza circa 5-8 ms
LENTO    (YIN su segnale decimato a circa 12 kHz, finestra 25-40 ms, hop 5 ms): d'_min, f0 → voiced e nota   latenza circa 30-45 ms
ONSET    (FFT 1024, hop 5 ms):        SFlog + peak picking online (soglia + media passata + distanza minima 30 ms)
STATO    con isteresi (2-3 hop) per evitare oscillazioni
DECISIONI per il doppio: offset per segmento, detune per nota, Consonant Guard, programmazione dei salti
```

Regole decisionali di partenza (da tarare su dati annotati):
- voiced se d'_min < 0.2 e ρ1 > 0.4 sopra il gate;
- sibilante se non voiced e (HFR > 0.5 oppure ZCR > 3000/s);
- esplosione se c'è un picco di SFlog con HFR in salita, durata < 30 ms.

Latenza [our inference]:
- Il doppio suona ciò che l'originale ha suonato D ms prima, quindi **l'analisi ha D ms di lookahead gratuito** sul materiale del doppio.
- Con D ≥ 10-15 ms il percorso veloce (5-8 ms) fa intervenire il Consonant Guard in tempo senza latenza aggiunta.
- Il percorso lento (30-45 ms) arriva dopo l'attacco della nota, il che va bene: anche un cantante corregge l'intonazione dopo circa 200 ms (Grell 2009). Gli offset di pitch si applicano con una rampa dopo l'attacco.
- Gli offset **negativi** (doppio in anticipo, possibile nell'ADT di Abbey Road) richiedono una latenza dichiarata all'host (PDC) pari almeno all'anticipo massimo più la latenza d'analisi. La specifica del progetto vieta di nascondere la latenza: va dichiarata e documentata.

Determinismo [our inference]:

```
u(k)      = hash32(seed XOR (k · 0x9E3779B9)) / 2^32                       uniforme in [0,1), "counter-based"
rumore(t) = interpolazione_liscia( u(⌊t/L⌋), u(⌊t/L⌋ + 1), frazione(t/L) )  value noise ancorato alla timeline
par_seg   = Φ⁻¹( u( hash(seed, round(t_onset / 10 ms)) ) )                  gaussiano per segmento
```

- t è la posizione in campioni sulla timeline dell'host quando il trasporto è in play, altrimenti un contatore interno.
- Niente `rand()` globali né stato che dipenda dalla dimensione del blocco; aggiornamenti per campione.
- Test: render offline ripetuto, poi render con blocchi di 32, 512 e 4096 campioni, con confronto bit a bit.
- Limite noto: partendo da metà brano, gli stimatori con memoria (rumore di fondo, isteresi) hanno un transitorio d'avvio. I risultati convergono dopo il tempo di memoria più lungo, da documentare (circa 1 s).

CPU [our inference, stime da misurare]:
- YIN a 12 kHz, con finestra di 300 campioni, ritardi fino a 200 (60 Hz) e hop di 5 ms: circa 12 milioni di moltiplicazioni-somme al secondo per voce, pochi punti percentuali di un core con SIMD. Riducibile con la funzione differenza via FFT o con hop di 10 ms.
- Doppler a due prese con Lagrange di 3° ordine: trascurabile.
- SFlog con FFT 1024 ogni 5 ms: trascurabile.

### 4.6 Accuratezza attesa e cosa misurare

- Non esistono numeri pubblicati per questa pipeline: ogni accuratezza va **misurata** su un set annotato a mano (voci maschili gravi, femminili acute, aspirate, creaky, rap e parlato; lingue ricche di sibilanti, incluso l'italiano con "s" e "z") [our inference].
- Metriche: precisione e richiamo per le classi silenzio/voiced/sibilante/esplosione a livello di frame; F-measure degli onset con tolleranza dichiarata (±25 ms come Böck 2012); errore grossolano di f0 come in YIN.

---

## 5. Cosa NON dichiarare

1. Che il doppio sia "indistinguibile" da un double-tracking reale: nessun test lo dimostra, e fraseggio, respiri e testo restano identici (§1.5).
2. Che crei una "nuova performance" o una "interpretazione indipendente" in senso letterale. Va detto che genera **variazioni plausibili di timing, intonazione, vibrato e livello** della stessa take.
3. Superiorità rispetto a ADT, chorus, MicroPitch o altri doubler senza test d'ascolto ripetibili (specifica del progetto, regola 18).
4. "Nessun filtro a pettine in mono": qualsiasi copia correlata produce un pettine nel mono. Si può dichiarare solo la riduzione misurata (dB di deviazione spettrale del mono rispetto alla somma in potenza).
5. "Preserva le formanti" se il motore è a Doppler. Si può dichiarare uno spostamento ≤ 1.2% fino a ±20 cents (§3.5).
6. "Zero latenza" se sono attivi gli offset negativi o la modalità HQ (§4.5).
7. "AI" o "machine learning": il progetto usa DSP e la specifica vieta l'ML dove un DSP più semplice basta (regola 14).
8. Accuratezze di rilevamento (V/UV, onset) non misurate sul nostro set annotato.
9. Valori "naturali" di timing e intonazione dei doppi pop come fatti misurati: oggi sono **inferenze** da dati corali e di duo (§1). Diventeranno fatti solo dopo la misura proposta in §6.

---

## 6. Questioni aperte e piano di verifica

1. **Corpus di doppi reali**. Raccogliere multitraccia con doppi veri (registrati da noi o con licenza) e misurare:
   - offset per sillaba (allineamento con DTW su feature spettrali, come fa VocAlign);
   - differenza di pitch per nota (YIN);
   - differenza di vibrato (frequenza, estensione, fase);
   - differenze di livello per frase.

   Questi dati sostituiranno i default inferiti della tabella §1.6.
2. **Test d'ascolto**:
   - scelta forzata "quale sembra un double vero" come in Tamaru (2019), contro un doppio reale;
   - test MUSHRA con il doppio reale come riferimento nascosto;
   - valutazione della colorazione nel mono.
3. **Misure oggettive**: deviazione spettrale del mono rispetto alla somma in potenza; coerenza tra i canali; istogrammi di asincronia e detune in uscita contro quelli bersaglio; CPU per voce; latenza; test bit-exact di determinismo.
4. **Valori dello studio DAFx-06** sulle categorie percettive: recuperarli per fissare i range di rate e depth.
5. **Dibattuti da chiarire con i nostri test**: quanto contano i timbri (Chandna) rispetto a pitch e timing; l'ottimo tra Doppler e PSOLA per la voce; se il Consonant Guard per attenuazione sia preferito all'allineamento.

---

## Fonti

Il tipo di fonte è indicato tra parentesi quadre. "(PubMed)" indica metadati o abstract recuperati tramite PubMed.

**Canto d'insieme, intonazione, timing**
- Ternström, S. (1993). Perceptual evaluations of voice scatter in unison choir sounds. *Journal of Voice*, 7(2), 129-135. [doi:10.1016/S0892-1997(05)80342-X](https://doi.org/10.1016/S0892-1997(05)80342-X) (PubMed) [peer-reviewed]. Versione precedente: STL-QPSR 32, 41-49 (1991), citata in Chandna et al. 2020.
- Rossing, T. D., Sundberg, J., Ternström, S. (1987). Acoustic comparison of soprano solo and choir singing. *JASA*, 82(3), 830-836. [doi:10.1121/1.395281](https://doi.org/10.1121/1.395281) (PubMed) [peer-reviewed]
- Cuesta, H., Gómez, E., Martorell, A., Loáiciga, F. (2018). Analysis of intonation in unison choir singing. *Proc. ICMPC15/ESCOM10*, Graz, 125-130. Repository UPF: https://repositori.upf.edu/items/fc7337cd-8275-4878-aad3-118a47f036be [atti di convegno]
- Chandna, P., Cuesta, H., Gómez, E. (2020). A deep learning based analysis-synthesis framework for unison singing. *Proc. ISMIR 2020*, Montréal. https://arxiv.org/abs/2009.09875 [atti di convegno]
- Dai, J., Dixon, S. (2019). Singing together: Pitch accuracy and interaction in unaccompanied unison and duet singing. *JASA*, 145(2), 663-675. [doi:10.1121/1.5087817](https://doi.org/10.1121/1.5087817) [peer-reviewed]
- Mauch, M., Frieler, K., Dixon, S. (2014). Intonation in unaccompanied singing: Accuracy, drift, and a model of reference pitch memory. *JASA*, 136(1), 401 e seguenti. [doi:10.1121/1.4881915](https://doi.org/10.1121/1.4881915) [peer-reviewed; numeri da abstract]
- Grell, A., Sundberg, J., Ternström, S., Ptok, M., Altenmüller, E. (2009). Rapid pitch correction in choir singers. *JASA*, 126(1), 407-413. [doi:10.1121/1.3147508](https://doi.org/10.1121/1.3147508) (PubMed) [peer-reviewed]
- D'Amario, S., Daffern, H., Bailes, F. (2018). Synchronization in singing duo performances: The roles of visual contact and leadership instruction. *Frontiers in Psychology*, 9, 1208. [doi:10.3389/fpsyg.2018.01208](https://doi.org/10.3389/fpsyg.2018.01208) (PubMed) [peer-reviewed]. Fonte anche per Rasch (1979, *Acustica* 43, 121-131) e Wing et al. (2014), citati.
- D'Amario, S., Daffern, H., Bailes, F. (2019a). Perception of synchronization in singing ensembles. *PLoS ONE*, 14(6), e0218162. [doi:10.1371/journal.pone.0218162](https://doi.org/10.1371/journal.pone.0218162) (PubMed) [peer-reviewed]. Fonte anche per Wallach et al., Hirsh, Bregman e Pinker, Goebl e Parncutt, citati.
- D'Amario, S., Daffern, H., Bailes, F. (2019b). A new method of onset and offset detection in ensemble singing. *Logopedics Phoniatrics Vocology*, 44(4), 143-158. [doi:10.1080/14015439.2018.1452977](https://doi.org/10.1080/14015439.2018.1452977) (PubMed) [peer-reviewed]
- Hofmann, A., Wesolowski, B. C., Goebl, W. (2017). The tight-interlocked rhythm section: Production and perception of synchronisation in jazz trio performance. *Journal of New Music Research*. https://pmc.ncbi.nlm.nih.gov/articles/PMC5706983 [peer-reviewed]
- Bretos, J., Sundberg, J. (2003). Measurements of vibrato parameters in long sustained crescendo notes as sung by ten sopranos. *Journal of Voice*, 17(3), 343-352. [doi:10.1067/s0892-1997(03)00006-7](https://doi.org/10.1067/s0892-1997(03)00006-7) (PubMed) [peer-reviewed]
- Prame, E. (1994). Measurements of the vibrato rate of ten singers. *JASA*, 96, 1979-1984. [peer-reviewed; valori di frequenza solo da fonte secondaria]
- Desain, P., Aarts, R., Honing, H., Timmers, R. (1999). Rhythmic aspects of vibrato. In P. Desain e W. L. Windsor (a cura di), *Rhythm Perception and Production*, Swets & Zeitlinger, 203-216. https://mcg.uva.nl/mcg-2023/papers/dhat-2/dhat-2.html [capitolo]

**Doubling, ADT, sintesi d'unisono**
- Tamaru, H., Saito, Y., Takamichi, S., Koriyama, T., Saruwatari, H. (2019). Generative moment matching network-based random modulation post-filter for DNN-based singing voice synthesis and neural double-tracking. *Proc. IEEE ICASSP 2019*. https://arxiv.org/abs/1902.03389 [atti di convegno]. Fonte anche dei parametri ADT presi da Izhaki, R., *Mixing Audio: Concepts, Practices and Tools* (citato). Versione successiva dello stesso gruppo: *Generative Moment Matching Network-Based Neural Double-Tracking for Synthesized and Natural Singing Voices* (vista solo come titolo, scheda ResearchGate: https://www.researchgate.net/publication/339612252).
- Schnell, N., Peeters, G., Lemouton, S., Manoury, P., Rodet, X. (2000). Synthesizing a choir in real-time using Pitch Synchronous Overlap Add (PSOLA). *Proc. ICMC 2000*, Berlino. [atti di convegno; solo abstract]
- Bonada, J. (2005). Voice solo to unison choir transformation. *118th AES Convention*, Barcellona (numero del paper indicato come 6362 o 6361 in pagine AES diverse). [atti di convegno; solo abstract]
- Dolson, M. B. (1983). *A tracking phase vocoder and its use in the analysis of ensemble sounds*. Tesi di dottorato, California Institute of Technology (citata in Chandna et al. 2020). [tesi]
- Abbey Road Studios. *Inside Abbey Road: Artificial Double Tracking*. https://www.abbeyroad.com/news/inside-abbey-road-artificial-double-tracking-2530 [fonte primaria storica, senza data]
- Wikipedia. *Automatic double tracking* (consultata il 2026-12-22). https://en.wikipedia.org/wiki/Automatic_double_tracking. Cita Lewisohn, M. (1988), *The Complete Beatles Recording Sessions*, e Martin, G. (1979), *All You Need Is Ears*. [enciclopedia; secondaria]
- Eventide Audio. *Company timeline*. https://www.eventideaudio.com/?p=97504 [produttore]
- Eventide Audio. *Flashback #7.2: H949 – The New One*. https://www.eventideaudio.com/flashback-7-2-h949-the-new-one/ [produttore]
- Tozzoli, R. (27 maggio 2020). Eventide H3000 Factory Plug-In – A Real-World Review. *Mix*. https://www.mixonline.com/?p=115705 [rivista di settore]
- Eventide. Scheda dell'app MicroPitch. https://apps.apple.com/app/micropitch/id1463785645 [produttore; visto solo come estratto di ricerca]
- White, P. (aprile 2009). Double-tracking Vocals. *Sound On Sound*. https://www.soundonsound.com/techniques/double-tracking-vocals [rivista di settore]
- Houghton, M. (settembre 2020). Managing Sibilance. *Sound On Sound*. https://www.soundonsound.com/techniques/managing-sibilance [rivista di settore]
- Walden, J. (aprile 2026). Cubase 15: Vocal Doubling Techniques. *Sound On Sound*. https://www.soundonsound.com/techniques/cubase-15-vocal-doubling-techniques [rivista di settore]
- Synchro Arts. *VocAlign 6 Standard User Guide: What is VocAlign*. https://www.synchroarts.com/manuals/VocAlign6Standard/Manual/HTML/what-is-vocalign-6-standard.html [manuale produttore]
- MusicRadar. Recensione di Synchro Arts VocAlign Project 3. https://www.musicradar.com/reviews/tech/synchro-arts-vocalign-project-3-261734 [rivista di settore; da estratto]

**Effetti a ritardo modulato, chorus, BBD**
- Dattorro, J. (1997). Effect Design, Part 2: Delay-Line Modulation and Chorus. *Journal of the Audio Engineering Society*, 45(10), 764-788. https://ccrma.stanford.edu/~dattorro/EffectDesignPart2.pdf [peer-reviewed, tutorial]
- Bode, H. (1984). History of Electronic Sound Modification. *JAES*, 32(10), 730-738. Ristampa: https://electroacoustique.ca/en/econtact/13_4/bode_history/ [peer-reviewed, storico]
- *Categories of Perception for Vibrato, Flange, and Stereo Chorus: Mapping Out the Musically Useful Ranges of Modulation Rate and Depth for Delay-Based Effects*. *Proc. DAFx-06*, Montréal. https://dafx.de/paper-archive/details/o5E1oJMJjW58SzTgLy5Bsg [atti di convegno; autori e valori non verificati, letto solo l'abstract]
- Huovilainen, A. (2005). Enhanced digital models for analog modulation effects. *Proc. DAFx-05*. https://dafx.de/paper-archive/details/jPSmVsZq6Xn0nTNK6sygIQ [atti di convegno; solo abstract]
- Raffel, C., Smith, J. O. (2010). Practical modeling of bucket-brigade device circuits. *Proc. DAFx-10*. https://dafx.de/paper-archive/details/JhVfAOFXD1lAtctkMTUODg [atti di convegno; solo abstract]
- Universal Audio WebZine (aprile 2005). Articolo su Roland CE-1 e Dimension D. https://www.uaudio.com/webzine/2005/april/text/content2.html [rivista di produttore; solo estratto]
- Sound On Sound. Recensione di Arturia Solina V. https://www.soundonsound.com/reviews/arturia-solina-v [rivista di settore; solo estratto]

**Psicoacustica**
- Litovsky, R. Y., Colburn, H. S., Yost, W. A., Guzman, S. J. (1999). The precedence effect. *JASA*, 106(4), 1633-1654. [doi:10.1121/1.427914](https://doi.org/10.1121/1.427914) (PubMed) [peer-reviewed, rassegna]
- Moore, B. C. J., Glasberg, B. R., Peters, R. W. (1986). Thresholds for hearing mistuned partials as separate tones in harmonic complexes. *JASA*, 80(2), 479-483. [doi:10.1121/1.394043](https://doi.org/10.1121/1.394043) (PubMed) [peer-reviewed]
- Kewley-Port, D., Watson, C. S. (1994). Formant-frequency discrimination for isolated English vowels. *JASA*, 95(1), 485-496. [peer-reviewed; numeri da abstract e fonti secondarie]
- Fastl, H., Zwicker, E. (2007). *Psychoacoustics: Facts and Models*, 3ª ed., Springer, capitoli su fluctuation strength e roughness. https://rd.springer.com/chapter/10.1007/978-3-540-68888-4_10 [libro; valori da estratti]

**Pitch shifting**
- Moulines, E., Charpentier, F. (1990). Pitch-synchronous waveform processing techniques for text-to-speech synthesis using diphones. *Speech Communication*, 9(5-6), 453-467. [peer-reviewed]
- Moulines, E., Laroche, J. (1995). Non-parametric techniques for pitch-scale and time-scale modification of speech. *Speech Communication*, 16(2), 175-205. [doi:10.1016/0167-6393(94)00054-E](https://doi.org/10.1016/0167-6393(94)00054-E) [peer-reviewed, rassegna]
- Laroche, J., Dolson, M. (1999a). New phase-vocoder techniques for pitch-shifting, harmonizing and other exotic effects. *Proc. IEEE WASPAA 1999*, New Paltz, 91-94. https://www.ee.columbia.edu/~dpwe/papers/LaroD99-pvoc.pdf [atti di convegno]. Versione su rivista: *JAES*, 47(11), 928-936 (1999).
- Laroche, J., Dolson, M. (1999b). Improved phase vocoder time-scale modification of audio. *IEEE Transactions on Speech and Audio Processing*, 7(3), 323-332. [peer-reviewed]
- Flanagan, J. L., Golden, R. M. (1966). Phase vocoder. *Bell System Technical Journal*, 45, 1493-1509 (citato in Laroche e Dolson 1999a). [peer-reviewed]
- Bristow-Johnson, R. (1995). A detailed analysis of a time-domain formant-corrected pitch-shifting algorithm. *JAES*, 43(5), 340-352. [peer-reviewed; solo abstract]

**Rilevamento: voiced/unvoiced, f0, onset**
- de Cheveigné, A., Kawahara, H. (2002). YIN, a fundamental frequency estimator for speech and music. *JASA*, 111(4), 1917-1930. [doi:10.1121/1.1458024](https://doi.org/10.1121/1.1458024) [peer-reviewed]
- Böck, S., Krebs, F., Schedl, M. (2012). Evaluating the online capabilities of onset detection methods. *Proc. ISMIR 2012*, Porto, 49-54. [doi:10.5281/zenodo.1416036](https://doi.org/10.5281/zenodo.1416036) [atti di convegno]
- Gong, R., Serra, X. (2018). Singing voice phoneme segmentation by hierarchically inferring syllable and phoneme onset positions. *Proc. Interspeech 2018*. https://arxiv.org/abs/1806.01665 [atti di convegno; F1 da estratto]
- Atal, B. S., Rabiner, L. R. (1976). A pattern recognition approach to voiced-unvoiced-silence classification with applications to speech recognition. *IEEE Transactions on Acoustics, Speech, and Signal Processing*, 24(3), 201-212. [peer-reviewed; solo feature, percentuali non recuperate]
- Bäckström, T., et al. *Introduction to Speech Processing*, sezione "Zero-crossing rate". Aalto University, libro online, senza data. https://speechprocessingbook.aalto.fi/representations/zero-crossing-rate [libro didattico]
