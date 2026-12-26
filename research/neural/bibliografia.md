# Bibliografia dello studio sull'intelligenza artificiale

ZYGOTE STEREO, 26 dicembre 2026.

**Come sono state lette.** Le pagine sono state aperte durante lo studio attraverso uno strumento che le converte o le riassume: prima di citare un numero altrove, o di scaricare un dato, va
riletta la fonte. **(riassunto)**: letto solo il sommario o la scheda. **(n.v.)**: visto solo nei risultati di una ricerca, pagina non aperta.

## Matematica del campo stereo

- Scheiber 1971, *Analyzing Phase-Amplitude Matrices*, J. Audio Eng. Soc. 19(10), p. 835: la sfera delle coppie stereo. **(n.v.)**, citato da brevetti sui decodificatori surround.
- Duong, Vincent, Gribonval 2010, separazione con covarianze spaziali a rango pieno e filtro di Wiener multicanale. https://arxiv.org/abs/0912.0171 (riassunto)
- Paulus, Torcoli 2022: vedi R11.

## R. Separazione, centro, ambiente, upmix

- R1. Venkatesh, Benilov, Coleman, Roskam 2024, HS-TasNet. https://arxiv.org/html/2402.17701v1
- R2. Wu, Liu, Pan, Tang, Wu 2025, RT-STT. https://arxiv.org/html/2511.13146v1
- R3. Stöter, Liutkus, Ito 2018, campagna SiSEC e oracoli. https://arxiv.org/abs/1804.06267
- R4. Negru, Morosanu, Neacsu 2026, S2X-Net, upmix 5.1/7.1 (riassunto). https://signalprocessingsociety.org/publications-resources/ieee-transactions-audio-speech-and-language-processing/2026/10/s2x-net-stereo-multichannel-neural-upmixing-network
- R5. Turner, Murphy 2024, DAFx24, parametri spaziali per upmix. https://eprints.whiterose.ac.uk/id/eprint/227755/1/DAFx24_paper_82.pdf
- R6. Li, Liu, Malsky, Yi 2026, separazione in tempo reale su un DSP a basso consumo. https://arxiv.org/html/2609.12201
- R7. Yang e altri 2025, Band-SCNet, Interspeech (riassunto). https://www.isca-archive.org/interspeech_2025/yang25d_interspeech.html
- R8. Défossez e altri 2019, Demucs, tabella 1 con la maschera ideale. https://ar5iv.labs.arxiv.org/html/1911.13254
- R9. Mocanu, Ricaud, Cernak 2020. https://ar5iv.labs.arxiv.org/html/2010.09453
- R10. Petermann, Kim 2022, SpaIn-Net, la posizione detta alla rete. https://ar5iv.labs.arxiv.org/html/2202.07523
- R11. Paulus, Torcoli 2022, primario/ambiente geometrico con estrazione del centro. https://ar5iv.labs.arxiv.org/html/2206.02125
- R12. Kavalerov e altri 2019, *Universal Sound Separation*. https://ar5iv.labs.arxiv.org/html/1905.03330
- R13. Wisdom e altri 2018, coerenza con la miscela. https://ar5iv.labs.arxiv.org/html/1811.08521
- R14. Serrà e altri 2023, da mono a stereo con stereo parametrico generato. https://ar5iv.labs.arxiv.org/html/2306.14647
- R15. Ibrahim, Allam 2018, prima rete per primario/ambiente (riassunto). https://karimibrahim.com/publication/PAE_NN
- R16. Wang, Naithani, Politis, Virtanen 2021, finestre asimmetriche a bassa latenza. https://ar5iv.labs.arxiv.org/html/2106.11794
- R17. Master e altri 2023, DeepSpace (riassunto). https://arxiv.org/abs/2302.08202

**Da leggere prima di cominciare**, non si sono aperti: PAEDB, Tong e Collins, DAFx 2026 (dati primario/ambiente, n.v.); Uhle e Habets 2015; He, Tan, Gan 2014; Kraft e Zölzer 2015.

## E. Reti piccole e addestramento

- E1. Ahn e altri 2025, FastEnhancer, tempi su processore. https://arxiv.org/html/2509.21867v1
- E2. Yang e altri 2026, CoFi-Lite. https://arxiv.org/html/2607.10142
- E3. Kim 2026, una rete scritta in C con interi a 8 bit. https://arxiv.org/html/2607.25350
- E4. Bökman e altri 2025, simmetria speculare con canali pari e dispari. https://arxiv.org/html/2502.05169v2
- E5. Yuksel e altri 2026, EquiSELD, simmetrie nella posizione dei suoni. https://arxiv.org/html/2609.23156
- E6. Pandey e altri 2026, scambio casuale dei canali. https://arxiv.org/html/2606.16551
- E7. Dym e altri 2024, perché raddrizzare la scena rompe la continuità. https://arxiv.org/abs/2402.16077
- E8. Xu e altri 2024, TIGER, taglio in bande. https://arxiv.org/html/2410.01469
- E9. Borrelli e altri 2024, accordo fra i canali (SSA). https://ar5iv.labs.arxiv.org/html/2401.12068
- E10. Mohan e altri 2019, reti senza costanti additive e livello. https://ar5iv.labs.arxiv.org/html/1906.05478
- E11. NVIDIA 2026, confronto fra ottimizzatori. https://arxiv.org/html/2607.20548
- E12. Karras e altri 2024, media dei pesi scelta dopo. https://ar5iv.labs.arxiv.org/html/2312.02696 (dagli appunti di ZYGOTE GATE)

Esperienza di casa: `docs/NEURAL_DESIGN.md` e diario di ZYGOTE GATE; `docs/machine_learning/training_strategy.md` di ZYGOTE REPAIR; `docs/NEURAL_DESIGN.md` di ZYGOTE TUNE; `docs/mathematics/neural_formulation.md` di ZYGOTE DEESS.

## C. Doppie e unisoni

- C1. Chandna, Cuesta, Gómez 2020, sintesi di unisoni, con prova d'ascolto; riferisce Ternström e Cuesta 2018. https://arxiv.org/abs/2009.09875
- C2. D'Amario, Daffern, Bailes 2018, asincronie nei duo. https://www.frontiersin.org/articles/10.3389/fpsyg.2018.01208/full
- C3. Gillick e altri 2019, GrooVAE. https://ar5iv.labs.arxiv.org/html/1905.06118
- C4. Huang e altri 2025, StylePitcher. https://arxiv.org/html/2510.21685v1
- C5. Lopez-Paz, Oquab, confronto di distribuzioni con un classificatore. https://ar5iv.labs.arxiv.org/html/1610.06545
- C6. Chong, Forsyth, distorsione della distanza di Fréchet. https://ar5iv.labs.arxiv.org/html/1911.07023
- Raccolte: Choral Singing Dataset https://zenodo.org/records/2649950 · Dagstuhl ChoirSet https://zenodo.org/records/4618287 · ESMUC https://zenodo.org/records/5848990 · GTSinger https://github.com/AaronZ345/GTSinger ·
  Children's Song Dataset https://zenodo.org/records/4916302 · VocalSet https://zenodo.org/records/1442513 · HumTrans https://huggingface.co/datasets/dadinghh2/HumTrans

## D. Dati e mix pubblicati

- D1. Slakh2100 redux, CC BY 4.0. https://zenodo.org/records/4599666
- D2. SPDMX 2026, CC BY 4.0, con prova di separazione su MUSDB18. https://arxiv.org/html/2611.09140
- D3. E-GMD, CC BY 4.0. https://magenta.tensorflow.org/datasets/e-gmd
- D4. Guitar-TECHS, CC BY 4.0. https://zenodo.org/records/14963133
- D5. Detmold SRIR, CC BY 4.0. https://zenodo.org/records/4116247
- D6. StemGMD, CC BY 4.0. https://zenodo.org/records/7860223
- D7. MUSDB18, solo uso didattico. https://zenodo.org/records/1117372
- D8. MoisesDB, CC BY-NC-SA 4.0. https://github.com/moises-ai/moises-db
- D9. MTG-Jamendo, raccolta non commerciale. https://github.com/MTG/mtg-jamendo-dataset
- D10. RoEx, problemi di fase e mono nei brani caricati. https://www.roexaudio.com/blog/what-roex-learned-from-7-million-tracks (lo studio è F8)
- D11. Wilson, Fazenda 2017, generatore di mix. https://www.mdpi.com/2076-3417/7/12/1329
- D12. Martínez-Ramírez e altri 2022, riverbero nel mixer neurale. https://ar5iv.labs.arxiv.org/html/2208.11428
- D13. **Da leggere:** De Man e altri, ISMIR 2014, panorama e lati per strumento e per banda. https://archives.ismir.net/ismir2014/paper/000293.pdf · Pestana, Reiss 2014, regole di mix verificate

## F. Assistenti, preferenze, misure

- F1. Steinmetz e altri 2024, ST-ITO: ricerca con i veri plug-in. https://arxiv.org/html/2410.21233v1
- F2. ST-ITO con preset come conoscenza di partenza, 2025. https://arxiv.org/html/2505.11315v2
- F3. Text2FX 2024. https://arxiv.org/html/2409.18847v2
- F4. Koyama e altri 2020, *Sequential Gallery*. https://ar5iv.labs.arxiv.org/html/2005.04107
- F5. Nielsen e altri 2014, apparecchi acustici e confronti a coppie. https://doi.org/10.1109/TASLP.2014.2377581 (riassunto)
- F6. QASTAnet 2025 https://arxiv.org/html/2509.16715v1 · BINAQUAL 2025 https://arxiv.org/html/2505.11915v2
- F7. Stirnat, Ziemer 2017, goniometro contro ascolto (riassunto). https://easychair.org/publications/paper/q73J
- F8. Mourgela e altri 2024, 218 mila mix e master di utenti. https://arxiv.org/abs/2412.03373
- F9. Stewart 2024, side e mid di 54 successi. https://www.izotope.com/en/learn/mastering-trends
- F10. Mitic, Rossholm 2025, misure di panorama. https://dafx25.dii.univpm.it/wp-content/uploads/2025/09/DAFx25_paper_26.pdf
- F11. Akiba e altri 2019, Optuna. https://arxiv.org/abs/1907.10902 (n.v.)
- F12. Loshchilov, Hutter 2016, CMA-ES. https://arxiv.org/abs/1604.07269 (n.v.)
- F13. Confronto fra ottimizzatori su dati tabulari, 2023. https://arxiv.org/abs/2311.15854 (n.v.)
- F14. Volume e giudizio di qualità, ICMC 2014. https://speech.di.uoa.gr/ICMC-SMC-2014/images/VOL_2/0920.pdf (n.v.)

## B. Prodotti

- B1. https://www.izotope.com/en/learn/behind-the-technology-of-izotope-ozone-10
- B2. https://www.izotope.com/en/learn/how-to-use-master-assistant-in-ozone.html
- B3. https://www.soundonsound.com/reviews/izotope-ozone-12-advanced
- B4. https://support.apple.com/108294
- B5. https://www.masteringthemix.com/pages/stereovault-manual
- B6. https://s3.amazonaws.com/izotopedownloads/docs/neutron4/en/assistant/index.html
- B7. https://www.soundonsound.com/reviews/landr-mastering-plugin
- B8. https://www.bonedo.de/artikel/dreamtonics-vocoflex-test
- B9. https://www.sonarworks.com/blog/product-news/soundid-voiceai-unison-mode
- B10. https://www.sonarworks.com/blog/learn/what-are-the-buffer-size-recommendations-for-soundid-voice-ai
- B11. https://www.soundonsound.com/reviews/izotope-nectar-4-advanced
- B12. https://www.production-expert.com/production-expert-1/sonible-smartchain-intelligent-channel-strip-plugin-released
- B13. https://audioxpress.com/news/NUGEN-Audio-Releases-Upmixing-Software-for-Film-and-TV-at-IBC-2015
- B14. https://www.soundonsound.com/news/m-imager-plug-techivation
- B15. https://rekkerd.org/ik-multimedia-launches-resing-doubling/
- B16. https://synchroarts.com/manuals/RevoiceProV5/Manual/HTML/doubler.html
