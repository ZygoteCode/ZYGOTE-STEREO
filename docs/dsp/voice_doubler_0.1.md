# ZYGOTE VOICE DOUBLER, motore 0.1

> Il motore della versione 0.1, conservato bit per bit: le sessioni e i preset salvati con la 0.1 si aprono con questo
> motore. Quello attuale è descritto in [`voice_doubler.md`](voice_doubler.md). `VocalAnalyzer` (sezione 1) è comune
> ai due. Unica differenza dalla 0.1: riacceso durante l'ascolto, il modulo riparte da una linea di ritardo vuota (prima
> si sentiva un click), e Tone e HPF scivolano invece di scattare.

Codice: [`Source/DSP/VoiceDoubler/VoiceDoubler.h`](../../Source/DSP/VoiceDoubler/VoiceDoubler.h),
[`VoiceDoubler.cpp`](../../Source/DSP/VoiceDoubler/VoiceDoubler.cpp); la voce a ritardo variabile è `DoubleVoice`,
descritta in [`doubler.md`](doubler.md). Convenzioni matematiche:
[`docs/mathematics/CONVENTIONS.md`](../mathematics/CONVENTIONS.md).

## Scopo

Generare da una sola take vocale da 1 a 8 esecuzioni secondarie plausibili: ognuna con un proprio ritardo, una
propria intonazione, un proprio livello e un proprio timbro, che cambiano a ogni frase (durante le pause) e, per
l'altezza, a ogni sillaba cantata. Un'analisi vocale causale indica dove variare l'altezza (suono sonoro), dove le
copie farebbero "flam" (consonanti) e dove un cambio non si sente (pause). Tutto è deterministico per seme. Fraseggio,
respiri e testo restano quelli della take originale.

## Posizione nel flusso

Come il doubler, riceve una coppia `(l, r)` e **aggiunge** le copie all'uscita; la coppia che riceve dipende dalla
topologia ([`engine.md`](engine.md)). È eseguito solo mentre è acceso o mentre il suo livello sta scendendo a zero.

## Flusso del segnale

```
(l + r)/2 ─┬─ analisi vocale: voiced, consonant, breath, pausa, indice di frase, indice di sillaba
           └─ HPF ─ tono ─ shelf consonanti (3 kHz) ─ × guadagno sorgente ─ linea di ritardo (250 ms)
linea ─ voce 1 … N (DoubleVoice: ritardo per frase; altezza per frase + per nota + deriva sul sonoro)
      ─ timbro per voce (shelf 2 kHz) ─ livello ─ pan a potenza costante ─ Σ · mix · √2 → aggiunto all'uscita
```

## 1. Analisi vocale (`VocalAnalyzer`)

Sul fold-down `x = (l + r)/2`:

```
corpo = passa-banda SVF normalizzato a 700 Hz, Q 0,6        (prime formanti, sonorità)
alto  = passa-alto SVF a 4 kHz, Q 1/√2                      (fricative, sibilanti, esplosioni)
eBody, eHigh, eAll: potenze con filtro a un polo di 5 ms
ogni 32 campioni (dB):
  floor  = minimo istantaneo, risale con costante 2 s, mai sotto −100 dB
  above  = livello − floor
  voiced    = S(body − high; 0, 10)·S(above; 12, 20)
  consonant = S(high − body; −6, 4)·S(above; 8, 16)
  phraseDb  = media a un polo di 1 s del livello, aggiornata solo con voiced > 0,5
  breath    = (1 − voiced)·(1 − consonant)·S(above; 4, 10)·S(phraseDb − livello; 12, 18)
  pausa     = above < 12 dB                     (soglia della ricerca, doubling_science §4.4)
  fine frase: pausa ininterrotta ≥ 120 ms dopo una frase aperta → indice di frase + 1
  sillaba:  stato sonoro con isteresi (entra con voiced > 0,6, esce con voiced < 0,3);
            un attacco sonoro dopo almeno 30 ms senza sonorità → indice di sillaba + 1
```

`S(x; a, b)` è `smoothstep(x, a, b)`. Sono probabilità in [0, 1], non una trascrizione fonetica. Telemetria:
`vocalVoiced`, `vocalConsonant`, `vocalBreath`, `vocalPhrase`.

## 2. Sorgente delle copie

```
src = HP(x)                                     SVF di Butterworth, Voice Doubler HPF (20–1000 Hz)
tono = clamp(Voice Doubler Tone + tono dello stile, −1, 1)
se tono ≠ 0: high shelf 2,5 kHz (+6·tono dB) ∘ low shelf 900 Hz (−3·tono dB)     RBJ, pendenza 0,6
shelf consonanti: high shelf 3 kHz (pendenza 0,7), guadagno −18·Consonants·consonant dB,
                  inseguito con attacco 2 ms (verso valori più negativi) e rilascio 40 ms;
                  coefficienti aggiornati a passi di 0,5 dB, escluso sotto 0,25 dB
guadagno sorgente → 10^((−6·Consonants·consonant − 20·Breaths·breath)/20), filtro a un polo di 20 ms
linea ← src·guadagno sorgente                   (capacità 250 ms più 64 campioni)
```

Le consonanti perdono nelle copie fino a 18 dB sopra 3 kHz e fino a 6 dB a banda larga; i respiri fino a 20 dB.
La voce originale non viene toccata.

## 3. Variazione per frase

Per ogni voce `v` (0…7) si estraggono quattro numeri uniformi `u1…u4` in [−1, 1) da
`Rng(mixSeed(seed, v, indice + 100))`, con `indice` = indice di frase se `Phrase Aware` è acceso, altrimenti 0.
Con il profilo dello stile (sezione 6):

```
baseMs_v = base + spread·k_v,      k = (−0,5, 0,5, −1, 1, −0,25, 0,75, −0,75, 0,25)
t_v      = baseMs_v + timingVar·(2·Timing)·u1;  se t_v < 10 ms → t_v = 20 ms − t_v   ritardo (≥ 10 ms, riflesso)
c_v      = s_v·detune + pitchVar·(2·Pitch)·u2,   s_v = −1 per v pari, +1 per v dispari
g_v      = level − 1 dB·floor(v/2) + levelVar·u3                              livello (dB)
timbro_v = timbre·(2·Timbre)·u4                                               shelf a 2 kHz, pendenza 0,7
```

Transizioni: il ritardo segue una rampa di 100 ms che **avanza solo durante le pause** (fuori dalle pause resta
fermo); altezza e livello seguono rampe di 200 ms ovunque; lo shelf di timbro cambia subito. Con `Phrase Aware`
acceso la nuova variazione viene estratta appena la frase finisce, cioè durante la pausa. Una nuova estrazione avviene
anche quando cambiano stile, seme, `Timing`, `Pitch`, `Timbre` o `Phrase Aware`. Al reset la frase 0 è applicata
senza rampe.

## 4. Variazione per nota

A ogni nuovo indice di sillaba (indipendentemente da `Phrase Aware`) ogni voce estrae un nuovo scarto d'altezza
`c_nota,v = 0,7·pitchVar·2·Notes·u`, con `u` uniforme in [−1, 1) da `Rng(mixSeed(seed, v, sillaba + 1000003))`,
raggiunto con una rampa di 40 ms all'attacco della sillaba (dove l'attacco lo maschera, commento del codice). Una
nuova estrazione avviene anche quando cambia `Notes` o nei casi della sezione 3.

## 5. Altezza istantanea e voci

```
cents_v(n) = clamp(c_v + c_nota,v + drift·(2·Pitch)·voiced(n)·D_v(n), −50, +50)     D_v = SmoothRandom a 0,4 Hz (seme mixSeed(seed, v, 7))
base       = t_v·fs/1000
W          = clamp(2·(base − 0,001·fs), 0,004·fs, 0,040·fs)        finestra di giunzione (4–40 ms)
ritardo    = max(base, W/2 + 0,001·fs)                             nessun termine di modulazione
y_v        = DoubleVoice(linea, ritardo, ρ = 2^(cents_v/1200), W, pausa)
y_v        ← shelf di timbro (se timbro_v ≠ 0)
uscita    += mix·√2·Σ_v y_v·10^(g_v/20)·equalPowerPan(p_v·Spread·spread_stile)
p          = (−1, 1, −0,6, 0,6, −0,85, 0,85, −0,3, 0,3)
```

La deriva lenta dell'altezza è scalata dalla probabilità di sonorità: consonanti e respiri non ricevono movimento
d'altezza; lo scarto per frase, quello per nota e il detune statico restano invece applicati. Le giunzioni di
`DoubleVoice` sono anticipate durante le pause ([`doubler.md`](doubler.md)). Le voci oltre `Voices` non vengono lette,
ma le loro rampe avanzano.

## 6. Profili di stile

Valori della tabella `kStyles` (`VoiceDoubler.cpp`). Tempi in ms, altezze in cents, livelli in dB. Le ultime due
colonne sono l'escursione d'altezza massima teorica `detune + 1,7·pitchVar + drift` con `Pitch` e `Notes` al 50 %
(default) e `detune + 3,4·pitchVar + 2·drift` con entrambi al 100 % (derivazione dalle formule delle sezioni 3–5); l'altezza istantanea è comunque limitata a ±50 cents.

| Stile | base | spread | timingVar | pitchVar | drift | detune | level | levelVar | tone | timbre | max cents (50 %) | max cents (100 %) |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Tight Double | 12 | 4 | 6 | 6 | 3 | 0 | −2 | 0,5 | 0 | 1 | 13,2 | 26,4 |
| Natural Double (default) | 22 | 8 | 15 | 9 | 4 | 0 | −1 | 1 | 0 | 1,5 | 19,3 | 38,6 |
| Wide Double | 25 | 10 | 15 | 10 | 5 | 0 | −1 | 1 | 0,1 | 1,5 | 22,0 | 44,0 |
| Intimate Double | 15 | 5 | 8 | 5 | 3 | 0 | −6 | 0,5 | −0,3 | 1 | 11,5 | 23,0 |
| Soft Backing Vocal | 30 | 12 | 20 | 8 | 5 | 0 | −8 | 1 | −0,4 | 2 | 18,6 | 37,2 |
| Pop Double | 18 | 6 | 10 | 7 | 3 | 6 | −2 | 0,5 | 0,1 | 1 | 20,9 | 35,8 |
| Rock Double | 28 | 10 | 18 | 12 | 6 | 0 | 0 | 1,5 | 0 | 2 | 26,4 | 50 (limite) |
| Thick Vocal | 16 | 6 | 8 | 6 | 4 | 9 | −3 | 0,5 | 0 | 1 | 23,2 | 37,4 |
| Choir-Like | 30 | 20 | 25 | 15 | 8 | 0 | −6 | 2 | −0,1 | 2,5 | 33,5 | 50 (limite) |
| Subtle Ensemble | 20 | 8 | 10 | 6 | 3 | 5 | −8 | 0,5 | 0 | 1 | 18,2 | 31,4 |
| Aggressive Ensemble | 15 | 10 | 12 | 12 | 6 | 15 | −3 | 1,5 | 0,2 | 2 | 41,4 | 50 (limite) |
| Cinematic Vocal | 40 | 20 | 30 | 10 | 6 | 8 | −6 | 1,5 | 0,2 | 2 | 31,0 | 50 (limite) |
| Stereo Vocal Layer | 13 | 3 | 4 | 4 | 2 | 4 | −3 | 0,5 | 0 | 0,5 | 12,8 | 21,6 |
| Artificial Double Tracking | 25 | 5 | 6 | 3 | 8 | 0 | −2 | 0,5 | 0 | 0,5 | 13,1 | 26,2 |
| Creative Pitch Double | 18 | 6 | 8 | 0 | 2 | 25 | −4 | 0,5 | 0 | 1 | 27,0 | 29,0 |

Il campo `spread` del profilo (allargamento del pan dello stile: *Intimate Double* 0,5, *Wide Double* 1) è
moltiplicato per il controllo `Spread`: al 100 % le copie hanno la larghezza dello stile. Il passa-alto viene solo dal
parametro `Voice Doubler HPF`.

Ritardo minimo: 10 ms per ogni stile e ogni voce. Un valore estratto sotto 10 ms viene riflesso sopra il limite
(`20 − t`), così le voci non si accumulano sullo stesso ritardo: sotto i 10 ms una copia suona come un filtro a pettine
o un flanger, non come un doppio (doubling_science §2.8, regola 2).

## Parametri

| Parametro (ID) | Intervallo | Default |
|---|---|---|
| Voice Doubler On (`vocalOn`) | on/off | off |
| Voice Style (`vocalStyle`) | 15 stili (sezione 6) | Natural Double |
| Voice Doubler Voices (`vocalVoices`) | 1–8 | 2 |
| Voice Doubler Mix (`vocalMix`) | 0–100 % | 50 % |
| Voice Doubler Spread (`vocalSpread`) | 0–100 % | 80 % |
| Timing Variation (`vocalTiming`) | 0–100 % | 50 % (scala `2·Timing`: 50 % = valori del profilo) |
| Pitch Variation (`vocalPitch`) | 0–100 % | 50 % |
| Timbre Variation (`vocalTimbre`) | 0–100 % | 30 % |
| Note Variation (`vocalNotes`) | 0–100 % | 50 % |
| Consonant Anchoring (`vocalConsonants`) | 0–100 % | 60 % |
| Breath Control (`vocalBreaths`) | 0–100 % | 50 % |
| Phrase Aware (`vocalPhrase`) | on/off | on |
| Voice Doubler HPF (`vocalHpf`) | 20–1000 Hz | 150 Hz |
| Voice Doubler Tone (`vocalTone`) | −100…+100 % | 0 (sommato al tono dello stile) |
| Voice Doubler Seed (`vocalSeed`) | 1–999 | 1 |

## Latenza e CPU

- Latenza: zero. Le copie seguono l'originale; nessun lookahead.
- Per campione: analisi (2 sezioni SVF, 3 medie; ogni 32 campioni tre logaritmi e le funzioni `smoothstep`),
  sorgente (passa-alto, eventuali shelf di tono e consonanti; il guadagno di consonanti e respiri ogni 16 campioni), e
  per ogni voce attiva una o due letture interpolate, uno shelf di timbro, il rapporto d'altezza con un polinomio
  (`centsToRatioFast`), il livello convertito ogni 16 campioni (la rampa è di 200 ms), la sorgente casuale; il pan
  delle voci è calcolato una volta per blocco ([`CPU.md`](../benchmarks/CPU.md)).

## Verifiche automatiche

`Voice doubler: deterministic, phrase-aware, consonants tamed` (`tests/Unit/ModuleTests.cpp`): 6 s di frasi
sintetiche (1 s di vocale armonica a 200 Hz con un rumore sibilante al centro, poi 0,5 s di pausa), 2 voci, mix
100 %. Verifica che l'indice di frase arrivi almeno a 3, che due render siano identici e che la correlazione d'uscita
scenda sotto 0,98. L'attenuazione delle consonanti non è misurata da questo test.

## Limiti noti

- **Analisi.** Due energie di banda e soglie fisse: nessuna stima di f0, nessuna validazione su un insieme annotato.
  Le sillabe sono individuate solo come attacchi sonori dopo almeno 30 ms senza sonorità (note legate senza
  consonante non vengono separate).
- **Altezza sui suoni non sonori.** Il detune statico e gli scarti per frase e per nota restano applicati su
  consonanti e respiri; solo la deriva lenta segue la sonorità.
- **Escursione e formanti.** Lo spostamento d'altezza a ritardo variabile sposta anche le formanti dello stesso
  rapporto. L'altezza istantanea è limitata a ±50 cents (2,9 % sulle formanti): gli stili più larghi (*Aggressive
  Ensemble*, *Choir-Like*, *Rock Double*, *Cinematic Vocal*) toccano il limite con `Pitch` e `Notes` al 100 %.
- **Vibrato.** Non c'è un trattamento del vibrato: le copie ereditano quello della voce, con la fase spostata dal
  ritardo; l'unico movimento interno alla frase è la deriva casuale a 0,4 Hz.
- **Transizioni.** Le rampe di altezza e livello (200 ms) partono 120 ms dopo l'inizio della pausa: con pause più
  brevi di circa 320 ms la transizione finisce dentro la frase successiva. Il ritardo cambia solo durante le pause:
  con un canto senza pause riconosciute non cambia mai.
- **Mono.** Le copie sono sommate in entrambi i canali: nel fold-down formano un filtro a pettine variabile nel tempo.
- **Determinismo.** Gli indici di frase e di sillaba contano dall'ultimo reset: partire da metà brano dà una sequenza
  di variazioni diversa da quella ottenuta partendo dall'inizio.
- **Giunzioni.** La pausa è valutata sull'ingresso attuale mentre la voce legge un segnale di `t_v` ms prima.
- **Cambio di seme in riproduzione.** Rigenera le derive (salto) e ridistribuisce la variazione della frase corrente.

## Riferimenti alla ricerca

Scelte del codice che vengono dalla ricerca
([research/vocal_doubling/doubling_science.md](../../research/vocal_doubling/doubling_science.md) salvo dove indicato):

- variazione non periodica, per segmento, cambiata ai confini (silenzi) invece di una deriva periodica continua: §1.5,
  §1.6 (prima riga), §2.5 ("cambio di offset nei silenzi, dove il salto non si sente");
- pitch e timing che variano insieme, timbro come variabile secondaria: §1.5 punto 1 (Chandna et al. 2020);
- scarti d'altezza piccoli, con zona preferita fino a circa 5 cents di deviazione standard e tolleranza di circa 14
  (Ternström 1993): §1.2 e §1.5; scarto per nota: §1.6 e commento del codice;
- detune di segno opposto tra le voci di sinistra e di destra: §2.8 regola 5;
- Consonant Guard per attenuazione nelle copie, con attacco 2–5 ms e rilascio 20–40 ms (default −12 dB "tight",
  −6 dB "loose"): §3.6 regola 1 (il codice: fino a −18 dB sopra 3 kHz e −6 dB a banda larga, attacco 2 ms, rilascio
  40 ms); [research/user_complaints/taxonomy.md](../../research/user_complaints/taxonomy.md), DB-05 ("Duck");
- giunzioni programmate nei silenzi: §3.2;
- nessuno spostamento di formanti nel doppio "stesso cantante": §1.4 e §3.5;
- segmentazione in frasi con silenzi (precedente di Chandna et al. con silenzi oltre 80 ms): §4.4;
- registro grave escluso dalle copie (HPF a 150 Hz di default): §1.6 e §2.4;
- determinismo per seme: §4.5.

Differenze tra ricerca e codice:

- §4.4 propone silenzio a 12 dB sopra il rumore di fondo con 60 ms di tenuta e confine di frase con un silenzio di
  almeno 120 ms (o un respiro); il codice usa 6 dB sopra il minimo e 150 ms;
- §4.1–4.5 propongono YIN, ZCR, ρ1, HFR e flusso spettrale; il codice usa due energie di banda e nessun f0;
- §3.6 regola 3: niente detune sui tratti non sonori; il codice applica detune e scarti anche lì;
- §1.3 e §1.6: un vibrato con profondità propria (fattore `k`) e fase indipendente; non implementato;
- §1.6: scarto d'altezza che parte all'attacco e si assesta in 150–300 ms, distribuzioni gaussiane, tetto del detune in
  funzione di f0, ampiezza extra all'attacco di frase; il codice usa scarti uniformi costanti per nota e per frase,
  senza tetto in funzione di f0;
- §1.6 (riga Timbro): leggero calo degli acuti nel doppio; il codice applica uno shelf a 2 kHz di segno casuale
  (`±timbre` dB);
- §2.8 regola 2 indica un ritardo nominale di 10–40 ms e la tabella di §1.6 limiti di 5–25 ms (*Tight*) e 0–40 ms
  (*Natural*); il codice estrae ritardi fino a 2 ms;
- §3.5 e §5 punto 5: fino a ±15–20 cents lo spostamento di formante è sotto soglia o al limite, verso ±50 cents può
  superarla su F2, e si può dichiarare solo uno spostamento ≤ 1,2 % fino a ±20 cents; il commento di
  `VoiceDoubler.h` dichiara invece che fino a 50 cents (3 %) si resta sotto la soglia differenziale.
