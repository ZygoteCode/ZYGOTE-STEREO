# L'esame dell'assistente

Versione 0.4.0, 30 dicembre 2026. Script: [`validation/examine_assistant.py`](../../validation/examine_assistant.py). Com'è fatto l'assistente:
[`docs/dsp/assistant.md`](../dsp/assistant.md). Le regole erano scritte prima, nello studio
([`research/neural/assistente.md`](../../research/neural/assistente.md), capitolo 9).

## Il materiale

138 registrazioni **mai usate per progettare**: 40 mix (Free Music Archive, licenze libere, 30 s), 16 voci e 12 chitarre (raccolte pubbliche, 30–50 s), 70 estratti da 7 s
di 14 brani divisi in voce, basso, batteria, altro e mix. Servono solo a misurare: non sono nel repository e non ne distribuiamo l'audio. Per il progetto ne sono state usate altre 114.

Le cifre vengono da due parti: dall'assistente e da uno script indipendente (NumPy) che misura l'audio prodotto dal renderer con le impostazioni proposte. Il processore era condiviso con
altri lavori: i tempi sono indicativi.

## Risultati

| Regola | Risultato |
|---|---|
| limiti rispettati sul pezzo ascoltato, **sempre** | **sì**: 440 proposte su 440 (110 registrazioni, quattro punti della mappa, due dei quali al bordo) |
| la perdita in mono, rimisurata da fuori | mai oltre il limite di più di 0,1 dB; differenza mediana 0,001 dB, massima 0,22 (i doppi cambiano ogni volta) |
| stessa loudness | differenza mediana 0,03 LU, massima 0,45 (una chitarra raddoppiata) |
| sul resto del brano, che non ha sentito: limiti rispettati o avviso | **in mono sì**: 4 proposte su 208 oltre il limite, al massimo di 0,24 dB (l'avviso parte da 0,3). Gli altri limiti, che l'avviso non guarda, non sempre: sotto |
| contro i preset di fabbrica per quella sorgente: almeno altrettanto largo senza rompere un limite, in 8 casi su 10 | **sì**: 79 su 82 (96 %) |
| il thread audio mentre cerca | nessun blocco, nessuna allocazione, suono identico campione per campione (test automatici) |
| ascolto alla cieca del proprietario | **da fare** |

Le altre 28 registrazioni erano già ai limiti: l'assistente l'ha detto e non ha proposto nulla. Venti sono mix, cinque batterie: già larghi così.

**Quanto allarga.** Larghezza media 10,7° in partenza; 14,8° e 21,4° le due proposte che vede un utente nuovo; 23–24° al bordo della mappa.

**Carta e motore.** La larghezza calcolata in forma chiusa dista da quella misurata 0,010° in mediana, 0,54° al massimo.

**Correlazione per banda.** Con finestre e soglie diverse dalle nostre, lo script indipendente trova 430 proposte su 440 sotto il 5 % del tempo ammesso; le altre dieci arrivano al 6–12 % (17 % in un
estratto di 7 s). È il limite meno netto dei sei.

**La parte che non ha sentito.** 52 registrazioni da 30–50 s, di cui l'assistente ascolta solo i primi 15. Tutti e sei i limiti reggono anche sul resto in 50 e 48 casi per le due proposte che vede un
utente nuovo, in 41 e 45 al bordo della mappa. Quando uno cede, il più delle volte è la correlazione di una banda. È il motivo per far sentire il ritornello, e per non mettersi sempre al bordo.

## Contro i preset

| Registrazioni | Preset provati | Almeno altrettanto largo | Larghezza media: assistente | miglior preset |
|---|---|---|---|---|
| 40 mix | 27 | 37 (92 %) | 26,8° | 22,0° |
| 16 voci | 49 | 16 (100 %) | 23,4° | 20,2° |
| 12 chitarre | 45 | 12 (100 %) | 29,5° | 24,5° |
| 14 batterie | 6 | 14 (100 %) | 29,4° | 25,8° |

Per l'assistente conta il bordo destro della mappa (*fino ai limiti*), perché è la stessa domanda: quanto si può allargare senza rompere niente. I preset, applicati così come sono a
queste registrazioni, un limite lo rompono nel 12 % dei casi sui mix, 8 % sulle voci, 21 % sulle chitarre, 37 % sulle batterie.

«Migliore preset» è, per ogni registrazione, il più largo fra quelli che non superano i limiti: chi sceglie a mano non lo sa in anticipo.

## Solo ciò che è sbagliato

Venti mix com'erano, e gli stessi rovinati apposta.

| | Trovato | Fold-down contro stereo |
|---|---|---|
| un canale capovolto | 17 su 18 | −8,6 → −0,6 dB |
| un canale in ritardo di 0,6 ms | 14 su 14 | −2,0 → −0,6 dB |
| un canale più basso di 4 dB | 6 su 6 | centro da 3,9 a 0,0 dB |
| bassi in antifase | 14 su 14 | −2,2 → −0,7 dB |

Si contano i mix in cui il difetto si può dimostrare: per il centro, quelli dove un centro c'è; per i bassi, quelli che ne hanno.

Sui venti mix com'erano dice «niente di sbagliato» in 13. Negli altri sette ciò che trova è misurato, ma può darsi che l'autore lo volesse: in quattro allineare la fase fa guadagnare al fold-down da 0,8 a 4,9
dB (in uno è un errore vero: da −5,0 a 0,0), in tre una banda resta in antifase per parte del tempo, in due i bassi stanno più ai lati di −8 dB. È una proposta: decide chi ascolta.

Su 82 correzioni proposte in tutto, in due casi (lo stesso brano) un passaggio perde in mono 0,8–0,9 dB più di prima, pur migliorando l'insieme di 1,4: la pagina lo segnala.

## Come un altro brano

23 coppie di mix a caso. Verso un brano più stretto la distanza media su cinque bande scende da 7,9 a 4,4 dB (una larghezza sola) o 3,4 (banda per banda). Verso uno più largo, da 8,3 a 5,1: i
limiti vengono prima. Sempre dentro i limiti.

## Che cosa crede di sentire

*Auto* ha indovinato 106 volte su 138 (77 %): voci 27 su 30, batterie 13 su 14, bassi 14 su 14, chitarre 9 su 12, mix 38 su 54, «altro» 5 su 14 (quasi sempre preso per un mix, che ha limiti più
severi). Quando sbaglia lo si legge nella riga di stato e lo si corregge.

## Tempi

Con un thread solo, quattro proposte invece di due, processore occupato: 3 secondi in mediana, 10 al massimo, per un pezzo di 30 s o meno.

## Che cosa non dice

- **Se suona bene.** Nessuna di queste misure lo sa. Serve l'ascolto, meglio se alla cieca.
- Come si comporta in una DAW: le prove girano nell'host offline del progetto.
- I limiti sono nostri: ragionati e scritti ([`assistant.md`](../dsp/assistant.md), capitolo 4), non legge.
