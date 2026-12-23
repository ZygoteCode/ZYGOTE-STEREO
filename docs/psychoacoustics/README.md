# Psicoacustica, compatibilità mono e doubling: sintesi per ZYGOTE STEREO

Questa pagina riassume i risultati della ricerca che guidano il progetto e indica, per ciascuno, il punto del codice
che lo applica (oppure dove il codice se ne discosta). Fonti:

- [research/psychoacoustics/correlation_width_localisation.md](../../research/psychoacoustics/correlation_width_localisation.md) (PSY);
- [research/mono_compatibility/mono_foldown.md](../../research/mono_compatibility/mono_foldown.md) (MONO);
- [research/scientific_papers/decorrelation_ms_fractional_delay.md](../../research/scientific_papers/decorrelation_ms_fractional_delay.md) (SCI);
- [research/vocal_doubling/doubling_science.md](../../research/vocal_doubling/doubling_science.md) (VOC).

Le etichette della ricerca restano valide: *established* (consolidato), *debated* (discusso), *our inference*
(deduzione del progetto, da validare). I numeri di riga si riferiscono al codice del 2026-12-22. Riferimenti completi:
[research/bibliography.md](../../research/bibliography.md). Formule: [docs/mathematics/CONVENTIONS.md](../mathematics/CONVENTIONS.md).
Nessuna affermazione su qualità percepita o superiorità deriva da questa pagina: nessun test d'ascolto è stato fatto.

---

## 1. La correlazione non misura la larghezza

- Una sorgente panpottata in ampiezza ha correlazione +1 in qualunque posizione; per sorgenti coerenti l'IACC predice
  male la larghezza (R² = 0,65), il vettore energia molto meglio (R² = 0,97) (Frank 2013) [established]. La larghezza
  dipende da |r|, la distanza percepita da r con il segno (Kurozumi & Ohgushi 1983) [established]. PSY 1.4, 2.1;
  regole R2, R3.
- **Nel codice.** SPAE non converte la correlazione in "gradi di larghezza": riporta correlazione con segno,
  rapporto S/M, quota mono, asse principale della covarianza (stima di posizione) e dispersione degli autovalori
  (indice di tipo vettore energia): `Source/DSP/Analysis/StereoAnalyzer.h:22-47` (`Moments`, `angleDeg` riga 41,
  `spread` riga 42). Una correlazione negativa è trattata come avviso, non come larghezza:
  `Source/DSP/Analysis/DefectDetector.h:68-71` (`PhaseProblem`, `PolarityInverted`).

## 2. Frequenza: bassi coerenti, larghezza dai medi e dagli acuti

- In un campo diffuso i segnali alle orecchie restano quasi coerenti in bassa frequenza; per la larghezza apparente
  contano le bande 500 Hz–2 kHz e, sotto 250 Hz, il livello più della decorrelazione (Hidaka et al. 1995; Okano et
  al. 1998) [established]. Riflessioni laterali con componenti sopra circa 3 kHz allargano l'immagine (Blauert &
  Lindemann 1986a) [established]. Il ruolo della decorrelazione in bassa frequenza nella spazialità è *debated*
  (Griesinger contro Blauert & Lindemann). PSY 1.2, 1.3; regola R4; SCI regola D2.
- **Nel codice.** La strategia *Decorrelate* decorrela solo il mid passato in un passa-alto regolabile (default
  250 Hz, `Source/DSP/StereoImager/Imager.cpp:140`); *Spectral* non aggiunge nulla sotto 300 Hz, metà tra 300 Hz e
  2,5 kHz, tutto sopra 2,5 kHz (`Imager.cpp:9`, `275-282`). I doubler escludono il grave dalle copie (passa-alto a
  120 e 150 Hz di default). Il bass mono è opzionale e spento di default (`Source/DSP/Spatial/IntegrityGuard.h`).

## 3. Integrazione temporale e soglie di discriminazione

- Finestra binaurale con durata rettangolare equivalente di circa 86 ms (Boehnke et al. 2002) [established]. La
  sensibilità alla correlazione è massima vicino a 1: JND circa 0,004–0,04 partendo da 1, circa 0,35 partendo da 0
  (Gabriel & Colburn 1981; Culling et al. 2001) [established]. JND di IACC_E3 tra circa 0,04 e 0,075 [debated sul
  valore]. PSY 1.2, regole R1 e R5.
- **Nel codice.** SPAE usa medie di 0,3 s (vista) e 3 s (rilevazioni) (`StereoAnalyzer.cpp:35-36`), non la costante
  "percettiva" di 80–100 ms proposta da R1, e non riporta percentili. Il controllo `Width` è lineare da 0 a 200 %:
  la mappatura più fine vicino a ICC = 1 suggerita da R5 non è applicata.

## 4. Tempo intercanale, precedenza ed effetto Haas

- Su altoparlanti un ritardo intercanale fino a circa 1 ms sposta l'immagine (circa 13 % ogni 0,1 ms nella zona
  lineare); oltre 0,6 ms può degradare timbro e messa a fuoco (Wittek & Theile 2002) [established come pratica].
  Fusione per somma sotto circa 1 ms, dominanza del primo fronte tra circa 1 e 10 ms, soglia d'eco da 2 a oltre
  100 ms secondo lo stimolo (circa 5 ms per i click) (Brown et al. 2015; Litovsky et al. 1999) [established]. In
  cuffia il ritardo è direttamente un'ITD. Un "Haas widener" non garantisce più larghezza [our inference]. PSY 2.2–2.5;
  regole R8, R9.
- **Nel codice.** La strategia *Haas* ritarda il canale destro di `(w − 1)·t_max` con `t_max` da 1 a 30 ms
  (default 12 ms, zona "doubling/Haas" di R8) ed è l'unica strategia che cambia il fold-down; il codice lo dichiara e
  il test `Haas widening changes the mono fold-down (documented trade-off)` lo verifica (`Imager.cpp:135`, `302-308`).
  Quando l'elaborazione abbassa il mono di una banda e la strategia è *Haas*, ASCE *Assist* propone di passare a
  *Decorrelate* (`Source/Utilities/Advisor.h`). Il pan di default è di livello a potenza costante, −3 dB al centro (regola R10):
  `Source/DSP/Core/MathUtils.h:41`.

## 5. Somma mono: il pettine e il bilanciamento sono due problemi diversi

- Una copia ritardata di `τ` sommata in mono dà notch a `(2k + 1)/(2τ)` con profondità
  `20·log10((1 + g)/(1 − g))`; una rotazione di fase su un solo canale scava un notch nel mono [established,
  algebra]. Per due canali di pari livello la potenza della somma rispetto alla somma delle potenze vale `1 + r`;
  con livelli diversi la quota d'energia che sopravvive è `(1 + c)/2` [our inference, derivazione]. MONO 6.1, 6.2.
- La compatibilità mono va misurata per banda: una correlazione media vicina a zero può nascondere notch profondi
  (MONO 6.2, 6.5). Pettine (colorazione) e bilanciamento (elementi che spariscono in mono) sono problemi distinti: l'M/S
  elimina il primo ma non il secondo (regola MC4).
- In stereo il sistema binaurale nasconde parte della colorazione dei ritardi brevi; la somma mono è un ascolto
  diotico e la fa emergere: "non si sente in stereo" non vuol dire "non si sente in mono" (Buchholz 2007)
  [established + our inference]. Copie a 1–10 ms in mono producono una colorazione con carattere d'altezza (Yost 1978).
  MONO 6.4.
- **Nel codice.** La quota mono `(1 + c)/2` è calcolata per banda e a banda larga (`StereoAnalyzer.h:36`); SDDE
  segnala la perdita di fold-down causata dall'elaborazione confrontando uscita e ingresso per banda
  (`DefectDetector.h:75-90`). La loudness BS.1770 del fold-down è misurata accanto a quella dello stereo
  (`Source/DSP/Analysis/Loudness.h:107-116`), perché BS.1770 somma le potenze e non vede le cancellazioni
  (verificato sul testo in [doublers_and_meters.md](../../research/competitors/doublers_and_meters.md) §3.3; MONO lo
  segnava come da verificare). I monitor *Mono* e *Mono Delta* fanno ascoltare il fold-down e ciò che l'elaborazione
  vi cambia (`Source/DSP/Monitoring/Monitor.h:58-64`). Tutti i filtri di crossover sono applicati in modo identico
  alla coppia (M e S, oppure L e R), come chiede MONO 6.1.
- **Differenze.** La ricerca propone avvisi a soglie assolute (−3, −6, −10 dB) e la polarità per bande sotto 150 Hz
  (MONO 6.5); il codice usa una caduta relativa all'ingresso (2–5 dB) e la correlazione a banda larga.

## 6. Mid/Side: cosa garantisce e cosa no

- Tutto ciò che si applica solo a S lascia invariata la somma `L + R` [established, algebra]. Limiti: il mono reale non
  è sempre `L + R` (guadagni diversi, un solo canale, somma acustica fuori asse); ciò che vive solo in S sparisce in
  mono; un EQ a fase minima su S altera l'immagine (phasiness) anche se il mono non cambia (Gerzon 1986, Vanderlyn)
  [established]. Allargare con il guadagno di S alza la potenza stereo di una sorgente laterale di +4 dB a `w = 2`
  mentre il mono resta uguale [our inference, calcolo]. SCI 4.2, 4.3; regole MS1–MS4.
- **Nel codice.** Forma ortonormale ovunque (`kSqrtHalf`, CONVENTIONS §2). *Classic*, *Decorrelate*, *Spectral*,
  il soffitto del side di Repair, la profondità di Shaper e il pavimento di correlazione modificano solo S. L'auto
  gain mantiene la potenza del fold-down mono (`Source/DSP/Engine/StereoEngine.cpp:331-348`): con la larghezza
  *Classic* il livello stereo può salire. Il bass mono *Cut* usa un crossover Linkwitz-Riley su S e il passa-tutto
  corrispondente su M (SCI 4.5): `IntegrityGuard.h:75-106`.
- **Differenze.** Le inclinazioni e il focus di Shaper sono filtri a fase minima diversi su M e S
  (`Source/DSP/StereoShaper/Shaper.h:79-91`), senza la compensazione raccomandata da SCI 4.3 e MS2. Il selettore di
  riferimento di livello (stereo, mono, bilanciato) proposto in
  [taxonomy.md](../../research/user_complaints/taxonomy.md) ST-11 non esiste: c'è solo il riferimento mono.

## 7. Decorrelazione: un compromesso da dichiarare

- Tre forme per ottenere un ICC voluto; nella forma "M ± D" (copia decorrelata solo nel side) il mono resta 2M
  esatto e l'energia stereo sale di `10·log10(1 + E_D/E_M)` [our inference, derivazione]. Per una sorgente coerente
  non si possono avere insieme timbro piatto per canale, mono piatto e una decorrelazione percettivamente vera
  [our inference]. Le catene di passa-tutto sbavano i transitori (Moorer 1979); i decorrelatori velvet usano un
  inviluppo decrescente per evitarlo [established]. SCI 3.1–3.6; regole D1–D7.
- **Nel codice.** Forma "M ± D" con decorrelatori deterministici a sezioni passa-tutto del secondo ordine, senza
  linee di ritardo né retroazione (`Source/DSP/StereoImager/Decorrelator.h:20-41`, `Imager.cpp:270-282`), regole D1
  (modo mono-safe), D2 e D3. La guardia dei transitori abbassa la copia decorrelata sugli attacchi
  (`Imager.cpp:262`), in linea con D4 e con la lacuna 10 di
  [stereo_imagers.md](../../research/competitors/stereo_imagers.md). Il test `Decorrelate widens a mono source and
  leaves its mono fold-down unchanged` verifica il mono entro −100 dB.
- **Differenze.** Non c'è il modo "Full" (decorrelazione su entrambi i canali con increspatura mono dichiarata) e la
  colorazione per canale, l'ICC per banda e la sbavatura non sono misurati né pubblicati (D1, D6).

## 8. Ritardi frazionari e ritardi modulati

- L'interpolazione lineare perde 5,1 dB a 15 kHz (48 kHz, frazione 0,5) e, sotto modulazione, produce una modulazione
  d'ampiezza; per i ritardi modulati serve almeno Lagrange 3 o Hermite (regola FD1) [our inference, calcolo]. Grandi
  salti di ritardo vanno fatti con una dissolvenza tra due punti di lettura (Smith, PASP) [established]. Un ritardo
  variabile cambia l'altezza: `r = 1 − dτ/dt`, circa `−1731·dτ/dt` cents [established, Dattorro 1997]. SCI 5.1–5.5;
  VOC §2.5.
- **Nel codice.** Hermite di default, Lagrange 5 e 7 nelle qualità alte, mai lineare sui ritardi modulati
  (`Source/DSP/Core/DelayLine.h:57-74`; `interpolationFor` in `Imager.cpp`, `Doubler.cpp`, `VoiceDoubler.cpp`). Le
  giunzioni del detune usano una dissolvenza a potenza costante di 25 ms tra due prese
  (`Source/DSP/Doubler/DoubleVoice.h:37-75`). Il vibrato del doubler è calcolato dalla relazione `1731,2·2π·f·A`
  (`Doubler.cpp:145`).
- **Differenze.** Per la qualità alta la ricerca indica una sinc finestrata polifase e per i ritardi statici fini un
  FIR a fase lineare con latenza dichiarata (FD1, FD2); il codice usa Lagrange e Hermite a latenza zero. Variare la
  larghezza in modo *Haas* fa scorrere il ritardo in 50 ms e quindi l'altezza del canale destro.

## 9. Doubling: che cosa rende credibile una seconda esecuzione

- Mancano misure dirette delle differenze tra due take dello stesso cantante: i valori vengono da cori, duo e pratica
  di studio (VOC, limite 1). Dati principali: dispersione di F0 preferita 0–5 cents di deviazione standard, tollerata
  fino a circa 14 (Ternström 1993) [established]; asincronie di decine di millisecondi tra esecutori (D'Amario et al.
  2018) [established]; una variazione casuale e lenta è preferita a un ADT con LFO periodico nel 72–74 % dei confronti
  (Tamaru et al. 2019) [debated]; per Dattorro la modulazione del doubling va randomizzata [established, pratica]. Una
  copia correlata a ritardo fisso è un filtro a pettine; il timbro "phasey" cambia a ogni nota [established + our
  inference]. Con 5–10 cents i battimenti sono lenti (spessore); con 20–50 cents la zona di presenza entra nella
  ruvidità [our inference, da Fastl & Zwicker]. VOC §1, §2.4–2.8.
- **Nel codice.** Vibrato periodico spento di default, con il motivo scritto nel codice
  (`Source/DSP/Engine/Parameters.h:183`); derive casuali lisce di tempo (±3 ms × Drift a 0,15 Hz), altezza
  (±4 cents × Drift a 0,35 Hz) e livello (±1 dB × Drift a 0,25 Hz) (`Doubler.cpp:8-10`, `59-61`); la pendenza della
  deriva di tempo resta sotto 3 ms/s (VOC §2.8 regola 3). Detune di segno opposto tra voci di sinistra e di destra
  (regola 5): valori di default in `Parameters.h`. Le copie si abbassano sugli attacchi
  (`Doubler.cpp:120-121`), le giunzioni sono anticipate nelle pause (`DoubleVoice.h:45`, `Doubler.cpp:122`). Tutto è
  deterministico per seme.
- **Differenze.** Il ritardo di default della voce 3 (9 ms) e quelli estratti dal Voice Doubler (fino a 2 ms) scendono
  sotto i 10 ms della regola 2; non c'è tetto del detune in funzione di f0 né scelta della giunzione per correlazione
  (VOC §1.6, §3.2); le copie sono sommate in entrambi i canali (topologia A di MONO 6.8), senza un modo con i doppi
  solo nel side.

## 10. Voce: consonanti, respiri, frasi, formanti

- Le consonanti si comportano come click: la fusione per precedenza vale fino a circa 5 ms per i click contro circa
  40 ms per i suoni continui, e l'ordine temporale si percepisce da 15–20 ms (D'Amario 2019a, che riporta Wallach,
  Hirsh) [established]; le sibilanti non allineate suonano doppie o "frullano" (Houghton 2020; White 2009)
  [established come pratica]. Proposta: attenuare il doppio sulle consonanti (Consonant Guard), non spostarlo
  [our inference]. VOC §3.6.
- I cambi di timing vanno fatti ai confini (silenzi), dove il salto non si sente; un detune ottenuto con il Doppler
  sposta il timing e viceversa [our inference, VOC §2.5]. La correzione dell'intonazione di un cantante arriva dopo
  circa 200 ms (Grell et al. 2009) [established].
- Il pitch shifting a ritardo variabile sposta le formanti dello stesso rapporto: circa 0,6 % a 10 cents, 2,9 % a
  50 cents; la soglia differenziale è circa 14 Hz nella regione di F1 (Kewley-Port & Watson 1994); fino a ±15–20 cents
  lo spostamento è sotto soglia o al limite, verso ±50 cents può superarla su F2 [established + our inference]. VOC
  §3.5.
- **Nel codice.** Analisi causale di sonorità, consonanti, respiri, pause, frasi e sillabe
  (`Source/DSP/VoiceDoubler/VoiceDoubler.cpp:81-137`); copie attenuate fino a −18 dB sopra 3 kHz e −6 dB a banda
  larga sulle consonanti e fino a −20 dB sui respiri (`VoiceDoubler.cpp:296-307`); variazione per frase cambiata
  nelle pause (`VoiceDoubler.cpp:126`, ritardo che si muove solo in pausa riga 320); nuovo scarto d'altezza a ogni
  sillaba con rampa di 40 ms (`VoiceDoubler.cpp:188-203`); deriva dell'altezza scalata dalla sonorità
  (`VoiceDoubler.cpp:321`).
- **Differenze.** Detune e scarti per frase e per nota restano applicati anche su consonanti e respiri (VOC §3.6 regola
  3); non c'è un trattamento del vibrato (VOC §1.3); soglie di pausa e frase diverse da VOC §4.4 (6 dB e 150 ms contro
  12 dB e 120 ms); l'escursione arriva a circa 68 cents, mentre il commento di `VoiceDoubler.h` dichiara al massimo
  50 cents e uno spostamento di formanti sotto soglia, contro quanto dice VOC §3.5.

## 11. Che cosa la ricerca chiede di non dichiarare

| Da non dichiarare (fonte) | Stato nel progetto |
|---|---|
| Che la correlazione misuri la larghezza o la compatibilità mono per frequenza (R2, R6, MC5) | SPAE riporta correlazione, S/M, quota mono e posizione separatamente |
| "100 % mono compatible" senza qualificazione; "nessun comb filtering" per il widening a ritardo (MC5, D7, MS4) | il README parla di fold-down identico all'ingresso per *Decorrelate* e *Spectral* e indica *Haas* come unico modo che lo cambia; la garanzia vale per il fold-down `L + R` ideale |
| Effetto valido in ogni posizione d'ascolto o per ogni ascoltatore (R6; Zotter & Frank 2013: ±30–40 cm; Whitmer et al. 2012) | nessuna dichiarazione in questo senso |
| Doppio "indistinguibile" da un double-tracking reale, "nuova interpretazione", superiorità senza test d'ascolto (VOC §5) | il README dichiara che test d'ascolto e confronti misurati non sono stati fatti |
| "Preserva le formanti" con un motore a Doppler (VOC §5 punto 5) | il codice non lo dichiara; il commento di `VoiceDoubler.h` afferma però che lo spostamento resta sotto la soglia differenziale |
| "Zero latenza" con offset negativi o modi HQ (VOC §5 punto 6) | il codice non ha offset negativi; la latenza è zero salvo i tre stadi della pagina LOOKAHEAD, che la dichiarano e la mostrano |
