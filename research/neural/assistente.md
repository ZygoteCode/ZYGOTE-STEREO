# L'assistente: ascolta, prova davvero, propone, impara il gusto

> **Fatto nella 0.4.0 (30 dicembre 2026).** Questo è lo studio di prima, lasciato com'era; ciò che è stato costruito è in [`docs/dsp/assistant.md`](../../docs/dsp/assistant.md).
> Le differenze: la ricerca sta quasi tutta in forma chiusa (circa 7 esecuzioni del motore in tutto, non 60); al posto del «prezzo per manopola» ogni proposta usa pochi mezzi scelti; i gusti sono
> su due assi insieme e non uno per volta, perché due punti su una mappa li interrogano entrambi; niente distanza dai preset; l'obiettivo «più naturale» non c'è, c'è «solo ciò che è sbagliato».

ZYGOTE STEREO, studio sull'intelligenza artificiale. 26 dicembre 2026. **Solo carta: niente implementato o misurato.** Formule nel capitolo 8 di
[`formulazione.md`](formulazione.md), fonti `[B…]` e `[F…]` in [`bibliografia.md`](bibliografia.md).

## 1. Verdetto

**Alza molto la posta e non chiede nessun addestramento.** È la parte con il miglior rapporto fra ciò che dà e ciò che rischia: niente dati, niente licenze, niente pesi, niente scheda grafica, latenza zero sul
suono. È intelligenza artificiale (ricerca con vincoli e apprendimento delle preferenze), ma **non è una rete neurale**, e va detto.

## 2. Che cosa fanno gli altri

L'assistente più noto propone la larghezza così, secondo chi lo produce [B1]: misura il rapporto side/mid in quattro bande (tagli a 120 Hz, 2 e 10 kHz) e porta l'imager al bersaglio di un genere o di un brano di
riferimento. Il concorrente più diretto fa una cosa simile e nel manuale non la chiama nemmeno intelligenza artificiale [B5]. Quindi:

- **una misura e un bersaglio, non una rete**: per *questo* la rete non serve a nessuno;
- **nessuno, fra le pagine aperte, prova l'impostazione** sul suono dell'utente prima di proporla, dichiara quanto si perde in mono o continua a verificare;
- il genere e la sorgente li sceglie l'utente;
- la prima versione di quell'assistente allargava anche i bassi quasi mono, e fu corretta dopo le proteste [B1].

## 3. Perché un bersaglio medio non basta

- Il side dei successi del 2024 sta in media 8,5 LU sotto il mid, ma metà dei brani va da −10,9 a −6 [F9]: **cinque dB di gusto** dentro la musica che vende.
- Nell'unico confronto trovato fra goniometro e orecchio, i giudizi di spaziosità delle persone **si contraddicono fra loro** [F7].
- Il genere dice poco della larghezza [F10].
- Allargare e perdere il mono sono due cose diverse, legate pochissimo (V di Cramer 0,06–0,07 su 218 mila brani caricati dagli utenti) [F8]: servono due misure.

Un bersaglio solo appiattisce tutto. Servono **limiti** (uguali per tutti, si misurano) e **gusto** (diverso per ognuno, si chiede).

## 4. Come funzionerebbe

| Passo | Che cosa vede l'utente | Che cosa succede |
|---|---|---|
| 1. Ascolta | *LISTEN*, 10–30 s; il consiglio di suonare il ritornello | si tengono il suono in memoria e le statistiche per finestra e banda |
| 2. Due domande | che cos'è (voce, strumento, batteria, mix), che cosa vuoi (più largo, più solido, più naturale, come questo brano) | si scelgono limiti e obiettivi |
| 3. Cerca | una barra, pochi secondi | prima l'algebra, poi **il vero motore** sul pezzo ascoltato, fuori dal thread audio |
| 4. Propone | **due** proposte, a pari volume, con i loro numeri: larghezza per banda, decibel persi in mono, coda dopo un attacco, colore | nessuna supera i limiti: sono misurate, non previste |
| 5. Raffina, se si vuole | «questa o quella?», fino a una decina di volte | si impara il gusto su uno o due assi |
| 6. Verifica | un segnale quando il brano esce da ciò che è stato ascoltato | confronto continuo con le statistiche del pezzo sentito |

Muove soltanto le manopole esistenti, **poche**: la ricerca paga un prezzo per ogni comando toccato, così l'utente capisce che cosa è stato fatto. Un solo passo di annulla. Non corregge mai da solo: quello resta ASCE *Auto*.

**Due proposte e non una** è una lezione misurata da altri: lasciare scegliere all'ascoltatore fra due risultati porta i giudizi positivi da circa 47 a 67–74 % [F3], molto più di qualunque ottimizzatore migliore.

## 5. La ricerca

**Vincoli, obiettivi, prezzo.**

```
minimo di   Σ distanze dagli obiettivi  +  prezzo per ogni manopola mossa  +  distanza dal preset più vicino
con         perdita in mono ≤ limite,  correlazione per banda ≥ pavimento,  side dopo un attacco ≤ limite,
            colore ≤ limite,  bassi mai più larghi di com'erano,  stessa loudness
contano     le finestre peggiori del pezzo, non la media
```

Tenersi vicino a impostazioni sensate non è un ripiego: in un lavoro del 2025 la sola media di 365 preset sbaglia 5,31, l'ottimizzazione completa 5,17, quella senza preset 7,76 [F2].

**Quanto costa**, con i tempi del motore 0.3 già dichiarati ([`CPU.md`](../../docs/benchmarks/CPU.md)):

| Stadio | Prove | Conto |
|---|---|---|
| algebra sulle statistiche | circa 100 000 | qualche centinaio di milioni di operazioni: meno di un secondo |
| motore vero, pezzo da 8 s | 60 | 10–30 ms di calcolo per secondo di suono: 5–14 s di un core, 2–5 s con tre thread |

**Quale metodo.** Lo spazio è misto (interruttori, modi, valori continui) e il conto è di decine di prove vere: pochi modi elencati per intero, e per ciascuno l'algebra trova il minimo quasi da sola; il motore
vero rifinisce i migliori. La ricerca pubblicata sull'uso di veri plug-in arriva a 1 600 prove e un minuto con 36–73 parametri [F1]; noi ne abbiamo una decina e la maggior parte in forma chiusa. Sugli ottimizzatori
generici non abbiamo trovato un confronto nelle nostre condizioni; quelli vicini dicono: metodi a densità (TPE) per spazi misti e poche centinaia di prove, CMA-ES oltre, ricerca a caso quasi sempre peggiore [F11–F13].

**Il precedente più vicino** è ST-ITO [F1]: cerca le impostazioni facendo girare il vero effetto. All'ascolto batte la rete diretta in 3 casi su 10, e nei casi semplici **vince un sistema a regole**. Per noi: limiti e regole
prima, ricerca dopo, rete mai per abitudine.

## 6. Imparare il gusto da poche scelte

- Il conto dei bit (formulazione, capitolo 8) dice che con risposte affidabili all'80 % un asse chiede almeno 11 scelte, due assi 22. **Un asse per volta**, e si smette quando le due proposte non si distinguono più.
- Risultati di altri: da 10 a 20 confronti bastano per personalizzare fino a quattro parametri di un apparecchio acustico (Nielsen 2015, letto solo nel riassunto) [F5]; con gallerie di immagini cinque persone su sei sono soddisfatte in
  meno di 15 passi, ma gli autori avvertono che con i suoni è più difficile, perché si ascoltano uno alla volta [F4].
- **Sempre a pari volume**: il più forte sembra migliore [F14].
- Il gusto resta in un file sul computer dell'utente, si cancella con un pulsante, non esce mai.

Modello: utilità lineare su uno o due assi, risposta probabilistica (Bradley–Terry o probit), stima bayesiana in forma chiusa approssimata. Meno di dieci numeri. La prossima coppia è quella la cui risposta toglie più incertezza.

## 7. Mentre il brano suona

È qui che servono i «fattori in tempo reale». Dieci secondi garantiscono poco sul resto del brano (al 95 %, fino al 15 % delle finestre può essere fuori limite). Quindi:

- a ogni secondo si confrontano le statistiche del suono con quelle del pezzo ascoltato;
- se escono dalla fascia, un avviso con la cifra: «*il ritornello perde 2,4 dB in mono: ascolto anche questo?*»;
- la guardia per banda, che c'è già, resta l'unica cosa che interviene da sola.

Costa quasi niente: sono misure che il plug-in fa già.

## 8. Dove una rete potrebbe entrare nell'assistente

| Idea | Che cosa darebbe | Decisione |
|---|---|---|
| indovinare le prime proposte | qualche secondo in meno | no: la ricerca è già breve |
| riconoscere il materiale | un clic in meno | non ora: l'utente lo sa già; si riapre se la sorgente si sbaglia spesso |
| un «giudice» che dice quale suona meglio | sarebbe la cosa più potente | **no**: gli ascoltatori si contraddicono [F7]; le misure spaziali esistenti vogliono un riferimento, vengono da codec e perdono molto appena cambia il materiale (da 0,9 a 0,5–0,7 di correlazione [F6]). Nessuna è provata su musica allargata. Ottimizzare un giudice sbagliato è il modo più sicuro per avere cifre splendide e un suono brutto |
| scrivere «più largo e caldo» | comodità | no: con il testo gli equalizzatori piacciono nel 45–48 % dei casi contro il 22 del caso, i riverberi nel 52–53 contro 49 [F3] |
| sapere quanto è centro, strumenti e spazio | larghezze proposte separatamente | **sì, ma è la rete della [separazione](separazione_spaziale.md)**: l'assistente la userebbe se ci fosse, e funziona anche senza |

## 9. L'esame, fissato prima

| Prova | Regola |
|---|---|
| 30 brani e tracce mai usati per progettare: limiti rispettati sul pezzo ascoltato | sempre |
| limiti sul resto del brano, che l'assistente non ha sentito | rispettati, oppure l'avviso è comparso |
| contro il miglior preset di fabbrica per quella sorgente, stessi obiettivi | meglio in almeno 8 casi su 10, mai peggio nei limiti |
| ascolto alla cieca del proprietario: assistente, preset, niente; 12 brani, pari volume | scelto almeno 8 volte su 12 (a caso capiterebbe meno del 2 % delle volte) |
| il thread audio mentre l'assistente cerca | nessun blocco, nessuna allocazione |

## 10. Rischi

| Rischio | Rimedio |
|---|---|
| appiattire tutto allo stesso bersaglio | nessun bersaglio di genere come predefinito: limiti, due proposte, gusto |
| ottimizzare la misura sbagliata | poche misure, ognuna con un significato, tutte mostrate; decide l'orecchio |
| tarare sul pezzo e sbagliare il brano | finestre peggiori, verifica continua, invito a far sentire il ritornello |
| convincere con il volume | pari loudness, sempre |
| occupare il processore mentre si registra | un thread in sottofondo, si ferma da solo se il carico sale |
