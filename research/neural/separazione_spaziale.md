# Separare per posizione: centro, strumenti ai lati, spazio

ZYGOTE STEREO, studio sull'intelligenza artificiale. 26 dicembre 2026. **Solo carta: niente implementato, addestrato o misurato per questo studio.**
La matematica sta in [`formulazione.md`](formulazione.md), dati e addestramento in [`dati_e_addestramento.md`](dati_e_addestramento.md), le fonti `[R…]` in
[`bibliografia.md`](bibliografia.md).

## 1. Verdetto

**È l'unico posto del plug-in in cui una rete può fare qualcosa che nessuna formula può fare.** Il resto di questo documento dice quanto, a che prezzo e che cosa ci
farebbe rinunciare.

| Domanda | Risposta |
|---|---|
| Quanto margine c'è? | sulle nostre miscele di prova con strumenti a metà strada: motore di oggi 4,5 dB, maschera perfetta 11–13 dB. Su quelle con strumenti tutti a lato siamo già a 8,8 |
| Quanto ne prenderebbe una rete piccola? | **stima: +2 dB in media, fra 0 e 4**; di più nei mix con riverbero e strumenti a metà strada, quasi niente in quelli asciutti. Nessuna fonte risponde a questa domanda precisa |
| Latenza | LIVE zero (regola solo guadagni); STUDIO la stessa di oggi, 21 ms, più al massimo 40 ms facoltativi |
| Processore (stima) | LIVE 5–9 % di un core, STUDIO 7–14 %. L'estrazione DSP di oggi ne prende circa il 2 % |
| Che cosa può andare storto per l'ascoltatore | niente nel mono e niente nella somma, per costruzione; un'immagine che si muove o strumenti divisi a metà, sì |
| Addestramento | sì, vero: circa 90 minuti sulla RTX 2060 (stima), solo su ordine, dopo i controlli T1–T4 |

## 2. Che cosa ci guadagna chi usa il plug-in

| Funzione | Oggi | Con la rete |
|---|---|---|
| **Center Extract** | prende anche strumenti a metà strada e riverbero | li lascia dove sono |
| **Larghezza degli strumenti e larghezza dello spazio, separate** (*Sources Width*, *Space Width*) | una larghezza sola: allargare il riverbero sposta anche le chitarre | due manopole, mono esatto, latenza zero |
| **Livello dello spazio** (*Space*) | non esiste | asciugare o bagnare un mix senza toccare la voce al centro |
| **Estrazione da un punto qualsiasi del palco** | solo il centro | un angolo scelto dall'utente, stessa rete |
| **Mappa del palco** | punti per banda | ciò che sta al centro, ai lati e nello spazio, distinti |

Nella ricerca di dicembre 2026 non abbiamo trovato nessun prodotto con un comando di larghezza **per parte** dentro un mix, né larghezza di sorgenti e spazio
separate ([`concorrenza.md`](concorrenza.md)). «Non trovato» non vuol dire «non esiste».

## 3. Che cosa dice la letteratura

Quasi tutti separano per **strumento**, noi per **posizione**: le cifre servono a capire gli ordini di grandezza, non a prevedere le nostre.

**A bassa latenza le reti restano lontane dal tetto.** MUSDB18, separazione in quattro strumenti, SDR in dB:

| Sistema | Latenza | Pesi | Moltiplicazioni al secondo | SDR | Fonte |
|---|---|---|---|---|---|
| HS-TasNet | 23 ms | 42 M | almeno 3,6 G | 4,65 | R1, R6 |
| rete installata su un DSP a basso consumo | 23 ms | 131 mila | 1,9 G | 4,70 | R6 |
| RT-STT | 23 ms | 383 mila | 11,4 G | 5,17 | R2, R6 |
| Band-SCNet | 92 ms | 2,6 M | non detto | 7,79 | R7, solo riassunto |
| maschera ideale (finestra non dichiarata) | – | – | – | 8,22 | R8 |

Tre lezioni:

1. **Conta la forma, non la grandezza**: 383 mila pesi battono 42 milioni.
2. **Pochi pesi non vuol dire pochi conti.** Il numero da guardare è l'ultimo prima dell'SDR.
3. **Dire alla rete *dove* sono i suoni rende**: +1,4 dB in media, circa +3 su due chitarre uguali in posti diversi (R10, stereo simulato). Noi il *dove* lo misuriamo già.

**La finestra.** Analisi lunga e sintesi corta danno a pari latenza +2 dB alla maschera ideale e +1,4 alla rete (R16, parlato). **Lo facciamo già** dalla 0.3.0: analisi 85 ms,
latenza 21.

**Le due orecchie devono restare d'accordo.** Una rete che lavora un canale per volta ha lo stesso errore medio di una stereo ma sinistra e destra sbagliano in modo diverso
(1,8–2,3 dB contro 1,1, misura SSA; E9). L'orecchio lo sente come immagine che balla. SSA va fra le nostre misure.

**Nessuno ha pubblicato il confronto che ci serve**, DSP contro rete piccola sulla separazione per posizione a pari latenza, almeno fra ciò che abbiamo potuto aprire. Due lavori del
2026 molto vicini (PAEDB, dati per primario/ambiente; S2X-Net, upmix con ritorno esatto allo stereo) sono rimasti chiusi: vanno letti prima di cominciare.

### Da dove viene la stima «+2 dB, fra 0 e 4»

- A 23 ms le reti musicali prendono circa il 60 % in decibel della maschera ideale (5,17 su 8,22). Sulle nostre miscele difficili il 60 % di 11–13 fa circa 7: **+2,5** sul 4,5 di oggi.
- A favore: la posizione, che a quelle reti manca, noi la misuriamo. Contro: le nostre miscele sono artificiali, e nella musica vera i casi difficili sono solo una parte.
- Sui mix asciutti con strumenti tutti a lato non c'è niente da vincere: la formula è già quasi esatta.

È un ragionamento, non una misura. Lo decidono T1, T2 e il pilota.

## 4. La rete

Una sola, con due uscite: LIVE per banda, STUDIO per bin. Forma presa da ciò che nelle altre reti ZYGOTE ha retto alle prove, non da mode.

| Parte | Scelta | Perché |
|---|---|---|
| Che cosa sente | per banda, ogni 5,3 ms: il punto `(m, b, q)` su medie da 10 e 80 ms; livello adesso meno livelli ricordati (veloci, lenti, pavimenti) | niente che dipenda dal volume; attacchi e code si vedono nelle differenze |
| Bande | 40, strette in basso, più 4 gettoni per l'intero spettro | le bande strette in basso rendono +0,34 dB a pari conti (E8) |
| Tronco | 3 blocchi: memoria nel tempo (cella balistica di GATE), scambio fra bande, scambio fra canali; pesi uguali per tutte le bande | la forma con pesi condivisi è fra le tre cose che hanno spostato i risultati negli altri progetti |
| Simmetria | 45 coppie di canali, scena e specchio | nessun lato preferito, per costruzione; larga √2 volte, non dimezzata |
| Uscita LIVE | una quota di spazio per banda | *Sources Width* e *Space Width* |
| Uscita STUDIO | altri 2 blocchi ogni 10,7 ms, poi una piccola testa uguale per tutti i bin fino a 8 kHz: `λ, ν, g_c, g_a, g_s` | le quattro manopole del capitolo 4 della formulazione |
| Punto di partenza | uscite a zero = motore 0.3, campione per campione | si migliora ciò che c'è, non si riscopre |
| Grandezza (stima) | circa 0,25 M pesi, 1 MB | come la rete di GATE |

**Costo, conto a mano** partendo dalla rete di GATE (0,77 G moltiplicazioni al secondo, 36 gettoni, 3 blocchi, 187,5 passi al secondo, quindi 38 mila per gettone, blocco e passo):

```
LIVE    44 gettoni × 3 blocchi × 187,5 × 38 mila                         = 0,94 G/s
STUDIO  + 44 × 2 × 93,75 × 38 mila + circa 0,1 G per la parte per bin    = 1,35 G/s
a 10–20 G eseguite al secondo da un core:   LIVE 5–9 %,   STUDIO 7–14 %
```

L'ultima riga usa i tempi di un'altra rete su un altro processore (E1): è la stima più debole di questa pagina.

**Fuori dalla rete**: con la rete spenta il plug-in è quello di oggi, bit per bit, e costa zero in più. Come ogni cambio di suono, entra solo come motore nuovo accanto ai vecchi: le sessioni salvate
non cambiano.

## 5. La perdita: si insegna ciò che l'utente sente

Le parti sommate ridanno sempre l'ingresso, quindi un errore di separazione si sente solo **quando le manopole sono diverse**. L'addestramento fa lo stesso **[nostro]**:

```
manopole a caso dentro le corse vere:  w_centro, w_sorgenti, w_spazio, livelli
bersaglio   y° = Σ T_j x_j°      (le parti vere, note)
risposta    ŷ  = Σ T_j x̂_j
errore      ŷ − y° = Σ (T_j − T̄)(x̂_j − x_j°)      per qualunque T̄, perché Σ x̂_j = Σ x_j°
```

A manopole uguali l'errore è zero da solo; più l'utente le allontana, più un errore pesa, esattamente quanto si sente. Sopra si misurano spettro compresso (esponente 0,3), L1 sull'onda (R1: SI-SNR
provata e peggiore) e un termine sul punto `(m, b, q)` dell'uscita, perché l'immagine non balli.

## 6. L'esame, fissato prima

| Prova | Contro chi | Regola |
|---|---|---|
| SDR di centro, sorgenti e spazio su mix con verità nota, da brani, cantanti e stanze mai sentiti | motore 0.3, stessa latenza | pilota: almeno +1,5 dB in media e nessuna categoria sotto −0,5; definitivo: almeno +2 |
| Accordo fra i canali (SSA) e movimento dell'immagine su suoni fermi | motore 0.3 | mai peggio |
| Musica vera già mixata, senza verità | ascolto alla cieca del proprietario | la rete non diventa predefinita senza il suo sì |
| Sentinelle: mono, antifase, silenzio, uno strumento solo, voce sola con riverbero, applausi, 44,1–192 kHz, MP3, livello ±30 dB | – | somma esatta, mono esatto, niente rumori |
| Scambio dei canali | se stessa | identica bit per bit |
| La stessa rete nel motore C++ | Python a 64 bit | errore sotto 10⁻⁶ |

**Che cosa ci farebbe rinunciare:** T1 sotto 2 dB; pilota sotto +1,5; un'immagine che balla su più di qualche brano; costo oltre il doppio della stima. In quei casi restano le idee che non chiedono
una rete: la quota di spazio in forma chiusa (T4) e la separazione delle due larghezze.

## 7. Mono → stereo: una rete no, una stanza forse

L'unico studio trovato con ascolto (R14, 12 ascoltatori): la rete che predice direttamente i parametri stereo **vale quanto un decorrelatore** (preferenza 0,451 contro 0,457). Fa meglio solo il modello
generativo (0,608), con 34,5 milioni di pesi e 5,8 volte più lento del tempo reale; lo stereo vero sta a 0,908. Il plug-in ha già decorrelatori dal colore più basso del nostro confronto: **qui una rete non
alza niente**.

Resta un'idea piccola e nostra: aprire **solo il riverbero** di una sorgente mono, lasciando la voce ferma al centro (capitolo 6 della formulazione). È un'uscita in più della stessa rete, da provare dopo.
Può fallire da sola senza toccare il resto.
