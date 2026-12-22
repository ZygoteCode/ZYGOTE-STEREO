# ZYGOTE STEREO — Tassonomia delle lamentele degli utenti

**Stereo widener, imager, Mid/Side, doubler e vocal doubler: problemi, cause, soluzioni e test**

- Data: 22 dicembre 2026
- Tipo di documento: ricerca (input per architettura DSP, analyzer, doubler, preset e piano di test). Nessuna affermazione di superiorità: ogni soluzione proposta resta da dimostrare con il test indicato.
- Fonti: in inglese; le segnalazioni sono riportate in italiano come parafrasi attribuite (vedi 1.3).

---

## 0. Sintesi: i problemi che contano di più

1. **Collasso in mono, phasing e comb filtering (ST-02, ST-03, ST-04)**: la lamentela più frequente in assoluto. Widener basati su delay/Haas, crossfeed invertito o chorus fanno sparire voci, chitarre, synth e riverberi su casse Bluetooth, in auto, su smart speaker e in alcuni club. Risposta: architettura mono-invariante per costruzione, budget di perdita mono per banda, monitor di traduzione.
2. **Doppi che suonano come un chorus o "fanno phasing" (DB-02, DB-07)**: la lamentela più frequente sui doubler, seguita da "sembra un delay" (DB-01). Risposta: doubler a "modello di esecuzione" senza LFO periodici, con controllo della coerenza tra lead e doppio.
3. **Bassi larghi (ST-07)**: largo consenso su basso mono sotto circa 80–120 Hz per club, vinile e piccoli altoparlanti. Risposta: Bass Mono consapevole della fase (allinea prima di sommare).
4. **Abuso di larghezza sul master, centro svuotato e perdita di punch (ST-13, ST-06, ST-05)**. Risposta: profilo Master prudente, Center Protect, Transient Guard.
5. **Livello che cambia tra stereo e mono, confronti A/B falsati (ST-11)**: allargare cambia per forza il livello stereo o quello mono. Risposta: riferimento di livello dichiarato e bypass a loudness allineata.
6. **Consonanti impastate, flam e attacchi doppi nei raddoppi (DB-05, DB-06)**. Risposta: Consonant Lock/Duck e doubling consapevole dei transitori.
7. **Riverberi che spariscono in mono (ST-12) e immagine che si muove nota per nota (ST-10)**. Risposta: larghezza consapevole dell'ambienza (mai anti-fase) e decorrelazione fine rispetto alle bande uditive.
8. **Doppi metallici/robotici e modulazione di intonazione evidente (DB-04, DB-03)**. Risposta: micro-variazioni con ritardo variabile a pendenza limitata, pitch shifting con formanti solo dove serve.

---

## 1. Metodo e limiti

### 1.1 Dove si è cercato
Reddit (r/audioengineering, r/WeAreTheMusicMakers, r/mixingmastering), Gearspace, KVR Audio, Sound On Sound (articoli, Q&A, forum), VI-Control, forum di mastering, comunità di produzione vocale (Steinberg Lounge, forum Image-Line, Logic Pro Help, REAPER/Cockos, MOTUnation), forum Vienna Symphonic Library, DJTechTools, Spotify Community, Audiofanzine, più recensioni, articoli tecnici e letteratura scientifica per le cause e le soglie.

### 1.2 Accessibilità reale delle fonti
- **Reddit: non consultabile.** Il dominio reddit.com rifiuta l'user-agent degli strumenti usati (errore esplicito "domain not accessible"). Nessun contenuto Reddit è stato letto né citato. Le stesse tipologie di lamentela sono state cercate negli altri forum.
- **Gearspace:** la lettura diretta delle pagine restituisce HTTP 403. Titoli e contenuti dei thread sono stati visti solo tramite l'indice del motore di ricerca: sono marcati **[UTENTE-indice]** e il loro testo non è stato verificato sulla pagina.
- **REAPER/Cockos:** pagina di verifica anti-bot, non aggirata, quindi non consultato. **Logic Pro Help e MOTUnation:** HTTP 403.
- **VI-Control:** nessun thread pertinente emerso; per il mondo orchestrale è stato usato il forum Vienna Symphonic Library.
- **Sound On Sound:** articoli e Q&A letti; nessun thread del forum SOS emerso dalla ricerca.
- Il budget di ricerche web (condiviso con gli altri agenti della sessione) si è esaurito a fine lavoro: un punto (codec a basso bitrate) è rimasto senza fonte ed è marcato [IPOTESI].

### 1.3 Citazioni
Per rispetto del diritto d'autore le segnalazioni sono riportate come **parafrasi brevi attribuite** (utente, forum, data, link alla fonte numerata nella sezione 8). Il documento contiene **una sola citazione testuale** (in ST-02). Le date sono quelle mostrate dai forum.

### 1.4 Etichette di evidenza
- **[UTENTE]** segnalazione utente documentata, letta sulla pagina.
- **[UTENTE-indice]** segnalazione utente vista solo tramite l'indice di ricerca (pagina non accessibile): da verificare a mano.
- **[EDITORIALE]** articolo, recensione, Q&A di rivista, manuale o pagina di supporto. Nelle Q&A di Sound On Sound il problema del lettore è una segnalazione utente, la risposta dell'esperto è editoriale. **[EDITORIALE-indice]**: come sopra, ma vista solo tramite indice.
- **[INFERENZA]** inferenza tecnica: derivazione matematica o conoscenza DSP/psicoacustica consolidata.
- **[IPOTESI]** ipotesi da validare: soglie iniziali e scelte di design non ancora provate. Ogni soglia marcata così va tarata con misure e test d'ascolto prima di diventare un criterio di rilascio (regola 8 della specifica: niente valori arbitrari senza motivazione).

### 1.5 Scala di frequenza
Stima qualitativa basata sul numero di discussioni o fonti indipendenti trovate in questa ricerca. Non è un campione statistico (Reddit escluso).
- **Molto alta**: 6 o più · **Alta**: 4–5 · **Media**: 2–3 · **Bassa**: 1 o solo indiretta · **Non documentata**: nessuna segnalazione diretta trovata.

---

## 2. Tabella tassonomica

Le sigle SIG-x e MET-x rimandano al banco di prova (sezione 4). Le soglie sono dettagliate e motivate nelle schede della sezione 5.

| ID — Problema (frequenza) | Causa tecnica tipica | Soluzione per ZYGOTE STEREO | Test oggettivo (segnale → metrica → criterio) |
|---|---|---|---|
| **ST-01** Stereo artificiale, "finto", "economico" (Alta) | Pseudo-stereo da delay, comb o chorus: differenze tra i canali senza corrispettivo acustico (ITD di 5–35 ms contro un massimo naturale di circa 0,7 ms, ILD alternato in frequenza, modulazioni periodiche) | Motore "Natural Width": controllo dell'ICC per banda ERB con decorrelatori a fase densa nella forma mono-invariante; early reflections plausibili; ITD sintetici ≤ 0,7 ms; modalità vistose dichiarate "Creative" | SIG-PN-M, SIG-VOX → MET-1 ≤ −90 dB, MET-4 ICC = target ± 0,05, MET-6 ITD ≤ 0,7 ms; MUSHRA naturalezza ≥ riferimento "solo guadagno su S" a pari larghezza e loudness |
| **ST-02** Phasing e comb filtering (Molto alta) | Somma con copia ritardata o sfasata: notch a (2k+1)/(2τ), escursione 20·log10((1+g)/(1−g)); ritardo variabile = flanging; all-pass su un solo canale = notch nella somma mono | Invarianza della somma mono per costruzione (si agisce solo su S); decorrelatori a magnitudine piatta e fase densa; niente copie ritardate non variate nelle modalità Safe | SIG-PN-M, SIG-SWEEP, SIG-SUPERSAW → MET-1 ≤ −90 dB; MET-2 deviazione per canale (lisciata ERB) ≤ ±0,5 dB; MET-8 prominenza cepstrale mono ≤ bypass + 1 dB |
| **ST-03** Collasso in mono: club, telefono, Bluetooth, auto (Molto alta) | Componenti anti-correlate si cancellano: P_mono/P_canale = (1+ρ)/2 | Modalità Safe mono-invarianti di default; "Mono Loss Budget" B → ρ_min = 2·10^(−B/10) − 1 per banda; "Mono Rescue" solo sulle bande con ρ < 0; Translation Monitor con più fold-down | SIG-MIX, rumore con componenti anti-fase note → MET-3 ΔL_mono ≤ B (default 1 dB); MET-4 ρ_b ≥ ρ_min dove c'è energia; previsione vs misura offline ≤ 0,1 dB |
| **ST-04** Haas: collasso mono e colorazione (Alta) | Copia ritardata di 5–35 ms in un canale → comb nella somma (τ = 10 ms: notch a 50, 150, 250 Hz…) | "Haas-Safe" complementare in M/S (L = M + g·M(t−τ), R = M − g·M(t−τ)); Haas classico solo in Creative con ripple mono misurato in tempo reale; mai sotto il crossover dei bassi | SIG-IMP, SIG-PN-M → Haas-Safe: MET-1 ≤ −90 dB; Haas classico: ripple misurato = teorico ± 0,1 dB; sotto il crossover ΔW ≤ 0,1 dB |
| **ST-05** Perdita di punch (Media) | Decorrelatori, delay e riverberi spalmano il transitorio su 10–30 ms; transitori divisi tra i canali; centro più debole; pre-ringing dei crossover a fase lineare | "Transient Guard": si allarga solo la parte stazionaria, i transitori restano in M; crossover a fase minima di default | SIG-DRUM, SIG-IMP → MET-7 Δcrest factor ≤ 0,5 dB, Δrise time ≤ 0,5 ms, pre-onset ≤ −60 dB, ρ nei primi 10 ms ≥ 0,9 |
| **ST-06** Centro debole, "buco al centro" (Media) | Più S rispetto a M; crossfeed invertito (centro × (1−a)); EQ M/S che svuota M | "Center Protect": stima della componente centrale per banda e mantenimento del suo livello; la larghezza agisce sul resto; macro Focus | SIG-MIX con stem → MET-10 guadagno dello stem centrale (L, R, mono) invariato entro 0,5 dB per larghezza 0–200% |
| **ST-07** Bassi larghi o instabili (Alta) | Chorus, Haas, decorrelazione o riverbero in bassa frequenza → cancellazione su sub mono, club, vinile; ILD in LF → sbilanciamento; sommare un basso anti-fase lo cancella | "Bass Mono" consapevole della fase (stima ritardo e polarità, allinea, poi somma); topologia solo-S; crossover 40–300 Hz (default 100–120 Hz); modo "ellittico" | SIG-BASS mono / anti-fase / ITD 0,5 ms → energia LF mono ≥ media canali − 1 dB anche con ingresso anti-fase; ρ sotto fc ≥ 0,99; sopra fc null ≤ −60 dB |
| **ST-08** Troppa larghezza in alta frequenza (Media-bassa) | S ricco di alte (riverberi, piatti, decorrelazione), shelving sui lati, ascolto in cuffia senza crosstalk | Curva di larghezza per frequenza con default ricavato da corpus; "Side Harshness Guard" (EQ dinamico su S, 2–8 kHz); anteprima cuffia/altoparlanti | SIG-MIX → MET-9 rapporto S/M sopra 2 kHz entro il 5°–95° percentile del corpus nei preset di fabbrica; MUSHRA asprezza ≤ bypass |
| **ST-09** Immagine sbilanciata o asimmetrica (Media) | Squilibri per banda, offset tra microfoni e bleed, polarità, contenuto in un solo canale, bassi panati, campioni stereo; a volte catena d'ascolto | Analyzer "Geometria stereo" (bilancio per banda, centroide, GCC-PHAT, polarità, dual-mono) + repair con indice di confidenza | SIG-ASYM a parametri noti → stima guadagno ± 0,1 dB, ritardo ± 10 µs, polarità 100%; dopo repair ǀcentroideǀ ≤ 0,02 |
| **ST-10** Movimento stereo innaturale (Media) | Comb complementari = panning che cambia con la frequenza (ogni nota si sposta); LFO periodici; dinamica non linkata o M/S | Decorrelazione a fase densa (ILD medio ≈ 0 per banda ERB); vincolo "Image Stability"; nessun LFO periodico nelle modalità Natural; detector linkati; repair "Stabilize" | SIG-SAW cromatico → MET-5 std tra note ≤ 1 dB, MET-6 std centroide ≤ 0,05; su rumore stazionario spettro di modulazione dell'ILD ≤ bypass + 1 dB |
| **ST-11** Livello che cambia tra stereo e mono, bias di loudness (Media) | Il rapporto mono/stereo dipende solo da ρ: allargare cambia per forza uno dei due livelli; il guadagno su S alza la loudness stereo | Selettore "Level Reference" (Stereo / Mono / Bilanciato) con compensazione automatica; bypass a loudness allineata; indicatore "Translation Gap" | SIG-PN-M, SIG-MIX, larghezza 0–200% → Ref Stereo ǀΔL_stereoǀ ≤ 0,2 dB; Ref Mono MET-1 ≤ −90 dB; A/B ≤ 0,2 dB |
| **ST-12** Code di riverbero allargate (Media-alta) | Code già quasi non correlate (ρ ≈ 0, −3 dB in mono) spinte verso ρ < 0; riverberi modulati | Larghezza "ambience-aware": separazione diretto/ambiente per coerenza, vincolo ρ_ambiente ≥ 0; controllo separato delle code; "Tail Mono Keep" opzionale | SIG-REV → ρ della coda ≥ 0 per banda; EDC della somma mono: variazione ≤ 1 dB a impostazione neutra, ≤ budget se allargata |
| **ST-13** Abuso di larghezza nel mastering (Alta) | Allargamento a banda larga su tutto (centro, bassi), larghezza su larghezza, bias di loudness, nessun riferimento | Profilo "Master": range prudenti, invarianza mono, Bass Mono e Center Protect attivi, bypass a loudness allineata, confronto per banda con corpus di riferimento | Corpus di master → MET-1 ≤ −90 dB; ǀΔL_stereoǀ ≤ 0,2 dB; ρ per banda ≥ 5° percentile del corpus; ABX/MUSHRA a loudness allineata |
| **ST-14** Preset che funzionano solo su alcune sorgenti (Bassa, indiretta) | Valori assoluti (ms, cents, dB) mentre l'effetto dipende da larghezza in ingresso, spettro, periodicità, tempo, F0 | Preset "a obiettivo" (target percettivi) risolti sull'analisi dell'ingresso, entro vincoli di sicurezza; l'analyzer segnala i target irraggiungibili | Matrice preset × ≥ 30 sorgenti → ≥ 95% entro tutti i vincoli; ǀρ_out − ρ_targetǀ ≤ 0,05; 0 violazioni non segnalate |
| **ST-15** Troppi parametri (Non documentata; ipotesi) | Parametri tecnici interdipendenti e non monotoni dal punto di vista percettivo | Interfaccia a livelli: pagina EASY con macro in unità percettive, pagina avanzata; meter delle conseguenze | Automatico: ogni controllo cambia l'uscita, macro monotone (Spearman ≥ 0,95); usabilità ≥ 5 utenti per round, successo ≥ 80% |
| **ST-16** Sorgenti già troppo larghe (Media) | Larghezza impilata (unison + chorus + riverbero stereo + widener), librerie registrate a piena larghezza | "Width Normalize" verso un target per banda; restringimento + posizionamento combinati; nessuna colorazione | SIG-SUPERSAW, campioni orchestrali → W = target ± 0,5 dB; centroide = posizione ± 0,02; colorazione ERB ≤ 0,5 dB |
| **DB-01** Il doppio suona come un delay o uno slapback (Media) | Offset costante: sopra la soglia d'eco si sente una ripetizione, sotto circa 10 ms un comb; manca la variabilità di una seconda esecuzione | Doubler a "modello di esecuzione": traiettoria temporale casuale, liscia, limitata, ancorata alle consonanti; intonazione e livello indipendenti | SIG-VOX, SIG-DBL → MET-12 lag di massima correlazione non costante, dispersione entro il 5°–95° percentile dei doppi reali; MUSHRA "seconda take vs eco" |
| **DB-02** Chorus indesiderato, phasing tra lead e doppio (Molto alta) | Copia quasi identica + offset piccolo → comb; LFO periodico → comb che spazza con regolarità; take troppo intonate o quantizzate | Traiettorie aperiodiche senza LFO; "Coherence Guard"; consonanti gestite a parte; livello del doppio di default sotto il lead | MET-11, MET-12, MET-15 entro il 5°–95° percentile dei doppi reali; indice di periodicità ≤ 0,3; MUSHRA "chorus" ≤ doppio reale + 10 |
| **DB-03** Modulazione di intonazione evidente, "mal di mare" (Media-bassa) | LFO sinusoidale sul ritardo: deviazione ≈ 1731·2π·f·A cents (A = 2 ms, f = 1 Hz → circa 22 cents, oltre la tolleranza di circa 14) | Traiettorie casuali a pendenza limitata: ǀτ'ǀ ≤ 0,29% (≈ 5 cents) di default, massimo 0,81% (≈ 14 cents); vibrato originale preservato | SIG-VOX → MET-11 std 2–8 cents, ǀdeviazioneǀ ≤ 14 cents nel 99% dei frame, periodicità ≤ 0,3, picco/mediana dello spettro di modulazione ≤ 6 dB |
| **DB-04** Voci metalliche o robotiche (Media) | Artefatti di pitch shifting, tracking errato nelle transizioni rapide o con bassa frequenza nel rilevatore, formanti spostate, quantizzazione dura; ritardi brevissimi con feedback | Micro-variazioni con ritardo variabile (nessun pitch tracking); pitch shift con formanti solo per spostamenti grandi, con fallback nei frame incerti; HPF solo nel rilevatore; vietati ritardi < 5 ms con feedback | SIG-VOX con melismi → MET-16 ǀΔHNRǀ ≤ 1 dB, errori d'ottava ≤ 0,1% dei frame; MET-14 formanti ≤ 7%; MUSHRA "metallico/robotico" |
| **DB-05** Consonanti impastate, sibilanti che "frullano" (Media) | Consonanti brevi a banda larga raddoppiate da offset di decine di ms; due sibilanti sfasate = flutter | "Consonant Lock / Duck": rilevamento delle consonanti; Lock = onset allineati; Duck = doppio attenuato sulle consonanti; de-esser solo sul doppio | MET-12 95° percentile offset consonantici ≤ 5 ms (Lock); MET-13 sibilanti del doppio ≥ 10 dB sotto il lead (Duck); ABX flam non rilevati (p > 0,05) |
| **DB-06** Attacchi raddoppiati, flam (Media) | L'ADT copia ogni transitorio con un offset: 10–50 ms = flam, < 10 ms = click colorato | Doubling consapevole dei transitori: "Shared Attack" (offset → 0 all'onset) o "Soft Attack" (il doppio entra dopo l'onset) | SIG-VOX, SIG-DRUM, chitarra → tasso di doppio attacco ≤ 5% degli onset, contro una baseline ADT a ritardo fisso |
| **DB-07** Fluttuazioni di livello, "phasey a tratti", collasso mono dei doppi (Media) | Quando offset e intonazione coincidono con il lead compaiono notch profondi; in mono i doppi panati riportano il comb | "Coherence Guard": fuori dalle consonanti evita la zona di comb profondo o abbassa il doppio; controllo mono dei doppi | Vocali sostenute → MET-15 ≤ 0,5 dB; tempo in zona critica ≤ 1%; somma mono dei doppi con MET-8 entro la soglia di ST-02 |
| **DB-08** Preset legati a tipo di voce e stile (Bassa) | Valori fissi in ms/cents contro F0, vibrato, respiro, velocità sillabica e stile diversi | Profili di stile in unità percettive con adattamento a tempo, F0 e velocità sillabica | Corpus multi-voce × preset → metriche entro gli intervalli dei doppi reali nel ≥ 90% dei casi; MUSHRA per tipologia di voce |
| **DB-09** CPU e latenza dei doubler "di qualità" (Bassa-media) | Analisi/risintesi con finestre lunghe e look-ahead | Nucleo a ritardo variabile a latenza zero; processi pesanti solo se servono; latenza dichiarata esatta | MET-17 latenza dichiarata = misurata (0 campioni di errore); CPU pubblicata con procedura ripetibile |
| **CX-01** Riproduzione mono reale: streaming, smart speaker, telefono, una sola cuffia, accessibilità, club, auto (Alta, contesto) | Somme L+R con leggi diverse, ascolto di un solo canale, altoparlanti ravvicinati, impianti in parte mono | Translation Monitor con fold-down (L+R)/2, (L+R)·0,707, solo L, solo R, piccolo altoparlante, club; indice di rischio; report | Variazioni previste dal plugin = implementazione di riferimento offline entro 0,1 dB su segnali di test |

---

## 3. Principi tecnici trasversali [INFERENZA]

Questi principi collegano le lamentele a cause misurabili e permettono di ricavare soglie motivate invece di valori arbitrari.

**P1 — Invarianza della somma mono per costruzione.** Con M = (L+R)/2 e S = (L−R)/2, ogni elaborazione che modifica solo S (guadagno, EQ, dinamica sul lato) o che aggiunge a S un segnale derivato S' = D{M} lascia la somma mono identica: (L'+R')/2 = M. Il widening "sicuro" si costruisce così ed è verificabile con un null test (MET-1). Lo stesso principio compare nel brevetto del sintetizzatore stereo di Orban: l'ascoltatore mono sente il segnale originale qualunque sia il filtro usato (T2). Limite: non garantisce il livello stereo (P3), il centro (ST-06), l'assenza di colorazione nei singoli canali (P6) né la stabilità dell'immagine (ST-10).

**P2 — Correlazione e perdita in mono.** Per due canali di uguale potenza P con coefficiente di correlazione ρ: P_mono / P = (1+ρ)/2, quindi perdita = 10·log10((1+ρ)/2).

| ρ | 1 | 0,8 | 0,6 | 0,5 | 0 | −0,5 | −1 |
|---|---|---|---|---|---|---|---|
| Perdita mono (dB) | 0 | −0,46 | −0,97 | −1,25 | −3,01 | −6,02 | −∞ |

Inverso: con un budget di perdita B (dB), ρ_min = 2·10^(−B/10) − 1, cioè B = 0,5 → 0,78; B = 1 → 0,59; B = 2 → 0,26; B = 3 → circa 0. Con potenze diverse: P_mono = (P_L + P_R + 2ρ·√(P_L·P_R)) / 4. Applicato per banda (1/3 d'ottava o ERB), un "budget di perdita mono" scelto dall'utente diventa un vincolo di correlazione non arbitrario. La somma (L+R)·0,707 usata da alcuni dispositivi sposta tutti i valori di +3 dB ma non cambia la perdita relativa.

**P3 — Compromesso inevitabile tra livello stereo e livello mono.** Poiché il rapporto tra livello mono e livello stereo dipende solo da ρ, allargare (ridurre ρ) cambia necessariamente almeno uno dei due. Con guadagno su S la somma mono resta uguale e la loudness stereo sale (nel confronto A/B "più forte" sembra "migliore"); con potenza stereo costante è la somma mono a scendere. Il plugin deve dichiarare quale riferimento mantiene (ST-11).

**P4 — Comb filter da copia ritardata.** x(t) + g·x(t−τ) ha risposta H(f) = 1 + g·e^(−j2πfτ): notch a f_k = (2k+1)/(2τ) (τ = 10 ms → 50, 150, 250 Hz…), escursione picco-notch R = 20·log10((1+g)/(1−g)): g = 1 → infinita; 0,5 → 9,5 dB; 0,25 → 4,4 dB; 0,1 → 1,7 dB. Inverso: g ≤ (10^(R/20) − 1)/(10^(R/20) + 1), quindi R = 1 dB → g ≤ 0,058; R = 3 dB → g ≤ 0,17. Vale per Haas, copie spostate, ADT a ritardo fisso. Se τ varia nel tempo i notch si muovono (flanging/chorus). Un all-pass applicato a un solo canale dà nella somma mono |cos(φ/2)|, con notch dove la fase vale π.

**P5 — Ritardo variabile e intonazione.** y(t) = x(t − τ(t)) scala la frequenza istantanea di (1 − τ'(t)); la deviazione vale circa −1731·τ' cents (1200/ln 2). Con le soglie di Ternström per l'unisono corale (dispersione preferita 0–5 cents, limite di tolleranza circa 14 cents; T8, T9, fonti secondarie) si ottiene ǀτ'ǀ ≤ 0,29% e ≤ 0,81%. Un LFO sinusoidale di ampiezza A e frequenza f ha ǀτ'ǀmax = 2π·f·A: con A = 2 ms e f = 1 Hz sono circa 22 cents (effetto "mal di mare"); per restare entro 5 cents a 1 Hz serve A ≤ 0,46 ms, a 0,05 Hz basta A ≤ 9,2 ms. Derive temporali ampie e lente sono compatibili con un'intonazione naturale, quelle rapide no. Una linea di ritardo variabile basta a simulare il doubling (T1).

**P6 — Granularità della decorrelazione rispetto alle bande uditive.** Con L = M + g·D{M} e R = M − g·D{M}, D a magnitudine piatta e fase φ(f), ciascun canale vale ǀ1 ± g·e^(jφ)ǀ: un ILD che cambia con la frequenza. Se la fase ruota di almeno 2π dentro ogni banda ERB (ERB(f) = 24,7·(4,37·f/1000 + 1) Hz, Glasberg & Moore), l'ILD medio per banda tende a 0 (immagine centrata ma più larga) e la colorazione, lisciata per ERB, si riduce a un offset uniforme di 10·log10(1+g²) dB. Serve un ritardo di gruppo di almeno circa 1/ERB: circa 7,5 ms a 1 kHz, 28 ms a 100 Hz, 2,2 ms a 4 kHz. Conseguenze: (a) i comb complementari a poche bande spostano le singole note (ST-10); (b) i decorrelatori abbastanza densi per i medi spalmano i transitori (ST-05) e in bassa frequenza diventano lunghi e rischiosi (ST-07): servono un percorso separato per i transitori e un bass mono. I decorrelatori a "velvet noise" sono una famiglia efficiente e senza latenza (T6).

**P7 — La larghezza percepita è governata dalla coerenza inter-canale.** Nel modello di Faller e Baumgarte, differenze di livello (ICLD) e di tempo (ICTD) determinano la lateralizzazione, la coerenza (ICC) la larghezza e la diffusione (T5). Kendall collega la decorrelazione alla percezione di immagini diffuse o di sorgenti separate (T7). Un widener "pulito" controlla l'ICC per banda e lascia invariati ICLD e ICTD per banda delle sorgenti centrali (niente deriva).

**P8 — Transitori separati dalla parte stazionaria.** I transitori portano punch e localizzazione; la parte stazionaria porta la sensazione di larghezza. Elaborarle in modo diverso riduce perdita di punch, flam e attacchi doppi.

**P9 — Somma dei bassi consapevole della fase.** Sommare a mono un basso in anti-fase lo cancella. Prima di monoizzare bisogna stimare ritardo e polarità inter-canale (GCC-PHAT) e allineare.

**P10 — Soglie da corpus, non arbitrarie [IPOTESI di metodo].** Dove la letteratura non dà soglie (rapporto S/M in alta frequenza, statistiche di un doppio "naturale"), le soglie si ricavano da corpus di riferimento (master commerciali, doppi reali dello stesso cantante) come intervalli 5°–95° percentile, poi si validano con test d'ascolto (MUSHRA, ITU-R BS.1534).

---

## 4. Banco di prova comune

### 4.1 Segnali
- **SIG-PN-M** rumore rosa mono (L = R), 30 s. **SIG-PN-U** rumore rosa stereo non correlato.
- **SIG-SWEEP** sweep sinusoidale logaritmico 20 Hz–20 kHz (solo per modalità lineari e tempo-invarianti).
- **SIG-IMP** impulsi e click isolati.
- **SIG-SAW** melodia cromatica a dente di sega C2–C6, 500 ms per nota (rivela la larghezza che cambia da nota a nota, ST-10).
- **SIG-SUPERSAW** dente di sega detunato (lo stesso test usato dagli utenti KVR, ST-02).
- **SIG-BASS** sinusoidi 30–120 Hz e basso tipo 808 in tre varianti: mono, anti-fase (R = −L), ITD di 0,5 ms.
- **SIG-DRUM** loop di batteria secca più overhead stereo.
- **SIG-VOX** voci soliste a secco: maschile, femminile, rap, belting, soffiata, consonanti dense, melismi rapidi (per esempio VocalSet e PTDB-TUG, di cui esistono copie locali nel progetto ZYGOTE-TUNE).
- **SIG-REV** impulsi e voce convoluti con risposte stereo (sala, plate, riverbero modulato).
- **SIG-MIX** mix e master di generi diversi con stem (per misurare il centro).
- **SIG-ASYM** segnali sintetici con squilibri noti (per esempio +1,5 dB a sinistra tra 1 e 4 kHz, R ritardato di 0,25 ms, polarità invertita sotto 200 Hz).
- **SIG-DBL** corpus di doppi reali: lo stesso cantante, due o più take della stessa parte (da costruire, vedi sezione 7).

### 4.2 Metriche
- **MET-1** Null della somma mono: residuo RMS di (L'+R')/2 − (L+R)/2, a latenza compensata, relativo al segnale.
- **MET-2** Deviazione spettrale per banda (1/3 d'ottava ed ERB) della somma mono e dei singoli canali rispetto al bypass.
- **MET-3** Loudness ITU-R BS.1770 (integrata e short-term) dello stereo e della somma mono; Translation Gap = L_stereo − L_mono, uscita contro ingresso.
- **MET-4** Correlazione o coerenza per banda su finestre di 400 ms: minimo, 5° percentile, perdita mono prevista (P2).
- **MET-5** Indice di larghezza per banda W = 10·log10(E_S/E_M) e sua variabilità tra note o finestre.
- **MET-6** Indice di panning o ILD per banda ERB (approccio di Avendano e Jot, T3, T4), ITD stimato (GCC-PHAT), varianza nel tempo e spettro di modulazione tra 0,5 e 10 Hz.
- **MET-7** Transitori: crest factor nei 10 ms dopo ogni onset (M e somma mono), rise time 10–90%, energia prima dell'onset (pre-ringing), correlazione nei primi 10 ms.
- **MET-8** Comb: prominenza del picco cepstrale per quefrency tra 0,5 e 40 ms, escursione picco-notch con risoluzione 1/24 d'ottava.
- **MET-9** Rapporto S/M per banda sopra 2 kHz rispetto alla distribuzione di un corpus di riferimento.
- **MET-10** Livello della componente centrale: proiezione ai minimi quadrati dell'uscita sullo stem centrale noto (guadagno effettivo in L, R e mono).
- **MET-11** Intonazione del doppio: F0 (pYIN) di doppio e lead allineati (DTW); deviazione in cents (deviazione standard, 99° percentile), indice di periodicità (massimo dell'autocorrelazione della deviazione tra 0,1 e 2 s), rapporto picco/mediana dello spettro di modulazione (0,1–8 Hz).
- **MET-12** Timing del doppio: offset degli onset consonantici e vocalici; lag di massima correlazione su finestre di 1 s; tasso di doppio attacco (picco secondario ≥ −12 dB entro 8–60 ms dall'onset principale nella funzione di onset della somma).
- **MET-13** Sibilanti: energia 4–10 kHz del doppio nei frame sibilanti rispetto al lead.
- **MET-14** Formanti: F1–F3 (LPC) di doppio e lead sulle vocali allineate, differenza percentuale.
- **MET-15** Fluttuazioni da interferenza: deviazione standard nel tempo di [livello RMS su 50 ms di (lead + doppio) − 10·log10(P_lead + P_doppio)] su vocali sostenute; profondità di modulazione d'ampiezza tra 2 e 20 Hz.
- **MET-16** Artefatti: differenza di HNR nei frame sonori, flatness spettrale nei frame sordi, conteggio degli errori d'ottava (oltre 600 cents).
- **MET-17** Prestazioni: latenza dichiarata contro latenza misurata con impulso; CPU per istanza a 48 kHz con buffer da 64 a 512 campioni.
- **MET-18** Ascolto: MUSHRA (ITU-R BS.1534) per attributi (naturalezza, artificialità, "chorus", metallico, punch, asprezza) con riferimento nascosto; ABX per la rilevabilità.

---

## 5. Schede dettagliate

### A. Imaging, larghezza e Mid/Side

#### ST-01 — Stereo artificiale, "finto", "economico"
**Descrizione.** Il segnale diventa più largo ma non più credibile: l'immagine sembra un effetto applicato, non uno spazio. Spesso si accompagna al collasso mono (ST-03).

**Causa tecnica tipica.** [INFERENZA] Pseudo-stereo ottenuto da una sola sorgente con delay, comb complementari o chorus: le differenze tra i canali non corrispondono a nessuna scena acustica plausibile. ITD di 5–35 ms sono molto oltre l'ITD massimo naturale della testa (circa 0,6–0,7 ms, conoscenza psicoacustica consolidata); l'ILD si alterna in frequenza (P6); le modulazioni periodiche hanno una firma riconoscibile; lo stesso transitorio arriva due volte. [EDITORIALE] Kendall collega la decorrelazione a immagini diffuse o a sorgenti percepite come separate (T7).

**Segnalazioni rappresentative.**
- [UTENTE] escalona (KVR, 28/02/2022): tutti i widener provati gli hanno peggiorato nettamente la musica anche con dosi prudenti, a meno di volere di proposito un effetto un po' strano. (F1)
- [UTENTE] DJ Warmonger (KVR, 05/11/2019): lo stereo finto resta finto e può sgretolarsi in mono. (F4)
- [UTENTE] MogwaiBoy e Synthman2000 (KVR, 04/06/2020): oltre il 50% l'effetto suona innaturale; affidarsi al plugin oltre il 25% circa è una cattiva strada; controllare spesso il mono. (F3)
- [UTENTE] NotIdentity25 (Image-Line, 16/05/2024): la larghezza ottenuta con chorus o widener è "a buon mercato" rispetto a vere varianti del suono tra sinistra e destra. (F22)
- [UTENTE] AGIGA (KVR, 10/02/2026): allargare troppo suona strano e il suono sembra ricadere verso il centro. (F5)
- [UTENTE-indice] Gearspace, forum mastering: un thread si apre definendo l'allargamento un effetto innaturale. (G10)

**Frequenza stimata.** Alta.

**Soluzione per ZYGOTE STEREO.**
- [INFERENZA] Motore "Natural Width" che controlla l'ICC per banda ERB (P7) con decorrelatori a fase densa e magnitudine piatta (P6), sempre nella forma mono-invariante S' = D{M} (P1).
- [INFERENZA] Per la larghezza "di sorgente": early reflections brevi e plausibili (la tecnica del riverbero cortissimo descritta da Mike Senior, E7) invece di ITD fuori scala; ITD sintetici ≤ 0,7 ms nella modalità Natural.
- [IPOTESI] Modalità "Variation": differenze tra i canali ispirate alla pratica descritta su Image-Line (texture, EQ, fase delle modulazioni), realizzate però come componente laterale complementare, così la somma mono non cambia.
- Le modalità vistose (Haas classico, comb) restano disponibili come "Creative" e sono dichiarate come tali (regola 17 della specifica: un effetto vistoso non è automaticamente una buona elaborazione).

**Test oggettivo.**
- Segnali: SIG-PN-M, SIG-VOX, SIG-SAW.
- MET-1 ≤ −90 dB rispetto al segnale in modalità Natural [IPOTESI: margine ampio sopra il rumore numerico in virgola mobile e molto sotto l'udibilità].
- MET-4: ICC per banda = target ± 0,05 [IPOTESI].
- MET-6: ITD stimato ≤ 0,7 ms in tutte le bande.
- MET-18: MUSHRA "naturalezza" non inferiore al riferimento "solo guadagno su S" a parità di larghezza misurata (MET-5) e di loudness (MET-3).

**Note e contro-evidenze.** [UTENTE] Altri utenti trovano strumenti che giudicano puliti: Trancit (KVR, 22/02/2022) su Ozone Imager, Digivolt (21/02/2022) su Leapwing StageOne (F2). Il problema non è allargare in sé, ma il metodo.

#### ST-02 — Phasing e comb filtering
**Descrizione.** Suono vuoto, "phasey", metallico o sfocato, in stereo e soprattutto nella somma mono; peggiora spingendo il controllo.

**Causa tecnica tipica.** [INFERENZA] P4: somma con una copia ritardata o sfasata. Con ritardo variabile i notch si muovono (flanging). Un all-pass su un solo canale produce notch nella somma mono. L'allargamento basato su delay è di fatto un comb filter.

**Segnalazioni rappresentative.**
- [UTENTE] Biome_Digital (KVR, 21/02/2022), su tutti gli altri widener provati tranne due: "mess up mono compatibility and add that awful phasing sound". (F2; unica citazione testuale del documento)
- [UTENTE] Digivolt (KVR, 21/02/2022): Wider di Polyverse diventa molto phasey quando lo si spinge. (F2)
- [UTENTE] Caine123 (KVR, 22/02 e 01/03/2022): su un supersaw detunato uno stereoizer dà un centro phasey e "sfocato" che Ozone Imager non produce. (F1, F2)
- [UTENTE] ATN69 ed ElevateAudio (KVR, 04/06/2020): oltre metà del mix un widener riduce un loop di batteria a un pasticcio sfasato. (F3)
- [UTENTE] yellowmix (KVR, 23/10/2019): l'allargamento basato su delay è in pratica un comb filter. (F4)
- [UTENTE] imrae (KVR, 25/11/2022): spostare nel tempo una copia esatta produce soltanto comb filtering. (F14)
- [UTENTE-indice] Gearspace, thread su un lead a dente di sega che sparisce in mono (nov. 2018): le risposte indicano cancellazione di fase; lo spread fatto con effetti chorus o di fase ha sempre un costo in mono. (G5)
- [EDITORIALE] iZotope (Stewart, 2022): il trucco Haas può creare un comb filtering marcato, anche su altoparlanti vicini tra loro. (E18)

**Frequenza stimata.** Molto alta.

**Soluzione per ZYGOTE STEREO.**
- [INFERENZA] Invarianza della somma mono per costruzione in tutte le modalità "Safe" (P1).
- [INFERENZA] Decorrelatori a magnitudine piatta e fase densa (P6): la colorazione per canale, lisciata per ERB, diventa un offset uniforme di 10·log10(1+g²) dB, compensabile.
- [INFERENZA] Nessuna copia ritardata non variata nelle modalità Safe; i comb restano solo nelle modalità Creative, con misura del ripple (P4).
- [EDITORIALE-indice] Alcuni produttori dichiarano una compatibilità mono totale (Polyverse Wider, V1; Stereoize di Ozone, V2): sono affermazioni verificabili con lo stesso null test, utile anche per i confronti con i concorrenti.

**Test oggettivo.**
- Segnali: SIG-PN-M, SIG-SWEEP (modalità lineari), SIG-SUPERSAW.
- MET-1 ≤ −90 dB [IPOTESI, come ST-01].
- MET-2: deviazione per canale lisciata per ERB, dopo compensazione dell'offset, entro ± 0,5 dB [IPOTESI: metà del JND tipico di livello di 0,5–1 dB, conoscenza psicoacustica].
- MET-8: prominenza cepstrale nella somma mono ≤ bypass + 1 dB; in ciascun canale ≤ bypass + 3 dB [IPOTESI, da tarare con ascolto].

#### ST-03 — Collasso in mono (club, telefono, Bluetooth, auto)
**Descrizione.** Elementi allargati (voci, chitarre, synth, riverberi) perdono livello o spariscono quando il mix viene sommato a mono: casse Bluetooth, smart speaker, alcuni impianti club, autoradio, impostazioni di accessibilità.

**Causa tecnica tipica.** [INFERENZA] P2: componenti a correlazione negativa si cancellano; con ρ = 0 si perdono circa 3 dB, in anti-fase si perde tutto. Fonti tipiche: Haas, crossfeed a polarità invertita, chorus stereo con inversione di fase, riverberi decorrelati spinti, sintetizzatori con uscite "pseudo-stereo".

**Segnalazioni rappresentative.**
- [UTENTE] Ben Laming, lettore di Sound On Sound (risposta di M. Houghton, ago. 2015): chitarre allargate con delay Haas quasi sparite in mono. (E1)
- [UTENTE] Lettore di Sound On Sound (risposta di H. Robjohns, ago. 2012): voce del ritornello quasi inudibile solo in auto, in un brano con widener e doppie tracce panate; differenza descritta come drammatica. (E4)
- [UTENTE] Bjorn_Wadensten (Steinberg, 17/07/2024): assoli di synth registrati in stereo spariscono in mono, per esempio su casse Bluetooth; risolto invertendo e ritardando un canale. (F19)
- [UTENTE] technobuka (KVR, 10–11/05/2020): mix più bassi in mono, colpa dei riverberi che spariscono. (F11)
- [UTENTE] lfm (KVR, 05/08/2023): gli enhancer usano elaborazioni spaziali che reggono male la somma mono. (F6)
- [UTENTE] Lettore di Sound On Sound (H. Robjohns, set. 2004): produttore dance i cui mix perdono impatto in mono, a differenza di alcuni dischi commerciali. (E3)
- [UTENTE-indice] Gearspace: thread su chitarre stereo che spariscono in mono (G7), su elementi del mix che "mezzo spariscono" in mono (G6), su un widening compatibile mono perché molti plugin suonano bene in stereo e crollano in mono (G1).
- [UTENTE] Spotify Community: ascoltatori sordi da un orecchio o con un solo auricolare perdono parti dei brani con panning marcato (F25; vedi CX-01).

**Frequenza stimata.** Molto alta.

**Soluzione per ZYGOTE STEREO.**
- [INFERENZA] Modalità Safe mono-invarianti come default (P1).
- [INFERENZA] "Mono Loss Budget" per le modalità non invarianti: l'utente sceglie B (dB) e il motore impone ρ_b ≥ 2·10^(−B/10) − 1 in ogni banda (P2).
- [INFERENZA] "Mono Rescue" per materiale già problematico (stereo repair): per banda, se ρ < 0, ridurre o ruotare solo la parte anti-fase di S fino a ρ = 0 (o al minimo concesso dal budget), lasciando intatte le bande sane.
- [INFERENZA] "Translation Monitor" con fold-down multipli: (L+R)/2, (L+R)·0,707, solo L, solo R, piccolo altoparlante (banda limitata + mono), club (sub mono sotto il crossover, medi e alti stereo); mappa del rischio per banda e nel tempo.

**Test oggettivo.**
- Segnali: SIG-MIX, SIG-PN-U con componenti anti-fase inserite in bande note, SIG-REV.
- MET-3: ΔL_mono ≤ B, default B = 1 dB [IPOTESI: ordine del JND di livello].
- MET-4: ρ_b ≥ ρ_min in tutte le bande con energia > −40 dB rispetto alla banda più forte [IPOTESI].
- Mono Rescue: le bande sane restano invariate (null per banda ≤ −60 dB) [IPOTESI].
- Translation Monitor: differenze previste = differenze misurate offline entro 0,1 dB.

#### ST-04 — Effetto Haas: collasso mono e colorazione
**Descrizione.** Il ritardo di pochi millisecondi su un canale suona spettacolare in stereo e crolla in mono o su altoparlanti ravvicinati.

**Causa tecnica tipica.** [INFERENZA] P4. [EDITORIALE] La zona Haas va da circa 5 a 35 ms (E1); oltre una soglia che dipende dal materiale (circa 15 ms secondo E2, circa 30 ms secondo E6) si sente un'eco. Con τ = 10 ms i notch della somma mono cadono a 50, 150, 250 Hz e così via.

**Segnalazioni rappresentative.**
- [UTENTE] Ben Laming (E1), vedi ST-03.
- [UTENTE] MogwaiBoy (KVR, 04/06/2020): gli effetti tipo Haas vanno bene come "ear candy" ma il mono ne esce distrutto. (F3)
- [UTENTE] 3ee (KVR, 04/06/2020): un widener gratuito molto diffuso sembra un delay Haas applicato al solo canale laterale, con feedback che cresce insieme al cursore. (F3)
- [UTENTE-indice] Gearspace: MicroShift descritto come un Haas con i canali leggermente intonati in modo diverso; in mono il segnale si indebolisce e i canali "flangiano" tra loro. (G3, G4)
- [EDITORIALE] Sound On Sound (Houghton, 2015): usarlo solo su parti non critiche; l'M/S è intrinsecamente mono-compatibile su materiale stereo (E1). Sound On Sound (Smith, 2012): un ritardo su un lato crea comb filtering significativo nella somma mono (E6).

**Frequenza stimata.** Alta.

**Soluzione per ZYGOTE STEREO.**
- [INFERENZA] "Haas-Safe" in forma complementare M/S: L = M + g·M(t−τ), R = M − g·M(t−τ), quindi somma mono = M esatta; in stereo i due canali hanno comb complementari (attenzione a ST-10).
- [INFERENZA] Ritardi diversi per banda o leggermente variati per non creare un pattern di notch regolare; mai sotto il crossover dei bassi.
- [INFERENZA] "Haas classico" solo nelle modalità Creative, con il ripple della somma mono misurato e mostrato in dB in tempo reale.

**Test oggettivo.**
- Segnali: SIG-IMP, SIG-PN-M, SIG-SAW.
- Haas-Safe: MET-1 ≤ −90 dB.
- Haas classico: ripple misurato (MET-8) = 20·log10((1+g)/(1−g)) ± 0,1 dB (validazione del meter).
- Sotto il crossover: MET-5 invariato (ΔW ≤ 0,1 dB). Stabilità nota per nota: vedi ST-10.

#### ST-05 — Perdita di punch e transitori ammorbiditi
**Descrizione.** Cassa, rullante, attacchi di chitarra e consonanti perdono impatto; la batteria sembra "risucchiata" o più morbida dopo l'allargamento.

**Causa tecnica tipica.** [INFERENZA] Decorrelatori, delay e riverberi spalmano l'energia del transitorio su 10–30 ms (P6) e ne abbassano il crest factor; i transitori arrivano ai due canali in istanti diversi; il centro diventa relativamente più debole; i crossover a fase lineare producono pre-ringing. [EDITORIALE] Secondo iZotope l'M/S su strumenti stereo può spalmare i transitori e alterare le relazioni di fase (E17).

**Segnalazioni rappresentative.**
- [UTENTE] TIMT (KVR, 19/06/2024): la cassa viene "risucchiata" perché c'è troppo stereo: non ha nulla di correlato a cui agganciarsi e il centro fantasma è debole. (F9)
- [UTENTE] Andreya_Autumn (KVR, 19/06/2024): tenere click e punch in mono e mettere lo stereo sotto, con un sidechain veloce. (F9)
- [UTENTE] jamcat (KVR, 13/05/2023): un enhancer sul master ha reso il brano vuoto e peggiore. (F6)
- [UTENTE] ATN69 (KVR, 04/06/2020): un loop di batteria diventa un pasticcio sfasato. (F3)
- [UTENTE-indice] Gearspace: il ritardo introdotto da MicroShift non si sposa con materiale ricco di transitori. (G3)
- [EDITORIALE] Mastering The Mix: rendere tutto largo svuota il mix e toglie punch. (E20)

**Frequenza stimata.** Media.

**Soluzione per ZYGOTE STEREO.**
- [INFERENZA] "Transient Guard" (P8): separazione tra transitori e parte stazionaria (HPSS o rilevatore d'inviluppo per banda); si allarga solo la parte stazionaria, i transitori restano in M o mantengono la relazione L/R originale.
- [IPOTESI] "Punch Width": guadagno di S ridotto per i primi 5–20 ms dopo ogni onset (intervallo da tarare con ascolto).
- [INFERENZA] Crossover a fase minima di default; fase lineare solo su richiesta, con latenza dichiarata.
- [EDITORIALE-indice] Esistono già modalità che dichiarano di preservare i transitori (Stereoize Mode II di Ozone, V2): il problema è riconosciuto anche dai produttori.

**Test oggettivo.**
- Segnali: SIG-DRUM, SIG-IMP, chitarra acustica.
- MET-7: Δcrest factor (M e somma mono) ≤ 0,5 dB [IPOTESI]; Δrise time ≤ 0,5 ms [IPOTESI]; energia oltre 1 ms prima dell'onset ≤ −60 dB rispetto al picco, nulla in fase minima [IPOTESI]; con Transient Guard attivo, correlazione nei primi 10 ms ≥ 0,9 [IPOTESI].
- MET-18: ABX e MUSHRA sull'attributo "punch", a loudness allineata.

#### ST-06 — Centro debole o "buco al centro"
**Descrizione.** Voce solista, cassa, rullante e basso sembrano più lontani o più deboli; il mix appare vuoto in mezzo.

**Causa tecnica tipica.** [INFERENZA] Aumentare S rispetto a M riduce il peso relativo della componente centrale. Il crossfeed a polarità invertita (L' = L − a·R) attenua il centro di 20·log10(1−a) dB. Un EQ M/S che taglia M svuota il centro. [EDITORIALE] Sound On Sound (Thornton, 2010): spingere il crossfeed invertito crea un "buco" al centro; allargare tutto produce un impasto stereo senza immagine chiara (E2).

**Segnalazioni rappresentative.**
- [UTENTE] jamcat (KVR, 13/05/2023): brano reso vuoto da un enhancer sul master. (F6)
- [UTENTE] TIMT (KVR, 19/06/2024): mix senza un centro fantasma solido. (F9)
- [EDITORIALE] Mastering The Mix: è il contrasto a rendere larghi gli elementi larghi; cassa, rullante, basso e voce vanno tenuti come ancore centrali. (E20)

**Frequenza stimata.** Media.

**Soluzione per ZYGOTE STEREO.**
- [INFERENZA] "Center Protect": stima per banda della componente centrale (alta coerenza, indice di panning vicino a 0; T3, T4) e mantenimento del suo livello; la larghezza agisce solo sulle componenti non centrali.
- [IPOTESI] Macro "Focus" per rialzare il centro quando si allarga molto.
- [INFERENZA] Meter "Center Energy Ratio" (energia coerente centrale su energia totale) in ingresso e in uscita.

**Test oggettivo.**
- Segnali: SIG-MIX con stem (voce al centro e pad larghi).
- MET-10: guadagno effettivo dello stem centrale in L, R e mono invariato entro 0,5 dB per larghezza 0–200% [IPOTESI: ordine del JND di livello].
- MET-5: la larghezza richiesta viene raggiunta (W entro ± 0,5 dB dal target).

#### ST-07 — Bassi larghi o instabili
**Descrizione.** Basso e cassa allargati perdono peso o spariscono su sub mono, in club, su vinile; il mix sembra sbilanciato.

**Causa tecnica tipica.** [INFERENZA] Chorus, Haas, decorrelazione o riverbero sotto circa 100–200 Hz producono componenti anti-fase che si cancellano; in bassa frequenza la localizzazione è debole, quindi il guadagno di larghezza è piccolo e il rischio grande; un ILD in bassa frequenza dà una sensazione di squilibrio; sommare a mono un basso già in anti-fase lo cancella (P9).

**Segnalazioni rappresentative.**
- [UTENTE] dark water (KVR, 29/09/2024): il basso si faceva mono per il vinile e per i club con impianti mono; lui lo preferisce mono sotto circa 100 Hz. (F7)
- [UTENTE] mixtur.se (KVR, 29/09/2024): un basso largo rovinerebbe il taglio del vinile. (F7)
- [UTENTE] Uncle E (KVR, 29/09/2024): sotto 80 Hz lo stereo porta solo svantaggi, cioè cancellazioni di fase. (F7)
- [UTENTE] gullfo (KVR, 29/09/2024): bassi sotto 100 Hz panati rendono il mix sbilanciato. (F7)
- [UTENTE] Azbest (KVR, 05/08/2021): un 808 allargato male suona pessimo; da evitare sulle sub; propone di dividere intorno a 200 Hz e allargare solo la parte alta. (F8)
- [UTENTE] Autore del thread sugli 808 (KVR, 29/06/2021): con un imager l'808 suonava senza vita. (F8)
- [UTENTE-indice] Gearspace: basso d'organo con chorus stereo sparito in mono (G8); nel live, sotto circa 120 Hz l'immagine non si traduce (G9).
- [EDITORIALE] Mastering The Mix: le basse frequenze sono dove l'allargamento fa più danni; controllare il contenuto largo sotto 250 Hz. (E21)

**Frequenza stimata.** Alta.

**Soluzione per ZYGOTE STEREO.**
- [INFERENZA] "Bass Mono" consapevole della fase: stima di ritardo e polarità inter-canale in bassa frequenza (GCC-PHAT) e allineamento prima della somma (P9).
- [INFERENZA] Topologia sul solo canale laterale: S_out = S − g·LP(S); con g = 0 la ricostruzione è esatta e la somma mono resta sempre invariata (P1).
- [IPOTESI] Crossover regolabile 40–300 Hz, default 100–120 Hz (consenso dei forum su 80–120 Hz, F7, G9), pendenza selezionabile; modalità "ellittica" (attenuazione parziale di S sotto il crossover) per il vinile.
- [INFERENZA] Meter di correlazione in bassa frequenza e avviso quando ρ_LF < 0.

**Test oggettivo.**
- SIG-BASS anti-fase (R = −L): con allineamento attivo, energia LF della somma mono ≥ media delle energie dei due canali − 1 dB; senza allineamento sarebbe praticamente nulla [IPOTESI sulla soglia].
- SIG-BASS con ITD di 0,5 ms: ritardo stimato entro ± 10 µs.
- Sopra il crossover: null con l'ingresso ≤ −60 dB [IPOTESI].
- MET-4: ρ sotto il crossover ≥ 0,99 a Bass Mono pieno.

**Note e contro-evidenze.** [UTENTE] zerocrossing (KVR, 29/09/2024) contesta l'argomento "energetico" e attribuisce la centralità del basso alla lunghezza d'onda rispetto alla distanza tra le orecchie (F7): la conclusione pratica (basso mono) resta condivisa.

#### ST-08 — Troppa larghezza in alta frequenza
**Descrizione.** Lati brillanti, aspri, "frizzanti"; affaticamento d'ascolto, soprattutto in cuffia.

**Causa tecnica tipica.** [INFERENZA] Il canale S è spesso ricco di alte (riverberi, piatti, decorrelazione); shelving sui lati ed exciter aumentano l'energia proprio dove l'orecchio è più sensibile (circa 2–5 kHz); in cuffia manca il crosstalk acustico e le differenze tra i canali risultano esagerate. [EDITORIALE] iZotope: imager a banda larga e sovra-allargamento causano un affaticamento simile a quello da sovra-compressione (E17).

**Segnalazioni rappresentative.**
- [UTENTE] El°HYM (KVR, 10/02/2026): abbassare un po' i lati quando l'asprezza diventa troppo forte. (F5)
- [UTENTE] AGIGA (KVR, 10/02/2026): allargare poco e solo medio-alti e alti suona più pulito che allargare tutto lo spettro. (F5)
- [UTENTE] kernaudioio (KVR, 04/05/2026): per restringere, tagliare il canale laterale tra circa 1 e 3 kHz. (F12)
- [UTENTE-indice] Nello stesso thread F5, secondo l'indice di ricerca, l'eccesso di larghezza suona strano soprattutto in cuffia.

**Frequenza stimata.** Media-bassa.

**Soluzione per ZYGOTE STEREO.**
- [IPOTESI] Curva di larghezza per frequenza con default ricavato da un corpus di riferimento (P10), non scelto a mano.
- [IPOTESI] "Side Harshness Guard": EQ dinamico sul solo S tra 2 e 8 kHz, attivato quando il rapporto S/M di banda supera il 95° percentile del corpus.
- [INFERENZA] Anteprima d'ascolto cuffia/altoparlanti (crossfeed) nel monitor.

**Test oggettivo.**
- Segnali: SIG-MIX, SIG-PN-U.
- MET-9: nei preset di fabbrica, rapporto S/M per banda sopra 2 kHz entro il 5°–95° percentile del corpus [IPOTESI].
- MET-18: MUSHRA sull'attributo "asprezza", non peggiore del bypass a loudness allineata.

#### ST-09 — Immagine sbilanciata o asimmetrica (stereo repair)
**Descrizione.** Il centro pende da un lato, una take sembra più stretta di un'altra, uno strumento "si sdoppia" o scivola verso un lato.

**Causa tecnica tipica.** [INFERENZA] Squilibri di guadagno per banda, offset temporali tra microfoni o bleed, polarità invertite, contenuto presente in un solo canale, bassi panati, campioni stereo registrati da posizioni diverse. A volte la causa è nella catena d'ascolto, non nel mix.

**Segnalazioni rappresentative.**
- [UTENTE] mbbx5aw2 (Steinberg, 05/09/2015): immagine leggermente storta nella propria stanza; raino (07/09/2015): se invertendo i cavi lo sbilanciamento si inverte, il problema è nella catena. (F21)
- [UTENTE] apan (KVR, 10–14/11/2025): una take suona più stretta dell'altra per interazione di fase tra il microfono della voce e la coppia stereo della chitarra; offset misurati di 18 e 6 campioni; allineare spostava immagine e timbro. (F13)
- [UTENTE] gullfo (KVR, 29/09/2024): bassi panati sbilanciano il mix. (F7)
- [UTENTE] Felix Bartelt (forum VSL): forte spostamento dal centro verso destra; il legato sembra suonato da due violinisti diversi. (F23)
- [UTENTE-indice] Gearspace: forme d'onda di un synth non allineate in fase; una traccia "mono" che suonava solo il canale sinistro. (G6)

**Frequenza stimata.** Media.

**Soluzione per ZYGOTE STEREO.**
- [INFERENZA] Analyzer "Geometria stereo": bilancio L/R per banda, centroide di panning pesato in energia, ritardo inter-canale per banda (GCC-PHAT), rilevamento della polarità (ρ vicino a −1 in bassa frequenza), rilevamento di contenuto in un solo canale e di falso stereo (L = R).
- [INFERENZA] Repair: correzione del bilancio per banda (tilt), rotazione dell'immagine, allineamento con ritardo frazionario, correzione di polarità. Ogni correzione automatica mostra un indice di confidenza e non si applica sotto soglia.
- [INFERENZA] La documentazione deve spiegare quando lo squilibrio è nella stanza o nei cavi (F21) e non va "corretto" nel mix.

**Test oggettivo.**
- Segnale: SIG-ASYM con parametri noti.
- Stime: guadagno ± 0,1 dB; ritardo ± 10 µs (ordine del JND di ITD, conoscenza psicoacustica) [IPOTESI]; polarità rilevata nel 100% dei casi di test.
- Dopo il repair: ǀcentroideǀ ≤ 0,02 su un segnale simmetrico di riferimento [IPOTESI].

#### ST-10 — Movimento stereo innaturale
**Descrizione.** Larghezza o posizione cambiano da nota a nota, l'immagine "ondeggia" o "respira", gli strumenti scivolano.

**Causa tecnica tipica.** [INFERENZA] (a) I comb complementari sono un panning che dipende dalla frequenza: ogni nota mette le sue armoniche su ILD diversi e cambia posizione o larghezza (P6). (b) LFO periodici su delay o pitch (chorus). (c) Dinamica non linkata o compressione M/S, che danno guadagni diversi ai canali nel tempo. (d) Campioni stereo registrati con posizioni diverse per nota. [EDITORIALE] iZotope: con la compressione M/S un elemento panato riceve due curve di riduzione e il suo livello e la sua posizione derivano (E17).

**Segnalazioni rappresentative.**
- [UTENTE] Brandon203113 (KVR, 23/10/2019): con widener a delay compatibili mono, la larghezza cambia drasticamente da una nota all'altra su forme d'onda semplici. (F4)
- [UTENTE] yellowmix (KVR, 23/10/2019): il risultato dipende moltissimo dall'ingresso e i timbri costanti rendono evidente il phasing al variare dell'altezza; suggerisce piuttosto un widener "in frequenza" che sposta bande a sinistra e a destra, togliendo a un lato quello che dà all'altro. (F4)
- [UTENTE] AGIGA (KVR, 10/02/2026): se si esagera il suono sembra ricadere verso il centro. (F5)
- [UTENTE] Felix Bartelt (forum VSL): forte spostamento dal centro verso destra durante il legato. (F23)
- [UTENTE-indice] Gearspace: MicroShift diventa leggermente "warbly" alle impostazioni estreme. (G3)

**Frequenza stimata.** Media.

**Soluzione per ZYGOTE STEREO.**
- [INFERENZA] Decorrelazione a fase densa (ILD medio vicino a 0 per banda ERB, P6) al posto di comb a poche bande.
- [INFERENZA] Vincolo "Image Stability": limite alla varianza dell'indice di panning per banda; nessun LFO periodico sui parametri inter-canale nelle modalità Natural; rilevamento linkato in tutte le sezioni dinamiche.
- [IPOTESI] Repair "Stabilize": smussa le fluttuazioni rapide dell'indice di panning per banda in materiale con immagine instabile.

**Test oggettivo.**
- Segnali: SIG-SAW cromatico C2–C6, SIG-SUPERSAW.
- MET-5: deviazione standard dell'indice di larghezza tra le note ≤ 1 dB [IPOTESI: ordine del JND di ILD].
- MET-6: deviazione standard del centroide di panning tra le note ≤ 0,05 su scala −1…+1 [IPOTESI].
- Su SIG-PN-M stazionario: energia dello spettro di modulazione dell'ILD tra 0,5 e 10 Hz ≤ bypass + 1 dB [IPOTESI].
- Gradini di livello di ± 10 dB su rumore rosa: spostamento del centroide ≤ 0,02.

#### ST-11 — Livello che cambia tra stereo e mono, bias di loudness
**Descrizione.** Il mix è più basso in mono; quando si inserisce il widener sembra "migliore" anche perché è più forte; i confronti A/B sono falsati.

**Causa tecnica tipica.** [INFERENZA] P2 e P3: il rapporto tra livello mono e livello stereo è fissato da ρ, quindi allargare cambia necessariamente almeno uno dei due; il guadagno su S alza la loudness stereo lasciando invariata quella mono. Leggi di pan diverse tra DAW e dispositivi aggiungono variabilità.

**Segnalazioni rappresentative.**
- [UTENTE] technobuka (KVR, 10/05/2020): i mix suonano bene in mono ma un po' più bassi che in stereo. (F11)
- [UTENTE] MogwaiBoy (KVR, 27/05/2020): un panning al 100% perde volume nella somma mono; già al 90% va molto meglio. (F11)
- [EDITORIALE] Production Expert (Goddard, 2022): l'allargamento produce spesso livelli più bassi nella somma mono (E15). Production Expert (2026, contenuto partner): molti strumenti causano spostamenti di timbro o di livello percepito sui dispositivi mono (E16).
- [EDITORIALE] Sound On Sound (Smith, 2012): allargando con il Direction Mixer di Logic serve compensare un calo di livello. (E6)

**Frequenza stimata.** Media.

**Soluzione per ZYGOTE STEREO.**
- [INFERENZA] Selettore "Level Reference": Stereo (loudness stereo costante), Mono (somma mono invariata), Bilanciato (metà della variazione su ciascuno); guadagno calcolato da potenze e correlazione misurate, smussato nel tempo.
- [INFERENZA] Bypass e confronto A/B a loudness allineata (ITU-R BS.1770).
- [INFERENZA] Indicatore "Translation Gap" (L_stereo − L_mono) prima e dopo l'elaborazione.

**Test oggettivo.**
- Segnali: SIG-PN-M, SIG-MIX, sweep della larghezza da 0 a 200%.
- Reference Stereo: ǀΔL_stereoǀ ≤ 0,2 dB [IPOTESI: sotto il JND di livello di 0,5–1 dB, così il confronto non è falsato].
- Reference Mono: MET-1 ≤ −90 dB.
- Bilanciato: ǀΔL_stereo + ΔL_monoǀ ≤ 0,2 dB.
- Confronto A/B: differenza di loudness ≤ 0,2 dB.

#### ST-12 — Code di riverbero allargate
**Descrizione.** Riverberi e delay larghi diventano impastati o spariscono in mono; il mix si svuota sugli altoparlanti mono.

**Causa tecnica tipica.** [INFERENZA] Le code algoritmiche sono già quasi non correlate (ρ vicino a 0, cioè −3 dB in mono); allargarle spinge ρ sotto zero in alcune bande; i riverberi modulati generano fasi variabili nel tempo. [EDITORIALE] Sound On Sound (Robjohns, 2004): alcuni riverberi quasi spariscono in mono perché i canali sono molto decorrelati; conviene ascoltare i ritorni anche in mono (E3).

**Segnalazioni rappresentative.**
- [UTENTE] bite_me (KVR, 29/01/2023): il riverbero diventa impastato e phasey in mono; cerca un riverbero che non sparisca passando in mono; osserva che proprio lo spread larghissimo fa sembrare il mix più grande in auto. (F10)
- [UTENTE] simon.a.billington (KVR, 01/02/2023): gli effetti tipo chorus o flanger dentro i riverberi si traducono male. (F10)
- [UTENTE] technobuka e legendCNCD (KVR, maggio 2020): riverberi che spariscono in mono; restringerli con un'utility. (F11)

**Frequenza stimata.** Media-alta.

**Soluzione per ZYGOTE STEREO.**
- [INFERENZA] Larghezza "ambience-aware": separazione tra suono diretto e ambienza basata sulla coerenza (Avendano e Jot, T11) e vincolo ρ_ambienza ≥ 0 per banda (perdita mono ≤ 3 dB, mai anti-fase).
- [INFERENZA] Controllo separato della larghezza delle code; opzione "Tail Mono Keep" con budget.
- [INFERENZA] Analyzer: correlazione della coda durante il decadimento.

**Test oggettivo.**
- Segnale: SIG-REV (sala, plate, modulato).
- ρ della coda ≥ 0 in tutte le bande con energia > −50 dB [IPOTESI].
- Curva di decadimento dell'energia (EDC) della somma mono: variazione ≤ 1 dB a impostazione neutra e ≤ budget quando si allarga.

**Note e contro-evidenze.** [UTENTE] chagzuki (KVR, 02/02/2023) trova utile un riverbero che sparisce in mono (più chiarezza) e nota che alcuni dispositivi aggiungono un allargamento che enfatizza troppo certi riverberi (F10). Il comportamento deve restare una scelta dell'utente, non un vincolo imposto.

#### ST-13 — Abuso di larghezza nel mastering
**Descrizione.** Widener sul master che allarga tutto: centro svuotato, bassi larghi, mix "staccato" tra sinistra, centro e destra.

**Causa tecnica tipica.** [INFERENZA] L'allargamento a banda larga agisce anche sugli elementi che dovrebbero restare centrali; si aggiunge larghezza a larghezza già presente; il bias di loudness (P3) premia l'eccesso; manca il confronto con riferimenti.

**Segnalazioni rappresentative.**
- [UTENTE] Thread KVR sugli enhancer sul master bus (maggio–agosto 2023): jamcat (brano reso vuoto e peggiore), _al_ (si allarga tutto, comprese parti già curate per ore), lfm (non regge il mono), enroe (un certo tipo di enhancer mai), osiris (la maggior parte dei club riproduce quasi solo in mono). (F6)
- [UTENTE] billinder33 (KVR, 10/02/2026): mai widener tradizionali a delay o fase per il rischio mono; in mastering usa compressione ed EQ M/S. (F5)
- [UTENTE-indice] Gearspace, forum mastering: la larghezza andrebbe decisa nel mix; un altro utente trova invece che un 10–15% separi gli elementi senza innaturalezza; allargare tutto allarga anche basso e cassa. (G10)
- [EDITORIALE] iZotope: alzare troppo S rompe il bilanciamento deciso nel mix; il sovra-allargamento affatica; non si allarga senza un perché. (E17)

**Frequenza stimata.** Alta.

**Soluzione per ZYGOTE STEREO.**
- [INFERENZA] Profilo "Master": range ridotti, invarianza mono, Bass Mono e Center Protect attivi di default, bypass a loudness allineata.
- [IPOTESI] Confronto per banda con un corpus di master di riferimento (correlazione, rapporto S/M) e avvisi quando si esce dal 5°–95° percentile (P10).
- [INFERENZA] L'analyzer segnala la larghezza già presente, per evitare larghezza su larghezza (ST-16).

**Test oggettivo.**
- Segnali: corpus di master di generi diversi, preset Master di fabbrica.
- MET-1 ≤ −90 dB; ǀΔL_stereoǀ ≤ 0,2 dB dopo la compensazione.
- MET-4: ρ per banda ≥ 5° percentile del corpus [IPOTESI].
- MET-18: ABX e MUSHRA a loudness allineata, con il bypass come riferimento nascosto.

#### ST-14 — Preset e impostazioni che funzionano solo su alcune sorgenti
**Descrizione.** Un'impostazione ottima su un pad rovina un lead; un trucco funziona su una traccia e non sull'altra.

**Causa tecnica tipica.** [INFERENZA] I preset memorizzano valori assoluti (ms, cents, dB, Hz) mentre l'effetto dipende da larghezza e correlazione in ingresso, spettro, periodicità (comb contro armoniche), tempo, F0 e stile.

**Segnalazioni rappresentative.**
- [UTENTE] yellowmix (KVR, 23/10/2019): l'allargamento a delay dipende moltissimo dall'ingresso; suoni complessi e mutevoli nascondono il phasing, suoni costanti lo rivelano. (F4)
- [UTENTE] Brandon203113 (KVR, 23/10/2019): stessa impostazione, larghezza diversa per ogni nota. (F4)
- [UTENTE] SparkySpark (KVR, 28/02/2022): apprezza poter stereoizzare per bande definite dall'utente, con bassi mono e registri alti larghi. (F1)
- [UTENTE-indice] Gearspace: il trucco mono→stereo di un doubler funziona su alcune tracce e non su altre. (G2)

**Frequenza stimata.** Bassa (evidenza soprattutto indiretta).

**Soluzione per ZYGOTE STEREO.**
- [IPOTESI] Preset "a obiettivo": salvano target percettivi (ρ per banda, rapporto S/M, budget mono, tightness e dispersione del doubler) e il motore li risolve sull'analisi dell'ingresso, sempre entro i vincoli di sicurezza.
- [INFERENZA] L'analyzer segnala quando un preset non può raggiungere il target senza violare un vincolo.

**Test oggettivo.**
- Matrice preset × almeno 30 sorgenti (voci di vari tipi, pad stereo, batteria, basso, mix completi).
- ≥ 95% delle combinazioni entro tutti i vincoli (budget mono, ρ_LF ≥ 0,9, ǀΔL_stereoǀ ≤ 0,2 dB, nessun clipping) [IPOTESI].
- Errore sul target ǀρ_out − ρ_targetǀ ≤ 0,05 [IPOTESI]; ogni combinazione fuori vincolo è segnalata dall'analyzer (0 casi non segnalati).

#### ST-15 — Troppi parametri
**Descrizione.** Ipotesi: molti controlli tecnici (ms, cents, feedback, LFO, bande) rendono difficile arrivare a un buon risultato e facile arrivare a uno cattivo.

**Evidenza.** Non sono state trovate lamentele dirette e verificabili. Indizi indiretti: [UTENTE] HansP (KVR, 04/06/2020) osserva che la larghezza nasce da un'idea di arrangiamento, non da uno strumento magico (F3); [EDITORIALE] iZotope sconsiglia di allargare senza intenzione (E17); [EDITORIALE-indice] il mercato propone molti widener "a una manopola" presentati come privi di complessità inutile (V3, V4). Da trattare come [IPOTESI].

**Causa tecnica tipica.** [IPOTESI] Parametri di basso livello interdipendenti e non monotoni dal punto di vista percettivo; l'utente non conosce gli intervalli sicuri.

**Frequenza stimata.** Non documentata.

**Soluzione per ZYGOTE STEREO.**
- [IPOTESI] Interfaccia a livelli: pagina EASY con poche macro in unità percettive (Width, Mono Safety, Bass Mono, Center Focus; per il doubler Amount, Tightness, Voices, Spread) e pagina avanzata.
- [INFERENZA] Ogni macro guida un insieme di parametri vincolati e mostra subito le conseguenze (perdita mono, correlazione, loudness).

**Test oggettivo.**
- Automatico: ogni controllo cambia l'uscita in modo misurabile (regola 5 della specifica: nessun pulsante senza funzione); ogni macro è monotona rispetto alla sua metrica percettiva (Spearman ≥ 0,95) [IPOTESI].
- Usabilità: almeno 5 utenti per round con compiti misurabili (per esempio "allarga questo pad con perdita mono ≤ 1 dB"); successo ≥ 80% [IPOTESI].

#### ST-16 — Sorgenti già troppo larghe (larghezza accumulata)
**Descrizione.** Synth, librerie e stem arrivano già larghissimi: non c'è più contrasto, il panning non funziona, serve restringere senza rovinare il suono.

**Causa tecnica tipica.** [INFERENZA] Larghezza impilata (unison + chorus + riverbero stereo + widener); librerie registrate a piena larghezza in sala.

**Segnalazioni rappresentative.**
- [UTENTE] Caine123 (KVR, 25/04/2026): l'analisi del mix suggeriva di restringere i medi e alcuni alti; i suoni erano già larghi. (F12)
- [UTENTE] kernaudioio (KVR, 04/05/2026): il problema è di solito a due strati (chorus su un synth stereo più riverbero stereo); se il centro si assottiglia, si è ristretto troppo. (F12)
- [UTENTE] simon.a.billington (KVR, 14/05/2026): trovare da dove viene l'allargamento e ridurlo; dopo aver ristretto, il panning funziona meglio. (F12)
- [UTENTE] skarvika (KVR, 10/02/2026): restringe i lead multisaw prima del mixer. (F5)
- [UTENTE] jbm (forum VSL): le registrazioni a piena larghezza suonano sempre troppo larghe; restringe e aggiunge un piccolo riverbero a convoluzione. (F23)

**Frequenza stimata.** Media.

**Soluzione per ZYGOTE STEREO.**
- [INFERENZA] "Width Normalize": restringe verso un target per banda invece di attenuare S in modo uniforme.
- [INFERENZA] Restringimento e posizionamento combinati (stereo pan, rotazione) per collocare una sorgente larga senza perderne metà.
- [IPOTESI] Riduzione della decorrelazione prodotta da modulazioni (chorus) tramite estrazione della componente coerente.

**Test oggettivo.**
- Segnali: SIG-SUPERSAW, campioni orchestrali stereo.
- MET-5: W = target ± 0,5 dB [IPOTESI]; centroide = posizione richiesta ± 0,02 [IPOTESI]; colorazione per canale lisciata per ERB ≤ 0,5 dB.

### B. Doubler e Voice Doubler

#### DB-01 — Il doppio suona come un delay o uno slapback
**Descrizione.** Invece di una seconda esecuzione si sente una ripetizione o un'eco della voce.

**Causa tecnica tipica.** [INFERENZA] Offset costante: sopra la soglia d'eco (che dipende dal materiale, circa 15–35 ms secondo E2 ed E6; per ricreare lo slapback dell'ADT a nastro E9 indica 80–120 ms) si percepisce una ripetizione; sotto circa 10 ms un comb o un flanger. Una seconda take reale ha invece asincronie variabili e legate al testo, intonazione e dinamica proprie, respiri propri. [EDITORIALE] Lo slapback usa un ritardo più lungo e fisso, il doubling un ritardo variabile (T1).

**Segnalazioni rappresentative.**
- [EDITORIALE] Computer Music su MusicRadar (14/05/2018), VoxDoubler: con il Timing al minimo il doppio è troppo vicino alla sorgente per convincere; verso il 70% comincia a sembrare un delay. (E11)
- [UTENTE] where02190 e tee boy (KVR, marzo 2007): raddoppiare e ritardare una traccia sono suoni del tutto diversi; il ritardo è un'imitazione. (F17)
- [UTENTE] 8Len8 (citato su KVR, 25/11/2022): gli effetti non emulano il timing casuale di un'esecuzione vera. (F14)
- [UTENTE] Ploki (KVR, 24/11/2022): nulla convince quanto un vero double tracking. (F14)
- [UTENTE-indice] Gearspace: un utente non ha mai trovato un modo convincente di fingere i doppi con delay e chorus. (G15)
- [EDITORIALE] Sound On Sound (Bigwood, 2014): un delay semplice non suona affatto come un vero double tracking (E10). Sonarworks: un delay troppo lungo crea un'eco evidente (E22).

**Frequenza stimata.** Media.

**Soluzione per ZYGOTE STEREO.**
- [INFERENZA] Doubler a "modello di esecuzione": traiettoria temporale τ(t) casuale, liscia e limitata (mai costante), con pendenza vincolata dall'intonazione (P5) e ancorata alle consonanti (DB-05).
- [IPOTESI] Controllo "Tightness" che mappa la dispersione dell'offset da stretta (pop, rap) a larga (rock), con valori tarati su un corpus di doppi reali (SIG-DBL). La letteratura sull'ensemble indica asincronie dell'ordine delle decine di millisecondi (T10, fonte vista solo nell'indice); un doppio pop curato è più stretto.
- [INFERENZA] Contorno di livello e micro-intonazione indipendenti dal lead.

**Test oggettivo.**
- Segnali: SIG-VOX, SIG-DBL.
- MET-12: il lag di massima correlazione su finestre di 1 s non è costante; la sua deviazione standard cade nel 5°–95° percentile misurato sui doppi reali [IPOTESI].
- MET-18: MUSHRA con attributo "seconda take contro eco", con un doppio reale come riferimento nascosto.

#### DB-02 — Chorus indesiderato e phasing tra lead e doppio
**Descrizione.** Il raddoppio suona come un chorus o un flanger: vibrazione, "phasing", effetto vistoso; il cantante sembra un altro.

**Causa tecnica tipica.** [INFERENZA] Copia quasi identica con offset piccolo → comb (P4); un LFO periodico fa spazzare il comb con regolarità (la firma del chorus); take troppo intonate o quantizzate rendono le due voci troppo simili; un doppio con livello vicino a quello del lead produce notch profondi.

**Segnalazioni rappresentative.**
- [UTENTE] hotmitts (KVR, 24–25/11/2022): le demo di Waves e ADT non gli suonavano giuste; vuole evitare effetti phasey tipo chorus; sceglie il doubler che ne ha meno. (F14, F15)
- [UTENTE] metalifuxx (KVR, 28/11/2022): secondo lui suoneranno tutti come un chorus. (F16)
- [UTENTE] Watchful (KVR, 25–26/11/2022): senza uno scarto di intonazione le copie fanno phasing o chorus; il chorus in insert cambia il carattere del cantante. (F14, F16)
- [UTENTE] alexis (Steinberg, 26/05/2015): MicroShift non imita davvero un double tracking; il doppio suona phasy finché non se ne abbassa il fader. (F20)
- [UTENTE] screentan (KVR, marzo 2007): doppio buono in alcuni punti, phasing in altri. (F17)
- [UTENTE-indice] Gearspace: thread su come raddoppiare senza un fastidioso effetto chorus (G11), su come ridurre l'effetto chorus dei doppi (G12), sul phasing di una voce raddoppiata che "fa impazzire" (G13), su come raddoppiare senza problemi di fase (G14); Waves Doubler ispessisce ma non imita due o più voci (G2).

**Frequenza stimata.** Molto alta.

**Soluzione per ZYGOTE STEREO.**
- [INFERENZA] Traiettorie aperiodiche (rumore filtrato con spettro di tipo 1/f, nessun LFO) a pendenza limitata (P5).
- [INFERENZA] "Coherence Guard": evita che offset e intonazione del doppio coincidano a lungo con quelli del lead (zona di comb profondo, vedi DB-07).
- [INFERENZA] Consonanti gestite a parte (DB-05); livello del doppio di default sotto il lead (gli utenti indicano 3–6 dB, F20, G11).
- [IPOTESI] Piccole differenze di timbro "da seconda take" (formanti entro la zona preferita di Ternström, circa 7%; T8, T9) per non creare un cantante diverso.

**Test oggettivo.**
- Segnali: SIG-VOX, SIG-DBL.
- MET-11, MET-12, MET-15: le statistiche del doppio generato (dispersione dell'offset e dell'intonazione, indice di periodicità, fluttuazioni) cadono nel 5°–95° percentile dei doppi reali [IPOTESI].
- Indice di periodicità della traiettoria ≤ 0,3 [IPOTESI].
- MET-18: MUSHRA sull'attributo "chorus", non oltre il doppio reale + 10 punti [IPOTESI].

#### DB-03 — Modulazione di intonazione evidente ("mal di mare")
**Descrizione.** Il doppio oscilla d'intonazione in modo regolare e riconoscibile: vibrato artificiale, "warble", nausea.

**Causa tecnica tipica.** [INFERENZA] P5: un LFO sinusoidale sul ritardo produce una deviazione periodica fino a circa 1731·2π·f·A cents; con A = 2 ms e f = 1 Hz sono circa 22 cents, oltre il limite di tolleranza di circa 14 cents riportato per l'unisono corale (T8, T9).

**Segnalazioni rappresentative.**
- [EDITORIALE] Sonarworks: troppa profondità di modulazione dà il mal di mare; una velocità troppo alta produce una modulazione comica. (E22)
- [UTENTE-indice] Gearspace: MicroShift diventa leggermente "warbly" alle impostazioni estreme. (G3)
- [UTENTE] lukasbrooklyn (Steinberg, 28/05/2015): una leggera FM casuale su ciascun lato evita il phasing evidente quando si somma a mono. (F20)
- [UTENTE] alexis (Steinberg, 26/05/2015): timing e intonazione modulati gli suonano più naturali di un offset fisso. (F20)
- [EDITORIALE] Sound On Sound (Senior, 2008): il widener a pitch shift (prese a 5–20 ms, ± 2–10 cents) è un suono datato da usare con parsimonia. (E7)

**Frequenza stimata.** Media-bassa.

**Soluzione per ZYGOTE STEREO.**
- [INFERENZA] Traiettorie casuali a pendenza limitata: di default ǀτ'ǀ ≤ 0,29% (circa 5 cents, zona "preferita"), massimo 0,81% (circa 14 cents, "tollerabile").
- [INFERENZA] Spettro di modulazione senza picchi; il vibrato originale del cantante si conserva (la variazione si somma, non lo sostituisce).

**Test oggettivo.**
- Segnale: SIG-VOX, incluso vibrato marcato.
- MET-11: deviazione standard della differenza d'intonazione tra 2 e 8 cents nel preset di default [IPOTESI]; ǀdeviazioneǀ ≤ 14 cents nel 99% dei frame sonori; indice di periodicità ≤ 0,3; rapporto picco/mediana dello spettro di modulazione (0,1–8 Hz) ≤ 6 dB [IPOTESI].

#### DB-04 — Voci metalliche o robotiche
**Descrizione.** Il doppio suona sintetico, metallico, "da vocoder", con distorsioni nelle transizioni.

**Causa tecnica tipica.** [INFERENZA] Artefatti di pitch shifting (phasiness del phase vocoder, ronzio della PSOLA con marche di periodo sbagliate); errori di tracking nelle transizioni rapide o con bassa frequenza nel rilevatore; formanti spostate; quantizzazione dura dell'intonazione sul doppio; ritardi brevissimi con feedback, che danno un comb metallico.

**Segnalazioni rappresentative.**
- [UTENTE] moosers (Audiofanzine, 2010): Avox Duo non suona realistico, non lo userebbe in un mix vero, il tracking non è dei migliori. (F26)
- [UTENTE] LNTKLUNATYK (KVR, 20/02/2025): distorsioni e artefatti con iZotope Vocal Doubler e vari Auto-Tune, peggiori con transizioni di nota rapide, anche su acappella scaricate; donkey tugger (23/02/2025): i rilevatori di pitch si confondono con le basse frequenze. (F18)
- [UTENTE] screentan (KVR, marzo 2007): un plugin di pitch shift suonava troppo artificiale. (F17)
- [UTENTE] Woodcrest_Studio e John_Cafarella (Steinberg, 26/05/2015): gli artefatti della correzione si sentono se non sono mascherati dal mix; il doppio suona strano in solo. (F20)
- [UTENTE-indice] Gearspace: un utente lamenta che MicroShift aggiunga un alone di alte che confonde il mix (thread rimasto senza soluzione). (G4)

**Frequenza stimata.** Media.

**Soluzione per ZYGOTE STEREO.**
- [INFERENZA] Le micro-variazioni (fino a circa 15 cents) passano da una linea di ritardo variabile, senza analisi né pitch tracking: nessun artefatto da phase vocoder (P5, T1).
- [INFERENZA] Pitch shifting con formanti preservate solo per spostamenti intenzionali grandi (armonie, ottave), con rilevamento robusto, confidenza di voicing e ritorno a "nessuno spostamento" nei frame incerti.
- [INFERENZA] Filtro passa-alto solo nel ramo di rilevamento, non nell'audio.
- [INFERENZA] Nella modalità doubler sono vietati ritardi sotto 5 ms con feedback.

**Test oggettivo.**
- Segnali: SIG-VOX con melismi rapidi, voci molto acute e molto gravi.
- MET-16: ǀΔHNRǀ ≤ 1 dB [IPOTESI]; errori d'ottava ≤ 0,1% dei frame [IPOTESI].
- MET-14: deviazione delle formanti ≤ 7% (zona preferita di Ternström, T8, T9).
- MET-18: MUSHRA sull'attributo "metallico/robotico".

#### DB-05 — Consonanti impastate e sibilanti che "frullano"
**Descrizione.** T, K, P e S del doppio non coincidono con quelle del lead: consonanti sporche, sibilanti che "sfarfallano".

**Causa tecnica tipica.** [INFERENZA] Le consonanti sono eventi brevi a banda larga: un offset di decine di millisecondi le raddoppia; due sibilanti sovrapposte e sfasate producono uno sfarfallio; il time-stretch le deforma. [INFERENZA] La soglia classica per percepire l'ordine temporale di due eventi è intorno ai 20 ms (Hirsh, 1959; conoscenza pregressa, non verificata in questa sessione).

**Segnalazioni rappresentative.**
- [EDITORIALE] Sound On Sound (White, 2009): con consonanti finali dure il risultato è disordinato se il cantante non è precisissimo; si ammorbidiscono i finali, si tagliano e si allineano le parole. (E9)
- [EDITORIALE] Sound On Sound (Bigwood, 2014): consonanti e finali non allineati rendono il risultato raffazzonato. (E10)
- [EDITORIALE] Computer Music (12/07/2010): l'allineamento elimina il fastidioso sfarfallio di più "s" sovrapposte. (E12)
- [EDITORIALE] Nail The Mix (2025): un timing preciso evita i flam delle consonanti. (E13)
- [EDITORIALE] Production Expert (Krantzberg, 2020): le differenze stanno spesso in una o due parole o sillabe nel mezzo della frase, difficili da isolare. (E14)
- [UTENTE-indice] Gearspace: de-essare o filtrare il doppio finto perché si fonda con il lead. (G15)

**Frequenza stimata.** Media (evidenza soprattutto editoriale).

**Soluzione per ZYGOTE STEREO.**
- [INFERENZA] "Consonant Lock / Duck" con rilevamento delle consonanti (flusso spettrale, rapporto di energia in alta frequenza, zero crossing, assenza di voicing).
- Lock: la traiettoria τ(t) converge a un offset minimo sugli onset consonantici [IPOTESI: entro 5 ms, un quarto della soglia di circa 20 ms].
- Duck: il doppio viene attenuato sulle consonanti con fade brevi (come i fade sui finali di parola descritti in E9 e il de-essing dei doppi).
- [INFERENZA] De-esser dedicato al solo doppio.

**Test oggettivo.**
- Segnale: SIG-VOX ricco di consonanti.
- MET-12: 95° percentile dell'offset sugli onset consonantici ≤ 5 ms in Lock [IPOTESI].
- MET-13: energia sibilante del doppio ≥ 10 dB sotto il lead in Duck [IPOTESI].
- MET-18: ABX, flam non rilevati oltre il caso (p > 0,05).

#### DB-06 — Attacchi raddoppiati e flam
**Descrizione.** Ogni attacco si sente due volte (voce, chitarra, batteria): flam, attacco sbavato.

**Causa tecnica tipica.** [INFERENZA] L'ADT copia ogni transitorio con un offset: tra circa 10 e 50 ms si sente un flam, sotto circa 10 ms un click colorato dal comb.

**Segnalazioni rappresentative.**
- [EDITORIALE] Sound On Sound (White, 2018): il raddoppio artificiale dei transitori affligge la maggior parte dei metodi ADT; il controllo Depth di VoxDoubler aiuta a moderarlo. (E8)
- [EDITORIALE] Nail The Mix (2025): strati non allineati portano a un risultato phasey e pieno di flam. (E13)
- [UTENTE] ATN69 (KVR, 04/06/2020): widener su un loop di batteria, risultato sfasato. (F3)
- [UTENTE-indice] Gearspace: MicroShift non si adatta al materiale ricco di transitori. (G3)

**Frequenza stimata.** Media.

**Soluzione per ZYGOTE STEREO.**
- [INFERENZA] Doubling consapevole dei transitori (P8): modalità "Shared Attack" (offset che tende a 0 all'onset, poi deriva) e "Soft Attack" (il doppio entra con un fade di pochi millisecondi dopo l'onset).
- [INFERENZA] Modalità per sorgenti percussive con rilevamento degli onset per banda.

**Test oggettivo.**
- Segnali: SIG-VOX, SIG-DRUM, chitarra acustica pizzicata.
- MET-12: tasso di doppio attacco ≤ 5% degli onset [IPOTESI], confrontato con un ADT a ritardo fisso come baseline.

#### DB-07 — Fluttuazioni di livello, "phasey a tratti", collasso mono dei doppi
**Descrizione.** Il doppio va bene in alcuni punti e "fa phasing" in altri; livello e timbro pulsano; in mono i doppi panati peggiorano.

**Causa tecnica tipica.** [INFERENZA] Quando offset e intonazione del doppio si avvicinano per qualche istante a quelli del lead compaiono notch profondi che fanno pulsare le armoniche; in mono i doppi panati si risommano al lead e il comb torna intero.

**Segnalazioni rappresentative.**
- [UTENTE] screentan (KVR, marzo 2007): phasing solo a tratti. (F17)
- [UTENTE] alexis (Steinberg, 26/05/2015): suona phasy a meno di abbassare il fader del doppio. (F20)
- [UTENTE] John_Cafarella (Steinberg, 27/05/2015): un doppio reale molto vicino nel tempo aveva un phasing sgradevole; lo ha diviso in frasi, spostato e ritoccato d'intonazione; tiene il doppio 3–6 dB sotto il lead. (F20)
- [UTENTE] lukasbrooklyn (Steinberg, 28/05/2015): FM casuale per evitare il phasing in mono. (F20)
- [UTENTE-indice] Gearspace: con il doppio circa 6 dB sotto si ottiene spessore senza chorus; take intonate in modo troppo rigido possono creare comb. (G11)

**Frequenza stimata.** Media.

**Soluzione per ZYGOTE STEREO.**
- [INFERENZA] "Coherence Guard": misura continua di coerenza e offset tra lead e doppio; se l'offset entra nella zona di comb profondo (sotto circa 8 ms [IPOTESI]) con coerenza alta fuori dalle consonanti, la traiettoria viene deviata oppure il doppio viene abbassato automaticamente (la pratica "abbassa il fader" resa automatica).
- [INFERENZA] Controllo mono dei doppi nel Translation Monitor.

**Test oggettivo.**
- Segnali: vocali sostenute (SIG-VOX), doppi panati L/R.
- MET-15 ≤ 0,5 dB [IPOTESI]; tempo nella zona critica ≤ 1% fuori dalle consonanti [IPOTESI].
- Somma mono dei doppi: MET-8 entro la soglia di ST-02.

#### DB-08 — Preset legati al tipo di voce e allo stile
**Descrizione.** Un preset va bene su una voce maschile e non su una femminile, sul canto e non sul rap, su una strofa e non su un ritornello.

**Causa tecnica tipica.** [INFERENZA] Valori fissi (ms, cents) a fronte di F0, vibrato, respiro, velocità sillabica e stile molto diversi; anche l'idea di "naturale" cambia (ispessimento da studio contro unisono reale).

**Segnalazioni rappresentative.**
- [UTENTE-indice] Gearspace: il trucco mono→stereo funziona su alcune tracce e non su altre. (G2)
- [EDITORIALE-indice] Manuale TC-Helicon VoiceDoubler: i preset per il rap non sono adatti al canto melodico. (M3)
- [EDITORIALE] Computer Music (2018): VoxDoubler convince solo nella zona centrale del controllo Timing. (E11)
- [EDITORIALE] Sonarworks: raddoppiare un'intera strofa può suonare sciatto o datato. (E22)
- [UTENTE] imrae (KVR, 25/11/2022): il classico ispessimento da studio non è il suono reale di più cantanti all'unisono. (F14)

**Frequenza stimata.** Bassa.

**Soluzione per ZYGOTE STEREO.**
- [IPOTESI] Profili di stile in unità percettive (Tightness, dispersione d'intonazione, gestione delle consonanti) con adattamento automatico a tempo, F0 e velocità sillabica misurati.

**Test oggettivo.**
- Corpus multi-voce (maschile, femminile, rap, belting, soffiata; per esempio VocalSet e PTDB-TUG, copie locali in ZYGOTE-TUNE) × preset.
- Metriche di DB-02, DB-03 e DB-05 entro gli intervalli dei doppi reali in almeno il 90% delle combinazioni [IPOTESI]; MUSHRA separato per tipologia di voce.

#### DB-09 — CPU e latenza dei doubler "di qualità"
**Descrizione.** I doubler più convincenti costano molta CPU o hanno latenze alte, scomode in registrazione.

**Causa tecnica tipica.** [INFERENZA] Analisi e risintesi con finestre lunghe e look-ahead.

**Segnalazioni rappresentative.**
- [EDITORIALE] Computer Music (2018): carico di CPU serio per VoxDoubler. (E11)
- [UTENTE] jens (KVR, 26/11/2022): i plugin Sonnox discussi come alternativa hanno una latenza enorme. (F16)

**Frequenza stimata.** Bassa-media.

**Soluzione per ZYGOTE STEREO.**
- [INFERENZA] Nucleo a ritardo variabile, a latenza zero, per le micro-variazioni; elaborazioni pesanti solo quando servono; modalità Live e Quality.
- [INFERENZA] Latenza sempre dichiarata all'host in modo esatto (regola 13 della specifica: non nascondere la latenza).

**Test oggettivo.**
- MET-17: latenza dichiarata = latenza misurata (errore 0 campioni) in tutte le modalità; CPU per istanza misurata e pubblicata su una macchina di riferimento (48 kHz, buffer 64–512), con procedura ripetibile (regola 16).

### C. Contesto d'ascolto

#### CX-01 — La riproduzione mono è reale (streaming, smart speaker, telefono, una sola cuffia, accessibilità, club, auto)
**Descrizione.** Le lamentele su mono e livelli nascono da come si ascolta oggi: molti ascolti avvengono su sistemi mono o quasi mono, oppure con un solo canale.

**Evidenza.**
- [EDITORIALE] Spotify: l'impostazione Mono audio fa riprodurre lo stesso audio ai due lati. (M1)
- [UTENTE] Spotify Community: utenti sordi da un orecchio o con un solo auricolare (lavoro, sicurezza) perdono parti dei brani con panning marcato e chiedono un'opzione mono. (F25)
- [EDITORIALE-indice] Apple: l'opzione Mono Audio di iPhone combina i due canali. (M2)
- [EDITORIALE] iZotope (Wainwright, 2022): gli assistenti domestici a singolo altoparlante (Echo, Google Home) sono ormai comuni. (E19)
- [EDITORIALE] ProSoundWeb (Altrove, 2024): un telefono o un tablet alla distanza d'uso offre un angolo molto inferiore ai 60° di riferimento (ITU-R BS.775), quindi poca stereofonia; in alcune situazioni il mix viene sommato a mono e può suonare sottile o con parti mancanti; il controllo mono conta soprattutto per streaming e broadcast. (E23)
- [EDITORIALE] Sound On Sound (Robjohns, 2005): una parte del pubblico ascolta in mono (FM debole, radio portatili, club, online); il mono su un solo altoparlante mostra il vero bilanciamento dei bassi (E5). Sound On Sound (Thornton, 2010): controllare sempre il mono (E2).
- [UTENTE] Club: osiris (KVR, 10/05/2023) sostiene che la maggior parte dei club riproduce quasi solo in mono (F6); dark water ricorda gli impianti mono per il basso (F7); su DJTechTools (febbraio 2010) le opinioni sono divise: alcuni club sommano a mono dopo il mixer, altri DJ considerano il mono inaccettabile (F24).
- [UTENTE] Auto e Bluetooth: voce che sparisce in auto (E4); synth che spariscono su casse Bluetooth (F19).
- [IPOTESI] I codec a basso bitrate con stereo parametrico potrebbero alterare i contenuti molto decorrelati: non verificato (budget di ricerca esaurito).

**Frequenza stimata.** Alta (come contesto delle lamentele ST-03, ST-04, ST-11, ST-12).

**Implicazioni.** [INFERENZA] Il mono non è un caso limite. Esiste anche l'ascolto a un solo canale (solo L o solo R), che penalizza i contenuti solo laterali o panati al massimo: va simulato a parte.

**Soluzione e test.** Translation Monitor (vedi ST-03) con fold-down (L+R)/2, (L+R)·0,707, solo L, solo R, piccolo altoparlante, club; indice di rischio e report esportabile. Test: per ogni fold-down, la variazione di loudness e di spettro prevista dal plugin coincide entro 0,1 dB con un'implementazione di riferimento offline sugli stessi segnali.

---

## 6. Priorità per ZYGOTE STEREO

| Priorità | Problemi | Motivo | Componente |
|---|---|---|---|
| 1 | ST-02, ST-03, ST-04, CX-01 | Frequenza molto alta, danno grave e misurabile | Architettura mono-invariante, Mono Loss Budget, Translation Monitor |
| 2 | DB-02, DB-07, DB-01 | Lamentele più frequenti sui doubler | Doubler a modello di esecuzione, Coherence Guard |
| 3 | ST-07 | Alta frequenza, danno irreversibile in club e su vinile | Bass Mono consapevole della fase |
| 4 | ST-11, ST-13 | Falsano il giudizio (A/B) e l'uso nel mastering | Level Reference, bypass a loudness allineata, profilo Master |
| 5 | ST-05, ST-06, DB-05, DB-06 | Punch, centro, consonanti: qualità percepita | Transient Guard, Center Protect, Consonant Lock/Duck |
| 6 | ST-12, ST-10 | Riverberi in mono, immagine che si muove | Larghezza ambience-aware, decorrelazione densa, Image Stability |
| 7 | DB-03, DB-04 | Naturalezza del doubler | Ritardo variabile a pendenza limitata, pitch shift con formanti |
| 8 | ST-09, ST-16 | Stereo repair | Analyzer "Geometria stereo" e funzioni di repair |
| 9 | ST-08, ST-14, DB-08 | Evidenza minore o indiretta | Curve da corpus, preset a obiettivo |
| 10 | ST-15, DB-09 | Ipotesi di usabilità, prestazioni | Pagina EASY, nucleo a latenza zero |

---

## 7. Lacune e prossimi passi di ricerca

1. **Reddit non consultato**: se serve, i thread possono essere aperti dal browser dell'utente; vanno anche verificati a mano i thread Gearspace marcati [UTENTE-indice].
2. **Corpus di doppi reali** (stesso cantante, due o più take della stessa parte): è la base per tarare DB-01, DB-02, DB-03 e DB-07 senza valori arbitrari.
3. **Corpus di master di riferimento** con licenza chiara, per le soglie di P10 (ST-08, ST-13).
4. **Fonti primarie**: verificare sui testi originali i valori di Ternström (1993) e Rasch (1979), qui ripresi da fonti secondarie.
5. **Test d'ascolto** (MUSHRA, ABX) per tutte le soglie marcate [IPOTESI].
6. **Codec a basso bitrate**: verificare l'effetto dello stereo parametrico su materiale molto largo.

---

## 8. Fonti

### 8.1 Forum (pagine lette)
- F1 — KVR Audio, "Stereo wideners or EQ?" (feb.–mar. 2022): https://www.kvraudio.com/forum/viewtopic.php?p=8362926
- F2 — KVR Audio, "when would use use such a plugin vs eq the sides with a EQ?" (feb. 2022): https://www.kvraudio.com/forum/viewtopic.php?p=8352672
- F3 — KVR Audio, "need a stereo widener" (giu. 2020): https://www.kvraudio.com/forum/viewtopic.php?p=7791953
- F4 — KVR Audio, "Issue with stereo plugins using delay" (ott.–nov. 2019): https://www.kvraudio.com/forum/viewtopic.php?p=7554433
- F5 — KVR Audio, "Stereo Widener Plugins" (feb. 2026): https://www.kvraudio.com/forum/viewtopic.php?p=9199623
- F6 — KVR Audio, "Stereo Enhancers on MAster BUS? yes/no" (mag.–ago. 2023): https://www.kvraudio.com/forum/viewtopic.php?p=8674368
- F7 — KVR Audio, "Why bass mono?" (set. 2024): https://www.kvraudio.com/forum/viewtopic.php?p=8971434
- F8 — KVR Audio, "Suggestions for widening 808s?" (giu.–ago. 2021): https://www.kvraudio.com/forum/viewtopic.php?p=8158251
- F9 — KVR Audio, "Why does my Kick get sucked in? even with sidechain?" (giu. 2024): https://www.kvraudio.com/forum/viewtopic.php?p=8922585
- F10 — KVR Audio, "Which reverb sounds great in mono?" (gen.–feb. 2023): https://www.kvraudio.com/forum/viewtopic.php?p=8606263
- F11 — KVR Audio, "Differences in volume between stereo and mono - how to compensate them?" (mag. 2020): https://www.kvraudio.com/forum/viewtopic.php?p=7782043
- F12 — KVR Audio, "How do you narrow/un-widen your sounds?" (apr.–mag. 2026): https://www.kvraudio.com/forum/viewtopic.php?p=9236668
- F13 — KVR Audio, "Comping multi-miced singing guitarist, phase etc." (nov. 2025): https://www.kvraudio.com/forum/viewtopic.php?p=9153728
- F14 — KVR Audio, "Double tracking - natural sounding options?", pagina 1 (nov. 2022): https://www.kvraudio.com/forum/viewtopic.php?p=8564224
- F15 — KVR Audio, stesso thread, pagina 2: https://www.kvraudio.com/forum/viewtopic.php?p=8564723
- F16 — KVR Audio, stesso thread, pagina successiva: https://www.kvraudio.com/forum/viewtopic.php?p=8565577
- F17 — KVR Audio, "Double Tracking Sounds Too Phasey In Places" (mar. 2007): https://www.kvraudio.com/forum/viewtopic.php?t=171865
- F18 — KVR Audio, "Vocal causing Artifacts/Disortion when using Vocal Doubler/Auto-Tune" (feb. 2025): https://www.kvraudio.com/forum/viewtopic.php?t=618670
- F19 — Steinberg Forums, "Stereo-recorded sounds from synths disappearing in the soundscape" (lug. 2024): https://forums.steinberg.net/t/stereo-recorded-sounds-from-synths-disappearing-in-the-soundscape/923588
- F20 — Steinberg Forums, "How are you guys doubling, when not able to actually sing it" (mag. 2015): https://forums.steinberg.net/t/how-are-you-guys-doubling-when-not-able-to-actually-sing-it/59660
- F21 — Steinberg Forums, "Wonky stereo image" (set. 2015): https://forums.steinberg.net/t/wonky-stereo-image/63562
- F22 — Image-Line Forum, "Creating stereo width using things like choruses is so cheap…" (mag. 2024): https://forum.image-line.com/viewtopic.php?p=1946870
- F23 — Vienna Symphonic Library Forum (thread su immagine stereo e larghezza dei campioni): https://forum.vsl.co.at/post/123657
- F24 — DJTechTools Forum, "Do you run everything in the club mono or stereo?" (feb. 2010): https://forum.djtechtools.com/t/do-you-run-everything-in-the-club-mono-or-stereo/9059
- F25 — Spotify Community, "Mono option for hearing impaired": https://community.spotify.com/t5/Implemented-Ideas/All-Platforms-Other-Mono-option-for-hearing-impaired/idc-p/1222162/highlight/true
- F26 — Audiofanzine, recensioni utenti di Antares Avox Duo: https://en.audiofanzine.com/pitch-shifter-time-stretcher/antares-audio-technology/avox-duo/user_reviews/

### 8.2 Gearspace (solo indice di ricerca: pagine non leggibili, HTTP 403)
- G1 — "Mono compatible widening possible?": https://gearspace.com/threads/mono-compatible-widening-possible.1080413/
- G2 — "HELP with Waves Doubler!": https://gearspace.com/board/so-much-gear-so-little-time/429385-help-waves-doubler.html
- G3 — "Soundtoys Microshift.": https://gearspace.com/board/music-computers/907943-soundtoys-microshift.html
- G4 — "SoundToys Microshift. Why it ruins the mix?": https://gearspace.com/threads/soundtoys-microshift-why-it-ruins-the-mix.1156682/
- G5 — "Saw lead fades away in mono": https://gearspace.com/board/audio-student-engineering-production-question-zone/1238916-saw-lead-fades-away-mono.html
- G6 — "Mix elements half disappear in MONO. Need help troubleshooting.": https://gearspace.com/board/so-much-gear-so-little-time/1137281-mix-elements-half-disappear-mono-need-help-troubleshooting.html
- G7 — "Stereo guitars dissapear in mono": https://gearspace.com/threads/stereo-guitars-dissapear-in-mono.1174490/
- G8 — "Stereo bass. Do you give a damn?": https://gearspace.com/board/electronic-music-instruments-and-electronic-music-production/1006053-stereo-bass-do-you-give-damn.html
- G9 — "Stereo Bass?": https://gearspace.com/threads/stereo-bass.852920/
- G10 — "Stereo width in mastering: best techniques?": https://gearspace.com/threads/stereo-width-in-mastering-best-techniques.818586/
- G11 — "How do you double track vocals without getting an annoying chorus effect?": https://gearspace.com/board/so-much-gear-so-little-time/1172177-how-do-you-double-track-vocals-without-getting-annoying-chorus-effect.html
- G12 — "Doubled Vocals - reducing that chorus effect": https://gearspace.com/threads/doubled-vocals-reducing-that-chorus-effect.862387/
- G13 — "How to deal with phasing with double tracked voice? Loosing my mind.": https://gearspace.com/board/so-much-gear-so-little-time/1286504-how-deal-phasing-double-tracked-voice-loosing-my-mind.html
- G14 — "Doubling Vocals without Phase issues": https://gearspace.com/board/audio-student-engineering-production-question-zone/1010070-doubling-vocals-without-phase-issues.html
- G15 — "\"faking\" a double on a lead vocal": https://gearspace.com/board/so-much-gear-so-little-time/744972-quot-faking-quot-double-lead-vocal.html

### 8.3 Articoli, Q&A e recensioni (lette)
- E1 — Sound On Sound, M. Houghton, "Q. Can Haas delays be mono compatible?" (2015): https://www.soundonsound.com/sound-advice/q-can-haas-delays-be-mono-compatible
- E2 — Sound On Sound, M. Thornton, "Classic Stereo Widening" (2010): https://www.soundonsound.com/techniques/classic-stereo-widening
- E3 — Sound On Sound, H. Robjohns, "Q. Why don't my mixes sound big in mono?" (2004): https://www.soundonsound.com/sound-advice/q-why-dont-my-mixes-sound-big-mono
- E4 — Sound On Sound, H. Robjohns, "Q. Why aren't my vocals audible in the car?" (2012): https://www.soundonsound.com/sound-advice/q-why-arent-my-vocals-audible-car
- E5 — Sound On Sound, H. Robjohns, "Q. What is the difference between mono with one speaker and mono with two?" (2005): https://www.soundonsound.com/sound-advice/q-what-difference-between-mono-one-speaker-and-mono-two
- E6 — Sound On Sound, G. Smith, "Middle Management" (2012): https://www.soundonsound.com/techniques/middle-management
- E7 — Sound On Sound, M. Senior, "Q. How can I achieve a wider vocal sound?" (2008): https://www.soundonsound.com/sound-advice/q-how-can-i-achieve-wider-vocal-sound
- E8 — Sound On Sound, P. White, recensione Sonnox VoxDoubler (2018): https://www.soundonsound.com/reviews/sonnox-voxdoubler
- E9 — Sound On Sound, P. White, "Double-tracking Vocals" (2009): https://www.soundonsound.com/techniques/double-tracking-vocals
- E10 — Sound On Sound, R. Bigwood, "Easy D-T" (2014): https://www.soundonsound.com/techniques/easy-d-t
- E11 — MusicRadar / Computer Music, recensione Sonnox VoxDoubler (2018): https://musicradar.com/reviews/sonnox-voxdoubler
- E12 — MusicRadar / Computer Music, recensione Synchro Arts VocALign Project 3 (2010): https://www.musicradar.com/reviews/tech/synchro-arts-vocalign-project-3-261734
- E13 — Nail The Mix, "How to time align vocals with Elastic Audio in Pro Tools" (2025): https://nailthemix.com/how-to-time-align-vocals-with-elastic-audio-in-pro-tools
- E14 — Production Expert, E. Krantzberg, "Tighten doubled vocals with Synchro Arts VocAlign Project" (2020): https://www.production-expert.com/production-expert-1/tighten-doubled-vocals-with-synchro-arts-vocalign-project
- E15 — Production Expert, L. Goddard, "If you think stereo widening breaks mono, read this" (2022): https://www.production-expert.com/production-expert-1/if-you-think-stereo-widening-breaks-mono-read-this
- E16 — Production Expert, L. Goddard, recensione Zynaptiq WIDE (2026, contenuto partner): https://www.production-expert.com/production-expert-1/zynaptiq-wide-review-we-check-out-width-that-works
- E17 — iZotope, "8 common mistakes in mid/side mixing": https://www.izotope.com/en/learn/8-common-mistakes-in-mid-side-mixing
- E18 — iZotope, I. Stewart, "What is the Haas effect and how to use it" (2022): https://www.izotope.com/en/learn/what-is-the-haas-effect
- E19 — iZotope, C. Wainwright, "Mono vs. stereo in audio mixing" (2022): https://www.izotope.com/en/learn/mono-vs-stereo
- E20 — Mastering The Mix, "3 awful width mistakes and how to avoid them": https://www.masteringthemix.com/blogs/learn/3-awful-width-mistakes-and-how-to-avoid-them
- E21 — Mastering The Mix, "How to dial in perfect stereo width when mastering": https://www.masteringthemix.com/blogs/learn/how-to-dial-in-perfect-stereo-width-when-mastering
- E22 — Sonarworks, "Vocal doubling tips and secrets": https://www.sonarworks.com/blog/learn/vocal-doubling-tips-and-secrets
- E23 — ProSoundWeb, J. Altrove, "Ask Jonah: at what point does it become stereo?" (2024): https://www.prosoundweb.com/ask-jonah-at-what-point-does-it-become-stereo/

### 8.4 Supporto, manuali e pagine di prodotto
- M1 — Spotify Community, FAQ "Update your Accessibility settings" (letta): https://community.spotify.com/t5/FAQs/Update-your-Accessibility-settings/ta-p/5497737
- M2 — Apple, iPhone User Guide, "Volume balance and Mono Audio" (solo indice): https://support.apple.com/guide/iphone/volume-balance-and-mono-audio-iph3e2e2cdc/12.0/ios
- M3 — TC-Helicon VoiceDoubler, addendum al manuale (solo indice): https://manualmachine.com/tchelicon/voicedoubleraddendum/1803718-user-manual
- V1 — Polyverse, pagina di Wider (dichiarazione del produttore, solo indice): https://polyversemusic.com/products/wider
- V2 — iZotope, documentazione Ozone 9 Imager (Stereoize, solo indice): https://s3.amazonaws.com/izotopedownloads/docs/ozone9/en/imager/index.html
- V3 — KVR, scheda "Width Knob" di Boz Digital Labs (solo indice): https://www.kvraudio.com/product/width-knob-by-boz-digital-labs
- V4 — KVR, scheda "Spread" di Swivel Audio (solo indice): https://www.kvraudio.com/product/spread-by-dj-swivel

### 8.5 Letteratura tecnica
- T1 — J. O. Smith III, "Doubling and Slap-Back", Physical Audio Signal Processing, CCRMA (letta): https://ccrma.stanford.edu/~jos/pasp/Doubling_Slap_Back.html
- T2 — R. A. Orban, brevetto US3670106A "Stereo synthesizer" (letto): https://patents.google.com/patent/US3670106A/en
- T3 — C. Avendano, J.-M. Jot, "A Frequency-Domain Approach to Multichannel Upmix", JAES 52(7/8), 2004 (solo indice): https://www.aes.org/e-lib/browse.cfm?elib=13016
- T4 — C. Avendano, articolo sull'indice di panning (2003, solo indice): https://www.ee.columbia.edu/~dpwe/papers/Aven03-unmix.pdf
- T5 — C. Faller, tesi di dottorato EPFL (ICC e larghezza dell'immagine, solo indice): https://infoscience.epfl.ch/record/33532/files/EPFL_TH3062.pdf
- T6 — B. Alary, A. Politis, V. Välimäki, "Velvet Noise Decorrelator", DAFx 2017 (solo indice): https://dafx.de/paper-archive/details/QFIYNG5NjGx5Nsrw_3s-GA
- T7 — G. Kendall, "The Decorrelation of Audio Signals and Its Impact on Spatial Imagery", Computer Music Journal 19(4), 1995 (scheda bibliografica, solo indice): https://katalog.lib.cas.cz/KNAV/EdsRecord/edsjsr,edsjsr.10.2307.3680992
- T8 — S. Ternström, "Perceptual evaluations of voice scatter in unison choir sounds", Journal of Voice, 1993 (scheda, solo indice): https://data.zhenzhi.com/details/1/1006358988
- T9 — Rassegna sulla acustica corale che riporta i valori di Ternström (fonte secondaria, solo indice): https://typeset.io/pdf/choir-acoustics-an-overview-of-scientific-research-published-2em0kyqmrt.pdf
- T10 — R. Rasch, "Synchronisatie bij ensemblespel" (TNO, solo indice): https://publications.tno.nl/publication/34637177/fvRTQS/rasch1979synchronisatie.pdf
- T11 — C. Avendano, J.-M. Jot, "Frequency Domain Techniques for Stereo to Multichannel Upmix", conferenza AES 2002 (coerenza e ambienza, solo indice): https://www.aes.org/e-lib/browse.cfm?elib=11131

### 8.6 Riferimenti senza URL (normativi o conoscenza pregressa, non consultati in questa sessione)
- ITU-R BS.1770 (misura della loudness); ITU-R BS.1534 (MUSHRA); ITU-R BS.775 (citata in E23 per i 60° tra gli altoparlanti).
- B. R. Glasberg, B. C. J. Moore (1990), formula ERB.
- I. J. Hirsh (1959), soglia di percezione dell'ordine temporale (circa 20 ms).
- C. Knapp, G. Carter (1976), GCC-PHAT; M. Mauch, S. Dixon (2014), pYIN; D. Fitzgerald (2010), separazione armonico/percussiva (HPSS).
- Valori psicoacustici di riferimento usati come ordine di grandezza: JND di livello 0,5–1 dB, JND di ITD circa 10–20 µs, ITD massimo naturale circa 0,6–0,7 ms.
