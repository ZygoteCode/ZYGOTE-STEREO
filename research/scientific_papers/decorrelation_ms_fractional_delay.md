# Decorrelazione, Mid/Side e ritardi frazionari

ZYGOTE STEREO, ricerca di base. Temi 3, 4 e 5: metodi di decorrelazione e loro artefatti; teoria Mid/Side, shuffling di Blumlein, bass mono e rotazione; filtri a ritardo frazionario e ritardi modulati.

Data della ricerca: 2026-12-22.

Legenda: **[established]** consolidato, normato o derivazione standard; **[debated]** discusso o dipendente dalle condizioni; **[our inference]** deduzione o calcolo nostro, da validare. Il modo in cui è stata verificata ogni fonte è indicato in "Fonti". I calcoli numerici sono stati fatti con uno script numpy in questa sessione; formule e parametri sono riportati nel testo, quindi si possono rifare.

---

## 3. Decorrelazione

### 3.1 Obiettivo e forme base

Un decorrelatore ideale per ZYGOTE STEREO deve:

- abbassare la correlazione intercanale (ICC) per banda in modo controllabile;
- lasciare piatto il timbro di ciascun canale;
- non sbavare i transienti;
- avere un comportamento noto nella somma mono.

Come si vede in 3.5, queste richieste non si possono soddisfare tutte insieme.

Tre modi equivalenti di scrivere un ICC desiderato a partire da due segnali a, b incorrelati e di uguale varianza:

```
(A) asimmetrico (Zotter & Frank 2013, da Blauert & Lindemann 1986):  L = a,  R = ρ·a + sqrt(1−ρ²)·b          → ICC = ρ
(B) simmetrico in M/S [our inference]:  L = cos α·a + sin α·b,  R = cos α·a − sin α·b   → ICC = cos 2α, mono = 2·cos α·a
(C) iniezione in S, "M ± D" [our inference]:  L = M + D,  R = M − D,  con D ⟂ M      → ICC = (E_M − E_D)/(E_M + E_D), mono = 2M
```

Nella forma (B) il livello mono scende come cos α: −3 dB a ICC = 0. Nella forma (C) il mono resta esattamente 2M, ma l'energia stereo sale di 10·log10(1 + E_D/E_M): +3 dB a ICC = 0. In pratica b, oppure D, è l'uscita di un filtro decorrelatore applicato ad a, oppure a M.

### 3.2 Famiglie di decorrelatori

| Famiglia | Struttura | Effetto e note | Fonti |
|---|---|---|---|
| Pettini complementari (Lauridsen, Schroeder) | `L = x + g·x(t−T)`, `R = x − g·x(t−T)`. Forma a fase zero: `H1,2(z) = (z^N ± z^−N)/2`, cioè `H1 = cos ωT`, `H2 = i·sin ωT` | Coppia complementare in potenza: la somma dei moduli quadri dei due filtri vale 1. Schroeder mostra che bastano due risposte d'intensità a pettine complementari, senza bisogno del ritardo in sé. Gerzon (1992) giudica la coppia di Lauridsen "phasey" e attribuisce il difetto allo sfasamento di 90° tra i due filtri. | Schroeder 1958; Zotter & Frank 2013 (eq. 3–5; giudizio di Gerzon 1992 riportato lì) [established] |
| Passa-tutto e FIR a fase casuale | modulo piatto, fase pseudo-casuale per canale (IIR passa-tutto o FIR a fase casuale costruiti in frequenza) | Approccio di Orban, Gerzon, Kendall, Potard & Burnett, Bouéri & Kyriakakis. Timbro piatto per canale, ma somma mono increspata (vedi 3.5). | Zotter & Frank 2013 (rassegna); Kendall 1995; Orban 1970 [established] |
| Ritardi casuali per banda critica | ogni banda critica riceve uno spostamento temporale casuale | IACC molto più basso; studiati gli effetti su avvolgimento e perdita dell'immagine fantasma (abstract). Dalle Molle et al. 2015 descrivono l'implementazione con 24 bande ERB e ritardi limitati dalla lunghezza d'onda della banda, e la trovano troppo costosa per il loro uso in tempo reale. | Bouéri & Kyriakakis 2004; Dalle Molle et al. 2015 [established] |
| Decorrelazione variabile nel tempo e in frequenza | IACC abbassato in modo diverso per banda e nel tempo | Controllo dell'estensione apparente della sorgente; nei test l'estensione voluta coincide bene con quella media percepita (abstract). | Potard & Burnett 2004 [established] |
| Coppie deterministiche di Zotter–Frank | fase: `H1,2(ω) = (1/√2)·e^(±iφ·sin ωT)`; ampiezza: `H1,2(ω) = cos(π/4 ± φ·cos ωT)`; FIR troncato: `√2·H1,2(z) = g0 ± g1·(z^N − z^−N) + g2·(z^2N + z^−2N)` con `g0 = 1 − φ²/4`, `g1 = φ/2 − φ³/16`, `g2 = φ²/8` (forma non causale: aggiungere un ritardo di 2N campioni) | Complementarità in potenza entro 0,1 dB. Costo: 4 ritardi uguali, 8 addizioni, 10 moltiplicazioni. `ICCC = J0(2φ) ≈ cos(√2·φ)`; le versioni a fase e ad ampiezza danno lo stesso ICCC. Testato con T tra 1,6 e 5 ms; T = 0,8 ms escluso perché causava altri effetti. Colorazione fino a 5 dB in terzi d'ottava, crescente con φ; con T piccoli la versione a fase colora meno. Efficace entro circa ±30–40 cm dal centro. | Zotter et al. 2011; Zotter & Frank 2013 (testo integrale) [established per quel sistema] |
| Velvet noise (VND/OVN) | FIR sparso con impulsi ±1 su una griglia, decadimento esponenziale | Nessuna latenza. Circa l'87 % di operazioni in meno di un filtro a rumore bianco con attributi percettivi simili (VND). Le sequenze ottimizzate (OVN) richiedono il 76 % di operazioni in meno, l'88 % con densità ancora più bassa. Test d'ascolto su colorazione (cambio di timbro e sbavatura dei transienti) e qualità stereo (larghezza, localizzazione centrale). | Alary et al. 2017; Schlecht et al. 2018; Fagerström et al. 2020 [established] |
| Stereo parametrico | mono più parametri d'immagine; componente incoerente sintetizzata per banda | Purnhagen et al. 2004 studiano diverse tecniche di "ambienza sintetica" e ne discutono la compatibilità mono. Faller 2005 usa la stessa sintesi mono→stereo per la pseudo-stereofonia di vecchie registrazioni. | Breebaart et al. 2005; Purnhagen et al. 2004; Faller 2005 [established; dettagli interni non letti] |

**Velvet noise, formule** (dalla rassegna in Fagerström et al. 2020, che rimanda ad Alary et al. 2017 e Schlecht et al. 2018) **[established]**:

```
segno:      s(m)  = 2·round(r1(m)) − 1
posizione:  k(m)  = round( m·Td + r2(m)·(Td − 1) )        Td = fs/ρ: passo della griglia in campioni
guadagno:   se(m) = e^(−α·m) · s(m) · r3(m),   r3 ∈ [0.5, 2.0]
uscita:     y(n)  = Σ_m x(n − k(m)) · se(m)              (solo addizioni sui campioni non nulli)
```

- Con ρ = 1000 impulsi/s a 44,1 kHz circa il 98 % della sequenza è zero.
- Il decadimento esponenziale serve a non sbavare i transienti.
- Le sequenze ottimizzate raggiungono uno scarto massimo di modulo sotto 1 dB con lisciatura in terzi d'ottava.
- In un contesto FDN le lunghezze usate sono 10 ms (VN) e 30 ms (OVN).

### 3.3 Transienti

- Le catene di passa-tutto sbavano i transienti (Moorer 1979, come riportato da Fagerström et al. 2020) **[established]**. È il motivo dell'inviluppo esponenziale nei decorrelatori velvet **[established]**.
- **MPEG USAC, Transient Steering Decorrelator** (Kuntz et al. 2011): separa gli eventi transitori dall'uscita del decoder e li distribuisce nell'immagine con un decorrelatore dedicato, guidato da parametri; netto miglioramento soggettivo sugli applausi (abstract) **[established]**.
- **Penniman 2014**: decorrelatore da mono a 5 canali con estrazione dei transienti per mantenerne la fedeltà; test d'ascolto contro due algoritmi della letteratura (abstract) **[established]**.
- **Dalle Molle et al. 2015** (e-brief, testo letto) **[established come resoconto]**:
  - rilevamento con STFT da 128 campioni (2,7 ms) e sovrapposizione del 50 %;
  - soglia su medie lisciate del modulo su gruppi di bin;
  - i transienti saltano la decorrelazione;
  - sui multitraccia rock i cambi di timbro restano udibili, quindi i parametri vanno regolati per il materiale.

### 3.4 Artefatti percettivi

| Artefatto | Origine | Evidenza | Etichetta |
|---|---|---|---|
| Colorazione (ondulazione dello spettro) | modulo non piatto per canale, oppure somma acustica o mono | Zotter & Frank: fino a 5 dB in terzi d'ottava. Udibilità di circa 1 dB in terzi d'ottava nel contesto dell'equalizzazione di altoparlanti (Karjalainen et al. 1999, citato da Zotter & Frank). OVN sotto 1 dB. | [established] |
| Phasiness | sfasamenti costanti (90°) o ritardi di fase su S | Lauridsen (Gerzon 1992 via Zotter & Frank); gli sfasamenti in ritardo su S sono più fastidiosi di quelli in anticipo (dati BBC di Bower 1975 riportati da Gerzon 1986) | [established come pratica; dati primari BBC non letti] |
| Sbavatura dei transienti | dispersione della fase, filtri lunghi | Moorer 1979 via Fagerström et al.; test di colorazione e sbavatura in Schlecht et al. 2018 | [established] |
| Scissione dell'immagine, perdita del centro fantasma | ICC basso | Blauert & Lindemann 1986b (cuffia); Bouéri & Kyriakakis 2004 (perdita dell'immagine fantasma); Kendall 1994, via Truax: segnali incorrelati su altoparlanti tendono a essere percepiti come sorgenti separate | [established] |
| Dipendenza dalla posizione d'ascolto | crosstalk e geometria degli altoparlanti | Zotter & Frank 2013: controllo perso oltre circa ±30–40 cm | [established] |
| Modulazione udibile | decorrelatori variabili nel tempo | da verificare in ZYGOTE con test d'ascolto | [our inference] |

### 3.5 Compatibilità mono dei segnali decorrelati

Sono derivazioni nostre a partire dalle equazioni delle fonti. I dettagli sulle misure stanno in `research/mono_compatibility/mono_foldown.md`.

- **Passa-tutto su un canale** (`L = x`, `R = A·x`):

  ```
  L + R = (1 + A)·x
  |1 + e^(jφ)|² = 2 + 2·cos φ
  ```

  Con fase uniformemente casuale la potenza mono media è uguale alla somma delle potenze (0 dB rispetto a E_L + E_R), ma con buchi profondi. Frazione dei bin sotto la somma delle potenze:

  | Soglia | Bin sotto la soglia |
  |---|---|
  | −3 dB | 33,4 % |
  | −6 dB | 23,1 % |
  | −10 dB | 14,4 % |
  | −20 dB | 4,5 % |

  **[our inference, calcolo]**
- **Coppie di Zotter–Frank**: `|H1 + H2|² = 2·cos²(φ·sin ωT)` per la versione a fase e `1 + cos(2φ·cos ωT)` per quella ad ampiezza. Il minimo è lo stesso, `10·log10(2·cos²φ)` dB rispetto alla somma delle potenze (il massimo coerente è +3,01 dB). **[our inference, calcolo]**

| φ | ICCC = J0(2φ) | Somma mono (dB rispetto alla somma delle potenze) | Increspatura |
|---|---|---|---|
| 0,31 | 0,91 | da +2,59 a +3,01 | 0,4 dB |
| 0,45 | 0,81 | da +2,10 a +3,01 | 0,9 dB |
| 0,57 | 0,70 | da +1,52 a +3,01 | 1,5 dB |
| 0,66 | 0,61 | da +0,96 a +3,01 | 2,0 dB |
| 0,785 | 0,47 | da 0,00 a +3,01 | 3,0 dB |
| 1,00 | 0,22 | da −2,34 a +3,01 | 5,3 dB |
| 1,20 | ≈ 0 | da −5,81 a +3,01 | 8,8 dB |

- **Lauridsen**: `|cos ωT + i·sin ωT| = 1`. La somma mono è piatta in modulo; i singoli canali sono pettini complementari **[our inference, da Zotter & Frank 2013 eq. 4]**.
- **M ± D (iniezione in S)**: mono = 2M esatto. L'effetto e l'energia aggiunta spariscono in mono e il bilanciamento mono/stereo cambia **[our inference]**.
- **Il compromesso**. Due canali a modulo piatto (`|H1| = |H2| = 1`) con somma mono piatta richiedono una differenza di fase costante tra i canali. Una differenza costante di 90° (coppia di Hilbert) dà r = 0 a ritardo zero, ma:
  - l'inviluppo dei due canali è identico;
  - la cross-correlazione cercata su più ritardi resta alta per segnali a banda stretta;
  - Gerzon ha descritto proprio questo caso come phasey.

  Per una sorgente coerente non si possono avere insieme timbro piatto per canale, mono piatto e una decorrelazione percettivamente vera. Bisogna scegliere il compromesso e dichiararlo **[our inference]**.

### 3.6 Regole di progetto (decorrelazione)

- **D1.** Due modi dichiarati: **Mono-safe** (forma C, D ricavato da M, mono = 2M) e **Full** (passa-tutto o OVN su entrambi i canali, timbro per canale migliore, increspatura mono misurata e mostrata) [our inference].
- **D2.** Decorrelazione limitata in banda. Basse frequenze coerenti di default; soglia e quantità di decorrelazione in bassa frequenza regolabili, perché il tema è dibattuto [our inference, vedi file di psicoacustica, sezione 1.3].
- **D3.** Filtri deterministici: semi fissi oppure sequenze ottimizzate salvate. Così i risultati sono ripetibili, il richiamo dei preset è identico e i test sono riproducibili [our inference].
- **D4.** Separare transienti e parte stazionaria e decorrelare solo la seconda. Rilevatore con finestre di circa 2–3 ms; reinserimento con un release da regolare all'ascolto. Il punto di partenza dei release (decine di ms) va validato [our inference, da Kuntz 2011, Penniman 2014, Dalle Molle 2015].
- **D5.** Durata effettiva del decorrelatore nell'ordine di 10–30 ms con inviluppo decrescente. Filtri più lunghi sbavano; filtri più corti increspano di più lo spettro [our inference, coerente con la letteratura velvet].
- **D6.** Per ogni impostazione pubblicare ICC per banda, increspatura mono massima in terzi d'ottava, colorazione per canale e una metrica di sbavatura dei transienti [our inference].
- **D7.** Non dichiarare "phase-coherent" né "100 % mono compatible" per i modi a passa-tutto o OVN; non dichiarare che l'effetto vale in ogni posizione d'ascolto.

---

## 4. Teoria Mid/Side

### 4.1 Convenzioni di normalizzazione

| Convenzione | Codifica | Decodifica | Centro mono (L = R = 1) | Sorgente tutta a sinistra (L = 1) |
|---|---|---|---|---|
| Blumlein/Gerzon | `M = L+R`, `S = L−R` | `2L = M+S`, `2R = M−S` | M = 2 (+6 dB) | M = S = 1 |
| Semisomma | `M = (L+R)/2`, `S = (L−R)/2` | `L = M+S`, `R = M−S` | M = 1 (0 dB) | M = S = 0,5 (−6 dB) |
| Ortonormale | `M = (L+R)/√2`, `S = (L−R)/√2` | `L = (M+S)/√2` | M = √2 (+3 dB) | M = S = 0,707 (−3 dB) |

La prima convenzione è quella di Gerzon 1986 (dal brevetto Blumlein) **[established]**; le altre due sono derivazioni **[established, algebra]**. La convenzione ortonormale conserva l'energia (`E_L + E_R = E_M + E_S`) ed è la più comoda per l'analisi. La semisomma è la più comoda nel DSP, dove L = M + S.

**Regola [our inference]**: usare internamente la forma ortonormale per le misure di energia, documentare la convenzione dei misuratori in UI e non mescolare convenzioni tra un modulo e l'altro.

### 4.2 Controllo della larghezza in M/S

Con la convenzione a semisomma: `L' = M + w·S`, `R' = M − w·S`. Con w = 0 si ha mono, con w = 1 identità, con w > 1 un'immagine più larga.

- L'aumento del guadagno di S allarga, la riduzione restringe. È noto dal brevetto Blumlein 1931 e permette immagini oltre gli altoparlanti (Gerzon 1986) **[established]**.
- **Crosstalk di una sorgente tutta a sinistra**: `|1 − w| / (1 + w)`. È in fase per w < 1 e in antifase per w > 1, e ha lo stesso modulo per w e 1/w. Valori: S/M +1 dB → −24,8 dB; +2 dB → −18,8 dB; +3 dB → −15,3 dB; +6 dB → −9,6 dB; +10 dB → −5,7 dB; +20 dB → −1,7 dB. Coincidono con la tabella di Gerzon 1986, ricalcolata **[established]**.
- **Potenza stereo di una sorgente tutta a sinistra**: proporzionale a `(1 + w²)/2`. Vale +1,1 dB a w = 1,25, +2,1 dB a w = 1,5 e +4,0 dB a w = 2, mentre la somma mono L'+R' resta invariata. Gli elementi laterali quindi salgono in stereo ma non in mono, e il bilanciamento tra le due versioni cambia **[our inference, calcolo]**.
- **Problemi delle immagini oltre gli altoparlanti** (Gerzon 1986) **[established come pratica esperta]**:
  - le immagini oltre gli altoparlanti in bassa frequenza danno problemi di incisione su vinile;
  - con S > M quegli elementi si riducono drasticamente in mono e il mix mono risulta sbilanciato;
  - la localizzazione è poco convincente, l'immagine instabile o sfocata, anche se a volte d'effetto.
- **Larghezza su stereo non a sola ampiezza.** Con microfoni distanziati di pochi cm, coincidenti ipercardioidi, figure-8 o MS con componenti in antifase, effetti di phasing, errori di azimut o di temporizzazione dei convertitori, aumentare la larghezza allarga a certe frequenze e restringe ad altre. Esempio ORTF: 17 cm, circa 0,5 ms, in antifase a 1 kHz. Gerzon consiglia di limitare il controllo di larghezza sotto circa 5,4/d kHz (d in cm), circa 320 Hz per ORTF, salvo spaziature oltre 2 m dove i segnali sono di fatto incoerenti (Gerzon 1986) **[established come pratica esperta]**.

### 4.3 "S non arriva in mono" e i suoi limiti

- **Algebra.** `L' + R' = 2M`, qualunque elaborazione si applichi solo a S: guadagno, EQ, decorrelazione, ritardo di S **[established, algebra]**.
- **Limite 1: il mono reale non è sempre L+R** [our inference, derivazione]:
  - con guadagni diversi, `L + g·R = (1+g)·M + (1−g)·S`, quindi S filtra con rapporto `(1−g)/(1+g)`: −24,8 dB per g = −1 dB, −15,3 dB per −3 dB, −9,6 dB per −6 dB;
  - un dispositivo che riproduce un solo canale riceve S a pieno livello;
  - la somma acustica fuori asse aggiunge ritardi di percorso (0,29 ms per 10 cm) e quindi una fuga di S che dipende dalla frequenza.
- **Limite 2: il bilanciamento.** Ciò che vive solo in S (riverberi, doppie, parti allargate) sparisce in mono. Più si allarga, più cresce la differenza tra versione stereo e versione mono (vedi 4.2 e Gerzon 1986 sulle immagini oltre gli altoparlanti) **[established + our inference]**.
- **Limite 3: fase tra M e S.** Un EQ a fase minima su S sposta la fase di S rispetto a M e altera l'immagine stereo (phasiness), anche se il mono non cambia. Gerzon riporta che un boost di S di 8 dB in bassa frequenza produce circa 25° di ritardo di fase intorno a 600 Hz, dove l'orecchio è sensibile; Vanderlyn (1957) proponeva equalizzatori compensati in fase (Gerzon 1986) **[established]**.
- **Limite 4: trasmissione.** In FM la componente S è più rumorosa. Gerzon nota che il rumore di S intorno a 7 kHz è quello che pesa di più sul rumore percepito, e che ridurre la larghezza in quella zona lo attenua (Gerzon 1986) **[established, contesto storico]**.

### 4.4 Shuffling di Blumlein ed equalizzazione spaziale

- Lo **shuffling** è un controllo di larghezza dipendente dalla frequenza: si equalizza S rispetto a M prima di ricostruire L e R (Blumlein 1931; Gerzon 1986) **[established]**.
- **EMI Stereosonic** (Clark, Dutton & Vanderlyn 1957/58): aumentava la larghezza dei bassi nelle coppie coincidenti di figure-8, perché a parità di rapporto d'intensità le immagini dei bassi si riproducono più strette; il sistema non funzionò bene con le tecniche di ripresa dell'epoca e fu abbandonato (secondo Gerzon 1986) **[established storicamente]**.
- **Equalizzazione spaziale di Griesinger** (preprint 1985, riportata da Gerzon 1986): S da +4 a +8 dB rispetto a M sotto circa 600 Hz per aumentare il senso di spazio. Le osservazioni di Gerzon **[debated: Gerzon raccomanda di valutare caso per caso]**:
  - le armoniche acute possono essere tirate verso la posizione della fondamentale, ma i piatti no; in un esempio la cassa si sposta da un lato all'altro della batteria;
  - dà la spaziosità di un allargamento senza le anomalie gravi che quello produce in alta frequenza;
  - lascia intatto ciò che sta sopra circa 1 kHz e quindi non peggiora il rumore;
  - transizioni dolci, distribuite su più bande, suonano più nitide e meno phasey.
- **Gerzon 1994** (JAES): applicazioni dello shuffling a testa artificiale, sfera di Theile, microfoni boundary, cardioidi e shotgun. Testa artificiale e sfera richiedono un tipo di shuffler diverso (abstract) **[established]**.
- **Implementazione [our inference]**: shelving su S a fase lineare (con latenza dichiarata), oppure con fase compensata applicando a M lo stesso passa-tutto. Pendenze dolci. Default a 0 dB.

### 4.5 Bass mono

- **Motivi**:
  - incisione su vinile: un S forte in bassa frequenza è difficile da incidere (Gerzon 1986) **[established]**;
  - colpi trasmessi dal pavimento captati in S, attenuabili filtrando i bassi di S (Gerzon 1986) **[established]**;
  - sistemi PA e club con sub sommati in mono **[pratica di settore, non verificata su letteratura in questa sessione]**;
  - dispositivi mono.
- **Contro**: secondo Griesinger, riportato da Gerzon 1986, il senso di spazio dipende in buona parte da come vengono trattati i bassi **[debated]**.
- **Implementazione [our inference]**:
  - il passa-alto su S lascia il mono invariato per definizione;
  - un filtro a fase minima solo su S altera fase e posizione vicino al taglio; meglio un crossover tipo Linkwitz-Riley su S con il passa-tutto corrispondente su M, oppure fase lineare con latenza dichiarata;
  - frequenza regolabile (ordine 40–300 Hz) e pendenza regolabile; default spento o dolce;
  - l'analyzer mostra energia di S e correlazione in bassa frequenza e avvisa se r < 0 sotto 150 Hz (possibile inversione di polarità).

### 4.6 Rotazione

- **Rotazione ortogonale di L/R di un angolo θ** [our inference, derivazione]:

  ```
  L' = L·cos θ − R·sin θ
  R' = L·sin θ + R·cos θ
  L' + R' = L·(cos θ + sin θ) + R·(cos θ − sin θ)
  ```

  La potenza totale si conserva. A θ = 45° il mono vale √2·L: il canale destro sparisce dal mono.
- **Rotazione in M/S di un angolo α** [our inference, derivazione]:

  ```
  M' = M·cos α − S·sin α
  S' = M·sin α + S·cos α
  mono = 2M' = 2·(M·cos α − S·sin α)
  ```

  Per una sorgente centrale equivale a un panning d'ampiezza a potenza costante dell'intera immagine. In mono S entra con peso sin α e M si attenua di cos α.
- **Regola**: i controlli di rotazione o di pan dell'immagine devono mostrare l'effetto sul mono ed entrare nei test di compatibilità mono [our inference].

### 4.7 Regole di progetto (M/S)

- **MS1.** La larghezza in M/S è la base mono-invariante. In UI mostrare due cose: la variazione di bilanciamento mono/stereo (per una sorgente laterale +4 dB a w = 2) e l'avviso "oltre gli altoparlanti" quando E_S supera E_M in una banda [our inference + Gerzon 1986].
- **MS2.** Shuffler ed equalizzazione spaziale con fase compensata o lineare, default neutro e intervalli motivati: +4/+8 dB sotto circa 600 Hz come riferimento storico di Griesinger, non come preset automatico [Gerzon 1986].
- **MS3.** Bass mono opzionale, con crossover allineato in fase.
- **MS4.** Non dichiarare "mono perfetto" in generale. È esatto solo per un fold-down L+R ideale; per la riproduzione a canale singolo o la somma acustica non vale.

---

## 5. Ritardi frazionari

### 5.1 Strutture

- **Ideale**: `h(n) = sinc(n − D)`, infinito e non causale. È il riferimento della rassegna di Laakso, Välimäki, Karjalainen & Laine 1996, che descrive FIR, IIR passa-tutto e strutture variabili **[established]**.
- **Sinc finestrata**: `h(n) = w(n − D)·sinc(n − D)`, n = 0…L−1, D ≈ L/2 − 1 + d. Latenza circa L/2 campioni **[established]**.
- **Lagrange (FIR)**: `h(n) = Π_{k=0..N, k≠n} (D − k)/(n − k)`, massimamente piatto in continua (DC). Precisione massima con D vicino a N/2, per esempio 1 ≤ D ≤ 2 con N = 3. N = 1 è l'interpolazione lineare **[established]**.
- **Thiran (IIR passa-tutto)**: `a_k = (−1)^k·C(N,k)·Π_{n=0..N} (Δ − N + n)/(Δ − N + k + n)` con a_0 = 1. Ritardo di gruppo massimamente piatto in continua; è la controparte ricorsiva di Lagrange; stabile per Δ abbastanza grande, regola pratica Δ ≈ N (Smith, PASP; Thiran 1971) **[established]**.
- **Passa-tutto del primo ordine** (Smith, PASP) **[established]**:
  - `y(n) = η·x(n) + x(n−1) − η·y(n−1)` con `η ≈ (1 − Δ)/(1 + Δ)`;
  - intervallo consigliato Δ ∈ [0,1; 1,1], cioè η ∈ [−0,05; 0,82];
  - è ricorsivo e deve arrivare a regime, quindi non è adatto all'accesso casuale;
  - con Δ → 0 il polo va verso −1 e la risposta suona intorno a fs/2, con costante di tempo di circa 1/(1−R) campioni e T60 ≈ 7 costanti di tempo.
- **Farrow**: `H_Δ(z) = Σ_{m=0..Nc} C_m(z)·Δ^m`. I sottofiltri sono fissi e cambia solo Δ, quindi la risposta è sempre ben definita; con Nc = N realizza Lagrange in modo esatto (Smith, PASP; Farrow 1988; strutture efficienti in Franck 2008) **[established]**.
- **Passa-tutto variabili nel tempo**: producono transienti quando cambiano i coefficienti; esistono tecniche per eliminarli (Välimäki, Laakso & Mackenzie 1995) **[established]**.
- **Grandi salti di ritardo**: dissolvenza incrociata tra due punti di lettura. Raddoppia il costo durante la dissolvenza ed evita un Doppler indesiderato (Smith, PASP) **[established come pratica]**.
- **Interpolazione lineare**: "suona molto bene" quando la banda del segnale è piccola rispetto a fs/2. Come ricampionatore ha risposta sinc² e immagini spettrali attenuate solo di 26 dB (Smith, PASP) **[established]**.

### 5.2 Confronto numerico (frazione d = 0,5, caso peggiore)

Calcolo nostro: modulo della risposta in dB.

| fs = 48 kHz | 5 kHz | 10 kHz | 15 kHz | 18 kHz | 20 kHz |
|---|---|---|---|---|---|
| Lineare (N = 1) | −0,47 | −2,01 | −5,11 | −8,34 | −11,74 |
| Lagrange 3 / Hermite 4 punti | −0,04 | −0,53 | −2,53 | −5,26 | −8,41 |
| Lagrange 5 | 0,00 | −0,16 | −1,44 | −3,73 | −6,67 |
| Sinc con finestra di Kaiser, 16 tap (β = 6) | 0,00 | 0,00 | 0,00 | +0,01 | −0,64 |
| Sinc con finestra di Kaiser, 32 tap (β = 7) | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 |

A 44,1 kHz va peggio: lineare −6,35 dB a 15 kHz, Lagrange 3 −3,53 dB, sinc 16 tap −0,37 dB a 18 kHz **[our inference, calcolo]**.

Passa-tutto del primo ordine con Δ = 0,5 (η = 1/3): modulo piatto, ma il ritardo di fase si scosta con la frequenza (calcolo nostro a 48 kHz):

| Frequenza | Errore di ritardo di fase |
|---|---|
| 5 kHz | +0,014 campioni |
| 10 kHz | +0,060 campioni |
| 15 kHz | +0,154 campioni |
| 20 kHz | +0,324 campioni |

### 5.3 Ritardo variabile nel tempo: bande laterali, pitch, rumore d'interpolazione

**Modulazione** [our inference, derivazione da teoria standard della modulazione di fase]. Con `y(t) = x(t − τ(t))` e `τ(t) = τ0 + A·sin(2π·fm·t)`, una sinusoide a f0 esce modulata in fase:

```
y(t) = cos(2π·f0·t − 2π·f0·τ0 − β·sin(2π·fm·t)),     β = 2π·f0·A
```

- Bande laterali a f0 ± k·fm con ampiezza J_k(β).
- Frequenza istantanea f0·(1 − τ'(t)).
- Deviazione massima di pitch ±1200·log2(1 + 2π·fm·A) cent.

| A (± ms) | fm (Hz) | Deviazione di pitch | Pendenza del ritardo a 48 kHz | β a 1 kHz | β a 10 kHz |
|---|---|---|---|---|---|
| 0,5 | 0,2 | ±1,1 cent | 30 campioni/s | 3,1 | 31 |
| 1 | 0,5 | ±5,4 cent | 151 campioni/s | 6,3 | 63 |
| 2 | 0,5 | ±10,8 cent | 302 campioni/s | 12,6 | 126 |
| 3 | 1 | ±32,3 cent | 905 campioni/s | 18,8 | 189 |
| 1 | 5 | ±53,6 cent | 1508 campioni/s | 6,3 | 63 |

β cresce con la frequenza, quindi le parziali acute si allargano molto: è il tipico "luccichio" del chorus. Sul piano percettivo va ragionato in cent di deviazione, non in β [our inference]. Le profondità umane naturali delle micro-variazioni di una doppia vanno ricavate dalla ricerca sul vocal doubling (cartella `vocal_doubling`), non da qui.

**Rumore d'interpolazione** [our inference, calcolo]. Con l'interpolazione lineare il filtro effettivo cambia con la parte frazionaria d(t): in alta frequenza il modulo oscilla tra 1 (d = 0) e cos(ω/2) (d = 0,5).

- Ne nasce una modulazione d'ampiezza con frequenza pari alla velocità con cui scorre la parte frazionaria, |τ'|·fs cicli al secondo: per ±2 ms a 0,5 Hz fino a circa 300 Hz a 48 kHz.
- Profondità: −2,0 dB a 10 kHz e −5,1 dB a 15 kHz con l'interpolazione lineare; −0,5 e −2,5 dB con Lagrange 3; trascurabile con la sinc finestrata da 16 o 32 tap sotto 18 kHz.
- A ritardo fermo la lineare con d = 0,5 è un passa-basso fisso (−5,1 dB a 15 kHz). Conta anche per gli strumenti di allineamento di fase.

**Passa-tutto sotto modulazione** [our inference, da Smith PASP e Välimäki et al. 1995]: modulo piatto, ma errore di fase in alta frequenza e transienti ricorsivi quando cambia η. Da evitare per modulazioni veloci; accettabile per regolazioni fini lente o statiche.

### 5.4 Latenza e allineamento

Un FIR centrato di lunghezza L introduce circa (L−1)/2 campioni. Per ottenere ritardi intercanale di ±Δ intorno allo zero, entrambi i canali devono passare per un ritardo fisso di almeno Δ_max più mezza lunghezza del filtro. Va dichiarato come latenza del plugin (spec: "Non nascondere la latenza") [our inference].

### 5.5 Regole di progetto (ritardi frazionari)

- **FD1.** Ritardi modulati (doubler, chorus, micro-timing del voice doubler) [our inference, da 5.2 e 5.3]:
  - qualità "Eco": Lagrange 3 o Hermite (Farrow);
  - qualità "High": sinc finestrata polifase, 16–32 tap e almeno 256 fasi, oppure Farrow-sinc;
  - mai interpolazione lineare a 44,1/48 kHz su materiale a banda piena.
- **FD2.** Ritardi statici fini (allineamento intercanale, riparazione di fase): FIR a sinc finestrata a fase lineare, con latenza dichiarata. Thiran è un'alternativa con ritardo di fase non costante in alta frequenza [our inference].
- **FD3.** Lisciare il controllo del ritardo; per salti grandi usare la dissolvenza tra due punti di lettura (PASP). La costante di lisciatura va stabilita con misure e ascolto, ordine 20–50 ms [our inference].
- **FD4.** Test:
  - risposta all'impulso con d ∈ {0, 0,25, 0,5};
  - risposta in frequenza con sweep;
  - test di modulazione con sinusoide: bande laterali misurate contro J_k(β) teorico, rumore di fondo fuori dalle bande laterali;
  - latenza riportata contro latenza misurata.
- **FD5.** Non dichiarare "zero artefatti" per i ritardi modulati. Dichiarare i valori misurati: scarto in alta frequenza, rumore di fondo, latenza.

---

## Fonti

Metadati e DOI marcati "PubMed" sono stati verificati tramite PubMed (NLM). Le voci marcate "PASP" sono state verificate nella bibliografia online di J. O. Smith, *Physical Audio Signal Processing*.

1. Alary, B., Politis, A., & Välimäki, V. (2017). Velvet-noise decorrelator. *Proc. 20th Int. Conf. Digital Audio Effects (DAFx-17)*, Edinburgh, 405–411. (Abstract e citazioni; pagine confermate dalla bibliografia di Fagerström et al. 2020.)
2. Blauert, J., & Lindemann, W. (1986). Spatial mapping of intracranial auditory events for various degrees of interaural coherence. *JASA*, 79(3), 806–813. https://doi.org/10.1121/1.393471 (PubMed)
3. Blumlein, A. D. (1931, concesso 1933). British Patent Specification 394,325. Ristampa: *JAES*, 6(2), 91–98, 130 (1958). https://www.aes.org/e-lib/browse.cfm?elib=233
4. Bouéri (Boueri), M., & Kyriakakis, C. (2004). Audio signal decorrelation based on a critical band approach. AES 117th Convention, paper 6291, San Francisco. https://www.aes.org/e-lib/browse.cfm?elib=12948 (abstract)
5. Bower, J. S. (1975). The subjective effect of interchannel phase-shifts on the stereophonic image localisation of wideband audio signals (BBC RD 1975/27) e ... of narrowband audio signals (BBC RD 1975/28). BBC Research Department. (Voci e sintesi da Gerzon 1986; non letti.)
6. Breebaart, J., van de Par, S., Kohlrausch, A., & Schuijers, E. (2005). Parametric coding of stereo audio. *EURASIP Journal on Advances in Signal Processing*, 2005, art. 561917. https://doi.org/10.1155/ASP.2005.1305 (record bibliografico e abstract; testo integrale non letto)
7. Clark, H. A. M., Dutton, G. F., & Vanderlyn, P. B. (1957). The "Stereosonic" recording and reproducing system. *IRE Transactions on Audio*, AU-5, 96–111; ristampato con aggiunte in *JAES*, 6, 102–117 (1958). (Voce dalla bibliografia di Gerzon 1986.)
8. Dalle Molle, B., Pinkl, J., & Blewett, M. (2015). Decorrelated audio imaging in radial virtual reality environments. AES 139th Convention, e-Brief, New York. https://www.evl.uic.edu/documents/aes2015_decorrelatedaudio.pdf (testo integrale letto)
9. Fagerström, J., Alary, B., Schlecht, S. J., & Välimäki, V. (2020). Velvet-noise feedback delay network. *Proc. 23rd Int. Conf. Digital Audio Effects (DAFx2020)*, 219–226. https://acris.aalto.fi/ws/portalfiles/portal/52251303/DAFx2020_paper_23.pdf (testo integrale letto)
10. Faller, C. (2005). Pseudostereophony revisited. AES 118th Convention, paper 6477. https://www.aes.org/e-lib/browse.cfm?elib=13193 (abstract)
11. Farrow, C. W. (1988). A continuously variable digital delay element. *Proc. IEEE Int. Symp. Circuits and Systems*, Espoo, vol. 3, 2641–2645. (PASP)
12. Franck, A. (2008). Efficient algorithms and structures for fractional delay filtering based on Lagrange interpolation. *JAES*, 56, 1036–1056. (PASP)
13. Gerzon, M. A. (1986). Stereo shuffling: New approach — old technique. *Studio Sound*, luglio 1986. https://www.audiosignal.co.uk/Resources/Stereo_shuffling_A4.pdf (testo integrale letto)
14. Gerzon, M. A. (1992). Signal processing for simulating realistic stereo images. AES 93rd Convention, preprint 3423, San Francisco. (Voce e sintesi da Zotter & Frank 2013.)
15. Gerzon, M. A. (1994). Applications of Blumlein shuffling to stereo microphone techniques. *JAES*, 42(6), 435–453. https://www.aes.org/e-lib/browse.cfm?elib=6686 (abstract)
16. Griesinger, D. (1985). Spaciousness and localization in listening rooms: How to make coincident recordings sound as spacious as spaced microphone arrays. AES 79th Convention, preprint 2294, New York. (Voce e sintesi da Gerzon 1986.)
17. Karjalainen, M., Piirilä, E., Järvinen, A., & Huopaniemi, J. (1999). Comparison of loudspeaker equalization methods based on DSP techniques. *JAES*, 47(1/2), 14–31. (Voce e risultato da Zotter & Frank 2013.)
18. Kendall, G. S. (1995). The decorrelation of audio signals and its impact on spatial imagery. *Computer Music Journal*, 19(4), 71–87. (Record bibliografico JSTOR/catalogo; contenuto da fonti secondarie.) Kendall, G. S. (1994). The effects of multi-channel signal decorrelation in audio reproduction. *Proc. ICMC 1994*, 319–326. (Voce e sintesi da Truax, voce 32.)
19. Kuntz, A., Disch, S., Bäckström, T., & Robilliard, J. (2011). The transient steering decorrelator tool in the upcoming MPEG Unified Speech and Audio Coding standard. AES 131st Convention, paper 8533. https://www.aes.org/e-lib/browse.cfm?elib=16059 (abstract)
20. Laakso, T. I., Välimäki, V., Karjalainen, M., & Laine, U. K. (1996). Splitting the unit delay: Tools for fractional delay filter design. *IEEE Signal Processing Magazine*, 13(1), 30–60. (PASP)
21. Moorer, J. A. (1979). About this reverberation business. *Computer Music Journal*, 3(2), 13–28. (Voce e sintesi da Fagerström et al. 2020.)
22. Orban, R. (1970a). A rational technique for synthesizing pseudo-stereo from monophonic sources. *JAES*, 18(2), 157–164; Orban, R. (1970b). Further thoughts on "A rational technique…". *JAES*, 18(4), 443–444. (Voci verificate in Zotter & Frank 2013 e in brevetti.)
23. Penniman, R. (2014). A general-purpose decorrelation algorithm with transient fidelity. AES 137th Convention, paper 9170. https://www.aes.org/e-lib/browse.cfm?elib=17493 (abstract)
24. Potard, G., & Burnett, I. (2004). Decorrelation techniques for the rendering of apparent sound source width in 3D audio displays. *Proc. DAFx-04*, Napoli, 280–284. (Abstract; pagine dalla bibliografia di Zotter & Frank 2013.)
25. Purnhagen, H., Engdegård, J., Rödén, J., & Liljeryd, L. (2004). Synthetic ambience in parametric stereo coding. AES 116th Convention, paper 6074. https://www.aes.org/e-lib/browse.cfm?elib=12727 (abstract; ordine degli autori come riportato dall'elenco AES)
26. Rocchesso, D. (2000). Fractionally addressed delay lines. *IEEE Transactions on Speech and Audio Processing*, 8, 717–727. (PASP)
27. Schlecht, S. J., Alary, B., Välimäki, V., & Habets, E. A. P. (2018). Optimized velvet-noise decorrelator. *Proc. 21st Int. Conf. Digital Audio Effects (DAFx-18)*, Aveiro, 87–94. https://audiolabs-erlangen.com/resources/2018-DAFx-VND (pagina del progetto e abstract; pagine dalla bibliografia di Fagerström et al. 2020)
28. Schroeder, M. R. (1958). An artificial stereophonic effect obtained from a single audio signal. *JAES*, 6(2), 74–79. https://www.aes.org/e-lib/browse.cfm?elib=238 (abstract)
29. Smith, J. O. (2010). *Physical Audio Signal Processing*. W3K Publishing; edizione online CCRMA, pagine consultate: Delay_Line_Interpolation, First_Order_Allpass_Interpolation, Minimizing_First_Order_Allpass_Transient, Thiran_Allpass_Interpolators, Farrow_Structure, Linear_Interpolation_Frequency_Response, Large_Delay_Changes. https://ccrma.stanford.edu/~jos/pasp/
30. Smith, J. O., & Gossett, P. (1984). A flexible sampling-rate conversion method. *Proc. ICASSP-84*, San Diego, vol. 2, 19.4.1–19.4.2. (PASP)
31. Thiran, J. P. (1971). Recursive digital filters with maximally flat group delay. *IEEE Transactions on Circuit Theory*, 18(6), 659–664. (PASP; la pagina riporta "4659-664", refuso per 659–664.)
32. Truax, B. Composition and diffusion: space in sound in space. https://www.sfu.ca/~truax/OS2.html (fonte secondaria per Kendall 1994)
33. Välimäki, V. (1995). *Discrete-Time Modeling of Acoustic Tubes Using Fractional Delay Filters*. Tesi di dottorato, Helsinki University of Technology, report 37. (PASP)
34. Välimäki, V., Laakso, T. I., & Mackenzie, J. (1995). Elimination of transients in time-varying allpass fractional delay filters with application to digital waveguide modeling. *Proc. ICMC 1995*, Banff, 327–334. (PASP)
35. Zotter, F., Frank, M., Marentakis, G., & Sontacchi, A. (2011). Phantom source widening with deterministic frequency dependent time delays. *Proc. DAFx-11*, Paris, 307–312. (Voce verificata in Zotter & Frank 2013.)
36. Zotter, F., & Frank, M. (2013). Efficient phantom source widening. *Archives of Acoustics*, 38(1), 27–37. https://doi.org/10.2478/aoa-2013-0004 (testo integrale letto)
