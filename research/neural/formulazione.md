# Formulazione: che cosa può dire una rete, che cosa resta alla matematica

ZYGOTE STEREO, studio sull'intelligenza artificiale. Data: 26 dicembre 2026.

**Stato.** Solo carta. Niente di ciò che segue è nel plug-in, nessuna rete è stata scritta, addestrata o provata, nessuna misura è
stata fatta per questo studio. I conti numerici sono fatti a mano sulle formule e si possono rifare; le previsioni vanno provate con i
controlli del capitolo 7 prima di scrivere codice.

Legenda: **[dimostrato]** dimostrazione in questa pagina; **[letteratura]** risultato pubblicato, fonte in
[`bibliografia.md`](bibliografia.md); **[nostro]** formulazione che non abbiamo trovato altrove il 26 dicembre 2026 (non è una prova
che non esista), con il parente più vicino indicato; **[da misurare]** ipotesi.

Convenzioni: `M = (L + R)/√2`, `S = (L − R)/√2` ortonormali ([`CONVENTIONS.md`](../../docs/mathematics/CONVENTIONS.md) §2). `E` media nel
tempo, `*` coniugato.

---

## 1. Il campo stereo di un punto del suono è un punto dentro una palla

In un punto tempo-frequenza le statistiche del secondo ordine sono quattro numeri reali: `Φ_MM = E|M|²`, `Φ_SS = E|S|²` e il complesso
`Φ_MS = E[M S*]`. Con `T = Φ_MM + Φ_SS` (la potenza dei due canali) tre di essi diventano le coordinate di un punto:

```
m = (Φ_MM − Φ_SS) / T      +1 mono, −1 antifase
b = 2 Re Φ_MS / T          +1 tutto a sinistra, −1 tutto a destra
q = 2 Im Φ_MS / T          quadratura tra i canali

det Φ = T² (1 − m² − b² − q²) / 4     quindi   m² + b² + q² ≤ 1
```

- Sulla **superficie** i due canali sono coerenti: c'è una sorgente sola. È la sfera di Scheiber, usata dal 1971 per le matrici
  quadrifoniche **[letteratura]**, sorella della sfera di Poincaré dell'ottica.
- **Dentro** c'è ciò che coerente non è. La distanza dal centro della palla è il grado di coerenza.
- Il **livello** del suono non cambia il punto.

| Che cosa suona | Punto `(m, b, q)` |
|---|---|
| sorgente al centro | `(1, 0, 0)`, il polo |
| sorgente con pan d'ampiezza; `φ = 0` centro, `±45°` tutta a lato | `(cos 2φ, sin 2φ, 0)` |
| antifase | `(−1, 0, 0)` |
| ambiente diffuso, coerenza `γ` tra i canali | `(γ, 0, 0)`: per i riverberi da studio vicino al centro della palla |

Quando più cose suonano insieme il punto è il loro **baricentro**, con le potenze come masse. È qui che nasce il problema.

## 2. Al fonico servono due numeri che le statistiche non danno

Si vuole scrivere ciò che si è misurato come centro + ambiente + tutto il resto (gli strumenti messi a lato):

```
Φ = c·E + a·Γ + D          E = diag(1, 0),   Γ = diag(1 + γ, 1 − γ),   D ⪰ 0 (hermitiana, semidefinita positiva)
```

Quattro equazioni; le incognite sono sei (`c`, `a` e i quattro numeri di `D`). **Ne mancano due.**

**Proposizione 1 [dimostrato] [nostro].** Sia `Φ ≻ 0`, `|γ| < 1`, e

```
A = Φ_MM/(1+γ),   B = Φ_SS/(1−γ),   X² = |Φ_MS|²/(1−γ²)
a* = (A + B)/2 − √( ((A − B)/2)² + X² )                                      l'ambiente più forte possibile
c*(a) = det(Φ − aΓ) / (Φ_SS − a(1−γ))                                        il centro più forte possibile, dato l'ambiente
```

Allora ogni coppia `(α, κ)` tra 0 e 1 dà una scomposizione possibile, `a = α·a*`, `c = κ·c*(a)`, `D = Φ − aΓ − cE ⪰ 0`, che spiega
**esattamente** ciò che si è misurato; e ogni scomposizione possibile (con `a < a*`) viene da una sola coppia.

*Dimostrazione.* `Φ − aΓ ⪰ 0` se e solo se `a` non supera il più piccolo autovalore di `Γ^(−1/2) Φ Γ^(−1/2)`, che per una matrice 2 × 2 di
diagonale `A, B` e termine misto di modulo `X` è `a*`. Per `a < a*` la matrice `Φ_a = Φ − aΓ` è definita positiva, e `Φ_a − cE ⪰ 0` se e
solo se `c ≤ 1/(e₁ᵀ Φ_a⁻¹ e₁) = det Φ_a/(Φ_a)_SS = c*(a)`. Viceversa, da `Φ = cE + aΓ + D` con `c ≥ 0` e `D ⪰ 0` segue
`Φ − aΓ ⪰ 0`, quindi `a ≤ a*`, e poi `c ≤ c*(a)`: `α = a/a*` e `κ = c/c*(a)` sono determinati. ∎

Se in quel punto c'è **una sola** sorgente messa a lato, `D` ha rango uno, `κ = 1` e manca un numero soltanto, `α`.

**Che cosa vuol dire.** I due numeri non si possono calcolare meglio: nei due canali non ci sono. Sono domande sul *contenuto*:

1. Di ciò che non è coerente, quanto è spazio e quanto sono strumenti diversi? Due chitarre diverse, una per lato, danno `(0, 0, 0)`: lo stesso
   identico punto di un riverbero.
2. Di ciò che potrebbe essere centro, quanto lo è davvero? Due strumenti a metà strada, uno a sinistra e uno a destra, hanno il baricentro
   sull'asse del centro anche se al centro non c'è nessuno.

Chi sa come suonano una coda di riverbero, una chitarra e una voce sa rispondere; una formula sui due canali no. **Questo è il posto di una
rete**, e le bastano risposte tra 0 e 1.

Il parente più vicino trovato è Paulus e Torcoli 2022 **[letteratura]**: due modelli in forma chiusa separati (centro e lati incorrelati; una
sorgente e ambiente), ognuno con tante incognite quante equazioni. I tre insieme, e i due numeri mancanti, non li abbiamo trovati. Una ricerca
parallela di questo studio, partita dai parametri di Stokes e da un modello più semplice, è arrivata da sola alla stessa conclusione: manca un numero, e
dice quanto dell'incerto è ambiente.

## 3. Che cosa sbaglia oggi *Center Extract*, detto in questa lingua

Il motore 0.3 ([`centre.md`](../../docs/dsp/centre.md)) prende il più piccolo di due valori e lo eleva a una potenza (`e = 2` con Focus al 50 %):

```
c₁ = Φ_MM − Φ_SS                     «i lati sono incorrelati»
c₂ = det Φ / Φ_SS = c*(0)            «non c'è ambiente»                   quota = min(c₁⁺, c₂)/Φ_MM,   centro = M·quota^e
```

**Proposizione 2 [dimostrato].** Con sorgenti in fase (`|φ| ≤ 45°`) e `γ ≥ 0` i due valori sono sempre **troppo grandi**, o esatti:

```
c₁ − c = Σ dᵢ cos 2φᵢ + 2aγ ≥ 0          c₂ − c ≥ 0, perché c ≤ c*(a) ≤ c*(0)
```

*Dimostrazione.* La prima è la differenza `D_MM − D_SS = Σ dᵢ (cos²φᵢ − sin²φᵢ)` più quella dell'ambiente. Per la seconda, togliere una matrice
`aΓ ⪰ 0` non può aumentare il complemento di Schur `c*`. ∎

Quindi il motore di oggi sbaglia sempre dalla stessa parte: prende per centro qualcosa che non lo è. Spiega anche perché l'esponente 2 era risultato
il migliore: corregge a occhio un errore che ha sempre lo stesso segno. Quattro scene in cui **al centro non suona niente**, quindi la risposta giusta è
il silenzio:

| Scena (conto a mano) | Quota del mid creduta centro | Uscita del centro, Focus 50 % |
|---|---|---|
| due strumenti diversi, tutti a lato | 0 | silenzio: giusto |
| una chitarra a metà strada (`φ` = 22,5°), ambiente 10 dB sotto | 0,30 | −21 dB |
| la stessa, ambiente 4 dB sotto | 0,66 | **−7 dB** |
| due strumenti diversi a metà strada, uno per lato, sulla stessa frequenza | 0,83 | **−3 dB** |

Terza riga, passo per passo: `d = 0,5`, `a = 0,1` per canale, `γ = 0`. `Φ_MM = 0,4268 + 0,1 = 0,5268`; `Φ_SS = 0,0732 + 0,1 = 0,1732`;
`Φ_MS = 0,1768`. `c₁ = 0,3536`; `c₂ = 0,5268 − 0,03125/0,1732 = 0,3464`; quota `0,3464/0,5268 = 0,6575`; al quadrato 0,432, cioè −7,3 dB. Con
l'ambiente giusto la formula del capitolo 2 dà `c = 0` esatto.

**Conferma già misurata** quando è nato *Center Extract* (0.3.0, stesse miscele sintetiche, due voci; niente è stato rifatto per questo studio):

| Miscela | Motore 0.3 | Maschera perfetta sul mid, finestra 1024 | 4096 |
|---|---|---|---|
| strumenti al 55 e 70 % della strada verso il lato, riverbero largo | **4,7 e 4,2 dB** | 11,4 e 10,7 dB | **13,4 e 12,8 dB** |
| strumenti tutti a lato, basso e cassa al centro, stanza | 9,5 e 8,1 dB | non misurata | non misurata |

La media delle quattro è il 6,6 dB dichiarato. La nostra finestra (analisi 4096, sintesi 1024) sta fra le due colonne. **Dove la formula è esatta
il DSP va bene; dove la teoria dice che manca l'informazione restano da 6 a 9 dB.** È un tetto, non un obiettivo: nessuno
stimatore lo raggiunge. E sono poche miscele artificiali: quanto margine ci sia sulla musica va misurato (capitolo 7).

C'è un secondo errore, di altro tipo. Le medie durano 50 ms: su così poco suono anche due sorgenti indipendenti sembrano un po' correlate, con uno
scarto dell'ordine di `√(c·d/N)` per `N` osservazioni indipendenti. È il motivo per cui il filtro spaziale completo, provato allora con le stesse statistiche,
non batteva il semplice guadagno: da 2,1 a 4,4 dB secondo la regolazione.

## 4. Quattro manopole del DSP, un punto alla volta

La rete non fa suono e non dà guadagni liberi: regola grandezze che il DSP di oggi tiene fisse **[nostro]**. Il conto resta questo:

```
β  = Φ_MS/(Φ_SS + δ)                       quanto del mid è già spiegato dal side
M⊥ = M − ν·β·S                             il mid senza ciò che il side spiega
centro   C = g_c · M⊥
ambiente A_M = g_a · M⊥,   A_S = g_s · (S − ν·β'·M)          β' = Φ_SM/(Φ_MM + δ)
lati     tutto il resto:   (M − C − A_M,  S − A_S)
```

| Manopola, tra 0 e 1 | Oggi | Che cosa decide |
|---|---|---|
| `λ`, memoria delle medie (mai 1: si fermerebbe) | 50 ms per tutti i punti | svelta su un attacco, lenta su una nota tenuta: `Φ ← λΦ + (1 − λ)·y yᴴ` |
| `ν`, fiducia nell'annullamento | 0 | dove le statistiche sono buone uno strumento a lato si toglie dal centro per differenza, non per attenuazione |
| `g_c`, quota di centro | `quota²` | la domanda 2 del capitolo 2 |
| `g_a`, `g_s`, quota d'ambiente | 0 | la domanda 1 |

**Si parte dal motore di oggi, non da zero.** Con la seconda colonna la rete *è* il motore 0.3, campione per campione. Le uscite sono correzioni di quei
valori e l'ultimo strato nasce a zero: al primo passo di addestramento il risultato è quello di oggi. Con `ν = 1` e `g_c = c/c₂` si ha invece il filtro di
Wiener multicanale a modello gaussiano locale **[letteratura]** (Duong, Vincent, Gribonval 2010). Fra i due estremi decide la rete, punto per punto.

**Proposizione 3 (niente si perde) [dimostrato].** I lati sono la differenza fra l'ingresso e le altre parti: la somma è l'ingresso, qualunque cosa dica la
rete. A manopole uguali l'uscita è l'ingresso ritardato, come oggi. ∎

**Proposizione 4 (niente esplode) [dimostrato].** Per ogni `ν`, `g_c`, `g_a`, `g_s` in [0, 1] il centro estratto non è mai più forte del mid, né l'ambiente
del side, in media sulle statistiche usate.

*Dimostrazione.* `E|M − νβS|² = Φ_MM − 2ν|Φ_MS|²/(Φ_SS+δ) + ν²|Φ_MS|²Φ_SS/(Φ_SS+δ)² ≤ Φ_MM − ν(2 − ν)|Φ_MS|²/(Φ_SS+δ) ≤ Φ_MM`. Lo stesso scambiando
`M` e `S`. ∎ Le medie restano covarianze qualunque sia `λ`: somme con pesi positivi di matrici `y yᴴ`.

**Proposizione 5 (il mono è intoccabile) [dimostrato].** Se le manopole agiscono solo sul side, `M' = M` e `S' = w_sorgenti·(S − A_S) + w_spazio·A_S`, allora
`L' + R' = L + R` esattamente, anche con una rete sbagliata, rotta o mai addestrata. ∎

Vale per le larghezze separate di sorgenti e spazio. Non vale, per costruzione, per il *livello* del centro e dell'ambiente: lì il mono deve cambiare, perché è
ciò che l'utente chiede.

## 5. Simmetria: nessuna preferenza per un lato, per costruzione

Scambiando i canali `S → −S`, quindi `b → −b` e `q → −q`; `m`, i livelli e le quattro risposte devono restare uguali. Si può imparare dagli esempi, e allora è
vero *circa*. Oppure si può scrivere nella struttura, ed è vero *sempre*.

**Proposizione 6 [dimostrato].** Gli stati interni stanno in coppie `(h, h')`: la scena com'è e la scena allo specchio. Uno strato
`(h, h') → (A h + B h', B h + A h')` seguito dalla stessa non linearità su ogni elemento commuta con lo scambio dei canali, e si calcola con metà delle
moltiplicazioni e metà dei pesi di uno strato libero della stessa larghezza: con `s = (h + h')/2` e `d = (h − h')/2`,

```
P = (A + B) s,   Q = (A − B) d,       uscite:  P + Q,  P − Q          2n² moltiplicazioni invece di 4n²
```

*Dimostrazione.* Scambiare `h` e `h'` scambia le due uscite, e una funzione applicata elemento per elemento commuta con uno scambio. Per i conti:
`P + Q = A h + B h'`, `P − Q = B h + A h'`. ∎

**Il risparmio non si incassa: si reinveste.** Nelle reti piccole dimezzare i pesi in questo modo fa crollare il risultato (immagini, Bökman e altri 2025:
79,4 → 74,9 %) **[letteratura]**. A pari conti la rete simmetrica può essere larga √2 volte tanto: 90 canali invece di 64. Conseguenze: l'immagine non può pendere
da un lato per colpa della rete, ogni scena insegna anche la sua immagine speculare, e la prova è gratuita: scambiati i canali in ingresso, l'uscita deve essere la
stessa scambiata, bit per bit. La famiglia è nota (reti equivarianti rispetto a un gruppo); l'uso per lo scambio L/R in un separatore stereo non l'abbiamo
trovato **[nostro]**.

**Livello.** `m`, `b`, `q` non cambiano con il volume, e gli altri ingressi sono differenze fra il livello di adesso e i livelli ricordati: il volume della
registrazione non può influenzare la rete. È il principio della rete di ZYGOTE GATE, dove è già provato (30 dB in più: errore massimo 5·10⁻⁶).

**Un'altra direzione, la stessa rete.** Un pan d'ampiezza è una rotazione nel piano `(L, R)`, e l'ambiente con `γ = 0` non cambia ruotando. Per estrarre ciò che
sta in un punto qualsiasi del palco si ruota l'ingresso finché quel punto cade al centro, si applica la rete, si ruota indietro. L'angolo lo sceglie l'utente,
non la rete: nessun salto. Serve che l'addestramento contenga scene ruotate.

## 6. LIVE: due larghezze invece di una, latenza zero

Per banda la quota di *spazio* nel side è `r = a(1 − γ)/Φ_SS`, tra 0 e 1. Il side esce con un guadagno solo:

```
S'_b = [ w_sorgenti·(1 − r_b) + w_spazio·r_b ] · S_b
```

L'utente ha due manopole: quanto allargare gli strumenti e quanto allargare lo spazio attorno. Il mono è esatto (Proposizione 5), non c'è latenza (un guadagno
reale nelle bande che l'imager ha già), e anche se la rete sbaglia il guadagno resta **fra le due larghezze scelte dall'utente**: al peggio si torna
alla larghezza unica di oggi. Resta un rischio da sorvegliare: una quota che balla fa ballare l'immagine, quindi va lisciata e provata su suoni fermi.

**Su una sorgente mono** `Φ_SS = 0` e il punto è il polo della palla: i numeri del capitolo 2 non dicono niente. Lo spazio c'è, ma si sente solo dal contenuto. Serve
un'altra risposta, la quota `ρ` di riverbero nel mid: solo quella parte va al decorrelatore, e la stanza si apre mentre la voce resta ferma al centro. È un
compito diverso e più difficile (assomiglia alla de-riverberazione): va provato a parte e può fallire da solo.

## 7. Prima di qualunque addestramento: i controlli che possono chiudere la questione

Nessuno usa la scheda grafica. **Non sono stati fatti**: si fanno quando il computer è libero, su miscele di musica vera con la verità nota.

| Controllo | Domanda | Regola, scritta prima |
|---|---|---|
| **T1.** maschera perfetta sul mid, su musica vera | il margine di 6–9 dB esiste anche fuori dalle miscele artificiali? | meno di 2 dB sopra il motore di oggi: **niente rete** |
| **T2.** `c` e `a` veri nelle formule del capitolo 4, medie di oggi | quanto varrebbe una rete perfetta che risponde solo con quelle quote | meno di metà del margine di T1: la rete deve dare anche `λ` e `ν` |
| **T3.** come T2 con 32 e 48 bande invece dei bin | quanto resta alla versione LIVE | meno di 1 dB: LIVE regola solo le due larghezze, non estrae |
| **T4.** la quota d'ambiente in forma chiusa (una sorgente più ambiente: 1 meno la distanza dal centro della palla) contro quella vera | il DSP basta già per *Space Width*? | errore sotto 0,1: LIVE si fa senza rete |

## 8. Assistente: quasi tutto è algebra

**Quanto largo si può andare.** Allargare il side non tocca il mono, ma lo stereo diventa più forte del suo mono. Accettando una differenza di `x` dB, la
larghezza massima in una banda è

```
W_max(x) = 10 log10( 10^(x/10) − 1 )           1 dB → −5,9 dB      2 dB → −2,3 dB      3 dB → 0,0 dB      (S/M)
```

Un vincolo scritto così non si stima: si rispetta.

**Due stadi.** Le statistiche di una registrazione di 10 s, 40 finestre per 8 bande, sono 1 280 numeri. Per i moduli che agiscono con guadagni e rotazioni
`Φ' = TΦTᴴ`: provare un'impostazione costa qualche migliaio di operazioni, centomila impostazioni qualche centinaio di milioni, cioè una frazione di
secondo. Solo le poche migliori passano nel **motore vero**, che vede anche ciò che l'algebra non vede (decorrelatori, doppi, attacchi, guardia).

**Quanto vale ciò che si è ascoltato.** Se nelle `n` finestre ascoltate un limite non è mai superato, la quota di finestre del brano in cui può esserlo è sotto
`3/n` con il 95 % di confidenza (finestre indipendenti, e il resto del brano simile a quello sentito): 10 s in finestre da mezzo secondo, `n` = 20, danno il 15 %.
E le finestre vicine si somigliano, quindi la garanzia vera è più debole ancora. Troppo poco per promettere qualcosa. Perciò l'assistente deve **continuare a verificare mentre il brano suona** e dirlo quando arriva un ritornello che non
somiglia a ciò che ha sentito.

**Quante scelte A/B servono.** Una risposta giusta con probabilità `r` porta al massimo `1 − H(r)` bit, con `H(r) = −r log₂ r − (1−r) log₂(1−r)`. Per
trovare una fra 8 posizioni di gusto (3 bit) servono quindi almeno:

| Affidabilità di una scelta | bit per risposta | scelte per un asse | per due assi |
|---|---|---|---|
| 0,75 | 0,19 | 16 | 32 |
| 0,80 | 0,28 | 11 | 22 |
| 0,90 | 0,53 | 6 | 12 |

Nessun metodo può farne con meno. Quindi le 10–20 manopole non si danno in pasto al gusto: prima i vincoli e gli obiettivi riducono tutto a uno
o due assi («largo ↔ solido», «naturale ↔ evidente»), poi si chiede.

## 9. Doppie: un processo casuale ben fatto, non una rete

Lo scarto di un secondo cantante dalla guida si scrive con processi noti, i cui parametri dipendono dal contesto (salto della melodia, altezza, prima nota dopo
una pausa, durata):

```
nota:         o_j = ρ·o_(j−1) + √(1 − ρ²)·σ_o·ξ_j
dentro nota:  e_(t+1) = o_j + a·(e_t − o_j) + √(1 − a²)·σ_d·ξ_t          a = exp(−Δ/τ)
```

Stabili per costruzione (la deviazione standard resta `σ_d`), con verosimiglianza esatta in forma chiusa: si stimano in un attimo, senza addestramento.
**[dimostrato: è il processo di Ornstein e Uhlenbeck campionato]**

Quanti parametri si possono permettere? Le coppie vere a disposizione sono 54, con 1 256 note, e una stima seria vuole una decina o più di osservazioni per
parametro: **circa cento parametri**. Una rete da 50 000 pesi ne avrebbe quaranta per ogni nota. Finché i dati sono questi la rete imparerebbe a memoria
cinquantaquattro coppie.

## 10. Giudice dei difetti: rompere noi le cose buone

ASCE deve distinguere un difetto da una scelta. Si prendono mix buoni, li si rompe in modo noto (canale invertito, ritardo, sbilanciamento, side nei bassi,
rotazione di fase) e si addestra un classificatore piccolo: le etichette sono esatte e infinite.

La trappola è la frequenza dei difetti. Con metà esempi rotti e metà sani l'uscita è il rapporto di verosimiglianza `Λ`, non la probabilità. Nel mondo un
difetto ha una frequenza `π`:

```
probabilità = Λπ / (Λπ + 1 − π)          correggere solo se  probabilità ≥ C_falso/(C_falso + C_mancato)
```

Con `π` = 3 % e un falso allarme dieci volte peggio di una mancata correzione serve `Λ ≥ 10·(0,97/0,03) ≈ 320`. Lo stesso classificatore usato con la soglia
ingenua (`Λ > 1`) griderebbe al lupo su quasi ogni mix strano. Gli esempi sani devono essere dischi veri con immagini estreme, non solo mix ordinati.
