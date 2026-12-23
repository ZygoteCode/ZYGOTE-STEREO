# Validazione dei preset di fabbrica

Generato da `validation/validate_presets.py`: 229 preset, **229 conformi** all'intento dichiarato, 0 da rivedere. 32 preset di riparazione sono verificati anche sul difetto che correggono (canale invertito, ritardo di 1 ms, canale 6 dB più basso, lati troppo larghi, basso in antifase). Materiale sintetico deterministico a 48 kHz, 10 s (voce mono, mix stereo, batteria, materiale brillante, materiale troppo largo); misure dai 3 s (dai 5 s per le riparazioni). Le soglie sono nel docstring dello script. È una verifica oggettiva dell'intento (più largo o più stretto, nessuna banda persa nel fold-down mono, difetto corretto, nessun clip): **non sostituisce l'ascolto**.

| Preset | Categoria | Intensità | ΔS/M voce | ΔS/M mix | ΔS/M air | ΔS/M wide | corr. mix | mono mix (livello / banda peggiore) | Δlivello mix | Riparazione | Esito |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Airy Backings | Backing Vocals | moderate | +163.0 | +1.8 | +1.6 | -0.3 | +0.80 | +0.27 / -2.20 | +0.4 | - | ok |
| Backing Pad Wide | Backing Vocals | strong | +168.1 | +3.0 | +3.3 | -0.6 | +0.75 | +0.36 / -5.99 | +0.6 | - | ok |
| Backings Outside Mono | Backing Vocals | subtle | +169.3 | +4.5 | +4.5 | +0.1 | +0.66 | +0.00 / -0.00 | +0.5 | - | ok |
| Cinematic Backings | Backing Vocals | strong | +168.6 | +2.9 | +3.3 | -0.8 | +0.75 | -0.25 / -8.23 | +0.0 | - | ok |
| Dense Choir | Backing Vocals | extreme | +169.2 | +6.9 | +3.6 | -1.3 | +0.47 | +0.05 / -7.99 | +1.1 | - | ok |
| Gang Vocals | Backing Vocals | extreme | +173.1 | +9.4 | +5.7 | -3.3 | +0.21 | -1.03 / -5.53 | +0.8 | - | ok |
| Harmony Pair Tight | Backing Vocals | moderate | +163.8 | +4.7 | +1.5 | -0.7 | +0.68 | -0.57 / -4.50 | -0.0 | - | ok |
| Intimate Backings | Backing Vocals | subtle | +152.7 | -2.1 | -1.9 | -2.2 | +0.93 | +0.46 / -1.78 | +0.3 | - | ok |
| Layered Chorus | Backing Vocals | strong | +164.3 | +1.2 | +1.2 | -2.0 | +0.82 | +0.68 / -6.13 | +0.8 | - | ok |
| Left/Right Backings | Backing Vocals | moderate | +164.0 | +2.4 | -0.5 | -3.2 | +0.78 | -0.87 / -3.07 | -0.6 | - | ok |
| Pop Choir | Backing Vocals | strong | +168.0 | +4.8 | +3.0 | -1.0 | +0.63 | -0.72 / -4.46 | -0.1 | - | ok |
| Soft Choir | Backing Vocals | moderate | +166.3 | +4.4 | +2.4 | -0.7 | +0.67 | -0.27 / -4.33 | +0.2 | - | ok |
| Stereo Harmony | Backing Vocals | moderate | +168.6 | +2.1 | +3.4 | -0.8 | +0.82 | +0.46 / -2.99 | +0.6 | - | ok |
| Whisper Backings | Backing Vocals | subtle | +160.1 | +1.6 | +0.7 | -0.3 | +0.84 | +0.31 / -0.70 | +0.4 | - | ok |
| Wide Backings | Backing Vocals | strong | +170.7 | +3.7 | +4.4 | -3.4 | +0.71 | +2.64 / -1.41 | +3.0 | - | ok |
| Ambient Spread | Creative Stereo | strong | +171.5 | +3.4 | +8.0 | +0.3 | +0.72 | +0.00 / -0.00 | +0.3 | - | ok |
| Animated Synth | Creative Stereo | strong | +166.5 | +2.9 | +3.1 | -1.5 | +0.75 | -0.28 / -0.33 | +0.0 | - | ok |
| Breathing Width | Creative Stereo | moderate | -0.0 | +0.1 | +0.1 | +0.2 | +0.86 | +0.00 / -0.00 | +0.0 | - | ok |
| Cinematic Spread | Creative Stereo | strong | +169.8 | +2.7 | +6.1 | -0.7 | +0.76 | +0.25 / -0.04 | +0.5 | - | ok |
| Depth Field | Creative Stereo | strong | +166.0 | +2.3 | +0.6 | +1.2 | +0.78 | -0.00 / -0.00 | +0.2 | - | ok |
| Dotted Eighth Pan | Creative Stereo | moderate | +169.0 | +4.3 | +4.2 | -2.2 | +0.66 | -0.44 / -0.57 | +0.0 | - | ok |
| Experimental Field | Creative Stereo | extreme | +176.9 | +12.2 | +11.3 | -12.5 | -0.11 | -3.20 / -7.99 | -0.0 | - | ok |
| Extreme Modulation | Creative Stereo | extreme | +175.9 | +9.6 | +9.7 | -6.2 | +0.20 | -5.00 / -5.22 | -3.1 | - | ok |
| Frequency Placement | Creative Stereo | strong | +164.4 | +5.2 | +5.9 | -2.9 | +0.77 | -0.25 / -0.90 | +0.4 | - | ok |
| Moving Stereo | Creative Stereo | moderate | +167.5 | +3.0 | +3.3 | -1.6 | +0.74 | -0.34 / -0.41 | -0.0 | - | ok |
| Pan Eighths | Creative Stereo | moderate | +167.9 | +3.6 | +3.9 | -2.0 | +0.71 | -0.38 / -0.45 | -0.0 | - | ok |
| Pan Sixteenths S&H | Creative Stereo | moderate | +165.9 | +2.6 | +2.8 | -1.4 | +0.76 | -0.30 / -0.42 | -0.1 | - | ok |
| Ping-Pong Tremolo | Creative Stereo | moderate | +174.1 | +8.1 | +8.2 | -5.1 | +0.35 | -4.25 / -4.46 | -2.8 | - | ok |
| Random Pan Drift | Creative Stereo | moderate | +163.1 | +1.2 | +1.5 | -0.7 | +0.82 | -0.17 / -0.35 | -0.1 | - | ok |
| Rotating Doubles | Creative Stereo | strong | +165.6 | +2.7 | +3.1 | -1.2 | +0.79 | +0.25 / -0.00 | +0.5 | - | ok |
| Rotating Pad | Creative Stereo | moderate | +162.9 | +1.5 | +1.6 | -0.7 | +0.81 | -0.12 / -0.15 | +0.0 | - | ok |
| Shimmering Stereo | Creative Stereo | strong | +164.8 | +1.3 | +3.7 | -1.5 | +0.83 | +0.51 / -0.33 | +0.6 | - | ok |
| Slow Rotation 2 Bars | Creative Stereo | moderate | +167.4 | +3.4 | +3.3 | -1.6 | +0.72 | -0.35 / -0.41 | +0.0 | - | ok |
| Stereo Motion | Creative Stereo | moderate | +165.2 | +1.7 | +4.1 | +0.6 | +0.81 | +0.00 / -0.00 | +0.1 | - | ok |
| Tremolo Quarter Triplets | Creative Stereo | moderate | +167.9 | +3.7 | +3.6 | -1.8 | +0.70 | -3.04 / -3.17 | -2.7 | - | ok |
| Ultra Wide | Creative Stereo | extreme | +178.8 | +5.6 | +11.6 | -8.1 | +0.57 | -1.51 / -9.99 | -0.8 | - | ok |
| Wide Texture | Creative Stereo | strong | +166.2 | -0.4 | +10.2 | -1.1 | +0.88 | -0.00 / -0.00 | -0.0 | - | ok |
| Width Pulse Bar | Creative Stereo | moderate | -0.0 | +1.2 | +1.2 | +1.2 | +0.83 | +0.00 / -0.00 | +0.1 | - | ok |
| Eight Voice Ensemble | Doubling & Ensemble | extreme | +166.8 | +2.2 | +3.4 | -1.8 | +0.78 | +0.95 / -0.66 | +1.1 | - | ok |
| Four Voice Ensemble | Doubling & Ensemble | strong | +163.8 | +1.6 | +2.3 | -1.6 | +0.81 | +0.60 / -0.02 | +0.7 | - | ok |
| Guitar Doubler Loose | Doubling & Ensemble | moderate | +165.8 | +2.3 | +3.3 | -0.9 | +0.78 | +0.38 / -0.05 | +0.6 | - | ok |
| Guitar Doubler Tight | Doubling & Ensemble | moderate | +164.5 | +1.7 | +3.2 | -0.9 | +0.81 | +0.65 / -0.32 | +0.8 | - | ok |
| Keys Ensemble | Doubling & Ensemble | moderate | +162.0 | +0.9 | +1.5 | -1.1 | +0.84 | +0.52 / -0.00 | +0.6 | - | ok |
| Micro-Pitch Ensemble | Doubling & Ensemble | moderate | +164.4 | +1.8 | +2.8 | -0.7 | +0.80 | +0.39 / -0.00 | +0.5 | - | ok |
| Mono-Proof Guitar Double | Doubling & Ensemble | moderate | +168.5 | +4.6 | +6.8 | +0.3 | +0.65 | +0.00 / -0.00 | +0.5 | - | ok |
| Natural Chorus | Doubling & Ensemble | moderate | +163.4 | +1.3 | +2.4 | -0.8 | +0.82 | +0.45 / -0.00 | +0.6 | - | ok |
| Slow Wander Double | Doubling & Ensemble | moderate | +162.8 | +1.3 | +2.0 | -0.7 | +0.83 | +0.25 / -0.19 | +0.3 | - | ok |
| Stereo Texture | Doubling & Ensemble | strong | +165.5 | +1.7 | +3.3 | -1.2 | +0.80 | +0.52 / -0.00 | +0.7 | - | ok |
| Synth Unison 6 | Doubling & Ensemble | moderate | +167.5 | +2.1 | +4.2 | -1.7 | +0.79 | +1.52 / -0.00 | +1.7 | - | ok |
| Tight Ensemble | Doubling & Ensemble | moderate | +155.7 | -0.1 | +0.8 | -1.2 | +0.87 | +0.94 / -0.00 | +0.9 | - | ok |
| Vintage Ensemble | Doubling & Ensemble | moderate | +165.0 | +1.6 | +1.6 | -1.2 | +0.81 | +0.83 / -0.54 | +1.0 | - | ok |
| Wide Ensemble | Doubling & Ensemble | strong | +168.0 | +3.6 | +5.1 | -1.0 | +0.71 | +0.46 / -0.07 | +0.8 | - | ok |
| Acoustic Bus | Genre | moderate | +150.1 | -0.2 | +0.4 | -7.7 | +0.88 | +0.02 / -0.00 | +0.0 | - | ok |
| Acoustic Vocal | Genre | moderate | +150.5 | -0.6 | -0.3 | -8.9 | +0.89 | +0.35 / -1.27 | +0.3 | - | ok |
| Ambient Bus | Genre | moderate | +169.6 | +2.2 | +7.9 | -6.8 | +0.79 | +0.00 / -0.00 | +0.2 | - | ok |
| Ambient Vocal | Genre | moderate | +164.0 | +2.7 | +1.4 | -8.8 | +0.77 | +0.38 / -1.37 | +0.6 | - | ok |
| Broadcast Bus | Genre | moderate | -0.3 | -2.8 | -2.3 | -11.3 | +0.93 | +0.08 / -0.00 | -0.1 | - | ok |
| Broadcast Voice | Genre | moderate | -0.0 | -13.6 | -12.0 | -20.0 | +0.99 | -0.01 / -0.08 | -0.3 | - | ok |
| Cinematic Bus | Genre | moderate | +168.4 | +1.8 | +6.4 | -7.3 | +0.80 | +0.00 / -0.00 | +0.2 | - | ok |
| Cinematic Vocal | Genre | moderate | +164.7 | -0.2 | +1.6 | -8.9 | +0.87 | -0.44 / -7.71 | -0.5 | - | ok |
| EDM Bus | Genre | moderate | +160.2 | -1.2 | +4.9 | -8.0 | +0.90 | +0.06 / -0.00 | -0.0 | - | ok |
| EDM Vocal | Genre | moderate | +169.2 | +3.3 | +3.4 | -8.6 | +0.74 | +1.40 / -0.73 | +1.7 | - | ok |
| Electronic Bus | Genre | moderate | +158.4 | -0.9 | +3.5 | -8.1 | +0.90 | +0.04 / -0.00 | -0.0 | - | ok |
| Electronic Vocal | Genre | moderate | +166.5 | +0.8 | +2.5 | -8.9 | +0.86 | +0.29 / -3.14 | +0.3 | - | ok |
| Hip-Hop Bus | Genre | moderate | +146.1 | -0.9 | -0.1 | -9.2 | +0.89 | +0.07 / -0.00 | +0.0 | - | ok |
| Hip-Hop Vocal | Genre | moderate | +160.4 | +1.0 | +0.2 | -9.1 | +0.84 | +0.57 / -4.56 | +0.6 | - | ok |
| Indie Bus | Genre | moderate | +160.6 | +0.1 | +2.2 | -7.9 | +0.87 | +0.02 / -0.00 | +0.0 | - | ok |
| Indie Vocal | Genre | moderate | +163.6 | +2.6 | +1.1 | -9.1 | +0.77 | +1.21 / -0.25 | +1.4 | - | ok |
| Metal Bus | Genre | moderate | -0.1 | +0.8 | +1.0 | -7.9 | +0.84 | +0.04 / -0.00 | +0.1 | - | ok |
| Metal Vocal | Genre | moderate | +167.5 | +4.5 | +2.8 | -9.0 | +0.65 | +0.97 / -3.71 | +1.5 | - | ok |
| Orchestral Bus | Genre | moderate | -0.0 | +0.8 | +0.8 | -5.7 | +0.84 | -0.00 / -0.00 | +0.1 | - | ok |
| Orchestral Vocal | Genre | moderate | +164.7 | +3.1 | +1.6 | -9.0 | +0.74 | -0.21 / -3.91 | +0.1 | - | ok |
| Podcast Bus | Genre | moderate | -0.4 | -5.3 | -4.9 | -14.2 | +0.96 | +0.10 / -0.00 | -0.1 | - | ok |
| Podcast Voice | Genre | moderate | -0.0 | -8.7 | -8.0 | -15.8 | +0.98 | -0.01 / -0.06 | -0.3 | - | ok |
| Pop Bus | Genre | moderate | +155.7 | -1.0 | +2.4 | -8.3 | +0.90 | +0.06 / -0.00 | -0.0 | - | ok |
| Pop Vocal | Genre | moderate | +165.3 | +3.0 | +1.6 | -9.0 | +0.77 | +0.31 / -5.04 | +0.6 | - | ok |
| R&B Bus | Genre | moderate | +155.9 | -1.0 | +2.5 | -8.1 | +0.90 | +0.04 / -0.00 | -0.0 | - | ok |
| R&B Vocal | Genre | moderate | +158.6 | +1.8 | +0.2 | -8.8 | +0.81 | -0.53 / -1.90 | -0.4 | - | ok |
| Rock Bus | Genre | moderate | +158.6 | +0.1 | +1.0 | -8.4 | +0.87 | +0.04 / -0.00 | +0.0 | - | ok |
| Rock Vocal | Genre | moderate | +169.5 | +4.6 | +3.9 | -8.6 | +0.66 | +1.57 / -3.05 | +2.1 | - | ok |
| Trap Bus | Genre | moderate | +149.7 | -1.5 | +1.2 | -8.5 | +0.90 | +0.06 / -0.00 | -0.0 | - | ok |
| Trap Vocal | Genre | moderate | +166.1 | +0.2 | +2.1 | -8.7 | +0.86 | +0.10 / -2.13 | +0.1 | - | ok |
| 808 Mono | Instrument Imaging | moderate | -0.0 | -2.4 | -0.0 | -8.0 | +0.92 | -0.00 / -0.00 | -0.1 | side <150 Hz -42.7 dB | ok |
| Acoustic Duo | Instrument Imaging | moderate | -0.0 | -0.1 | -0.0 | -0.0 | +0.87 | -0.01 / -0.04 | -0.0 | - | ok |
| Acoustic Guitar Spread | Instrument Imaging | moderate | +160.7 | -0.6 | +3.7 | -8.1 | +0.89 | -0.00 / -0.00 | -0.0 | - | ok |
| Bass Guitar Mono | Instrument Imaging | moderate | -0.0 | -0.6 | +0.8 | -7.1 | +0.88 | -0.00 / -0.00 | -0.0 | side <150 Hz -34.9 dB | ok |
| Brass Spread | Instrument Imaging | moderate | -0.0 | +1.4 | +1.6 | -7.2 | +0.82 | -0.00 / -0.00 | +0.1 | - | ok |
| Choir Pad Width | Instrument Imaging | moderate | +162.4 | +0.1 | +4.7 | +0.1 | +0.88 | +0.00 / -0.00 | +0.0 | - | ok |
| Clean Guitar Chorus | Instrument Imaging | moderate | +163.2 | +1.1 | +2.4 | -0.8 | +0.83 | +0.39 / -0.00 | +0.5 | - | ok |
| Drum Bus Wide Safe | Instrument Imaging | moderate | +159.9 | -0.3 | +3.7 | -7.6 | +0.88 | -0.00 / -0.00 | -0.0 | - | ok |
| Drum Room Width | Instrument Imaging | moderate | -0.0 | +2.7 | +2.9 | -5.8 | +0.77 | -0.00 / -0.00 | +0.3 | - | ok |
| Electric Guitar Width | Instrument Imaging | moderate | -0.0 | +1.7 | +1.6 | -7.1 | +0.81 | -0.00 / -0.00 | +0.1 | - | ok |
| Haas Guitar Spread | Instrument Imaging | strong | +166.8 | +8.1 | +10.2 | -12.6 | +0.36 | -3.97 / -8.95 | -2.6 | - | ok |
| Harp & Mallets | Instrument Imaging | moderate | -0.0 | +0.6 | +3.5 | +0.0 | +0.85 | -0.00 / -0.00 | +0.0 | - | ok |
| Hi-Hat Placement | Instrument Imaging | moderate | +166.9 | +1.9 | +3.4 | +0.4 | +0.85 | -0.33 / -0.33 | -0.2 | - | ok |
| Keys Low Left High Right | Instrument Imaging | moderate | +162.2 | +4.2 | +4.0 | -2.4 | +0.81 | -0.19 / -0.55 | +0.3 | - | ok |
| Mandolin & Banjo Spread | Instrument Imaging | moderate | -0.0 | +0.5 | +2.9 | +0.6 | +0.85 | -0.00 / -0.00 | +0.0 | - | ok |
| Organ Width | Instrument Imaging | moderate | +164.9 | +0.6 | +3.7 | -7.9 | +0.85 | -0.00 / -0.00 | +0.0 | - | ok |
| Overheads Open | Instrument Imaging | moderate | -0.0 | +0.5 | +2.6 | +0.5 | +0.85 | -0.00 / -0.00 | +0.0 | - | ok |
| Overheads Tight | Instrument Imaging | moderate | -0.0 | -1.9 | -0.0 | -3.4 | +0.91 | -0.00 / -0.00 | -0.1 | - | ok |
| Pad Expansion | Instrument Imaging | strong | +171.3 | +3.5 | +8.0 | -6.6 | +0.72 | -0.00 / -0.00 | +0.4 | - | ok |
| Percussion Spread | Instrument Imaging | moderate | -0.0 | +1.4 | +3.5 | -1.9 | +0.82 | -0.00 / -0.00 | +0.1 | - | ok |
| Piano Width | Instrument Imaging | moderate | -0.0 | +1.2 | +2.6 | -4.4 | +0.83 | -0.00 / -0.00 | +0.1 | - | ok |
| Plucks Spread | Instrument Imaging | moderate | +156.5 | -0.1 | +1.7 | +0.0 | +0.88 | +0.00 / -0.00 | -0.0 | - | ok |
| Stereo Keys | Instrument Imaging | moderate | +168.7 | +2.3 | +6.0 | -7.7 | +0.78 | -0.00 / -0.00 | +0.2 | - | ok |
| String Ensemble | Instrument Imaging | strong | +163.4 | +1.1 | +2.1 | -8.7 | +0.83 | +0.43 / -0.43 | +0.5 | - | ok |
| Strummed Guitar Double | Instrument Imaging | moderate | +161.6 | +1.4 | +2.8 | -8.1 | +0.82 | +0.32 / -0.06 | +0.4 | - | ok |
| Synth Bass Width | Instrument Imaging | moderate | -0.0 | +3.5 | +4.1 | -3.8 | +0.72 | -0.00 / -0.00 | +0.4 | - | ok |
| Synth Spread | Instrument Imaging | strong | +164.9 | +0.1 | +6.5 | -7.4 | +0.88 | -0.00 / -0.00 | +0.0 | - | ok |
| Tom Spread | Instrument Imaging | moderate | -0.0 | +1.9 | +3.5 | -0.5 | +0.80 | -0.00 / -0.00 | +0.2 | - | ok |
| Transient-Safe Wide Pad | Instrument Imaging | strong | +170.9 | +3.1 | +8.0 | -7.0 | +0.74 | -0.00 / -0.00 | +0.3 | - | ok |
| Violin Section | Instrument Imaging | moderate | +158.3 | +0.1 | +1.8 | +0.0 | +0.86 | +0.00 / -0.00 | +0.0 | - | ok |
| Wide Guitar | Instrument Imaging | strong | +165.6 | +1.9 | +3.6 | -8.2 | +0.79 | +0.51 / -0.00 | +0.7 | - | ok |
| Acoustic Master | Mastering | subtle | +142.4 | -0.1 | +0.1 | -7.3 | +0.87 | -0.00 / -0.00 | -0.0 | - | ok |
| Ambient Master | Mastering | subtle | +154.8 | -0.2 | +1.3 | -7.9 | +0.88 | -0.00 / -0.00 | -0.0 | - | ok |
| Classical Master | Mastering | subtle | -0.0 | -0.0 | +0.0 | -2.7 | +0.87 | +0.00 / -0.00 | +0.0 | - | ok |
| Club Low End | Mastering | moderate | -0.0 | -0.0 | -0.0 | -7.8 | +0.87 | -0.00 / -0.00 | -0.0 | side <150 Hz -24.7 dB | ok |
| Controlled Side | Mastering | subtle | -0.0 | -0.0 | +0.0 | -5.7 | +0.87 | +0.00 / -0.00 | +0.0 | S/M +7.6 > +1.9 dB | ok |
| EDM Master | Mastering | subtle | +150.3 | -0.3 | +0.5 | -8.6 | +0.88 | -0.00 / -0.00 | -0.0 | - | ok |
| Gentle Stereo Expansion | Mastering | moderate | -0.0 | +0.9 | +1.4 | -5.0 | +0.84 | -0.00 / -0.00 | +0.1 | - | ok |
| High-Frequency Width | Mastering | subtle | -0.0 | +0.1 | +1.7 | +0.1 | +0.87 | +0.00 / -0.00 | +0.0 | - | ok |
| Hip-Hop Master | Mastering | subtle | +140.8 | -0.5 | +0.1 | -8.7 | +0.88 | -0.00 / -0.00 | -0.0 | - | ok |
| Jazz Master | Mastering | subtle | +140.8 | -0.1 | +0.1 | -6.5 | +0.87 | -0.00 / -0.00 | -0.0 | - | ok |
| Lead Lift | Mastering | moderate | -2.5 | -1.9 | -2.2 | -0.4 | +0.91 | +1.86 / -0.00 | +1.8 | - | ok |
| Lead Tuck | Mastering | moderate | +2.5 | +1.6 | +2.1 | +0.3 | +0.82 | -1.61 / -2.50 | -1.5 | - | ok |
| Low-End Anchor | Mastering | subtle | -0.0 | -0.1 | -0.0 | -7.1 | +0.87 | -0.00 / -0.00 | -0.0 | side <150 Hz -14.2 dB | ok |
| Metal Master | Mastering | subtle | +142.4 | -0.2 | +0.1 | -8.5 | +0.88 | -0.00 / -0.00 | -0.0 | - | ok |
| Mid Focus | Mastering | subtle | -0.2 | -0.2 | -0.2 | -0.6 | +0.87 | +0.05 / -0.00 | +0.0 | - | ok |
| Natural Mastering | Mastering | subtle | +144.9 | -0.1 | +0.1 | -7.9 | +0.87 | -0.00 / -0.00 | -0.0 | - | ok |
| Podcast Master | Mastering | subtle | -0.0 | -1.5 | -0.9 | -9.2 | +0.90 | -0.00 / -0.00 | -0.1 | - | ok |
| Pop Master | Mastering | subtle | +148.4 | -0.2 | +0.3 | -8.3 | +0.88 | -0.00 / -0.00 | -0.0 | - | ok |
| Real Sides Up | Mastering | moderate | -0.0 | +1.2 | +1.7 | -7.3 | +0.83 | +0.69 / -0.01 | +0.8 | - | ok |
| Rock Master | Mastering | subtle | +144.9 | -0.2 | +0.1 | -8.3 | +0.87 | -0.00 / -0.00 | -0.0 | - | ok |
| Stereo Stability | Mastering | subtle | -0.0 | -0.0 | -0.0 | -4.7 | +0.87 | +0.00 / -0.00 | -0.0 | - | ok |
| Streaming Mono-Safe | Mastering | subtle | -0.0 | -0.2 | -0.0 | -9.8 | +0.87 | -0.00 / -0.00 | -0.0 | S/M +7.6 > -2.2 dB | ok |
| Subtle Master Width | Mastering | subtle | -0.0 | +0.2 | +1.5 | +0.2 | +0.86 | -0.00 / -0.00 | +0.0 | - | ok |
| Transparent Width | Mastering | subtle | +146.8 | -0.1 | +0.2 | -3.5 | +0.87 | +0.00 / -0.00 | -0.0 | - | ok |
| Vinyl Fold Master | Mastering | moderate | -0.0 | -0.6 | -0.0 | -17.9 | +0.88 | +0.00 / -0.00 | -0.0 | side <150 Hz -34.1, mono <150 Hz +22.9 dB | ok |
| Vinyl Master Safe | Mastering | moderate | -0.0 | -0.6 | -0.0 | -15.4 | +0.88 | -0.00 / -0.00 | -0.0 | side <150 Hz -34.1 dB | ok |
| Wide but Controlled | Mastering | moderate | +152.8 | -0.2 | +0.8 | -8.2 | +0.88 | -0.00 / -0.00 | -0.0 | - | ok |
| Asymmetry Correction | Stereo Repair | strong | -0.0 | -0.2 | -0.0 | +0.0 | +0.87 | -0.02 / -0.09 | -0.0 | bal +7.3 > +0.8 dB | ok |
| Auto Stereo Repair | Stereo Repair | moderate | -0.0 | -0.0 | +0.0 | -17.5 | +0.87 | +0.00 / -0.00 | +0.0 | corr -0.87 > +0.87 | ok |
| Bass Center | Stereo Repair | moderate | -0.0 | -0.2 | -0.0 | -7.7 | +0.88 | -0.00 / -0.00 | -0.0 | side <150 Hz -19.6 dB | ok |
| Cassette Azimuth | Stereo Repair | moderate | -0.0 | -0.5 | -0.3 | -8.8 | +0.88 | -0.00 / -0.01 | -0.0 | corr +0.30 > +0.88 | ok |
| Center Recovery | Stereo Repair | moderate | -0.0 | -0.2 | -0.0 | +0.0 | +0.87 | -0.01 / -0.06 | -0.0 | bal +7.3 > +1.4 dB | ok |
| Delayed Mic Fix | Stereo Repair | moderate | -0.0 | -0.0 | -0.0 | +0.0 | +0.87 | -0.00 / -0.01 | -0.0 | corr +0.30 > +0.87 | ok |
| DI And Amp Aligned | Stereo Repair | moderate | -0.0 | -0.1 | -0.0 | -0.0 | +0.87 | -0.01 / -0.06 | -0.0 | corr +0.30 > +0.87 | ok |
| Fake Stereo Tamer | Stereo Repair | moderate | -0.0 | -1.4 | -0.0 | -18.2 | +0.90 | -0.00 / -0.00 | -0.1 | S/M +7.6 > -10.6 dB | ok |
| Interview Two Mics | Stereo Repair | moderate | -0.0 | -0.1 | -0.0 | +0.0 | +0.87 | -0.00 / -0.01 | -0.0 | corr +0.30 > +0.87 | ok |
| Inverted Channel Fix | Stereo Repair | moderate | +355.8 | +22.5 | +22.9 | -15.3 | -0.87 | -11.25 / -61.98 | +0.0 | corr -0.87 > +0.87 | ok |
| Live Board Mix | Stereo Repair | moderate | -0.0 | -0.2 | -0.0 | -14.0 | +0.87 | -0.00 / -0.00 | -0.0 | side <150 Hz -21.1 dB | ok |
| Low-End Stabilizer | Stereo Repair | moderate | -0.0 | -1.7 | -0.0 | -7.9 | +0.91 | -0.00 / -0.00 | -0.1 | - | ok |
| Mono Compatibility | Stereo Repair | moderate | -0.0 | -0.2 | -0.0 | -10.2 | +0.88 | -0.00 / -0.00 | -0.0 | S/M +7.6 > -2.6 dB | ok |
| Mono Loss Per Band | Stereo Repair | moderate | -0.0 | -0.1 | +0.0 | -7.8 | +0.87 | +0.00 / -0.00 | -0.0 | S/M +7.6 > -0.2 dB | ok |
| Narrow Mix Repair | Stereo Repair | moderate | +158.8 | -0.3 | +2.7 | -8.2 | +0.88 | -0.00 / -0.00 | -0.0 | - | ok |
| One Channel Low | Stereo Repair | moderate | -0.0 | -0.2 | -0.0 | -0.0 | +0.87 | -0.02 / -0.10 | -0.0 | bal +7.3 > +0.2 dB | ok |
| Out-of-Phase Bass Rescue | Stereo Repair | moderate | -0.0 | -0.6 | -0.0 | -15.2 | +0.88 | +0.00 / -0.00 | -0.0 | side <150 Hz -26.6, mono <150 Hz +30.3 dB | ok |
| Phase Recovery | Stereo Repair | moderate | -0.0 | -0.0 | -0.0 | +0.0 | +0.87 | -0.00 / -0.01 | -0.0 | corr -0.87 > +0.87 | ok |
| Phone Video Audio | Stereo Repair | moderate | -0.0 | -0.7 | -0.0 | -7.9 | +0.89 | -0.01 / -0.05 | -0.1 | bal +7.3 > +1.6 dB | ok |
| Side Reduction | Stereo Repair | moderate | -0.0 | -0.0 | +0.0 | -8.5 | +0.87 | +0.00 / -0.00 | +0.0 | S/M +7.6 > -0.8 dB | ok |
| Stereo Focus | Stereo Repair | moderate | -0.2 | -1.9 | -0.3 | -3.2 | +0.91 | +0.05 / -0.00 | -0.1 | - | ok |
| Stereo Rebalance | Stereo Repair | moderate | -0.0 | -0.2 | -0.0 | -0.0 | +0.87 | -0.01 / -0.08 | -0.0 | bal +7.3 > +1.6 dB | ok |
| Two Microphones Aligned | Stereo Repair | moderate | -0.0 | -0.0 | +0.0 | +0.0 | +0.87 | +0.00 / -0.00 | +0.0 | corr +0.30 > +0.87 | ok |
| Vinyl Rip Cleanup | Stereo Repair | moderate | -0.0 | -0.7 | -0.0 | -16.9 | +0.89 | -0.00 / -0.00 | -0.0 | side <150 Hz -35.6 dB | ok |
| Wide Reverb Tamer | Stereo Repair | moderate | -0.0 | -0.0 | +0.0 | -6.1 | +0.87 | +0.00 / -0.00 | +0.0 | S/M +7.6 > +1.5 dB | ok |
| Analyzer Only | Utility | subtle | -0.0 | -0.0 | +0.0 | +0.0 | +0.87 | +0.00 / -0.00 | +0.0 | - | ok |
| Center Only | Utility | extreme | -0.0 | -168.3 | -167.8 | -172.2 | +1.00 | -2.07 / -14.68 | -2.4 | - | ok |
| Center Removed | Utility | extreme | +177.9 | +6.4 | +14.9 | +1.1 | +0.55 | -6.45 / -61.27 | -5.5 | - | ok |
| Correlation Analysis | Utility | subtle | -0.0 | -0.0 | +0.0 | +0.0 | +0.87 | +0.00 / -0.00 | +0.0 | - | ok |
| Delta Monitor | Utility | subtle | -0.0 | -0.0 | +0.0 | +0.0 | +0.87 | +0.00 / -0.00 | +0.0 | - | ok |
| Full Mono | Utility | moderate | -0.0 | -170.4 | -169.2 | -184.9 | +1.00 | +0.00 / -0.00 | -0.3 | - | ok |
| Mid/Side Monitor | Utility | subtle | -0.0 | -0.0 | +0.0 | +0.0 | +0.87 | +0.00 / -0.00 | +0.0 | - | ok |
| Mono Below 150 Hz | Utility | moderate | -0.0 | -0.6 | -0.0 | -7.9 | +0.88 | -0.00 / -0.00 | -0.0 | side <150 Hz -26.6 dB | ok |
| Mono Below 80 Hz | Utility | moderate | -0.0 | -0.1 | -0.0 | -5.6 | +0.87 | -0.00 / -0.00 | -0.0 | side <150 Hz -8.6 dB | ok |
| Mono Check | Utility | subtle | -0.0 | -0.0 | +0.0 | +0.0 | +0.87 | +0.00 / -0.00 | +0.0 | - | ok |
| Phase Inspection | Utility | subtle | -0.0 | -0.0 | +0.0 | +0.0 | +0.87 | +0.00 / -0.00 | +0.0 | - | ok |
| Reference Matching | Utility | subtle | -0.0 | -0.0 | +0.0 | +0.0 | +0.87 | +0.00 / -0.00 | +0.0 | - | ok |
| Safe Widening | Utility | moderate | +162.5 | +0.6 | +2.4 | -8.7 | +0.85 | -0.00 / -0.00 | +0.0 | - | ok |
| Stereo Check | Utility | subtle | -0.0 | -0.0 | +0.0 | +0.0 | +0.87 | +0.00 / -0.00 | +0.0 | - | ok |
| Swap-Free Narrow 50 | Utility | moderate | -0.0 | -6.0 | -6.0 | -6.0 | +0.97 | +0.00 / -0.00 | -0.2 | - | ok |
| Ad-Lib Width | Vocal Imaging | strong | +179.6 | +11.1 | +11.7 | -15.4 | +0.02 | -5.22 / -19.34 | -2.6 | - | ok |
| Bright Vocal Spread | Vocal Imaging | moderate | +161.0 | -1.5 | +6.6 | -6.8 | +0.91 | -0.00 / -0.00 | -0.1 | - | ok |
| Centered Vocal | Vocal Imaging | moderate | -0.0 | -0.2 | -0.0 | +0.0 | +0.87 | -0.01 / -0.07 | -0.0 | - | ok |
| Falsetto Air | Vocal Imaging | subtle | -0.0 | +0.3 | +2.0 | +0.5 | +0.86 | -0.00 / -0.00 | +0.0 | - | ok |
| Intimate Vocal | Vocal Imaging | moderate | -0.3 | -3.8 | -1.8 | -11.2 | +0.94 | +0.06 / -0.00 | -0.1 | - | ok |
| Modern Pop Vocal | Vocal Imaging | moderate | +158.2 | -1.4 | +3.9 | -8.1 | +0.91 | +0.06 / -0.00 | -0.0 | - | ok |
| Natural Vocal Width | Vocal Imaging | subtle | +154.8 | -0.1 | +1.3 | -2.7 | +0.87 | +0.00 / -0.00 | -0.0 | - | ok |
| Rap Vocal Center | Vocal Imaging | moderate | -0.3 | -5.4 | -4.8 | -13.9 | +0.96 | +0.08 / -0.00 | -0.1 | - | ok |
| Rock Vocal Width | Vocal Imaging | moderate | +160.3 | -0.6 | +2.2 | -9.0 | +0.89 | +0.04 / -0.00 | -0.0 | - | ok |
| Smooth Vocal Spread | Vocal Imaging | moderate | +160.0 | +0.5 | +1.3 | -8.9 | +0.86 | -0.00 / -0.00 | +0.0 | - | ok |
| Soft Stereo Lead | Vocal Imaging | subtle | +163.3 | +0.6 | +3.2 | -2.1 | +0.86 | -0.04 / -1.12 | -0.0 | - | ok |
| Spoken Word Center | Vocal Imaging | moderate | -0.0 | -6.2 | -6.0 | -6.0 | +0.97 | -0.00 / -0.00 | -0.2 | - | ok |
| Stable Vocal Center | Vocal Imaging | moderate | +157.6 | +0.3 | +1.2 | -3.3 | +0.86 | +0.00 / -0.00 | +0.0 | - | ok |
| Stereo FX Tamer | Vocal Imaging | moderate | -0.0 | -0.2 | -0.0 | +0.0 | +0.87 | -0.00 / -0.00 | -0.0 | - | ok |
| Vocal Air Spread | Vocal Imaging | subtle | -0.0 | +0.2 | +3.3 | -2.4 | +0.86 | -0.00 / -0.00 | +0.0 | - | ok |
| Vocal Bus Width | Vocal Imaging | moderate | -0.0 | +0.3 | +2.6 | -7.0 | +0.86 | -0.00 / -0.00 | +0.0 | - | ok |
| Vocal Presence Width | Vocal Imaging | moderate | +155.4 | -0.4 | +1.2 | -3.5 | +0.88 | +0.10 / -0.00 | +0.1 | - | ok |
| Wide Lead | Vocal Imaging | strong | +163.7 | -0.4 | +5.6 | -8.1 | +0.89 | -0.00 / -0.00 | -0.0 | - | ok |
| Aggressive Double | Voice Doubling | extreme | +168.8 | +1.3 | +3.4 | -0.9 | +0.82 | +1.56 / -4.85 | +1.7 | - | ok |
| Airy Double | Voice Doubling | moderate | +165.5 | +2.9 | +1.9 | -0.4 | +0.74 | +0.03 / -3.99 | +0.3 | - | ok |
| Dark Double | Voice Doubling | moderate | +166.9 | +1.9 | +2.2 | -0.8 | +0.79 | +1.12 / -11.05 | +1.3 | - | ok |
| Doubles Keep Breaths | Voice Doubling | subtle | +165.9 | +1.8 | +1.7 | -0.5 | +0.80 | +0.72 / -3.23 | +0.9 | - | ok |
| Doubles Without Consonants | Voice Doubling | moderate | +165.8 | +3.7 | +2.0 | -0.8 | +0.70 | +1.47 / -0.00 | +1.9 | - | ok |
| High Voice Double | Voice Doubling | moderate | +165.4 | +0.1 | +1.9 | -0.4 | +0.86 | +0.24 / -3.16 | +0.2 | - | ok |
| Humanized Double | Voice Doubling | moderate | +166.1 | +1.9 | +2.1 | -0.7 | +0.79 | +1.44 / -2.21 | +1.6 | - | ok |
| Intimate Double | Voice Doubling | subtle | +144.7 | +0.1 | -0.0 | -0.1 | +0.87 | -0.13 / -1.77 | -0.1 | - | ok |
| Layered Vocal | Voice Doubling | strong | +161.0 | +0.5 | +0.5 | -0.9 | +0.85 | +0.55 / -2.06 | +0.6 | - | ok |
| Locked Pitch Double | Voice Doubling | subtle | +161.7 | +0.6 | +1.0 | -0.6 | +0.85 | -0.13 / -3.89 | -0.1 | - | ok |
| Low Voice Double | Voice Doubling | moderate | +167.2 | +3.2 | +2.3 | -0.7 | +0.73 | -0.19 / -4.79 | +0.1 | - | ok |
| Modern ADT | Voice Doubling | moderate | +159.4 | +0.4 | +0.1 | -0.7 | +0.85 | +0.27 / -10.75 | +0.3 | - | ok |
| Natural Double Wide 4 | Voice Doubling | moderate | +167.5 | +3.9 | +2.9 | -1.1 | +0.70 | +0.10 / -1.84 | +0.5 | - | ok |
| Natural Double | Voice Doubling | moderate | +166.0 | +3.7 | +2.0 | -0.8 | +0.70 | +1.47 / -0.00 | +1.9 | - | ok |
| Note-Level Double | Voice Doubling | moderate | +165.9 | +2.8 | +2.4 | -1.1 | +0.76 | +1.17 / -0.72 | +1.4 | - | ok |
| Phrase-Locked Double | Voice Doubling | moderate | +166.9 | -0.3 | +2.3 | -0.9 | +0.87 | +0.75 / -5.69 | +0.7 | - | ok |
| Pop Double | Voice Doubling | moderate | +166.8 | +4.9 | +2.7 | -0.7 | +0.63 | -0.56 / -4.78 | +0.0 | - | ok |
| Rock Double | Voice Doubling | strong | +170.4 | +2.8 | +5.0 | -0.9 | +0.75 | +1.76 / -1.40 | +2.0 | - | ok |
| Same Vibrato Double | Voice Doubling | subtle | +163.2 | +0.6 | +1.0 | -0.6 | +0.84 | +0.16 / -1.35 | +0.2 | - | ok |
| Soft Double | Voice Doubling | subtle | +151.1 | -0.2 | -0.1 | -0.2 | +0.88 | +0.28 / -1.40 | +0.3 | - | ok |
| Stereo Double | Voice Doubling | moderate | +167.1 | +1.3 | +2.7 | -0.4 | +0.84 | +0.52 / -1.04 | +0.6 | - | ok |
| Subtle Double | Voice Doubling | subtle | +149.3 | -0.1 | +0.0 | -0.1 | +0.87 | +0.14 / -0.31 | +0.1 | - | ok |
| Thick Double | Voice Doubling | strong | +159.5 | +1.6 | -0.1 | -1.3 | +0.81 | +0.98 / -1.86 | +1.1 | - | ok |
| Tight Double | Voice Doubling | moderate | +160.8 | +0.3 | +0.6 | -0.6 | +0.85 | +0.64 / -5.33 | +0.7 | - | ok |
| Tight Quad | Voice Doubling | moderate | +162.9 | -3.0 | +0.6 | -0.9 | +0.93 | +2.49 / -3.08 | +2.3 | - | ok |
| Two Singers | Voice Doubling | moderate | +167.0 | +3.9 | +2.8 | -0.7 | +0.71 | +0.49 / -3.84 | +0.9 | - | ok |
| Vanishing Double | Voice Doubling | moderate | +172.9 | +7.5 | +7.2 | +0.3 | +0.40 | +0.00 / -0.00 | +1.2 | - | ok |
| Vintage ADT | Voice Doubling | moderate | -0.8 | -0.6 | -0.5 | -0.5 | +0.88 | +0.59 / -4.07 | +0.6 | - | ok |
| Whisper Double | Voice Doubling | moderate | +150.1 | +0.1 | +0.0 | -0.1 | +0.87 | +0.44 / -0.70 | +0.4 | - | ok |
| Wide Double | Voice Doubling | strong | +169.9 | +3.6 | +4.0 | -0.7 | +0.72 | +0.25 / -2.06 | +0.6 | - | ok |
| Wide Hook, Clean Mono | Voice Doubling | strong | +174.6 | +7.1 | +7.1 | +0.3 | +0.44 | +0.00 / -0.00 | +1.1 | - | ok |
