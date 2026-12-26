# Dati, addestramento e gli errori da non rifare

ZYGOTE STEREO, studio sull'intelligenza artificiale. 26 dicembre 2026. **Nessun dato scaricato, nessun addestramento, nessuna prova.** Vale per la rete di
[`separazione_spaziale.md`](separazione_spaziale.md). Fonti `[D…]` e `[E…]` in [`bibliografia.md`](bibliografia.md); le licenze sono state lette attraverso uno strumento che riassume le
pagine: **ognuna va riletta sull'originale prima di scaricare**. Non è un parere legale.

## 1. Regola

L'addestramento vero parte **solo su ordine del proprietario**, ogni volta. Prima di chiederlo si dicono i minuti esatti, che cosa parte e che cosa aspettarsi. Prima ancora, ogni errore che si può
trovare sulla carta o sul processore va trovato lì: il capitolo 5 li elenca, con la cifra che sono costati negli altri progetti ZYGOTE.

## 2. I dati

**Il materiale giusto è mono e asciutto.** Pan, ritardi, doppie e riverberi li mettiamo noi: la verità è nota per costruzione. Uno stem già stereo porta dentro un'immagine sconosciuta.

### Già in casa, 0 GB da scaricare

| Raccolta | Che cosa | Ore | Licenza (dai registri degli altri progetti) |
|---|---|---|---|
| VocalSet | canto, 20 professionisti | 8,8 | CC BY 4.0 |
| URSing, solo voce | 65 canzoni pop | 4,1 | CC BY 4.0 |
| LM-SSD, senza chitarra | 12 canzoni | 3,5 | CC BY 4.0 |
| GuitarSet | chitarra acustica, 6 musicisti | 3 | CC BY 4.0 |
| strumenti di FSD50K e ARCA23K | note e frasi | 5 | CC0 e CC BY 3.0, clip per clip |
| TinySOL | 2 913 note d'orchestra | – | CC BY 4.0 |
| stanze misurate di sette raccolte | risposte impulsive | – | CC BY 4.0, MIT |

**Bastano per il pilota.** Circa 24 ore; mancano batteria, basso, tastiere e synth.

### Da scaricare solo se il pilota vince

| Raccolta | Che cosa | GB | Licenza letta | Nota |
|---|---|---|---|---|
| Slakh2100, solo l'inizio | basso, tastiere, synth, archi, fiati: 30 ore di mix in tracce separate, mono | circa 22 (stima) | CC BY 4.0 | resa con strumenti virtuali commerciali: i contratti a monte non sono verificati |
| E-GMD, una parte | batteria, 43 kit | circa 4 (stima) | CC BY 4.0 | lettura parziale dal server da provare |
| Guitar-TECHS | chitarra elettrica diretta | 4,1 | CC BY 4.0 | tre chitarristi |
| Detmold SRIR | 600 risposte multicanale di tre sale | 1,0 | CC BY 4.0 | |
| **Totale** | | **circa 31** | | con gli archivi interi circa 200 |

Alternativa più pulita a Slakh2100: SPDMX (fine 2026, CC BY 4.0, soundfont ridistribuibili), ma meno pop e peso non dichiarato. Chi ha addestrato un separatore solo su SPDMX ha ottenuto 9,5 dB sui
propri brani e **−0,5 su musica vera** (D2): i dati sintetici da soli non bastano, l'esame deve essere fatto di musica vera.

**Non entrano nei pesi** MUSDB18, MedleyDB, MoisesDB, MTG-Jamendo (non commerciali o solo didattici) e URMP (nessuna licenza sulla pagina). Se si possano usare per *misurare* è una domanda aperta anche negli altri registri.

**Scoperti:** sintetizzatori larghi, chitarre doppiate vere, voci pop trattate. Si costruiscono da tracce mono, con la verità nota.

### Decisioni del proprietario (servono solo se si fa la rete)

| Domanda | Consiglio |
|---|---|
| Solo licenze libere (CC0, CC BY) per i pesi, o anche raccolte non commerciali, con i pesi pubblicati a parte? | **solo libere**: per questo compito bastano, e i pesi restano dentro la release AGPL senza vincoli |
| Raccolte CC BY rese con librerie commerciali (Slakh2100)? | sì per il definitivo, scrivendo il dubbio nel registro; SPDMX se non convince |
| MUSDB18 e simili solo per misurare, mai distribuiti? | sì, come già scritto nel registro di REPAIR |

## 3. Il simulatore di mix

Negli altri progetti il limite è stato quasi sempre il simulatore, non la rete. Qui decide tutto.

| Parte | Regola | Da dove |
|---|---|---|
| Posizioni | metà delle scene come nei mix veri: voce, basso, cassa e rullante al centro (scarto della voce ±0,2), chitarre e panoramici da ±0,4 a tutto a lato; **metà a caso** | D11 per i valori |
| Perché metà a caso | se la voce fosse sempre al centro la rete imparerebbe «voce = centro». Deve separare per posizione; il contenuto serve solo a riconoscere lo spazio | trappola delle scorciatoie, capitolo 5 |
| Asciutto e bagnato | ogni combinazione: centro asciutto o riverberato, lati asciutti o riverberati. Altrimenti impara «asciutto = centro» | come sopra |
| Riverberi | da 1 a 4 s, mandata tagliata sotto 500–700 Hz e sopra 7–10 kHz; piastre e algoritmi generati da noi, sale misurate, stanze corte per la batteria | D12 |
| Doppie, unisoni, chorus, ritardi | generati, con la verità: ogni copia è una sorgente al suo posto | |
| Difetti | una scena su sei con problemi di fase o di mono | D10: 16–17 % dei mix caricati dagli utenti |
| Bus | compressore e limiter sul totale, MP3 e AAC, 44,1 kHz, 16 bit | cambiano il rapporto fra centro e lati |
| Livello | da −52 a −8 dB | REPAIR |
| Rotazioni | scene ruotate a caso | servono all'estrazione da un angolo qualsiasi |

**Buco dichiarato:** pan per strumento, larghezza per banda e quantità di riverbero nei dischi pubblicati stanno in PDF che non abbiamo potuto leggere (D13, il più utile è De Man, ISMIR 2014). Vanno letti
prima di tarare il simulatore.

## 4. Un addestramento veloce

**Scene senza suono, per LIVE [nostro].** Le statistiche di sorgenti indipendenti si sommano. Quindi una scena per la rete a bande si compone **senza generare audio**: di ogni traccia mono si tiene in memoria solo
la potenza per banda, un byte per valore; il pan è una rotazione di `(m, b)`, il riverbero è la potenza filtrata nel tempo, lo scambio dei canali un cambio di segno.

```
40 bande × 4 numeri × 187,5 al secondo × 1 byte = 108 MB per ora di traccia:   50 ore di materiale stanno in 5,4 GB; con le sole potenze (tracce mono), in 1,35
```

I prodotti incrociati, che in media sono zero ma su pochi millisecondi no, si aggiungono come rumore della varianza giusta. Niente trasformate, niente filtri, niente attese del disco. È la strada del de-esser: due
reti ufficiali in 22 minuti e 36 secondi. L'ultima parte va comunque fatta su scene di audio vero: nelle bande strette dei bassi l'approssimazione è debole.

**Si parte dal motore di oggi, non da zero** (formulazione, capitolo 4): i primi minuti non servono a riscoprire la formula.

| Scelta | Decisione | Prova |
|---|---|---|
| Ottimizzatore | Muon in 32 bit sulle matrici, AdamW sul resto | in casa: PESQ +0,044 ± 0,014 a pari tempo; quello di PyTorch usa bf16, emulato su questa scheda |
| Passo | scende dritto a zero sulla durata; un tasso che vince una corsa breve va diviso per la radice del rapporto delle durate | in casa, GATE |
| Precisione | 16 bit solo nei prodotti di matrici, controllo a ogni passo | un trabocco ha già distrutto una rete di prova |
| Memoria della scheda | mai oltre quattro quinti; 6 scene da 8 s, circa 3,8 GB (stima) | 6 GB condivisi con le altre sessioni |
| Media dei pesi | scelta dopo la corsa | gratis; fissata prima può costare fino al 72 % (E12) |
| Scene lunghe | l'ultimo sesto su scene da 32 s | senza, REPAIR peggiorava dopo 6 s: da +2,0 a −1,4 dB |
| Non si usano, alla prima corsa | SOAP, schedule-free, rete insegnante, state-space alla moda | nessuna prova su audio, o pareggio in casa |

**Quanto rende il tempo.** In GATE raddoppiarlo toglie circa l'11 % di ciò che manca. Per la nostra rete: 60 minuti sono 8–9 mila passi, 90 minuti 12–14 mila (il 7 % in meno di errore residuo), 180 minuti un altro 11 %. Viene da due
soli punti: è una stima fragile. Il punto consigliato è **90 minuti**; il numero vero si dice dopo aver misurato un passo, a scheda libera.

## 5. Prima di accendere la scheda: gli errori già fatti

Ogni riga è un errore vero di un addestramento ZYGOTE (una viene dalla letteratura). A destra il controllo che qui lo trova **prima**.

### Dati

| Errore già fatto | Che cosa è costato | Controllo |
|---|---|---|
| voci «pulite» con rimbombo, stanze e colpi d'aria | REPAIR: rimbombo 21 dB sotto la voce nei bersagli, quasi quanto tutto l'errore di una rete addestrata (17 sotto) | misura di fondo e di spegnimento su ogni traccia; sotto 30 Hz niente |
| la rete ha trovato una scorciatoia | REPAIR: prendeva qualunque voce in una stanza per «l'altra sorgente» | le combinazioni del capitolo 3; esame su scene con la scorciatoia rovesciata (voce a lato, chitarra al centro) |
| clip sorelle fra addestramento ed esame | REPAIR: 1 192 clip | divisione per persona, brano e raccolta, mai per file |
| casi rari mancanti | REPAIR: 69 % delle risate cancellate | le sentinelle del capitolo 6 della separazione stanno anche nei dati |
| più addestramento con un simulatore povero | TUNE: 22,8 minuti in più, 72,1 → 71,9 % | se il pilota si ferma presto si corregge il simulatore, non si allunga la corsa |

### Struttura

| Errore già fatto | Che cosa è costato | Controllo |
|---|---|---|
| addestrare dove il DSP è già al tetto | TUNE: tre piloti da −1,5 a −0,5 punti | T1–T4 prima di scrivere la rete |
| finestra troppo corta per i bassi | REPAIR: il vero tetto della 0.2, «più addestramento non dà quasi niente» | analisi da 4096 campioni fin dall'inizio |
| risposta in ritardo di un passo sulla verità | GATE: 2,7 ms di ritardo imparati sulle consonanti; REPAIR: mezzo campione, −56 dB | una rete finta che conosce la verità: ogni perdita deve avere il minimo al momento giusto |
| provata a spezzoni, usata di continuo | R6: da 3,93 a 0,04 dB | stessa risposta a pezzi e tutta insieme, bit per bit |
| limiti interni sbagliati | GATE: gate aperti un secondo dopo la voce | risposta a gradini noti, confrontata col conto |
| 44,1 kHz con le bande fuori posto | REPAIR: 0,4 dB | bande legate ai bin dell'addestramento |

### Corsa

| Errore già fatto | Che cosa è costato | Controllo |
|---|---|---|
| trabocco a 16 bit | REPAIR: tutte le matrici perse in un passo | un passo non finito non cambia niente; prova apposta |
| passo pieno su pesi già buoni | REPAIR: 40 minuti per tornare al punto di partenza | un decimo sui blocchi che sanno già |
| fidarsi di una corsa sola | GATE: tre corse uguali distano 0,012, il triplo del «caso» stimato: quattro risposte su sei erano pareggi | tre semi per ogni domanda |
| pochi esempi per passo | TUNE: la rete è peggiorata | dimensione del lotto misurata, non scelta |
| memoria che manca di notte | REPAIR: trovata solo dalla prova generale | tutta la catena percorsa in mezzo minuto, ripresa compresa |
| tempi misurati con la scheda occupata | non valgono niente | si misura solo a scheda libera |

### Misura

| Errore già fatto | Che cosa è costato | Controllo |
|---|---|---|
| un metro ingannabile | GATE: un gate chiuso sulla voce prendeva voti perfetti | il metro si prova con risposte sbagliate apposta |
| i giudici automatici dicono sì, l'orecchio no | un pilota intero da buttare | l'ascolto decide; le cifre servono solo a scartare |
| la media nasconde i danni | REPAIR: +0,4 dB in media, cinque registrazioni su 24 peggiori | regola per categoria, non solo media |
| il voto che sceglie i pesi premia la cosa sbagliata | DEESS | si sceglie con l'esame di prova, scritto prima |
| costanti tarate prima dell'addestramento | DEESS | si ricavano di nuovo sui pesi finali |

## 6. L'ordine di lavoro, con i minuti

| Passo | Scheda | Minuti (stima) | Che cosa | Se va male |
|---|---|---|---|---|
| 0 | no | – | T1–T4 su musica vera | sotto 2 dB: fine, niente rete |
| 1 | no | – | simulatore, dati già in casa, rete nel motore C++ con le uscite a zero: deve suonare come la 0.3, bit per bit | si corregge |
| 2 | no | 5 | quattro scene imparate a memoria sul processore | c'è un errore di codice |
| 3 | sì | 2 | tempo vero di un passo, memoria | si riduce la rete |
| 4 | sì | 25 | prove: due domande, tre semi ciascuna | si sceglie |
| 5 | sì | 15 | **un pilota**, poi l'esame nel motore C++ | sotto +1,5 dB: ci si ferma |
| 6 | sì | 3 | prova generale della corsa lunga | si corregge |
| 7 | sì | **90** | l'addestramento definitivo | |

Totale della scheda: circa 2 ore e un quarto, in quattro momenti, **ognuno dei quali chiede un ordine**. I passi 0–2 si fanno solo a computer libero: finché un'altra sessione addestra, non parte niente.
