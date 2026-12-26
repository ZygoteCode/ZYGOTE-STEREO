# Che cosa fa davvero l'intelligenza artificiale nei prodotti vicini

ZYGOTE STEREO, 26 dicembre 2026. Solo pagine pubbliche: manuali, pagine ufficiali, recensioni, forum. **Nessun prodotto è stato provato, misurato o smontato per questo studio.** I nomi servono solo a descrivere.
Fonti `[B…]` in [`bibliografia.md`](bibliografia.md).

Chi parla: **P** il produttore, **R** un recensore, **M** misurato da terzi, **(n.v.)** visto solo in un riassunto di ricerca. «Non trovato» vuol dire cercato e non trovato.

## Assistenti

| Prodotto | Imposta la larghezza? | Come | Rete neurale? |
|---|---|---|---|
| iZotope Ozone, Master Assistant | sì, per banda | rapporto side/mid in 4 bande portato al bersaglio di un genere o di un file (P, descritto per la versione 10) [B1, B2] | per la larghezza non è dichiarata: è una misura |
| Mastering The Mix STEREOVAULT | sì, è il suo unico scopo, fino a 6 bande | l'utente sceglie genere, sorgente e quanto largo, oppure un riferimento (P) [B5] | il manuale non la nomina |
| Logic Pro, Mastering Assistant | sì, una manopola | analisi del progetto (P) [B4] | non trovato |
| LANDR Mastering Plugin | la misura; il cursore parte dal centro (R) [B7] | confronto con una libreria | – |
| iZotope Neutron, assistente (manuale della 4) | solo globale (P) [B6] | bersagli per strumento | classifica le tracce |
| iZotope Nectar 4; sonible smart:chain | non risulta (R) [B11, B12] | | |

## Imager, upmix, centro

| Prodotto | Rete o DSP | Latenza |
|---|---|---|
| Ozone 12 Stem EQ: equalizza voce, basso, batteria e altro dentro un master | **rete** | circa 85 ms (M) [B3]; qualità sotto i separatori fuori linea (R) |
| zplane Peel Stems 2 | rete (n.v.) | 245 ms (n.v.) |
| NUGEN Halo Upmix | rete solo per estrarre i dialoghi; il resto è DSP (P, 2015) [B13] | non trovata |
| Techivation M-Imager | DSP, decorrelazione di fase (P) [B14] | non trovata |
| Leapwing CenterOne e simili | DSP (n.v.) | non trovata |

Nessun imager o convertitore mono→stereo trovato dichiara insieme una rete neurale e la sua latenza.

## Doppie e cori

| Prodotto | Rete | Latenza |
|---|---|---|
| Dreamtonics Vocoflex: cambia la voce, si usa per cori e sfondi | sì | 166 ms, 36 al minimo (M) [B8] |
| Sonarworks SoundID VoiceAI, *Unison*: fino a 8 doppie | sì (P) [B9, B10] | l'elaborazione locale dura circa 1,5 volte il brano (P) |
| IK Multimedia ReSing Doubling (2026) | non detto in modo esplicito [B15] | non trovata |
| Synchro Arts Revoice Pro 5, Doubler | non nominata (P) [B16] | – |
| iZotope Nectar 4, Backer e Voices | non specificata (R) [B11] | non trovata |

## Che cosa ne segue

- **Proporre una larghezza è una misura con un bersaglio**, anche in casa altrui. Farlo con una rete sarebbe un'etichetta.
- **Dove la rete lavora davvero è la separazione**, e il prezzo misurato nel caso migliore è 85 ms. Per posizione invece che per strumento, con latenza zero o 21 ms, non abbiamo trovato nessuno.
- **Le doppie neurali cambiano il timbro**, che il DSP non fa, ma non sono da tempo reale stretto.

## Buchi trovati

1. Proposta **provata sul suono dell'utente** con il vero motore, con la perdita in mono come limite e la cifra mostrata prima di applicarla.
2. Verifica che **continua mentre il brano suona**.
3. Larghezza **per parte** dentro un mix già fatto; larghezza di strumenti e di spazio separate.
4. Latenza delle parti neurali dichiarata dal produttore: quasi mai.
5. Confronto indipendente fra doppie neurali, DSP e vere: non trovato.

Correzione di fase e compatibilità mono con apprendimento automatico: trovati solo strumenti classici (n.v.). Può essere un buco vero, o il segno che lì la rete non serve. Le nostre cifre (correlazione 1,00 dopo *Phase Align*) dicono la seconda.

## Limiti di questa pagina

Manuali di Ozone 12 e Nectar 4 non leggibili; opinioni degli utenti da una sola discussione, quindi nessuna lamentela può essere chiamata «ricorrente»; alcune recensioni hanno due o tre anni.
