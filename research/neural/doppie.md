# Doppie vocali: serve una rete?

ZYGOTE STEREO, studio sull'intelligenza artificiale. 26 dicembre 2026. **Solo carta: niente implementato o misurato.** Il motore di oggi: [`voice_doubler.md`](../../docs/dsp/voice_doubler.md); il confronto:
[`DOUBLERS.md`](../../docs/benchmarks/DOUBLERS.md). Fonti `[C…]` e `[B…]` in [`bibliografia.md`](bibliografia.md).

## 1. Verdetto

**No, non adesso.** L'idea era una rete minuscola che non fa suono ma genera le curve (altezza, tempo, livello, timbro) di un secondo cantante credibile. Tre ragioni contro, e la terza è una buona notizia:

1. **Mancano i dati.** Nessuna raccolta con coppie vere, fra quelle controllate, permette di distribuire i pesi.
2. **Vero non vuol dire preferito.** Copiare fedelmente due cantanti veri può suonare peggio di ciò che c'è.
3. **Il divario più grande si chiude senza rete.** È il tempo, ed è un numero da cambiare nel DSP.

## 2. Dove siamo

| | Doppie 0.3, naturale | Take vere dello stesso cantante (VocalSet, tempo libero) | Letteratura |
|---|---|---|---|
| altezza, da nota a nota | 13,6 cent | 26 (13–55) | coppie di coristi: circa 20, da 0 a 50 [C1] |
| attacco della nota | 22 cent | 44 (8–142) | – |
| movimento lento nella nota | deriva propria | 19 (8–42) | – |
| **tempo da nota a nota** | **6,3 ms** | non misurabile (nessuna guida in cuffia) | 12 duo a due parti: asincronia media 59 ms [C2]; altri doubler nel nostro confronto, posizione naturale: 14–21 ms |

**Sull'altezza siamo stretti per scelta.** Ascoltatori esperti preferiscono voci sparse di 0–5 cent e ne tollerano 14 (Ternström, riferito in [C1]). I cori veri stanno a 20–30.

**Sul tempo siamo stretti e basta.** Nell'unica prova d'ascolto trovata su unisoni costruiti (17 persone, scala da 1 a 5, «sembra un unisono vero» [C1]):

| Che cosa varia | Voto |
|---|---|
| altezza, tempo e timbro | 3,2 ± 1,0 |
| altezza e tempo | 3,0 ± 1,2 |
| altezza e timbro, **senza tempo** | **2,6 ± 0,9** |
| tempo e timbro, senza altezza | 2,3 ± 1,1 |

Pochi ascoltatori e scarti larghi: un indizio, non una prova. Oltre 40 ms la qualità del loro metodo crollava. Lo scarto vero non è uniforme: cresce dopo una pausa e sulla prima nota [C2].

## 3. Che cosa si può fare senza rete

Proposta per una versione futura, **come motore nuovo** (le sessioni salvate non cambiano):

- scarto di tempo più ampio, verso 15–30 ms, maggiore dopo le pause e sulla prima nota della frase, minore nelle note veloci; gli spostamenti grandi solo nei silenzi e nelle consonanti sorde, perché 26 cent tenuti per un secondo spostano già il ritardo di 15 ms;
- attacco un po' più libero, con rientro rapido;
- altezza della nota **ferma dov'è**, finché un ascolto alla cieca non dice altro;
- parametri del processo casuale legati al contesto (salto, altezza, pausa, durata): un centinaio in tutto, stimati in forma chiusa (formulazione, capitolo 9).

**Una decisione è del proprietario.** I cantanti veri anticipano quasi quanto ritardano. Un plug-in senza latenza può solo ritardare. Imitare anche gli anticipi vuol dire dichiarare alcune decine di millisecondi: un modo *Lookahead* facoltativo,
non il predefinito.

## 4. I dati, se un giorno si volesse la rete

| Raccolta | Coppie vere? | Licenza letta | Per i pesi |
|---|---|---|---|
| Choral Singing Dataset | sì, 4 voci per sezione | CC BY-NC 4.0 | no |
| Dagstuhl ChoirSet, ESMUC | sì | CC BY-NC(-SA) 4.0 | no |
| GTSinger | probabile: ogni brano con e senza una tecnica; che la persona sia la stessa non è scritto nella pagina letta | CC BY-NC-SA 4.0 | no, salvo pubblicare i pesi a parte come non commerciali |
| HumTrans | sì, la stessa persona due volte, ma a bocca chiusa | CC BY-NC 4.0 | no |
| VocalSet | non vere coppie: stesso brano con tecniche diverse | **CC BY 4.0** | sì |

La strada pulita sarebbe **registrare coppie nostre**: la stessa persona due volte sulla stessa base, qualche ora, con il suo consenso. Bastano le curve; l'audio non si distribuisce.

**Le doppie che cambiano voce** (timbro nuovo, altro cantante) sono un altro mestiere: chi le fa dichiara o misura da 36 a 166 ms, oppure lavora più lentamente del brano [B8–B10]. Chi ne ha una può già portarla su una seconda
traccia: qui non serve rifarla.

## 5. Quando riaprire la questione

Tutte e tre insieme:

1. fatti tempo, attacco e contesto nel DSP;
2. in un ascolto alla cieca la doppia si riconosce ancora come finta;
3. un confronto statistico con coppie vere, diviso per cantante, la separa ancora (con 100 esempi di prova servono più di 58 risposte giuste per dire «diverse»), e il confronto «vero contro vero» no.

Se si farà, la rete dovrà **pescare a caso da una distribuzione**, non predire la media: chi impara la media fa curve piatte (batterie umanizzate, distanza fra distribuzioni 7,62 contro 0,31 [C3]). E il guadagno
atteso è piccolo: nello stesso lavoro solo il 18 % dell'errore di tempo era prevedibile; il resto era caso, che un buon processo casuale copre già.
