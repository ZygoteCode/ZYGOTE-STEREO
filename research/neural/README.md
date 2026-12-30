# Dove l'intelligenza artificiale alzerebbe davvero ZYGOTE STEREO

Studio del 26 dicembre 2026, richiesto dal proprietario: capire quanto senso abbia, **prima** di qualunque lavoro.

> **Aggiornamento, 30 dicembre 2026.** Il passo A, l'[assistente](assistente.md), è fatto: versione 0.4.0, senza rete e senza addestramento. Com'è fatto davvero:
> [`docs/dsp/assistant.md`](../../docs/dsp/assistant.md); l'esame: [`docs/validation/ASSISTANT.md`](../../docs/validation/ASSISTANT.md). I passi B–F aspettano una decisione. Il testo qui sotto è rimasto com'era.

**Che cosa è e che cosa non è.** Ricerca, matematica e conti a mano. Nessuna riga di codice, nessuna rete, nessun addestramento, nessun dato scaricato, nessuna misura nuova. Le cifre
vengono dalle misure già fatte per la 0.3.0, dai documenti delle altre reti ZYGOTE e dalla letteratura. Le previsioni sono chiamate stime.

## La risposta in quattro righe

1. **Sì in due posti.** Un **assistente** che prova davvero le impostazioni sul suono dell'utente (nessuna rete, nessun addestramento) e una **rete che separa per posizione** centro, strumenti e spazio (rete vera,
   addestramento vero).
2. **Forse in un terzo**: un giudice piccolissimo che distingue un difetto da una scelta artistica, per rendere affidabile ASCE *Auto*. Prima va misurato se serve.
3. **No in tutto il resto**, comprese idee che suonano bene: doppie generate da una rete, da mono a stereo neurale, comandi scritti a parole, un «giudice» di bellezza.
4. Il motivo è sempre lo stesso: **una rete serve solo dove ai due canali manca un'informazione**. Dove la formula è già esatta, aggiunge errori, peso e latenza.

## Tutte le idee, pesate

| # | Idea | Oggi | Che cosa cambierebbe | Rete? | Addestramento | Senso |
|---|---|---|---|---|---|---|
| 1 | **[Assistente](assistente.md)**: ascolta, prova con il vero motore, propone due soluzioni misurate, impara il gusto, continua a verificare | ASCE suggerisce da regole; nessuna ricerca | nessun prodotto trovato lo fa: limiti in mono rispettati e mostrati, non previsti | no: ricerca con vincoli e apprendimento delle preferenze | nessuno | **9/10** |
| 2 | **[Separare per posizione](separazione_spaziale.md)**: *Center Extract* migliore, larghezza di strumenti e di spazio separate, livello dello spazio | 4,5 dB sulle miscele di prova difficili, 8,8 sulle facili | tetto a 11–13 dB sulle difficili; stima +2 dB in media (0–4) e funzioni che oggi non esistono | sì, circa 0,25 M pesi | circa 90 minuti (stima) | **8/10**, se passa T1–T4 e il pilota |
| 3 | **Giudice dei difetti** per ASCE *Auto* | otto regole; falsi allarmi su musica vera **mai misurati** | meno correzioni sbagliate sui mix volutamente estremi | sì, 10–30 mila pesi, costo quasi nullo | pochi minuti | **6/10**, solo se T5 dice che serve |
| 4 | Aprire solo il riverbero di una sorgente mono | il decorrelatore allarga tutto | voce ferma, stanza larga | un'uscita in più della rete 2 | con la 2 | 5/10, dopo la 2 |
| 5 | Riparare il side rovinato da MP3 o da generatori di musica | niente | non approfondito qui | sì, generativa | lungo | 4/10; somiglia al lavoro di ZYGOTE REPAIR |
| 6 | **[Doppie](doppie.md)** con curve generate da una rete | altezza stretta per scelta, tempo troppo stretto | poco sopra un buon processo casuale; mancano dati liberi | – | – | **3/10**; il divario vero si chiude nel DSP |
| 7 | Rete per altezza, consonanti e respiri della voce | errore mediano sotto 5 cent su voce pulita | nessuna prova che oggi manchi qualcosa | – | – | 2/10 |
| 8 | Da mono a stereo neurale | decorrelatori con mono esatto | la rete diretta vale quanto un decorrelatore; quella generativa ha 34 M pesi e non sta nel tempo reale | – | – | 2/10 |
| 9 | Impostazioni da una frase scritta | – | con i riverberi piace quanto il caso | – | – | 1/10 |
| 10 | Una rete che giudica quale suona meglio | – | gli ascoltatori si contraddicono, le misure esistenti non sono nate per questo | – | – | 1/10 |
| 11 | Allineamento di fase, limiter, crossover, fase lineare, decorrelatori, guardia, *Motion* | già al tetto delle loro formule | niente da guadagnare | – | – | **0/10** |

Il voto è un giudizio nostro: quanto alza il plug-in, quanto è probabile che riesca, quanto costa. Non è una misura.

## Perché proprio la separazione

In ogni punto del suono i due canali danno quattro numeri; per sapere quanto è centro, quanto strumenti ai lati e quanto spazio ne servono sei. **Ne mancano due, e nessuna formula può trovarli**: due chitarre diverse, una
per lato, e un riverbero danno gli stessi identici numeri. Chi riconosce i suoni sa distinguerli. La dimostrazione, e il conto che
mostra dove sbaglia il motore di oggi, stanno in [`formulazione.md`](formulazione.md).

Da questo viene una rete diversa dal solito: non fa suono, regola quattro grandezze che il DSP oggi tiene fisse. Quattro proprietà valgono **qualunque siano i pesi**, anche sbagliati:

- le parti sommate ridanno l'ingresso; a manopole uguali l'uscita è l'ingresso;
- lavorando sulla larghezza, **il mono è identico all'originale**;
- il centro estratto non può essere più forte del mid;
- nessun lato preferito e nessuna dipendenza dal volume.

E parte dal motore di oggi, campione per campione: non deve riscoprirlo.

## Il giudice dei difetti

ASCE usa soglie. Un disco degli anni Sessanta con la batteria tutta a destra è uno sbilanciamento o una scelta? Una rete minuscola può imparare la differenza da esempi facili da fare: si prendono mix buoni e **li rompiamo noi**, in
modo noto. Ingressi: le statistiche che il plug-in calcola già. La trappola è nella soglia, non nella rete (formulazione, capitolo 10).

**T5, da fare prima:** quante volte gli otto rilevatori di oggi scattano su musica pubblicata, dove quasi tutto è voluto. Sotto un brano su venti: non serve nessuna rete. Oltre: si fa.

## L'ordine consigliato

| Passo | Che cosa | Quando | Scheda grafica |
|---|---|---|---|
| A | **Assistente** | quando il proprietario dice di cominciare | mai |
| B | i cinque controlli T1–T5 | a computer libero, una volta sola | no |
| C | decisione: rete sì o no, con le cifre di B in mano | proprietario | – |
| D | simulatore, dati già in casa, rete nel motore C++ con uscite a zero (deve suonare come la 0.3, bit per bit) | se C è sì | no |
| E | prove brevi e **un** pilota, circa 40 minuti in tutto (stima) | su ordine | sì |
| F | addestramento definitivo, circa 90 minuti (stima) | su ordine, solo se il pilota passa l'esame | sì |

L'assistente viene prima perché vale di più, non dipende da niente e, se un giorno ci sarà la rete, la userà senza cambiare. Dati, ricetta e l'elenco degli errori già fatti negli altri addestramenti, ognuno con il
controllo che lo trova prima, stanno in [`dati_e_addestramento.md`](dati_e_addestramento.md).

**Fuori dall'intelligenza artificiale, ma emerso qui:** nelle doppie vocali il tempo da nota a nota varia di 6 ms, contro 14–21 degli altri doubler e decine nei cantanti veri. Si corregge nel DSP.

## Decisioni del proprietario

| Quando | Domanda | Consiglio |
|---|---|---|
| ora | da dove cominciare | assistente, poi i controlli a computer libero |
| prima della rete | licenze ammesse nei pesi | solo CC0 e CC BY |
| prima della rete | scaricare circa 31 GB di tracce libere | solo dopo un pilota vinto: per il pilota bastano le 24 ore già in casa |
| prima delle doppie | dichiarare una latenza per imitare chi anticipa | no come predefinito; sì come modo facoltativo |

## Che cosa resta debole in questo studio

- Il margine di 6–9 dB viene da poche miscele artificiali. Va rimisurato su musica vera (T1): può ridursi.
- «+2 dB» e le quote di processore sono stime, con il ragionamento scritto accanto.
- Non abbiamo potuto leggere due lavori del 2026 vicinissimi al tema (PAEDB, S2X-Net) e le statistiche sui dischi pubblicati (De Man 2014). **Vanno letti prima del passo D.**
- Nessuna prova d'ascolto. Cifre ottime e un suono che non convince possono stare insieme: qui decide l'orecchio.

## I documenti

| Documento | Contenuto |
|---|---|
| [`formulazione.md`](formulazione.md) | la matematica: la palla stereo, i due numeri che mancano, le garanzie dimostrate |
| [`separazione_spaziale.md`](separazione_spaziale.md) | la rete: che cosa darebbe, letteratura, struttura, costo, esame |
| [`assistente.md`](assistente.md) | l'assistente: ricerca, vincoli, gusto, esame |
| [`doppie.md`](doppie.md) | perché no, e che cosa fare al suo posto |
| [`dati_e_addestramento.md`](dati_e_addestramento.md) | dati e licenze, simulatore, ricetta, errori da non rifare, minuti |
| [`concorrenza.md`](concorrenza.md) | che cosa fa l'intelligenza artificiale nei prodotti vicini |
| [`bibliografia.md`](bibliografia.md) | fonti, con ciò che non si è potuto leggere |
