# L'assistente

Codice: [`Source/DSP/Assistant/`](../../Source/DSP/Assistant/) (senza JUCE: statistiche, prove, ricerca, gusto, sorveglianza) e
[`Source/Assistant/AssistantController.*`](../../Source/Assistant/AssistantController.h) (thread, parametri, annulla, sessione); pagina in
[`Source/UI/AssistantPanel.*`](../../Source/UI/AssistantPanel.h); a riga di comando `zystereo_assist`. Lo studio da cui nasce:
[`research/neural/assistente.md`](../../research/neural/assistente.md). L'esame: [`docs/validation/ASSISTANT.md`](../validation/ASSISTANT.md).

## Scopo

Ascolta 10–30 secondi di ciò che entra, cerca impostazioni facendo suonare **il vero motore** su quel pezzo, ne propone due a pari volume con le
misure accanto, impara quale piace, e poi continua a controllare il fold-down mono mentre il brano va. Non è una rete neurale: è una ricerca con
vincoli più un piccolo modello del gusto (cinque numeri). Non c'è niente di addestrato e niente esce dal computer.

Tre regole:

1. **Muove solo i parametri del plug-in**, e solo quando l'utente chiede di sentire o di tenere. Per l'host una proposta è un preset.
2. **Le cifre mostrate sono misurate**, non previste. Ciò che si prova è ciò che suonerà: le impostazioni passano prima dai passi e dalla
   precisione dei parametri (`ParameterReader::asHeld`).
3. **Il suono non cambia** mentre ascolta, cerca o sorveglia (test `The sound does not change while the assistant listens, searches or
   watches`: identico campione per campione), e il thread audio non aspetta e non alloca mai.

## 1. Dal pezzo alle statistiche

Il registratore (`Clip.h`) copia ciò che il plug-in riceve in memoria presa prima. Le pause si saltano: 0,4 s dopo l'ultimo campione sopra
−55 dBFS (tolta la componente continua, 10 Hz) si ferma, e riprende col suono successivo.

La griglia (`FieldCells.h`): passi di circa 100 ms per 24 bande (circa un terzo d'ottava, con i tagli dell'analisi, 150, 500, 1500, 4000 e
10000 Hz, fra i loro). Dentro ogni passo, finestre seno di circa 43 ms sovrapposte a metà: le potenze delle finestre sommano alla
potenza del segnale. Per ogni passo e banda, e per ogni coppia di segnali `i, j`:

```
E[M_i M_j]   E[S_i S_j]   E[M_i S_j]        e le prime due con la pesatura K di BS.1770
```

## 2. L'algebra: perché bastano poche prove

Larghezza, decorrelazione, doppi, profondità: ciascuno aggiunge al suono qualcosa di **proporzionale** alla sua quantità. Quindi, se `M_0, S_0` è
l'ingresso e `M_k, S_k` ciò che l'ingrediente `k` aggiunge a piena quantità (il motore lo suona una volta), per qualunque dose

```
M = M_0 + Σ a_k M_k      E|M|² = Σ_ij a_i a_j E[M_i M_j]       (e lo stesso per S, con guadagni che possono dipendere dalla banda)
```

è esatto, senza produrre il suono. Con 3–5 esecuzioni del motore si conoscono larghezza, perdita in mono, correlazioni, colore e loudness di
**ogni** combinazione. I crossover (bass mono, sei bande) entrano come guadagni reali del side rispetto al mid; la guardia d'integrità, che non
è lineare, è rifatta sulla carta come nel motore: stessi filtri a 12 dB per ottava, potenze lisciate su 50 ms, discesa 20 ms, risalita 250 ms,
niente intervento 50 dB sotto il tutto.

Su 110 registrazioni mai usate per il progetto la larghezza misurata dista da quella calcolata 0,010 gradi in mediana e 0,54 al massimo (440 proposte). Il resto lo
corregge la prova vera (capitolo 5).

## 3. Le grandezze (`Reading`)

| Grandezza | Definizione |
|---|---|
| larghezza | angolo `atan √(E[S²]/E[M²])` di ogni banda da 150 Hz in su, media pesata con la loudness (legge di potenza 0,3); 0° mono, 45° tanto side quanto mid |
| perdita in mono | quanto il fold-down è più piano dello stereo, in uscita, più di quanto lo era in ingresso: i **3 secondi peggiori**, pesatura K |
| side | side su mid nei 3 secondi peggiori, come loudness |
| correlazione | di ogni banda da 150 Hz in su, su un secondo; non contano le bande 25 dB sotto il resto |
| attacchi | side su mid nei primi 30 ms dopo ogni attacco, sopra 150 Hz |
| colore | deviazione dello spettro per banda di ogni canale (dB RMS), tolto il livello; lo stesso per il fold-down |
| bassi | side su mid sotto 150 Hz |
| centro | dove sta il centro dell'immagine (capitolo 7) |
| loudness, picco | BS.1770-4 integrata con le due soglie; true peak |

Contano solo i momenti abbastanza forti (la soglia relativa di BS.1770), decisi una volta sola sull'ingresso.

## 4. I limiti (Limits)

Un side `s` volte il mid aggiunge allo stereo `10 log10(1 + s)` dB che il mono non ha: 1 dB vuol dire un side di −5,9 dB, 1,5 dB di −3,8. Da
qui le prime due colonne; le altre sono scelte nostre, tarate su registrazioni di sviluppo.

| | perdita in mono | side | correlazione | attacchi | colore | colore del mono | bassi |
|---|---|---|---|---|---|---|---|
| voce | 1,0 dB | −5 dB | 0 | −10 dB | 1,5 dB | 1,5 dB | −9 dB |
| strumento | 1,5 | −3,5 | 0 | −7 | 2,0 | 2,0 | −15 |
| batteria | 0,8 | −6 | 0,1 | −12 | 1,5 | 1,0 | −20 |
| mix | 0,7 | −5,5 | 0,1 | −12 | 1,0 | 0,3 | −20 |

- **Mai più severi di com'era arrivato il suono**: se l'ingresso è già oltre, il limite diventa ciò che era.
- La **correlazione** vale per il 95 % del tempo: il secondo più basso su decine è un caso. Un momento arrivato sotto il limite può perdere
  ancora un poco (0,15), nessuno scende 0,4 sotto il limite.
- Il limite sugli **attacchi** è per le copie che li sbavano; un side registrato con i suoi attacchi non lo ha (voce: ingresso +3 dB).
- La **guardia per banda** resta accesa come rete per le sorgenti stereo: non deve lavorare per più di un quarto dei momenti forti, né
  togliere più di 1,5 dB del side di partenza per più del 5 %. Il suo pavimento è il più alto fra quelli che lasciano quasi tutto lo spazio.
- I **doppi** cambiano da una volta all'altra (circa 0,1 dB di perdita in mono): la ricerca si tiene 0,15 dB di margine.
- Latenza: nessuna proposta ne aggiunge. Se l'utente ha acceso Linear Phase, anche i crossover delle proposte sono a fase lineare (48 ms ciascuno).

## 5. La ricerca (`Planner`)

**Una proposta è un'impostazione completa**: i mezzi scelti, e tutto il resto a riposo. Restano com'erano ingresso (guadagno, M/S, scambio),
qualità, Linear Phase, Limiter, Safety Clip e monitor, che i preset non toccano. Il motore è sempre lo 0.3.

**La mappa.** Ogni proposta è un punto: in orizzontale *quanto* (0 = com'era, 1 = fino al primo limite), in verticale *come*. Che cosa
significhino i due estremi dipende dalla sorgente e dall'obiettivo:

| Obiettivo | Sorgente | In basso | In alto |
|---|---|---|---|
| Wider | voce, strumento mono | CLEAN: copia decorrelata (Spectral o Decorrelate) | DOUBLED: esecuzioni secondarie |
| Wider | stereo (strumento, batteria, mix) | EVEN: il side che c'è, più forte | AIRY: aria decorrelata in alto |
| Wider | voce stereo | CLEAN: il side che c'è | DOUBLED |
| Wider | batteria mono | TIGHT: decorrelazione | ROOMY: primo schema di stanza (Depth) |
| Wider, Like another track | mix mono (*Like another track*: ogni sorgente mono) | AIRY: Spectral, più forte in alto | FULL: Decorrelate, uguale ovunque |
| More solid | stereo | WHERE NEEDED: guardia e bassi al centro | EVERYWHERE: più stretto ovunque |
| Like another track | stereo | WHOLE: una larghezza sola | BY BAND: sei bande |

Fra due mezzi che farebbero lo stesso lavoro si sceglie quello che costa meno colore a pari larghezza, purché arrivi abbastanza lontano. Se a un
estremo non c'è spazio, l'asse comincia dove ce n'è.

**Sulla carta** (`sketch`, millisecondi): bisezione sulla forza fino al primo limite; la quota chiesta dal punto; le impostazioni che la
realizzano. È ciò che si vede mentre si trascina un punto.

**Con il motore** (`tryOut`): si suona, si misura, si corregge. La differenza fra carta e misura entra nella domanda successiva; quando si
conoscono una forza dentro i limiti e una fuori, si va per interpolazione fra le due. Di solito basta una prova per proposta (1,1 in media su 90
registrazioni, 5 al massimo); in tutto una ricerca fa suonare il motore circa 7 volte. Vince chi rispetta i
limiti; a parità, chi è più vicino al punto chiesto. Alla fine il guadagno d'uscita (passi di 0,1 dB) porta la proposta **alla stessa loudness
delle impostazioni di prima**; se il Limiter o il Safety Clip dell'utente sono accesi, si cerca senza e l'ultima parola è con loro.

Il pezzo è diviso in tratti di circa 8 s, ognuno con motori suoi e una rincorsa di 1,5 s (8 s per ciò che deve prima ascoltare: allineamento
di fase, polarità, ribilanciamento, ASCE Auto). Il taglio dipende solo dalla lunghezza: la stessa registrazione dà sempre gli stessi numeri, con
qualunque numero di thread.

**Alza i picchi?** I crossover ruotano la fase: un master già tagliato perde le cime piatte e i picchi salgono anche di 5 dB. Prima di usarne
uno nei bassi lo si prova; se alza i picchi oltre −1 dBTP, se ne fa a meno.

## 6. *Like another track*

Dal file (WAV, AIFF, FLAC, Ogg, MP3, WMA; fino a due minuti, quattro tratti di 30 s se è lungo) si tiene solo il rapporto side/mid di ogni banda: 24
numeri, salvati con la sessione. La ricerca minimizza la distanza fra gli angoli, pesata con la loudness: side proprio, sei larghezze di
banda, copia decorrelata per ciò che manca. I limiti restano: verso un brano più largo si va fin dove si può.

## 7. *Only what is wrong*

Un difetto conta solo se la misura lo mostra **e** il motore dimostra che la correzione lo migliora senza peggiorare il fold-down di 0,3 dB.

| Difetto | Quando | Correzione |
|---|---|---|
| canale capovolto | correlazione sopra 150 Hz < −0,3 e il fold-down guadagna ≥ 0,7 dB | Invert Right |
| fase o ritardo | correlazione < 0,9, l'allineatore trova qualcosa, ≥ 0,3 dB (≥ 0,5 in più della sola polarità) | Phase Align |
| centro spostato | 0,8–6 dB, e almeno il 12 % del suono lo conferma | Balance |
| side nei bassi | side > −8 dB sotto 150 Hz | Mono Below 120 Hz, *Fold* se il basso è in antifase |
| banda instabile | correlazione di una banda sotto −0,2 per più del 5 % del tempo, e un secondo sotto −0,3 | guardia per banda |

**Il centro** non è il bilanciamento: una chitarra forte a sinistra sbilancia un mix giusto. Dove suona una sorgente sola i due canali sono
coerenti e il loro rapporto dice dove sta; ciò che sta in mezzo (voce, basso, rullante) dà sempre la stessa risposta e si accumula in un punto.
Oltre 6 dB si pensa a una scelta.

Una correzione è segnata *over a limit* se, pur migliorando l'insieme, qualche passaggio di 3 s perde in mono più di prima oltre il limite della sorgente.
Gli altri limiti qui non valgono: confronterebbero con il suono guasto.

La prima proposta corregge il difetto peggiore, la seconda tutti. Con un difetto solo: il 60 % e per intero; un canale capovolto si gira o non
si gira, e la proposta è una.

## 8. Che suono è (What kind of sound)

*Auto* decide con regole su ciò che ha misurato, tarate su circa 550 registrazioni libere o usate solo per misurare:

| Verdetto | Regola |
|---|---|
| voce | un'altezza sola per ≥ 45 % del tempo, che si muove (≥ 8 cent in 50 ms), pochi bassi, attacchi che non muoiono subito |
| batteria | `0,25·decadimento + 0,2·(brillantezza − medi) + 0,5·attacchi/s − 3·quota intonata > 2` |
| mix | energia dai bassi agli acuti |
| strumento | il resto |

Mono vuol dire side sotto −20 dB. Su 138 registrazioni nuove ne riconosce 106: quasi sempre voci, batterie e bassi, meno i mix e gli strumenti a banda piena. Nel dubbio
dice *mix*, che ha i limiti più severi. Il risultato è scritto nella riga di stato e si può correggere: la ricerca riparte sullo stesso pezzo.

## 9. Il gusto (Taste)

L'utente ha un posto preferito `t` sulla mappa e una proposta `p` piace tanto meno quanto ne è lontana: `u = −|p − t|²`. La differenza fra due
proposte è lineare in `t`, quindi

```
P(sceglie a) = Φ( 2 (a − b)·(t − (a + b)/2) / σ )            σ = 0,17: a 0,4 di distanza la scelta è giusta 4 volte su 5
```

La fiducia su `t` è una normale in due dimensioni (media iniziale 0,50 e 0,42) e resta tale dopo ogni risposta (momenti, in forma chiusa). Il paio
successivo è quello la cui migliore, in media, piacerà di più (utilità attesa della migliore); *BETTER: NEXT* tiene la vincitrice e cerca la
sfidante. Le scelte fatte su altre sorgenti contano, allentate: molto per il *quanto* (deviazione 0,18), poco per il *come* (0,6), perché lì gli
estremi significano altro. In simulazione, con 300 ascoltatori che a volte si contraddicono, dopo 8 scelte la migliore del primo paio è a meno del
70 % della distanza iniziale dal posto preferito.

Una scelta conta solo se **entrambe** le proposte sono state ascoltate per almeno un secondo di suono. Il file è
`Documenti\ZYGOTE STEREO\Assistant taste.json`: posti sulla mappa, sorgente e obiettivo, al massimo 400 scelte, niente audio e niente nomi. *FORGET* lo svuota.
Se il file è danneggiato non viene sovrascritto: è messo da parte con un altro nome.

## 10. Mentre suona (While it plays)

`FoldWatch` sta dentro il motore, prima del monitoraggio, e guarda soltanto. Ogni 100 ms confronta su 3 secondi la stessa grandezza promessa: quanto
stereo resta nel fold-down, in uscita contro l'ingresso, con la pesatura K. Dice qualcosa quando la perdita supera la promessa di 0,3 dB per mezzo
secondo; due secondi dentro chiudono il passaggio; i momenti 12 LU più piani del pezzo ascoltato non si giudicano. Avvisa anche se arriva un
suono più largo o più stretto di 3 dB di tutto ciò che era stato ascoltato: *HEAR THIS TOO* lo aggiunge (almeno 3 s, 90 in tutto) e ricerca su
entrambi. Sotto −25 dB un side non conta: è mono. La registrazione resta in memoria finché la sorveglianza è accesa, anche a finestra chiusa, e non si salva: in
una sessione riaperta il pulsante diventa *HEAR THIS* e la ricerca riparte su quel passaggio solo. Funziona con la finestra chiusa e la promessa è salvata con la sessione. Non corregge mai: quello è ASCE *Auto*.

## 11. Thread, sessione, annulla

- Cerca un thread normale, con al massimo tre aiutanti: tanti quanti sono i core liberi, nessuno sopra l'80 % di carico. A priorità più bassa un computer
  occupato lo lascerebbe fermo per minuti; i thread audio passano comunque davanti.
- *CANCEL*, un'altra domanda o la chiusura dell'host fermano la ricerca in circa un decimo di secondo; le proposte di prima restano.
- Una sessione caricata sopra (o un programma dell'host) chiude il confronto: le proposte parlavano di impostazioni che non ci sono più.
- Tutto ciò che si ascolta di una ricerca, anche andando avanti e indietro, è **un solo passo di annulla**; tornare a *BEFORE* lo toglie.
- Nella sessione c'è un elemento `<Assistant>` in più (obiettivo, sorgente, larghezze del riferimento, promessa) che la 0.3.0 ignora. Nessun
  parametro nuovo per l'host, nessun cambiamento nei preset.

## Limiti dichiarati

- Garantisce il pezzo ascoltato, non il brano: per il resto c'è la sorveglianza. Conviene fargli sentire il ritornello.
- Le proposte sono le migliori **dentro questi limiti e queste misure**. Nessuna misura dice se un suono è bello: per questo le proposte sono due e
  scegli tu. L'ascolto alla cieca non è ancora stato fatto.
- *Before* con Motion acceso è approssimato: la fase dell'LFO nella prova non è quella del brano.
- Mentre si trascina un punto, le cifre sono calcolate; quando lo si lascia, misurate.
