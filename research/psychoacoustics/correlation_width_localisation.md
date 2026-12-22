# Correlazione, larghezza percepita e localizzazione stereofonica

ZYGOTE STEREO, ricerca di base. Temi 1 e 2: correlazione interaurale e intercanale (IACC, ICC, coerenza) in rapporto a larghezza apparente (ASW) e avvolgimento (LEV); ITD/ILD, immagini fantasma, leggi di panning, effetto di precedenza, ritardo intercanale su altoparlanti e in cuffia.

Data della ricerca: 2026-12-22.

Legenda delle etichette:

- **[established]**: risultato consolidato, replicato, normato o derivazione matematica standard.
- **[debated]**: risultato discusso, dipendente dalle condizioni sperimentali o con evidenza parziale.
- **[our inference]**: deduzione nostra (calcolo, applicazione al progetto), non dimostrata da una fonte.

Nota sul metodo. Ogni riferimento in "Fonti" riporta come è stato verificato: metadati PubMed (con DOI), testo integrale letto, abstract dell'editore, oppure voce bibliografica trovata nella bibliografia di un articolo letto. Dove abbiamo solo l'abstract non attribuiamo agli autori dettagli che non abbiamo letto. I lavori di Ando sulla qualità delle sale non sono stati verificati in questa sessione e quindi non sono citati.

---

## 1. Correlazione, larghezza apparente e avvolgimento

### 1.1 Definizioni da implementare

**IACF e IACC** (ISO 3382-1:2009, nella forma riportata da Zotter & Frank 2013 e Frank 2013) **[established]**:

```
IACF(τ) = ∫[t1,t2] xL(t)·xR(t+τ) dt / sqrt( ∫[t1,t2] xL²(t) dt · ∫[t1,t2] xR²(t) dt )
IACC    = max |IACF(τ)|   per |τ| ≤ 1 ms
```

- Si misura sui segnali alle orecchie (testa artificiale o simulazione binaurale), non sui canali.
- IACC_E usa la parte iniziale della risposta all'impulso (t1 = 0, t2 = 80 ms). IACC_E3 è la media delle bande d'ottava 500 Hz, 1 kHz e 2 kHz (Hidaka, Beranek & Okano 1995, come definito nelle opere che li citano).

**ICCC (coefficiente di cross-correlazione intercanale)** **[established]**: stessa formula applicata ai due segnali degli altoparlanti, con il massimo cercato su un intervallo di ritardi (Zotter & Frank 2013).

**Correlazione a ritardo zero** (quella dei correlatori da studio) **[established]**:

```
r = E[L·R] / sqrt( E[L²]·E[R²] )          con -1 ≤ r ≤ +1
```

**Coerenza in banda** **[established]**: `γ²(f) = |S_LR(f)|² / (S_LL(f)·S_RR(f))`. Attenzione: γ² ignora segno e fase, quindi un segnale in antifase ha γ² = 1 come uno in fase. Per ZYGOTE serve anche la parte reale normalizzata `Re{S_LR}/sqrt(S_LL·S_RR)`, che conserva il segno **[our inference]**.

**Correlazione pesata sul livello e quota di energia in M** **[our inference, derivazione]**. Con M = (L+R)/2 e S = (L−R)/2:

```
c = 2·E[L·R] / (E[L²] + E[R²])
E_M / (E_M + E_S) = (1 + c) / 2
```

c coincide con r quando i due canali hanno lo stesso livello. Questa grandezza dice quanta energia sopravvive alla somma mono, ed è più utile di r per la compatibilità mono (vedi `research/mono_compatibility/mono_foldown.md`).

**Generazione di una coppia con correlazione assegnata ρ** da due segnali a, b incorrelati e di uguale varianza (Zotter & Frank 2013, che rimandano a Blauert & Lindemann 1986) **[established]**:

```
s1 = a
s2 = ρ·a + sqrt(1 − ρ²)·b
```

**Vettore energia** (Gerzon 1992, usato come predittore della larghezza da Frank 2013) **[established come modello]**:

```
r_E = Σ g_l²·u_l / Σ g_l²        (u_l = versore dell'altoparlante l, g_l = guadagno)
```

|r_E| = 1 con un solo altoparlante attivo; diminuisce quando l'energia si distribuisce su direzioni diverse.

### 1.2 Risultati principali

| Studio | Risultato | Etichetta |
|---|---|---|
| Barron & Marshall 1981 | Le prime riflessioni laterali producono l'impressione spaziale; da qui la misura della frazione laterale (LF). | [established] |
| Hidaka, Beranek & Okano 1995 (e abstract ASA 1995) | Media di IACC sulle ottave 0,5, 1 e 2 kHz, giudicate ugualmente importanti. 1−IACC_E3 da solo divide 17 sale negli stessi tre gruppi delle interviste. LF ha un intervallo troppo stretto e non separa le sale. Anche i livelli sotto e sopra 355 Hz influenzano l'ASW. IACC separato in parte iniziale (0–80 ms) e tardiva (80 ms–1 s). | [established] |
| Okano, Beranek & Hidaka 1998 | L'ASW è descritta al meglio dalla media di [1−IACC_E] a 500 Hz, 1 kHz e 2 kHz combinata con il livello G_low sotto 250 Hz: alle basse frequenze conta il livello, non la decorrelazione. | [established] |
| Okano 2002 | JND di [1−IACC_E3] = 0,065 ± 0,015. | [established] |
| Frank 2013 (rassegna dei JND) | JND di IACC_E3 in letteratura: 0,075 (ISO 3382-1; Cox et al. 1993), 0,05–0,08 (Okano 2002), 0,038 (Blau 2002). Zotter & Frank 2013 usano circa 0,05. | [debated sul valore esatto] |
| Bradley & Soulodre 1995 | L'avvolgimento (LEV) dipende soprattutto dall'energia laterale tardiva (dopo circa 80 ms); l'ASW dalle prime riflessioni. Propongono il livello laterale tardivo come misura del LEV. | [established; discusso il ruolo dell'energia dall'alto e da dietro] |
| Blauert & Lindemann 1986a | La spazialità è multidimensionale. Riflessioni laterali precoci con componenti sopra circa 3 kHz allargano l'immagine; senza quelle componenti l'immagine si espande in profondità (fronte-retro) e cresce l'avvolgimento. La riverberazione in bassa frequenza contribuisce poco e dipende dal gusto individuale. | [established] |
| Blauert & Lindemann 1986b (cuffia) | Al calare della coerenza interaurale l'evento uditivo si allarga e poi si divide in eventi parziali. A parità di larghezza di banda relativa, l'estensione diminuisce al crescere della frequenza centrale. Il numero di eventi parziali cala al crescere della coerenza. | [established] |
| Kurozumi & Ohgushi 1983 (altoparlanti, rumore) | La qualità dell'immagine dipende soprattutto da larghezza e distanza. La larghezza dipende dal valore assoluto di r; la distanza dipende da r con il suo segno. Nessuna differenza di fondo tra camera anecoica e riverberante. | [established per stimoli di rumore] |
| Mason, Brookes & Rumsey 2005 | La relazione IACC-larghezza dipende dalla frequenza anche con IACC = 1. Il modello aggiunge rettificazione e passa-basso (perdita del phase locking in alta frequenza) e una correzione per le basse frequenze. | [established per stimoli stazionari] |
| Morimoto & Iida 2005 | Per l'IACC come misura dell'ASW è preferibile la banda di 1/3 d'ottava rispetto alla banda larga e all'ottava. | [established, studio singolo] |
| Griesinger 1997 | Ipotesi: l'ascoltatore estrae l'informazione spaziale dalla struttura temporale del segnale (livelli, tempi di salita e discesa, pause tra le note), non da un IACC statico. Conosciuto qui solo da fonti secondarie. | [debated] |
| Zotter & Frank 2013 | Con sorgenti fantasma decorrelate, IACC_E3 ha correlazione statistica del 97–98 % con la larghezza percepita. Al posto d'ascolto centrale IACC_E3 ≈ 0,77·ICCC + 0,03. L'ICCC controlla l'IACC solo entro circa ±30–40 cm di spostamento laterale; oltre circa 40 cm non lo controlla più. Colorazione fino a 5 dB in terzi d'ottava. | [established per quel sistema] |
| Frank 2013 | Con sorgenti fantasma coerenti (1–3 altoparlanti) IACC_E3 predice male la larghezza: R² = 0,65, con valori tra 0,8 e 0,95 (2–4 JND) mentre gli ascoltatori discriminano bene. Il modulo del vettore energia arriva a R² = 0,97. Aggiungere un altoparlante centrale restringe la sorgente. La LF standard non è correlata (R² = 0,19). | [established per quel sistema] |
| Santala & Pulkki 2011 | Rumore incoerente da 13 altoparlanti frontali: la distribuzione è percepita più stretta del reale, le lacune non si sentono, al massimo tre sorgenti distinte. Già 4–7 altoparlanti suonano simili a 13. | [established] |
| Whitmer, Seeber & Akeroyd 2012 | Gli anziani con perdita uditiva discriminano peggio la coerenza interaurale, non percepiscono immagini puntiformi e sono poco sensibili ai cambi di larghezza dovuti alla coerenza. | [established] |
| Gabriel & Colburn 1981 | JND della correlazione: partendo da 1, circa 0,004 per bande ≤ 115 Hz, fino a circa 0,04 per bande più larghe; partendo da 0, circa 0,35 per bande > 115 Hz. | [established] |
| Culling, Colburn & Spurchise 2001 | In bassa frequenza la sensibilità è maggiore vicino a 1 che vicino a 0; la sensibilità massima cala sopra 750 Hz. | [established] |
| Boehnke, Hall & Marquardt 2002 | La discriminazione è migliore nel campo positivo che in quello negativo. Finestra temporale binaurale con durata rettangolare equivalente di circa 86 ms. | [established] |
| Faller & Merimaa 2004 | Modello in cui ITD e ILD vengono usati solo negli istanti con alta coerenza interaurale: bassa coerenza significa indizi direzionali inaffidabili. | [established come modello] |

### 1.3 Dipendenza dalla frequenza

- **Bassa frequenza.** In un campo diffuso ideale la coerenza tra due punti a distanza d vale sin(kd)/(kd). Per d = 0,17 m (ordine di grandezza della distanza tra le orecchie) risulta circa 0,94 a 200 Hz, 0,64 a 500 Hz e circa 0 a 1 kHz **[our inference: formula fisica standard, calcolo nostro; la diffrazione della testa modifica i valori]**. In natura, quindi, i segnali alle orecchie restano quasi coerenti in bassa frequenza. Per questo le misure da sala usano le bande 500 Hz–2 kHz (Hidaka et al. 1995) e trattano le basse frequenze tramite il livello (G_low, Okano et al. 1998) **[established]**.
- **In cuffia**, una bassa frequenza decorrelata produce allargamento e scissione dell'immagine (Blauert & Lindemann 1986b) **[established]**. **Su altoparlanti** il crosstalk acustico ricorrela in parte i segnali alle orecchie: nella misura di Zotter & Frank la pendenza IACC/ICCC è 0,77, non 1 **[established per quel sistema]**.
- **Alta frequenza.** Sopra circa 1,45 kHz la sensibilità all'ITD della struttura fine crolla (Hartmann & Macaulay 2014). Restano ILD e inviluppo, come nel modello di Mason et al. 2005 (rettificazione e passa-basso) **[established]**.
- **In discussione: decorrelazione in bassa frequenza e spazialità.** Griesinger (riportato da Gerzon 1986) sostiene che il senso di spazio dipende molto da come vengono trattate le basse frequenze. Blauert & Lindemann 1986a trovano invece un contributo modesto e dipendente dal gusto **[debated]**.

### 1.4 Limiti della correlazione come predittore della larghezza

1. **La correlazione misura la somiglianza, non la larghezza.** Una sorgente mono panpottata in ampiezza ha r = +1 in qualunque posizione [our inference, derivazione]. Per sorgenti coerenti l'IACC predice male la larghezza (R² = 0,65), il vettore energia molto meglio (R² = 0,97) (Frank 2013) **[established]**.
2. **Il segno conta.** La larghezza dipende da |r|, la distanza da r con il segno (Kurozumi & Ohgushi 1983). Un segnale in antifase non è "più largo": cambia la distanza percepita, aggiunge phasiness e si cancella in mono **[established]**.
3. **Dipendenza dalla frequenza.** Lo stesso valore di IACC dà larghezze diverse a frequenze diverse (Mason et al. 2005; Blauert & Lindemann 1986b), quindi un valore a banda larga nasconde la struttura **[established]**. Meglio bande da 1/3 d'ottava (Morimoto & Iida 2005).
4. **Posizione d'ascolto.** L'effetto dell'ICCC sull'IACC si perde oltre circa ±30–40 cm dal centro (Zotter & Frank 2013) **[established]**.
5. **Struttura temporale.** Ipotesi di Griesinger 1997 **[debated]**. In più l'udito integra su circa 86 ms (Boehnke et al. 2002) **[established]**, mentre un correlatore integra su finestre arbitrarie.
6. **Variabilità tra ascoltatori.** Ascoltatori anziani con perdita uditiva sono quasi insensibili ai cambi di larghezza basati sulla coerenza (Whitmer et al. 2012) **[established]**.
7. **Fluttuazioni di misura.** Le misure di spazialità nelle sale fluttuano molto da posto a posto anche dove la percezione non cambia (de Vries et al. 2001, come riportato da Frank 2013) **[established]**.
8. **Livello.** L'ASW dipende anche dal livello (G_low in Okano et al. 1998) **[established]**: due segnali con lo stesso IACC e livello diverso non hanno la stessa larghezza.
9. **Dal canale all'orecchio.** ICCC = 0 non dà IACC = 0. La relazione dipende da sala, altoparlanti e posizione (Zotter & Frank 2013) **[established]**.
10. **Sorgenti distribuite.** La larghezza fisica di una distribuzione incoerente viene sottostimata e le sue lacune non si sentono (Santala & Pulkki 2011) **[established]**.

### 1.5 Implicazioni per ZYGOTE STEREO

- **R1, analyzer** [our inference]. Calcolare per bande da 1/3 d'ottava (o ERB):
  - correlazione a ritardo zero con segno;
  - |ICC| massimo cercato entro ±1 ms, riportando anche il ritardo trovato;
  - rapporto di energia S/M e quota (1+c)/2;
  - coerenza γ².

  Usare due costanti di tempo: circa 80–100 ms per la vista "percettiva", in linea con la finestra binaurale di Boehnke et al., e diversi secondi per la statistica di brano. Mostrare la distribuzione (percentili), non solo la media.
- **R2** [our inference, da Frank 2013 e Kurozumi & Ohgushi 1983]. Mai convertire la correlazione in "gradi di larghezza" o "% più largo". Mostrarla come ICC o indice di decorrelazione, con una spiegazione. Per il materiale panpottato in ampiezza aggiungere una stima della posizione per banda (dall'ICLD) e un indice di dispersione tipo vettore energia.
- **R3** [established + our inference]. r < 0 è un avviso (phasiness, perdita in mono), non un'informazione di larghezza.
- **R4** [our inference, da Hidaka 1995, Okano 1998, Blauert & Lindemann 1986a]. Limitare in banda la decorrelazione usata per allargare. Di default tenere coerenti le basse frequenze (soglia regolabile, ordine 150–300 Hz) e agire soprattutto da circa 500 Hz in su, dove vivono gli indizi di ASW. Per la spazialità in bassa frequenza, che è un tema in discussione, prevedere un controllo dedicato.
- **R5, risoluzione dei controlli** [our inference]. Con JND di IACC tra circa 0,04 e 0,075 e pendenza IACC/ICCC di circa 0,77, un passo di ICC pari a 0,1 cambia l'IACC di circa 0,077, cioè 1–2 JND al centro. Zotter & Frank chiedono una pendenza di almeno 0,5, così che un passo di 0,1 valga almeno un JND. La sensibilità è massima vicino a correlazione 1 (Gabriel & Colburn; Culling et al.), quindi la mappatura dei controlli deve essere fine vicino a ICC = 1 e più grossolana verso 0.
- **R6, cosa non dichiarare.** Che l'allargamento funziona "in tutta la stanza" (Zotter & Frank: ±30–40 cm), "per ogni ascoltatore" (Whitmer et al.), che differenze di IACC sotto circa 0,05 siano udibili, o che la correlazione misuri la larghezza.
- **R7, validazione** [our inference]. Misurare l'IACC con testa artificiale o simulazione binaurale al centro e fuori asse (±20, ±40 cm). Le affermazioni sulla larghezza vanno sostenute con test d'ascolto a confronto (MUSHRA o confronti a coppie), non con il solo correlatore.

---

## 2. ITD/ILD, immagini fantasma, leggi di panning, precedenza

### 2.1 Leggi di panning e VBAP

Con θ0 il semiangolo della base (30° nello stereo standard), θ la direzione percepita (positiva verso L) e gL, gR i guadagni:

```
Legge dei seni      (Blumlein; forma fasoriale di Bauer 1961):  sin θ / sin θ0 = (gL − gR) / (gL + gR)
Legge delle tangenti (Pulkki & Karjalainen 2001; VBAP 2D):        tan θ / tan θ0 = (gL − gR) / (gL + gR)
Potenza costante:                                                 gL² + gR² = 1
VBAP 2D (Pulkki 1997):  g = pᵀ·L12⁻¹  poi normalizzato,  con p = versore della sorgente e L12 = matrice dei versori degli altoparlanti
```

- Sono modelli di bassa frequenza a testa ferma **[established]**. Bennett, Barker & Edeko 1985 ricavano una legge dei seni più generale valida anche a frequenze più alte e un criterio per la frequenza oltre la quale lo stereo non riproduce più fedelmente (abstract) **[established come teoria; validità debated]**.
- Pulkki & Karjalainen 2001 (test d'ascolto e modello uditivo): secondo i riassunti dell'abstract, ITD e ILD suggeriscono direzioni diverse a quasi tutte le frequenze e si scostano dal comportamento generale vicino a 1,7 kHz **[established]**. Conseguenza: la posizione di una sorgente panpottata dipende dalla frequenza.
- Una sorgente panpottata in ampiezza è coerente, con r = +1 a ogni posizione **[our inference, derivazione]**. Un correlatore non vede il panning: servono l'ICLD per banda e un indice di dispersione.

### 2.2 Differenze di tempo e di livello tra i canali (altoparlanti)

- **Wittek & Theile 2002** (sintesi dei dati di Leakey, Brittain & Leakey, Mertens, Simonsen e Sengpiel) **[established come pratica ingegneristica, con forte variabilità tra studi]**:
  - spostamento dell'immagine espresso in % (±100 % = ±30° nello stereo standard), indipendente dall'angolo della base;
  - curve lineari tra 0 e 75 %: circa **7,5 % per dB** e **13 % per 0,1 ms**;
  - equivalenza: circa **0,06 ms per dB**;
  - effetti combinati circa additivi (ORTF: 5 dB + 0,25 ms ≈ 70 % ≈ 21°);
  - il punto di spostamento al 100 % non è preciso e dipende dal segnale;
  - **ICTD sopra 0,6 ms può peggiorare timbro e messa a fuoco dell'immagine**.
- Dai fattori lineari: 75 % di spostamento ≈ 10 dB oppure ≈ 0,58 ms **[our inference, calcolo]**.
- **Lee & Rumsey 2013**: valori unificati di ICLD e ICTD per immagini a 10°, 20° e 30° con sorgenti musicali; funzioni lineari separate per 0–20° e 21–30° (abstract) **[established]**.
- **Kendall 1994** (come riportato da Truax): segnali incorrelati sugli altoparlanti tendono a essere percepiti come sorgenti separate. Nella stessa pagina Truax aggiunge, senza attribuirlo esplicitamente a Kendall, che segnali correlati danno un'immagine fantasma instabile che dipende dalla posizione della testa **[established come osservazione]**.

### 2.3 Localizzazione per somma, precedenza, soglia d'eco

Trattazione generale in Blauert 1997. I valori numerici qui sotto vengono dalle rassegne verificate.

| Fenomeno | Valori | Fonte | Etichetta |
|---|---|---|---|
| Localizzazione per somma (immagine unica tra i due) | ritardo lead-lag < circa 1 ms, soprattutto < 0,5 ms | Brown, Stecker & Tollin 2015 | [established] |
| Dominanza di localizzazione del primo fronte | circa 1–10 ms per stimoli a banda larga | Brown et al. 2015 | [established] |
| Soglia d'eco (fusione) | da 2 a oltre 100 ms secondo lo stimolo; click circa 5 ms; burst di rumore da 1 ms 4–7 ms; toni di pianoforte da 500 ms 7–8 ms a pari livello, 15–26 ms con lag attenuato; parlato più lungo | Litovsky et al. 1999; Brown et al. 2015 | [established, forte dipendenza dallo stimolo] |
| Build-up | la soglia sale da 5–10 ms a 15–30 ms dopo ripetizioni dello stimolo | Brown et al. 2015 | [established] |
| Precedenza (denominazione) | il primo suono di una serie ravvicinata determina la posizione | Wallach, Newman & Rosenzweig 1949 | [established] |
| Haas (parlato, eco singola) | fusione fino a circa 20 ms; il ritardato può essere fino a circa 10 dB più forte senza spostare la localizzazione tra 10 e 30 ms | Haas 1951/1972, valori da sintesi secondarie | [established il fenomeno; i 10 dB vanno verificati sul testo originale] |
| Cuffia, ITD contro ILD | soglie di fusione più alte per stimoli lateralizzati con ITD che con ILD; gli studi in cuffia solo-ITD possono non riprodurre il campo libero | Krumbholz & Nobbe 2002 e Stecker et al., citati da Brown et al. 2015 | [established] |

### 2.4 Intervallo fisiologico dell'ITD, cuffia contro altoparlanti

- ITD massima in bassa frequenza circa **763 µs** (limite 3a/c con a = 8,75 cm). Kuhn 1977 ha dovuto portare il raggio efficace a 9,3 cm per riprodurre le ITD in bassa frequenza di KEMAR. Sensibilità all'ITD della struttura fine con un limite netto intorno a **1,45 kHz** (Hartmann & Macaulay 2014) **[established]**.
- **In cuffia** il ritardo intercanale è direttamente un'ITD, senza crosstalk **[our inference, coerente con Brown et al. 2015 e Blauert & Lindemann 1986b]**:
  - fino a circa 0,7 ms: lateralizzazione dentro la testa, non allargamento;
  - oltre l'intervallo fisiologico ma sotto la soglia d'eco: immagine verso l'orecchio in anticipo, talvolta allargata o divisa;
  - oltre la soglia d'eco: eco separata.
- **Su altoparlanti** ogni orecchio riceve entrambi i canali **[our inference, da Wittek & Theile 2002, Brown et al. 2015 e dalla matematica del comb]**:
  - fino a circa 1 ms l'ICTD sposta l'immagine (circa 13 % ogni 0,1 ms nella zona lineare);
  - oltre circa 1 ms la precedenza tira l'immagine nell'altoparlante in anticipo;
  - a ciascun orecchio le due copie si sommano con ritardi di percorso diversi, producendo una colorazione a pettine che cambia con la posizione della testa;
  - fuori asse si aggiunge l'ITD della geometria: 10 cm di differenza di percorso valgono circa 0,29 ms, e la precedenza tira verso l'altoparlante più vicino.
- Quindi un "Haas widener" in cuffia lateralizza o divide l'immagine; su altoparlanti la sposta e la colora. In nessuno dei due casi garantisce più larghezza **[our inference]**.

### 2.5 Implicazioni per ZYGOTE STEREO

- **R8, zone del ritardo intercanale da mostrare in UI** [our inference, da Brown et al. 2015, Wittek & Theile 2002 e dalla matematica del comb in `mono_foldown.md`]:

| Ritardo | Uso | Rischio |
|---|---|---|
| < 0,1 ms | allineamento fine, riparazione di fase | primo notch in mono oltre 5 kHz |
| 0,1–1 ms | panning temporale: sposta l'immagine | primo notch in mono tra 5 kHz e 500 Hz; oltre 0,6 ms degrada timbro e fuoco |
| 1–10 ms | dominanza del primo fronte | immagine nell'altoparlante in anticipo; notch fitti da 500 a 50 Hz; colorazione e pitch di ripetizione |
| 10–40 ms | doubling / "Haas" | pettine denso in mono; possibile eco sui transienti (click circa 5 ms), meno sul materiale sostenuto |

- **R9.** Il widening a ritardo non va mai presentato come compatibile con il mono.
- **R10.** Panning di livello a potenza costante come default. Il panning temporale resta un'opzione per esperti. Combinazioni ICLD+ICTD (stile ORTF) entro 0,6 ms, come suggeriscono Wittek & Theile.
- **R11.** Il plugin non può sapere se si ascolta in cuffia o su altoparlanti. Si può offrire un'anteprima opzionale con un modello semplice di crosstalk da altoparlanti, senza dichiarare accuratezza HRTF [our inference].
- **R12.** L'analyzer mostra per banda:
  - posizione da ICLD e stima dell'ICTD;
  - dispersione;
  - correlazione con segno.

  Una sola cifra di "larghezza" sarebbe fuorviante (vedi 1.4) [our inference].

---

## Fonti

Metadati e DOI marcati "PubMed" sono stati verificati tramite PubMed (NLM). Le altre modalità di verifica sono indicate per ogni voce.

1. Barron, M., & Marshall, A. H. (1981). Spatial impression due to early lateral reflections in concert halls: The derivation of a physical measure. *Journal of Sound and Vibration*, 77(2), 211–232. (Voce verificata nella bibliografia di Frank 2013.)
2. Bauer, B. B. (1961). Phasor analysis of some stereophonic phenomena. *Journal of the Acoustical Society of America*, 33(11), 1536–1539. (Record bibliografico JASA via Scilit; contenuto dall'abstract: legge dei seni ricavata con fasori di pressione.)
3. Bennett, J. C., Barker, K., & Edeko, F. O. (1985). A new approach to the assessment of stereophonic sound system performance. *Journal of the Audio Engineering Society*, 33(5), 314–321. https://www.aes.org/e-lib/browse.cfm?elib=4449 (abstract AES)
4. Blau, M. (2002). Difference limens for measures of apparent source width. *Forum Acusticum*, Sevilla. (Voce verificata nelle bibliografie di Zotter & Frank 2013 e Frank 2013.)
5. Blauert, J. (1997). *Spatial Hearing: The Psychophysics of Human Sound Localization* (ed. riveduta). MIT Press. (Cataloghi bibliografici; trattato di riferimento generale.)
6. Blauert, J., & Lindemann, W. (1986a). Auditory spaciousness: Some further psychoacoustic analyses. *JASA*, 80(2), 533–542. https://doi.org/10.1121/1.394048 (PubMed)
7. Blauert, J., & Lindemann, W. (1986b). Spatial mapping of intracranial auditory events for various degrees of interaural coherence. *JASA*, 79(3), 806–813. https://doi.org/10.1121/1.393471 (PubMed)
8. Blumlein, A. D. (1931, concesso 1933). British Patent Specification 394,325. Ristampa: *Journal of the Audio Engineering Society*, 6(2), 91–98, 130 (1958). https://www.aes.org/e-lib/browse.cfm?elib=233 (AES E-Library)
9. Boehnke, S. E., Hall, S. E., & Marquardt, T. (2002). Detection of static and dynamic changes in interaural correlation. *JASA*, 112(4), 1617–1626. https://doi.org/10.1121/1.1504857 (PubMed)
10. Bradley, J. S., & Soulodre, G. A. (1995). Objective measures of listener envelopment. *JASA*, 98(5), 2590–2597. (Verificato tramite citazione in un lavoro di Barron; contenuto da fonti secondarie.)
11. Brown, A. D., Stecker, G. C., & Tollin, D. J. (2015). The precedence effect in sound localization. *Journal of the Association for Research in Otolaryngology*, 16(1), 1–28. https://doi.org/10.1007/s10162-014-0496-2 (PubMed; testo integrale PMC4310855 consultato)
12. Cox, T. J., Davies, W. J., & Lam, Y. W. (1993). The sensitivity of listeners to early sound field changes in auditoria. *Acustica*, 79(1), 27–41. (Voce verificata nella bibliografia di Frank 2013.)
13. Culling, J. F., Colburn, H. S., & Spurchise, M. (2001). Interaural correlation sensitivity. *JASA*, 110(2), 1020–1029. https://doi.org/10.1121/1.1383296 (PubMed)
14. de Vries, D., Hulsebos, E. M., & Baan, J. (2001). Spatial fluctuations in measures for spaciousness. *JASA*, 110(2), 947–954. (Voce e sintesi in Frank 2013.)
15. Faller, C., & Merimaa, J. (2004). Source localization in complex listening situations: Selection of binaural cues based on interaural coherence. *JASA*, 116(5), 3075–3089. https://doi.org/10.1121/1.1791872 (PubMed)
16. Frank, M. (2013). Source width of frontal phantom sources: Perception, measurement, and modeling. *Archives of Acoustics*, 38(3), 311–319. https://doi.org/10.2478/aoa-2013-0038 (testo integrale letto)
17. Gabriel, K. J., & Colburn, H. S. (1981). Interaural correlation discrimination: I. Bandwidth and level dependence. *JASA*, 69(5), 1394–1401. https://doi.org/10.1121/1.385821 (PubMed)
18. Gerzon, M. A. (1986). Stereo shuffling: New approach — old technique. *Studio Sound*, luglio 1986. Ristampa: https://www.audiosignal.co.uk/Resources/Stereo_shuffling_A4.pdf (testo integrale letto)
19. Gerzon, M. A. (1992). General metatheory of auditory localisation. AES 92nd Convention, preprint 3306, Vienna. (Voce verificata nella bibliografia di Frank 2013.)
20. Griesinger, D. (1997). The psychoacoustics of apparent source width, spaciousness and envelopment in performance spaces. *Acta Acustica (united with Acustica)*, 83, 721–731. (Verificato tramite citazioni; testo non letto.)
21. Haas, H. (1951). Über den Einfluss eines Einfachechos auf die Hörsamkeit von Sprache. *Acustica*, 1, 49–58. Traduzione: Haas, H. (1972). The influence of a single echo on the audibility of speech. *Journal of the Audio Engineering Society*, 20(2), 146–159. https://www.aes.org/e-lib/browse.cfm?elib=2093 (AES E-Library; voce del 1951 da citazione secondaria)
22. Hartmann, W. M., & Macaulay, E. J. (2014). Anatomical limits on interaural time differences: an ecological perspective. *Frontiers in Neuroscience*, 8, 34. https://doi.org/10.3389/fnins.2014.00034 (testo integrale consultato)
23. Hidaka, T., Beranek, L. L., & Okano, T. (1995). Interaural cross-correlation, lateral fraction, and low- and high-frequency sound levels as measures of acoustical quality in concert halls. *JASA*, 98(2), 988–1007. (Voce verificata nelle bibliografie di Zotter & Frank 2013 e Frank 2013.) Abstract ASA 1995: https://auditory.org/asamtgs/asa95wsh/3aAA/3aAA6.html
24. ISO 3382-1:2009. Acoustics — Measurement of room acoustic parameters — Part 1: Performance spaces. (Definizione di IACF/IACC come riportata in Zotter & Frank 2013 e Frank 2013.)
25. Kendall, G. S. (1994). The effects of multi-channel signal decorrelation in audio reproduction. *Proceedings of the International Computer Music Conference 1994*, 319–326. (Voce e sintesi da Truax, voce 39.)
26. Kuhn, G. F. (1977). Model for the interaural time differences in the azimuthal plane. *JASA*, 62. (Citato e riassunto in Hartmann & Macaulay 2014; pagine non verificate.)
27. Kurozumi, K., & Ohgushi, K. (1983). The relationship between the cross-correlation coefficient of two-channel acoustic signals and sound image quality. *JASA*, 74(6), 1726–1733. https://doi.org/10.1121/1.390281 (PubMed)
28. Lee, H., & Rumsey, F. (2013). Level and time panning of phantom images for musical sources. *Journal of the Audio Engineering Society*, 61(12), 978–988. https://www.aes.org/e-lib/browse.cfm?elib=17075 (abstract)
29. Litovsky, R. Y., Colburn, H. S., Yost, W. A., & Guzman, S. J. (1999). The precedence effect. *JASA*, 106(4), 1633–1654. https://doi.org/10.1121/1.427914 (PubMed)
30. Mason, R., Brookes, T., & Rumsey, F. (2005). Frequency dependency of the relationship between perceived auditory source width and the interaural cross-correlation coefficient for time-invariant stimuli. *JASA*, 117(3), 1337–1350. https://doi.org/10.1121/1.1853113 (PubMed)
31. Morimoto, M., & Iida, K. (2005). Appropriate frequency bandwidth in measuring interaural cross-correlation as a physical measure of auditory source width. *Acoustical Science and Technology*, 26(2), 179–184. https://doi.org/10.1250/ast.26.179 (abstract J-STAGE)
32. Okano, T. (2002). Judgments of noticeable differences in sound fields of concert halls caused by intensity variations in early reflections. *JASA*, 111(1), 217–229. https://doi.org/10.1121/1.1426374 (PubMed)
33. Okano, T., Beranek, L. L., & Hidaka, T. (1998). Relations among interaural cross-correlation coefficient (IACC_E), lateral fraction (LF_E), and apparent source width (ASW) in concert halls. *JASA*, 104(1), 255–265. https://doi.org/10.1121/1.423955 (PubMed)
34. Pulkki, V. (1997). Virtual sound source positioning using vector base amplitude panning. *Journal of the Audio Engineering Society*, 45(6), 456–466. https://www.aes.org/e-lib/browse.cfm?elib=7853 (record AES e abstract)
35. Pulkki, V., & Karjalainen, M. (2001). Localization of amplitude-panned virtual sources I: Stereophonic panning. *Journal of the Audio Engineering Society*, 49(9), 739–752. https://www.aes.org/e-lib/browse.cfm?elib=10180 (indice AES e abstract)
36. Santala, O., & Pulkki, V. (2011). Directional perception of distributed sound sources. *JASA*, 129(3), 1522–1530. https://doi.org/10.1121/1.3533727 (PubMed)
37. Wallach, H., Newman, E. B., & Rosenzweig, M. R. (1949). The precedence effect in sound localization. *American Journal of Psychology*, 62(3), 315–336. (Verificato tramite più citazioni, tra cui AES E-Library elib=10299.)
38. Whitmer, W. M., Seeber, B. U., & Akeroyd, M. A. (2012). Apparent auditory source width insensitivity in older hearing-impaired individuals. *JASA*, 132(1), 369–379. https://doi.org/10.1121/1.4728200 (PubMed)
39. Truax, B. Composition and diffusion: space in sound in space. Pagina web, Simon Fraser University: https://www.sfu.ca/~truax/OS2.html (fonte secondaria per Kendall 1994)
40. Wittek, H., & Theile, G. (2002). The recording angle — based on localisation curves. AES 112th Convention, paper 5568, Monaco di Baviera. http://www.hauptmikrofon.de/HW/AES112_Wittek_Theile.pdf (testo integrale letto). I dati storici che sintetizza (Leakey 1960; Brittain & Leakey 1956; Mertens 1965; Simonsen 1984; Sengpiel) sono citati attraverso questo lavoro.
41. Zotter, F., & Frank, M. (2013). Efficient phantom source widening. *Archives of Acoustics*, 38(1), 27–37. https://doi.org/10.2478/aoa-2013-0004 (testo integrale letto)
