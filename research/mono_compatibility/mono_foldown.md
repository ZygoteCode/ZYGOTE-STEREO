# Comb filtering e compatibilità mono (fold-down)

ZYGOTE STEREO, ricerca di base. Tema 6: quando e come la somma L+R cancella, notch spettrali dovuti a ritardi e sfasamenti intercanale, come si percepiscono, come misurare la compatibilità mono e quali regole ne derivano per i moduli di imaging, repair, decorrelazione e doubling.

Data della ricerca: 2026-12-22.

Legenda: **[established]** consolidato, normato o derivazione standard; **[debated]** discusso o dipendente dalle condizioni; **[our inference]** deduzione o calcolo nostro, da validare. Le tabelle numeriche sono state calcolate in questa sessione con uno script numpy sulle formule riportate, quindi si possono rifare. Documenti collegati:

- `research/psychoacoustics/correlation_width_localisation.md`
- `research/scientific_papers/decorrelation_ms_fractional_delay.md`

---

## 6.1 Quando L+R cancella: la matematica

**Copia ritardata con guadagno e polarità** **[established, derivazione standard]**. Con `L = x(t)` e `R = p·g·x(t − τ)`, dove p = +1 o −1 è la polarità e g ≥ 0 il guadagno relativo:

```
(L + R)(f) = X(f)·(1 + p·g·e^(−j2πfτ))
|H(f)|²    = 1 + g² + 2·p·g·cos(2πfτ)

p = +1: notch a f_k = (2k+1)/(2τ), picchi a k/τ (continua compresa: i bassi non si perdono)
p = −1: notch a f_k = k/τ, continua compresa (i bassi si cancellano); picchi a (2k+1)/(2τ)
rapporto picco/notch = 20·log10( (1+g)/(1−g) )
```

**Frequenze dei notch** (p = +1) **[our inference, calcolo]**:

| τ | Primo notch | Spaziatura | Notch sotto 20 kHz |
|---|---|---|---|
| 0,10 ms | 5000 Hz | 10000 Hz | 2 |
| 0,25 ms | 2000 Hz | 4000 Hz | 5 |
| 0,50 ms | 1000 Hz | 2000 Hz | 10 |
| 1 ms | 500 Hz | 1000 Hz | 20 |
| 2 ms | 250 Hz | 500 Hz | 40 |
| 5 ms | 100 Hz | 200 Hz | 100 |
| 10 ms | 50 Hz | 100 Hz | 200 |
| 20 ms | 25 Hz | 50 Hz | 400 |
| 30 ms | 16,7 Hz | 33,3 Hz | 600 |

**Profondità in funzione del guadagno della copia** **[our inference, calcolo]**:

| g | Picco/notch | Massimo | Minimo |
|---|---|---|---|
| 0 dB | ∞ (cancellazione totale) | +6,02 dB | −∞ |
| −1 dB | 24,8 dB | +5,53 dB | −19,27 dB |
| −3 dB | 15,3 dB | +4,65 dB | −10,69 dB |
| −6 dB | 9,6 dB | +3,53 dB | −6,04 dB |
| −10 dB | 5,7 dB | +2,39 dB | −3,30 dB |
| −20 dB | 1,7 dB | +0,83 dB | −0,92 dB |

**Casi particolari** **[established, algebra]**:

- τ = 0, p = −1: `L + R = (1 − g)·x`. Con g = 0,9 la perdita è di −20 dB; con g = 1 la cancellazione è totale.
- Tutto ciò che sta solo in S (`L = −R`) si annulla completamente.

**Rotazione di fase su un solo canale** **[our inference]**. Un passa-tutto (per esempio del secondo ordine) applicato a un solo canale, come fanno certi strumenti di "phase rotation" o "phase repair", porta i due canali vicino ai 180° intorno alla sua frequenza caratteristica e scava un notch in mono. Le rotazioni di fase vanno applicate in modo identico ai due canali, oppure misurate in mono.

## 6.2 Somma mono e correlazione

Per due canali di pari livello e correlazione r, la potenza della somma rispetto alla somma delle potenze è `1 + r`. Con livelli diversi si usa la correlazione pesata sul livello `c = 2·E[LR]/(E[L²]+E[R²])`. Rispetto a una sorgente centrale coerente, la frazione d'energia che sopravvive è `E_M/(E_M+E_S) = (1+c)/2` **[our inference, derivazione]**.

| r (o c) | Somma mono rispetto alla somma delle potenze | Frazione d'energia in M |
|---|---|---|
| 1,0 | +3,01 dB | 1,000 |
| 0,7 | +2,30 dB | 0,850 |
| 0,5 | +1,76 dB | 0,750 |
| 0,0 | 0,00 dB | 0,500 |
| −0,5 | −3,01 dB | 0,250 |
| −0,9 | −10,00 dB | 0,050 |
| −0,99 | −20,00 dB | 0,005 |

Attenzione: questi sono valori in potenza su tutta la banda. Un r medio prossimo a 0 può nascondere notch stretti e profondi, e un r alto (per esempio con τ = 0,1 ms) può convivere con un notch a 5 kHz. La misura va fatta per banda (6.5) **[our inference]**.

## 6.3 Da dove vengono ritardi e sfasamenti intercanale

**[our inference, salvo dove indicato]**

- **Moduli di ZYGOTE**:
  - widening a ritardo / Haas (un canale ritardato);
  - panning temporale;
  - decorrelatori: la fase dipende dalla frequenza;
  - doubler: copie a 10–40 ms modulate;
  - chorus;
  - rotazioni di fase;
  - shuffler non compensati in fase.
- **Materiale in ingresso**:
  - microfoni distanziati: per ORTF (17 cm) un suono da sinistra arriva con circa 0,5 ms di ritardo e a 1 kHz è in antifase (Gerzon 1986) **[established]**;
  - errori di azimut del nastro e di temporizzazione dei convertitori (Gerzon 1986) **[established]**;
  - riverberi stereo e autopanner con sfasamenti (Gerzon 1986) **[established]**.

## 6.4 Percezione

- **Pitch di ripetizione.** Un rumore sommato a una sua copia ritardata produce un pitch: circa 1/τ per la somma (cos+), e pitch ambigui intorno a 0,9/τ e 1,1/τ per la differenza (cos−). Yost 1978 ha studiato ritardi da 1 a 10 ms, cioè pitch tra circa 90 e 1100 Hz **[established]**. Conseguenza [our inference]: copie intercanale a 1–10 ms, una volta sommate in mono, producono una colorazione con carattere di altezza, non solo un'attenuazione.
- **Ascolto binaurale contro diotico.** Buchholz 2007 ha misurato le soglie di mascheramento di una riflessione da parte del suono diretto (rumore a banda larga), in presentazione diotica e dicotica **[established]**:
  - i meccanismi binaurali peggiorano la rivelazione delle riflessioni sotto 7–10 ms e la migliorano per ritardi maggiori;
  - il mascheramento in avanti conta solo sopra 7–10 ms.

  Conseguenze [our inference]:
  - in stereo una parte della colorazione da ritardi brevi è nascosta dal sistema binaurale; la somma mono è un ascolto diotico, toglie questo vantaggio e la fa emergere, quindi "in stereo non si sente" non implica "in mono non si sente";
  - per ritardi da doppia (oltre circa 10 ms) l'ascolto stereo rende la copia più distinguibile, che è l'effetto voluto dal doubling, mentre in mono la stessa copia diventa colorazione a pettine.
- **Modelli della colorazione.** La colorazione del rumore filtrato è predetta da un modello a banco di filtri a banda critica con spettro centrale (Kates 1985) **[established]**. Conseguenza [our inference]: valutare la somma mono su scala uditiva (ERB o terzi d'ottava), non bin per bin di una FFT.
- **Soglia pratica.** Uno scarto di circa 1 dB in terzi d'ottava è udibile nell'equalizzazione di altoparlanti (Karjalainen et al. 1999, citato da Zotter & Frank 2013) **[established in quel contesto]**.
- **Già in stereo.** ICTD sopra 0,6 ms può peggiorare timbro e fuoco dell'immagine (Wittek & Theile 2002) **[established come pratica]**.
- **Doppie ed eco.** Soglia d'eco circa 5 ms per i click, più lunga per materiale sostenuto e parlato; cresce con le ripetizioni (da 5–10 ms a 15–30 ms) (Brown et al. 2015) **[established]**. Copie a 10–30 ms si fondono sul materiale sostenuto ma possono separarsi sui transienti.
- **Bilanciamento.** Le immagini con S > M si riducono drasticamente in mono e sbilanciano il mix (Gerzon 1986) **[established]**.

## 6.5 Misure di compatibilità mono da implementare

Tutte **[our inference]**, costruite sulle definizioni verificate negli altri due documenti.

1. **r a banda larga e ritardo zero** (correlatore classico). È utile come vista d'insieme. Limiti: media su tempo e frequenza; r ≈ 0 non indica dove sono i notch e r > 0 non esclude notch in alta frequenza.
2. **Analisi per banda** (1/3 d'ottava come suggerito da Morimoto & Iida 2005 per l'IACC, oppure ERB). Per ogni banda b:
   - coerenza reale con segno: `ρ_b = Re{S_LR} / sqrt(S_LL·S_RR)`;
   - correlazione pesata sul livello c_b;
   - quota mono: `R_b = (1 + c_b)/2`;
   - perdita mono: `ΔL_b = 10·log10(R_b)` dB rispetto a una sorgente centrale coerente;
   - soglie d'avviso a −3, −6 e −10 dB.
3. **Funzione di trasferimento mono di un modulo.** Con ingresso centrale (solo M), confrontare la somma mono processata `(L'+R')/2` con quella in bypass. Ripetere con sorgenti tutte a sinistra e tutte a destra. Metriche:
   - scarto massimo in terzi d'ottava, da confrontare con la soglia di circa 1 dB;
   - notch peggiore alla risoluzione FFT;
   - percentuale di bande ERB sotto −3 dB;
   - variazione di bilanciamento mono/stereo per le sorgenti laterali.
4. **Stima del ritardo intercanale.** Argmax della cross-correlazione normalizzata (stessa forma dell'IACF) su ±1 ms per l'imaging e fino a ±40 ms per le doppie. Dal τ trovato si predicono i notch a (2k+1)/(2τ) e li si mostra sullo spettro mono.
5. **Polarità.** ρ_b < −0,5 nelle bande sotto circa 150 Hz fa scattare l'avviso di inversione di polarità o di cancellazione dei bassi.
6. **Rapporto S/M per banda.** E_S > E_M indica una regione "oltre gli altoparlanti", con perdita mono superiore a 3 dB in quella banda (collegamento con Gerzon 1986).
7. **Integrazione temporale.** Circa 100 ms per la vista dal vivo (finestra binaurale con durata equivalente di circa 86 ms, Boehnke et al. 2002) più statistiche di lungo periodo in percentili (5°, 50°, 95°) per i report.

## 6.6 Il "mono" nella pratica: limiti della somma L+R

**[our inference, salvo dove indicato]**

- **Scale diverse dello stesso mono**: L+R, (L+R)/2, −3 dB. Cambiano solo il livello.
- **Guadagni diversi**: `L + g·R = (1+g)·M + (1−g)·S`, quindi S filtra in mono: −24,8 dB per g = −1 dB, −15,3 dB per −3 dB, −9,6 dB per −6 dB.
- **Riproduzione a un solo canale**: S arriva a pieno livello e la "garanzia M/S" non vale.
- **Somma acustica**: altoparlanti vicini o un unico diffusore con due trasduttori sommano in aria con differenze di percorso; fuori asse 10 cm valgono circa 0,29 ms, che diventano un pettine dipendente dalla posizione.
- **FM stereo**: S è più rumoroso e il rumore di S intorno a 7 kHz è quello che si sente di più (Gerzon 1986) **[established, contesto storico]**. I ricevitori in condizioni difficili riducono la separazione: pratica nota, non verificata qui.
- **Sistemi PA e club**: sub spesso sommati in mono. Pratica di settore, non verificata su letteratura in questa sessione.
- **Misuratori di loudness**: se sommano le potenze dei canali, come ci aspettiamo dalla normativa di loudness, non vedono le cancellazioni mono. Un brano in antifase misura la stessa loudness di uno in fase. **Da verificare su ITU-R BS.1770**, non consultata in questa sessione.

## 6.7 Tipi di elaborazione e somma mono

| Elaborazione | Effetto in stereo | Somma mono | Rischio | Raccomandazione |
|---|---|---|---|---|
| Guadagno di S (w) | larghezza | invariata (esatta) | gli elementi laterali salgono in stereo ma non in mono (+4 dB a w = 2 per una sorgente tutta di lato) | mostrare lo spostamento di bilanciamento mono/stereo |
| EQ su S / shuffler | larghezza per frequenza | invariata | disallineamento di fase M/S, phasiness (Gerzon 1986) | fase compensata o lineare |
| Bass mono (passa-alto su S) | bassi più stretti | invariata | perdita di spazialità in bassa frequenza [debated] | regolabile, crossover allineato in fase |
| Ritardo su un canale (Haas) | spostamento d'immagine o "larghezza" | pettine: notch a (2k+1)/(2τ), profondità secondo g | alto | avviso, ascolto mono obbligatorio, mai etichettato come mono-safe |
| Pettini complementari (Lauridsen/Schroeder) | larghezza | piatta (esatta per la coppia di Lauridsen) | pettini nei singoli canali, phasiness | profondità limitata, solo dove serve |
| Passa-tutto / fase casuale | larghezza, diffusione | increspata: con fase uniforme il 14,4 % dei bin sta sotto −10 dB | colorazione in mono | limitare in banda, misurare e mostrare |
| Coppie Zotter–Frank | larghezza (ICCC = J0(2φ)) | increspatura di 0,4–2 dB per ICCC 0,9–0,6; circa 9 dB vicino a ICCC = 0 | moderato | preferire φ ≤ 0,66 (ICCC ≥ 0,6) se il mono conta |
| M ± D (iniezione in S) | larghezza | esattamente 2M | effetto ed energia spariscono in mono | modo mono-safe di default |
| Coppia a 90° (Hilbert) | r = 0 a ritardo zero | piatta | phasey; inviluppi identici: non è decorrelazione vera | non usarla come prova di larghezza |
| Doubler con copie in entrambi i canali | spessore | pettine variabile nel tempo (flanging/chorus in mono) | medio-alto | vedi 6.8 |

Valori numerici: calcolo nostro, vedi `decorrelation_ms_fractional_delay.md`, sezione 3.5. Lo stesso compromesso tra ambienza sintetica e mono è trattato esplicitamente nella codifica stereo parametrica (Purnhagen et al. 2004, abstract) **[established]**. Schroeder 1958 descrive la pseudo-stereofonia come due risposte d'intensità a pettine interlacciate, di tipo complementare **[established]**. Che la loro somma sia piatta è una proprietà algebrica della coppia complementare **[our inference]**.

## 6.8 Doubler e voice doubler contro somma mono

**[our inference, derivazione]**

- **Topologia A**: originale centrale più doppie ai lati, `L = x + a·d1`, `R = x + a·d2` con `d_i ≈ x(t − τ_i)` modulati. Il mono vale `2x + a·(d1 + d2)`. Nel caso statico peggiore l'ondulazione mono è `20·log10((1+a)/(1−a))`: 9,5 dB con a = −6 dB e 5,7 dB con a = −10 dB, la stessa scala della tabella 6.1. Con ritardi e pitch modulati i notch si muovono e in mono si sente un chorus o un flanger.
- **Topologia B**: doppie solo in S, `L = x + a·d`, `R = x − a·d`. Il mono vale esattamente 2x: niente pettine, ma la doppia sparisce in mono.
- **Topologia C**: due doppie senza originale, `L = d1`, `R = d2`. Il mono è `d1 + d2` e i notch dipendono da |τ1 − τ2| e dalla variazione relativa di pitch.
- **Scelta di progetto**: offrire le topologie in modo esplicito (per esempio "Mono-safe" = B, "Classic" = A) e un ascolto mono immediato. Le doppie convincenti dipendono da variazioni di tempo e pitch indipendenti e non statiche. Le profondità naturali vanno prese dalla ricerca sul vocal doubling (cartella `research/vocal_doubling`), non stabilite qui.

## 6.9 Protocollo di validazione (proposta)

**[our inference]**

1. **Segnali di prova**:
   - rumore rosa e sweep;
   - ingresso solo M (centro), solo L, solo R, stereo decorrelato.
2. **Metriche per ogni modulo e ogni preset**:
   - somma mono rispetto al bypass, in terzi d'ottava (scarto massimo e medio);
   - notch peggiore;
   - percentuale di bande ERB sotto −3 dB;
   - ICC per banda;
   - variazione di bilanciamento mono/stereo per sorgenti laterali.
3. **Etichetta "mono-safe"**: concessa solo se, con ingresso solo M, lo scarto della somma mono resta entro ±1 dB in terzi d'ottava per tutte le impostazioni del modulo. La soglia viene dall'udibilità di circa 1 dB citata in 6.4.
4. **Test dell'analyzer**: ritardi noti (0,1–30 ms) e inversioni di polarità iniettate. L'analyzer deve stimare τ, prevedere i notch e segnalare la polarità.
5. **Ascolto**: materiale reale (batteria, voce, chitarra, mix completo) in stereo e in mono, anche su un piccolo diffusore mono, con confronti in cieco.
6. **Ripetibilità**: decorrelatori a seme fisso, misure in batch automatico, risultati archiviati con la versione.

## 6.10 Regole di progetto e cosa non dichiarare

- **MC1.** La compatibilità mono è una proprietà misurata per modulo e per impostazione e va mostrata. Non è un'etichetta di marketing.
- **MC2.** Il modo di default di ogni allargatore è mono-invariante (M/S, M ± D). I modi a ritardo e a passa-tutto sono opzioni dichiarate.
- **MC3.** L'analyzer misura per banda: perdita mono, notch previsti dal τ stimato, polarità in bassa frequenza, rapporto S/M. Il correlatore a banda larga resta una vista secondaria.
- **MC4.** Distinguere sempre due problemi diversi: **il pettine** (colorazione in mono) e **il bilanciamento** (elementi che spariscono o si abbassano in mono). L'M/S elimina il primo ma non il secondo.
- **MC5. Cosa non dichiarare**:
  - "100 % mono compatible" senza qualificazione: vale solo per un fold-down L+R ideale e per l'elaborazione confinata in S;
  - "nessun comb filtering" per il widening a ritardo;
  - "phase-coherent widening" con decorrelatori a passa-tutto;
  - che la correlazione misuri la compatibilità mono per frequenza;
  - che un risultato "che non si sente in stereo" valga anche in mono (vedi Buchholz 2007).

---

## Fonti

Metadati e DOI marcati "PubMed" sono stati verificati tramite PubMed (NLM).

1. Boehnke, S. E., Hall, S. E., & Marquardt, T. (2002). Detection of static and dynamic changes in interaural correlation. *JASA*, 112(4), 1617–1626. https://doi.org/10.1121/1.1504857 (PubMed)
2. Brown, A. D., Stecker, G. C., & Tollin, D. J. (2015). The precedence effect in sound localization. *Journal of the Association for Research in Otolaryngology*, 16(1), 1–28. https://doi.org/10.1007/s10162-014-0496-2 (PubMed; testo integrale PMC4310855 consultato)
3. Buchholz, J. M. (2007). Characterizing the monaural and binaural processes underlying reflection masking. *Hearing Research*, 232(1–2), 52–66. https://doi.org/10.1016/j.heares.2007.06.008 (PubMed)
4. Gerzon, M. A. (1986). Stereo shuffling: New approach — old technique. *Studio Sound*, luglio 1986. https://www.audiosignal.co.uk/Resources/Stereo_shuffling_A4.pdf (testo integrale letto)
5. Karjalainen, M., Piirilä, E., Järvinen, A., & Huopaniemi, J. (1999). Comparison of loudspeaker equalization methods based on DSP techniques. *JAES*, 47(1/2), 14–31. (Voce e risultato da Zotter & Frank 2013.)
6. Kates, J. M. (1985). A central spectrum model for the perception of coloration in filtered Gaussian noise. *JASA*, 77(4), 1529–1534. https://doi.org/10.1121/1.391995 (PubMed)
7. Morimoto, M., & Iida, K. (2005). Appropriate frequency bandwidth in measuring interaural cross-correlation as a physical measure of auditory source width. *Acoustical Science and Technology*, 26(2), 179–184. https://doi.org/10.1250/ast.26.179 (abstract J-STAGE)
8. Schroeder, M. R. (1958). An artificial stereophonic effect obtained from a single audio signal. *JAES*, 6(2), 74–79. https://www.aes.org/e-lib/browse.cfm?elib=238 (abstract)
9. Wittek, H., & Theile, G. (2002). The recording angle — based on localisation curves. AES 112th Convention, paper 5568. http://www.hauptmikrofon.de/HW/AES112_Wittek_Theile.pdf (testo integrale letto)
10. Yost, W. A. (1978). Pitch and pitch discrimination of broadband signals with rippled power spectra. *JASA*, 63(4), 1166–1175. https://doi.org/10.1121/1.381824 (PubMed)
11. Zotter, F., & Frank, M. (2013). Efficient phantom source widening. *Archives of Acoustics*, 38(1), 27–37. https://doi.org/10.2478/aoa-2013-0004 (testo integrale letto)
12. Purnhagen, H., Engdegård, J., Rödén, J., & Liljeryd, L. (2004). Synthetic ambience in parametric stereo coding. AES 116th Convention, paper 6074. https://www.aes.org/e-lib/browse.cfm?elib=12727 (abstract: studia tecniche di ambienza sintetica e ne discute la compatibilità mono; utile come riferimento per i compromessi sul mono nella codifica parametrica)

Nota: la normativa ITU-R BS.1770 (loudness) e le raccomandazioni ITU-R di downmix non sono state consultate in questa sessione (i link diretti non erano raggiungibili). Le affermazioni che le riguardano sono marcate "da verificare".
