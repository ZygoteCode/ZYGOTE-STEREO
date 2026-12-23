"""Generates the factory presets of ZYGOTE STEREO (presets/factory/<category>/<slug>.json).

Every preset is written out explicitly below: its parameters, the source it is meant for, the result
it aims at, its intensity, its limits and how to gain-match it. Values are in the parameters' natural
units (width 0..2 = 0..200 %, percentages as 0..1, gains in dB, choices by name). Anything not set
keeps its default (an exact identity). validation/validate_presets.py renders every preset and
checks it against its stated intent; the report is docs/validation/PRESETS.md.

Run:  python scripts/make_presets.py
"""
from __future__ import annotations

import json
import re
import shutil
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "presets" / "factory"
PRESETS: list[dict] = []

# Intensity labels used in the descriptions (and checked by the validation script).
SUBTLE, MODERATE, STRONG, EXTREME = "subtle", "moderate", "strong", "extreme"


ENGINE = "Engine 0.3"   # written into every preset: a later version will play them as they were made


def P(category: str, name: str, desc: str, source: str, goal: str, intensity: str, limits: str, params: dict,
      mode: str = "", gain: str = "Gain-matched within 0.5 dB: compare with BYPASS directly.", mono_safe: bool = True,
      wider: int = 0, repairs: str = "") -> None:
    """wider: +1 the preset should widen (output S/M above input), -1 narrow, 0 no requirement.
    mono_safe: no band of the mono fold-down may lose more than 1.5 dB (level change within 1 dB).
    repairs: the defect the preset corrects (polarity, delay, balance, side, bass, fold); the validation
    renders it on material with that defect and checks the correction (validation/validate_presets.py)."""
    params = {"engine": ENGINE, **params}
    PRESETS.append(dict(category=category, name=name, description=desc, intendedSource=source, expectedBehavior=goal,
                        intensity=intensity, limitations=limits, processingMode=mode, gainMatching=gain,
                        parameters=params, monoSafe=mono_safe, wider=wider, repairs=repairs))


# Shorthands -------------------------------------------------------------------------------------
def wide(w, mode="Decorrelate", **kw):
    d = {"width": w, "widthMode": mode}
    d.update(kw)
    return d


def guard(i=0.5, floor=0.0, mono=0.0, **kw):
    d = {"integrity": i, "correlationFloor": floor}
    if mono:
        d["monoBelow"] = mono
    d.update(kw)
    return d


def merge(*ds):
    out = {}
    for d in ds:
        out.update(d)
    return out


def doubler(voices=2, mix=0.5, spread=0.8, detune=1.0, delay=1.0, rate=0.4, depth=0.0, drift=0.3, tone=0.0, hpf=120.0,
            attack=0.5, seed=1, levels=None, pans=None, delays=None, detunes=None):
    d = {"doublerOn": True, "doublerVoices": voices, "doublerMix": mix, "doublerSpread": spread, "doublerDetune": detune,
         "doublerDelay": delay, "doublerModRate": rate, "doublerModDepth": depth, "doublerDrift": drift, "doublerTone": tone,
         "doublerHpf": hpf, "doublerAttack": attack, "doublerSeed": seed}
    for key, vals in (("voiceLevel", levels), ("voicePan", pans), ("voiceDelay", delays), ("voiceDetune", detunes)):
        if vals:
            for k, v in enumerate(vals, 1):
                d[f"{key}{k}"] = v
    return d


def vocal(style, voices=2, mix=0.5, spread=0.8, timing=0.5, pitch=0.5, timbre=0.3, cons=0.6, breaths=0.5, hpf=150.0, tone=0.0,
          seed=1, phrase=True):
    return {"vocalOn": True, "vocalStyle": style, "vocalVoices": voices, "vocalMix": mix, "vocalSpread": spread,
            "vocalTiming": timing, "vocalPitch": pitch, "vocalTimbre": timbre, "vocalConsonants": cons, "vocalBreaths": breaths,
            "vocalHpf": hpf, "vocalTone": tone, "vocalSeed": seed, "vocalPhrase": phrase}


def bands(n, xovers, widths, sides=None, mids=None):
    choice = {1: "1", 2: "2", 3: "3", 4: "4", 6: "6", 8: "8"}[n]
    d = {"bands": choice}
    for k, f in enumerate(xovers, 1):
        d[f"crossover{k}"] = f
    for k, w in enumerate(widths, 1):
        d[f"bandWidth{k}"] = w
    for k, s in enumerate(sides or [], 1):
        d[f"bandSide{k}"] = s
    for k, m in enumerate(mids or [], 1):
        d[f"bandMid{k}"] = m
    return d


def repair(**kw):
    d = {"repairOn": True}
    d.update(kw)
    return d


def shaper(**kw):
    d = {"shaperOn": True}
    d.update(kw)
    return d


def motion(mode="Auto-Pan", rate=0.5, depth=0.5, shape="Sine", sync=False, division="1/4", phase=0.0):
    return {"motionOn": True, "motionMode": mode, "motionRate": rate, "motionDepth": depth, "motionShape": shape,
            "motionSync": sync, "motionDivision": division, "motionPhase": phase}


HAAS_LIMIT = "Haas widening changes the mono fold-down (comb filter): check MONITOR > Mono before committing."

# =================================================================================================
# A. Vocal Imaging (lead vocals: the centre is sacred, width only around it)
# =================================================================================================
A = "Vocal Imaging"
P(A, "Centered Vocal", "Pulls a lead that leans or smears back to a solid centre: coherent rebalance plus centre recovery.",
  "Lead vocal, stereo-recorded or with stereo effects printed", "A focused, centred lead; ambience keeps its width", MODERATE,
  "Moves panned elements of a stereo vocal bus towards the centre too.", merge(repair(balanceFix=0.7, centerRecovery=0.6)), wider=-1)
P(A, "Intimate Vocal", "Narrow, close and present: side down in the presence band, slight centre focus, tight bass.",
  "Close-miked lead vocal with room or stereo reverb", "A close, dry-feeling lead", MODERATE, "Reduces the size of printed reverbs.",
  merge(bands(3, [250, 4000], [0.6, 0.7, 0.85]), shaper(centerFocus=0.35), guard(0.3, 0.2, 120)), wider=-1)
P(A, "Natural Vocal Width", "A little air around the lead: decorrelated width above 1.2 kHz only, centre untouched.",
  "Mono lead vocal on a stereo track", "Slightly wider lead with an unchanged mono fold-down", SUBTLE,
  "On a dry mono vocal the added width is subtle by design.", merge(wide(1.25, "Spectral"), guard(0.4, 0.2)), wider=1)
P(A, "Wide Lead", "A wide lead for dense pop arrangements: spectral decorrelation with the integrity guard holding the floor.",
  "Mono lead vocal", "Wider, larger lead; mono identical", STRONG, "Can sound processed on exposed, sparse mixes.",
  merge(wide(1.7, "Spectral"), guard(0.6, 0.1, 150)), wider=1)
P(A, "Soft Stereo Lead", "Gentle decorrelation with a softer, more open centre (negative focus).",
  "Breathy or soft lead vocal", "A softer, more enveloping lead", SUBTLE, "Lowers the presence of the centre slightly.",
  merge(wide(1.35, "Decorrelate", decorrelationLow=400), shaper(centerFocus=-0.25), guard(0.4, 0.15)), wider=1)
P(A, "Modern Pop Vocal", "Focused centre, airy wide top: presence focus plus brighter side.",
  "Pop lead vocal", "Upfront lead with a shimmering width in the air band", MODERATE, "Adds side brightness: watch sibilance.",
  merge(wide(1.4, "Spectral"), shaper(centerFocus=0.3, sideTilt=3.0), guard(0.5, 0.1, 140)), wider=1)
P(A, "Rock Vocal Width", "Solid centre and a moderate decorrelated spread that stays out of the guitars' low mids.",
  "Rock lead vocal", "A lead that holds the centre against wide guitars", MODERATE, "Little effect on fully mono recordings below 500 Hz.",
  merge(wide(1.3, "Decorrelate", decorrelationLow=500), shaper(centerFocus=0.2), guard(0.5, 0.2, 150)), wider=1)
P(A, "Bright Vocal Spread", "Width only in the brilliance band with a brighter side.",
  "Dark or dull lead vocal", "Air and spread on top, centre unchanged", MODERATE, "Emphasises breaths and sibilants in the side.",
  merge(wide(1.5, "Spectral"), shaper(sideTilt=6.0), guard(0.5, 0.1, 150)), wider=1)
P(A, "Smooth Vocal Spread", "Width with a darker side: spread without harshness.",
  "Bright or harsh lead vocal", "Wide but smooth", MODERATE, "Less air than the Bright variant.",
  merge(wide(1.45, "Spectral"), shaper(sideTilt=-4.0), guard(0.5, 0.1, 150)), wider=1)
P(A, "Stable Vocal Center", "Keeps attacks centred and lets only tails widen: a lead that never wobbles.",
  "Lead vocal with stereo delays and reverb printed", "Stable centre, wide tails", MODERATE, "Tail widening needs decays to act on.",
  merge(wide(1.2), {"transientCenter": 0.7, "tailWidth": 0.4}, guard(0.5, 0.1)), wider=1)
P(A, "Vocal Presence Width", "Presence focus in the centre, width below and above it.",
  "Lead vocal in a busy mix", "Intelligible centre, wider surroundings", MODERATE, "The 2.5 kHz focus adds presence: compare level-matched.",
  merge(shaper(centerFocus=0.5), wide(1.3, "Spectral"), guard(0.4, 0.15)), wider=1)
P(A, "Vocal Air Spread", "Six bands: only the air band (above 10 kHz) is widened.",
  "Lead vocal, any", "Airier top without touching the body", SUBTLE, "Inaudible on band-limited sources.",
  merge(bands(4, [2000, 6000, 10000], [1.0, 1.0, 1.25, 1.6]), guard(0.4, 0.1)), wider=1)

# =================================================================================================
# B. Voice Doubling (ZVPI; the lead stays dry and centred, doubles carry the variation)
# =================================================================================================
B = "Voice Doubling"
VD = [
    ("Natural Double", "Natural Double", 2, 0.45, 0.85, 0.5, 0.5, MODERATE, "Two natural secondary takes left and right."),
    ("Tight Double", "Tight Double", 2, 0.4, 0.7, 0.35, 0.4, MODERATE, "Tight timing and pitch: a disciplined double."),
    ("Soft Double", "Intimate Double", 2, 0.3, 0.6, 0.5, 0.4, SUBTLE, "A soft double under the lead."),
    ("Wide Double", "Wide Double", 2, 0.5, 1.0, 0.55, 0.5, STRONG, "Hard-spread double for wide choruses."),
    ("Pop Double", "Pop Double", 2, 0.5, 0.9, 0.45, 0.45, MODERATE, "Bright, slightly detuned pop double."),
    ("Rock Double", "Rock Double", 2, 0.55, 1.0, 0.6, 0.6, STRONG, "Loose, wide rock double."),
    ("Intimate Double", "Intimate Double", 1, 0.3, 0.4, 0.4, 0.35, SUBTLE, "One close double, barely off centre."),
    ("Thick Double", "Thick Vocal", 4, 0.45, 0.6, 0.45, 0.45, STRONG, "Four close voices: thickness rather than width."),
    ("Aggressive Double", "Aggressive Ensemble", 4, 0.5, 1.0, 0.6, 0.7, EXTREME, "Loud, wide, detuned layer."),
    ("Subtle Double", "Subtle Ensemble", 2, 0.25, 0.6, 0.4, 0.35, SUBTLE, "A barely noticeable thickener."),
    ("Humanized Double", "Natural Double", 2, 0.45, 0.85, 0.75, 0.7, MODERATE, "More timing and pitch independence per phrase."),
    ("Stereo Double", "Stereo Vocal Layer", 2, 0.45, 1.0, 0.3, 0.3, MODERATE, "A tight stereo layer."),
    ("Vintage ADT", "Artificial Double Tracking", 1, 0.5, 0.0, 0.4, 0.5, MODERATE, "Tape-style ADT behind the lead (centred)."),
    ("Modern ADT", "Artificial Double Tracking", 2, 0.45, 0.7, 0.45, 0.45, MODERATE, "ADT copies spread left and right."),
    ("Layered Vocal", "Thick Vocal", 3, 0.45, 0.8, 0.5, 0.5, STRONG, "Three layered secondary performances."),
]
for name, style, n, mix, spread, timing, pitch, inten, what in VD:
    P(B, name, what + " Consonants are tamed in the doubles and breaths kept out.", "Lead vocal (mono)",
      "Secondary performances that do not flam on consonants", inten,
      "Simulated variation, not a recorded second take; very fast passages blur.",
      vocal(style, n, mix, spread, timing, pitch), mode="ZVPI", gain="Doubles add level (about +1 to +3 dB): use AUTO GAIN to compare.",
      mono_safe=False, wider=1 if spread > 0.2 else 0)
for k, (name, style, n, mix, spread) in enumerate([
        ("Natural Double Wide 4", "Natural Double", 4, 0.4, 1.0), ("Tight Quad", "Tight Double", 4, 0.35, 0.8),
        ("Dark Double", "Natural Double", 2, 0.45, 0.85), ("Airy Double", "Pop Double", 2, 0.4, 0.9),
        ("Whisper Double", "Intimate Double", 2, 0.25, 0.6)], 2):
    tone = -0.4 if "Dark" in name else (0.4 if "Airy" in name else 0.0)
    P(B, name, f"{style} profile with {n} voices" + (", darker doubles" if tone < 0 else ", brighter doubles" if tone > 0 else "") + ".",
      "Lead vocal (mono)", "A doubled lead with a distinct character", MODERATE, "Simulated variation, not a second take.",
      vocal(style, n, mix, spread, tone=tone, seed=k), mode="ZVPI", gain="Doubles add level: use AUTO GAIN to compare.", mono_safe=False, wider=1)

# =================================================================================================
# C. Backing Vocals
# =================================================================================================
C = "Backing Vocals"
P(C, "Left/Right Backings", "Backing vocal split into two spread performances; the source itself narrowed.",
  "Backing vocal (mono)", "Backings that sit at the sides", MODERATE, "Best on sustained harmonies.",
  merge(vocal("Soft Backing Vocal", 2, 0.6, 1.0), {"width": 0.7}), mode="ZVPI", mono_safe=False, wider=1,
  gain="Doubles add level: use AUTO GAIN.")
P(C, "Wide Backings", "Four wide backing performances with the integrity guard.", "Backing vocals", "A wide backing bed", STRONG,
  "Very wide: check the mono fold-down.", merge(vocal("Wide Double", 4, 0.5, 1.0), guard(0.4, 0.0)), mode="ZVPI", mono_safe=False, wider=1,
  gain="Doubles add level: use AUTO GAIN.")
P(C, "Soft Choir", "Choir-like spread, soft and darker.", "Sustained backing harmonies", "A soft choir pad", MODERATE,
  "Long variations: not for rhythmic parts.", vocal("Choir-Like", 6, 0.5, 0.9, tone=-0.3), mode="ZVPI", mono_safe=False, wider=1,
  gain="Doubles add level: use AUTO GAIN.")
P(C, "Pop Choir", "Bright, wide group of eight.", "Pop backing vocals", "A large pop choir", STRONG, "Eight voices: CPU is higher.",
  vocal("Choir-Like", 8, 0.55, 1.0, tone=0.2), mode="ZVPI", mono_safe=False, wider=1, gain="Doubles add level: use AUTO GAIN.")
P(C, "Dense Choir", "Eight voices with strong timing and pitch variation.", "Backing harmonies", "A dense choir", EXTREME,
  "Smears consonants of fast lyrics.", vocal("Choir-Like", 8, 0.65, 1.0, 0.8, 0.8), mode="ZVPI", mono_safe=False, wider=1,
  gain="Doubles add level: use AUTO GAIN.")
P(C, "Airy Backings", "Spread backings with an airy, high-passed double layer.", "Backing vocals", "Light, airy backings", MODERATE,
  "Thin on low voices.", merge(vocal("Soft Backing Vocal", 4, 0.5, 0.9, hpf=300, tone=0.4), wide(1.2, "Spectral")), mode="ZVPI",
  mono_safe=False, wider=1, gain="Doubles add level: use AUTO GAIN.")
P(C, "Intimate Backings", "Two close soft doubles, narrow source.", "Quiet backing vocals", "Close, intimate backings", SUBTLE,
  "Modest width by design.", merge(vocal("Intimate Double", 2, 0.4, 0.6), {"width": 0.8}), mode="ZVPI", mono_safe=False, wider=0,
  gain="Doubles add level: use AUTO GAIN.")
P(C, "Stereo Harmony", "Stereo layer with gentle detune for harmony stacks.", "Harmony vocals", "Wide, blended harmonies", MODERATE,
  "Detune thickens: avoid on exposed solo lines.", vocal("Stereo Vocal Layer", 4, 0.5, 1.0), mode="ZVPI", mono_safe=False, wider=1,
  gain="Doubles add level: use AUTO GAIN.")
P(C, "Layered Chorus", "Six layered voices for a chorus lift.", "Chorus backing vocals", "A big chorus layer", STRONG,
  "Large level increase: gain-match.", vocal("Thick Vocal", 6, 0.55, 0.9), mode="ZVPI", mono_safe=False, wider=1,
  gain="Doubles add level (+3 dB or more): use AUTO GAIN.")
P(C, "Cinematic Backings", "Long, wide, high-passed cinematic layer.", "Pads of voices, ooh/aah", "A cinematic vocal bed", STRONG,
  "Long delays: rhythmic material blurs.", vocal("Cinematic Vocal", 6, 0.6, 1.0), mode="ZVPI", mono_safe=False, wider=1,
  gain="Doubles add level: use AUTO GAIN.")

# =================================================================================================
# D. Instrument Imaging
# =================================================================================================
D = "Instrument Imaging"
P(D, "Wide Guitar", "Mono guitar opened with the ZVDA doubler (two voices left/right) and a mono-safe low end.",
  "Mono electric or acoustic guitar", "A wide guitar from one take", STRONG, "Doubling, not a real second take.",
  merge(doubler(2, 0.6, 1.0, drift=0.4, hpf=150), guard(0.4, 0.0, 120)), mode="ZVDA", mono_safe=False, wider=1,
  gain="Doubles add level: use AUTO GAIN.")
P(D, "Acoustic Guitar Spread", "Spectral width above 300 Hz on a stereo or mono acoustic guitar.", "Acoustic guitar",
  "Spread strings, solid body", MODERATE, "", merge(wide(1.5, "Spectral"), guard(0.5, 0.1, 150)), wider=1)
P(D, "Electric Guitar Width", "Stereo electric guitars widened in the mids, low end kept tight.", "Stereo electric guitar bus",
  "Wider guitars with a tight low end", MODERATE, "", merge(bands(3, [250, 3000], [0.9, 1.4, 1.2]), guard(0.5, 0.1, 120)), wider=1)
P(D, "Piano Width", "Stereo piano: bass narrowed, mids and top widened.", "Stereo piano", "A wider but stable piano", MODERATE,
  "Close-miked pianos can already be very wide.", merge(bands(3, [200, 2000], [0.7, 1.2, 1.35]), guard(0.5, 0.1)), wider=0)
P(D, "Stereo Keys", "Decorrelated width for mono keys and electric pianos.", "Mono keys, Rhodes, Wurlitzer", "Stereo keys", MODERATE,
  "", merge(wide(1.6, "Decorrelate", decorrelationLow=200), guard(0.5, 0.1, 120)), wider=1)
P(D, "Synth Spread", "Wide spectral spread for mono synth leads and plucks.", "Mono synth", "A wide synth", STRONG, "",
  merge(wide(1.8, "Spectral"), guard(0.6, 0.0, 120)), wider=1)
P(D, "Pad Expansion", "Very wide pads with tail widening.", "Pads, ambient keys", "A big, wide pad", STRONG, "",
  merge(wide(1.8, "Decorrelate", decorrelationLow=200), {"tailWidth": 0.5}, guard(0.5, -0.1, 120)), wider=1)
P(D, "Drum Room Width", "Room mics opened up while attacks stay centred.", "Stereo drum room mics", "Big room, centred hits", MODERATE,
  "", merge(wide(1.4, "Classic"), {"transientCenter": 0.6, "tailWidth": 0.4}, guard(0.5, 0.0, 100)), wider=1)
P(D, "Percussion Spread", "Percussion widened above 500 Hz.", "Percussion bus", "Spread percussion", MODERATE, "",
  merge(bands(2, [500], [1.0, 1.5]), guard(0.4, 0.1)), wider=1)
P(D, "String Ensemble", "Strings widened with the doubler in ensemble mode (four voices, slow drift).", "String section or pad",
  "A larger ensemble", STRONG, "Simulated ensemble, not more players.",
  merge(doubler(4, 0.45, 0.9, detune=0.6, depth=2.0, drift=0.5, hpf=200), guard(0.4, 0.0, 120)), mode="ZVDA", mono_safe=False, wider=1,
  gain="Doubles add level: use AUTO GAIN.")
P(D, "Brass Spread", "Brass section widened in the mids, focus kept.", "Brass section", "A wider brass section", MODERATE, "",
  merge(bands(3, [300, 3000], [1.0, 1.35, 1.2]), guard(0.5, 0.1, 120)), wider=1)
EXTRA_D = [
    ("Overheads Open", "Drum overheads widened above 1 kHz, attacks centred.", "Drum overheads", bands(2, [1000], [1.0, 1.35]),
     {"transientCenter": 0.4}, 1),
    ("Overheads Tight", "Overheads narrowed in the low mids where the kick and snare bleed.", "Drum overheads",
     bands(3, [200, 1200], [0.6, 0.8, 1.0]), {}, -1),
    ("Hi-Hat Placement", "Moves the centre of a hi-hat track to one side, width kept.", "Stereo hi-hat", {}, shaper(position=0.35), 0),
    ("Tom Spread", "Toms spread wider with their low end centred.", "Tom mics bus", bands(2, [300], [0.8, 1.5]), {}, 1),
    ("Choir Pad Width", "Choir pads opened with spectral decorrelation.", "Choir or vocal pads", wide(1.6, "Spectral"), {"tailWidth": 0.3}, 1),
    ("Organ Width", "Organ widened gently, bass mono.", "Organ", wide(1.4, "Decorrelate"), guard(0.4, 0.1, 150), 1),
    ("Harp & Mallets", "Harp, marimba or vibes: wide top, focused low mids.", "Harp, marimba, vibraphone",
     bands(3, [400, 2500], [0.9, 1.2, 1.5]), {}, 1),
    ("Acoustic Duo", "Two mics on one acoustic instrument: aligned and rebalanced.", "Spaced-pair recording of one instrument",
     repair(delayAlign=True, balanceFix=0.4), {}, 0),
    ("Bass Guitar Mono", "Bass DI or amp kept mono below 200 Hz, a little width above.", "Bass guitar", bands(2, [200], [0.0, 1.1]), {}, -1),
    ("808 Mono", "Sub bass made fully mono.", "808, sub bass", {"monoBelow": 250, "monoAmount": 1.0}, {}, -1),  # repairs: bass (below)
    ("Strummed Guitar Double", "A strummed acoustic doubled into a wide pair.", "Mono strummed guitar",
     doubler(2, 0.55, 1.0, detune=0.8, drift=0.5, attack=0.7), guard(0.4, 0.0, 120), 1),
    ("Synth Bass Width", "Synth bass with mono low end and wide harmonics.", "Synth bass", bands(2, [150], [0.0, 1.6]), {}, 1),
    ("Plucks Spread", "Short plucks widened only on their tails.", "Plucked synths", wide(1.3, "Spectral"), {"tailWidth": 0.6}, 1),
    ("Violin Section", "Section strings, a touch of depth and width.", "Violins", wide(1.3, "Spectral"), shaper(depth=0.3), 1),
]
for name, desc, src, a, b, w in EXTRA_D:
    dbl = "doublerOn" in a
    P(D, name, desc, src, desc.split(":")[0], MODERATE, "Effect depends on the source's own width.", merge(a, b),
      mode="ZVDA" if dbl else "", mono_safe=not dbl, wider=w, gain="Doubles add level: use AUTO GAIN." if dbl else
      "Gain-matched within 0.5 dB: compare with BYPASS directly.", repairs="bass" if name in ("808 Mono", "Bass Guitar Mono") else "")

# =================================================================================================
# E. Stereo Repair
# =================================================================================================
E = "Stereo Repair"
P(E, "Center Recovery", "Recovers a smeared or lopsided centre: rebalance plus centre recovery.", "Mixes with a weak centre",
  "A firmer centre", MODERATE, "Also narrows panned elements slightly.", repair(balanceFix=0.6, centerRecovery=0.7), wider=-1,
  repairs="balance")
P(E, "Bass Center", "Everything below 120 Hz to mono, phase-coherent.", "Mixes or stems with wide bass", "Mono bass", MODERATE,
  "Removes intentional bass width.", {"monoBelow": 120, "monoAmount": 1.0}, wider=-1, repairs="bass")
P(E, "Low-End Stabilizer", "Bass mono below 150 Hz and the low mids narrowed.", "Unstable low end", "A stable low end", MODERATE,
  "", merge({"monoBelow": 150}, bands(2, [400], [0.75, 1.0])), wider=-1)
P(E, "Side Reduction", "Side compressed above -6 dB S/M.", "Over-widened mixes", "A controlled side", MODERATE, "",
  repair(sideReduction=0.7, sideCeiling=-6.0), wider=-1, repairs="side")
P(E, "Stereo Rebalance", "Per-band rebalance of a lopsided coherent image.", "Mixes leaning to one side", "A centred image", MODERATE,
  "Evenly spread ambience does not move it; a loud one-sided uncorrelated part does.", repair(balanceFix=0.8), repairs="balance")
P(E, "Asymmetry Correction", "Rebalance with stronger centre recovery, per band.", "Asymmetric stereo recordings", "A symmetric image",
  STRONG, "", repair(balanceFix=0.9, centerRecovery=0.4), wider=-1, repairs="balance")
P(E, "Mono Compatibility", "Guard at a positive correlation floor with mono bass.", "Mixes for mono playback (phones, clubs)",
  "Safe mono fold-down", MODERATE, "Narrows very wide material.", guard(0.9, 0.3, 120), wider=-1, repairs="side")
P(E, "Phase Recovery", "Automatic polarity and delay alignment.", "Recordings with an inverted or delayed channel",
  "A coherent, centred image", MODERATE, "Only fixes a single inverted channel or a constant delay up to 5 ms.",
  repair(polarity="Auto", delayAlign=True), repairs="polarity")
P(E, "Stereo Focus", "Narrows the low mids and focuses the presence band.", "Diffuse mixes", "A more focused image", MODERATE, "",
  merge(bands(3, [250, 2500], [0.7, 0.85, 1.0]), shaper(centerFocus=0.3)), wider=-1)
P(E, "Narrow Mix Repair", "Opens a narrow mix with mono-safe spectral decorrelation.", "Narrow or near-mono mixes", "A wider mix",
  MODERATE, "Cannot recover spatial information that was never recorded.", merge(wide(1.4, "Spectral"), guard(0.6, 0.1, 120)), wider=1)
EXTRA_E = [
    ("Inverted Channel Fix", "Right channel inverted by hand (a wiring error).", repair(polarity="Invert Right"), 0, True),
    ("Delayed Mic Fix", "Constant delay between the two channels removed.", repair(delayAlign=True), 0, True),
    ("Vinyl Rip Cleanup", "Bass mono below 150 Hz and a side ceiling for rumble-wide rips.", merge({"monoBelow": 150}, repair(sideReduction=0.4, sideCeiling=-10)), -1, True),
    ("Cassette Azimuth", "Aligns the channels of an azimuth-misaligned tape transfer; residual treble side held under a ceiling.", repair(delayAlign=True, sideReduction=0.3, sideCeiling=-12), 0, True),
    ("One Channel Low", "Rebalance of a recording with one channel low.", repair(balanceFix=1.0), 0, True),
    ("Live Board Mix", "Board mixes: centre recovery, side ceiling, mono bass.", merge(repair(centerRecovery=0.4, sideReduction=0.4), {"monoBelow": 100}), -1, True),
    ("Fake Stereo Tamer", "Calms an old fake-stereo (Haas/comb) master: side ceiling and mono bass.", merge(repair(sideReduction=0.8, sideCeiling=-8), {"monoBelow": 200}), -1, True),
    ("Phone Video Audio", "Phone recordings: centre recovery and mono bass.", merge(repair(centerRecovery=0.5, balanceFix=0.5), {"monoBelow": 150}), -1, True),
    ("Interview Two Mics", "Two mics on one table: delay aligned, centre recovered.", repair(delayAlign=True, centerRecovery=0.3), 0, True),
    ("Wide Reverb Tamer", "Over-wide reverb returns brought under a side ceiling.", repair(sideReduction=0.6, sideCeiling=-3), -1, True),
]
EXTRA_E_REPAIRS = {"Inverted Channel Fix": "polarity", "Delayed Mic Fix": "delay", "Vinyl Rip Cleanup": "bass", "Cassette Azimuth": "delay",
                   "One Channel Low": "balance", "Live Board Mix": "bass", "Fake Stereo Tamer": "side", "Phone Video Audio": "balance",
                   "Interview Two Mics": "delay", "Wide Reverb Tamer": "side"}
for name, desc, params, w, safe in EXTRA_E:
    fixes = EXTRA_E_REPAIRS.get(name, "")
    # A fixed polarity inversion breaks a healthy recording: it is checked on the defect only.
    P(E, name, desc, desc.split(":")[0], "A corrected stereo image", MODERATE, "Measures first, corrects only what it measures."
      if name != "Inverted Channel Fix" else "Use only on a recording with one channel inverted: on a healthy one it creates the defect.",
      params, wider=w if name != "Inverted Channel Fix" else 0, mono_safe=safe and name != "Inverted Channel Fix", repairs=fixes)

# =================================================================================================
# F. Mastering (conservative: small amounts, guard on, bass mono)
# =================================================================================================
F = "Mastering"
P(F, "Transparent Width", "Spectral width +10 % with the integrity guard: barely more space.", "Full mix", "A touch more space", SUBTLE,
  "", merge(wide(1.1, "Spectral"), guard(0.5, 0.2)), wider=1)
P(F, "Subtle Master Width", "Classic side +1.5 dB above 2 kHz only.", "Full mix", "Subtle top width", SUBTLE, "",
  bands(2, [2000], [1.0, 1.19]), wider=1)
P(F, "Low-End Anchor", "Mono below 100 Hz, nothing else.", "Full mix", "A mono, anchored low end", SUBTLE, "", {"monoBelow": 100}, wider=-1,
  repairs="bass")
P(F, "Controlled Side", "Side ceiling at -4 dB S/M with a gentle ratio.", "Wide full mixes", "A controlled side", SUBTLE, "",
  repair(sideReduction=0.4, sideCeiling=-4), wider=-1, repairs="side")
P(F, "Gentle Stereo Expansion", "Three bands, wider mids and top, mono low end.", "Full mix", "A gently wider master", MODERATE, "",
  merge(bands(3, [150, 3000], [0.9, 1.12, 1.18]), {"monoBelow": 80}), wider=1)
P(F, "Mid Focus", "Centre focus in the presence band.", "Full mix with a weak centre", "A more present centre", SUBTLE, "",
  shaper(centerFocus=0.25))
P(F, "High-Frequency Width", "Width only above 6 kHz.", "Full mix", "Airier stereo top", SUBTLE, "", bands(2, [6000], [1.0, 1.25]), wider=1)
P(F, "Stereo Stability", "Attacks centred, guard at a positive floor.", "Full mix", "A stable stereo image", SUBTLE, "",
  merge({"transientCenter": 0.3}, guard(0.6, 0.3)))
P(F, "Natural Mastering", "Mono bass below 90 Hz, +8 % spectral width, guard on.", "Full mix", "A natural, safe master", SUBTLE, "",
  merge(wide(1.08, "Spectral"), guard(0.5, 0.2, 90)), wider=1)
P(F, "Wide but Controlled", "+20 % spectral width with the guard at 0.1.", "Full mix", "A wider master that keeps its mono", MODERATE, "",
  merge(wide(1.2, "Spectral"), guard(0.7, 0.1, 100)), wider=1)
for g, (w, mono) in {"Pop": (1.12, 100), "EDM": (1.15, 120), "Rock": (1.08, 100), "Hip-Hop": (1.05, 140), "Acoustic": (1.06, 80),
                     "Classical": (1.0, 0), "Jazz": (1.05, 70), "Metal": (1.06, 110), "Ambient": (1.25, 90), "Podcast": (0.9, 150)}.items():
    params = merge(wide(w, "Spectral"), guard(0.5, 0.2, mono)) if mono else merge(wide(w, "Spectral"), guard(0.4, 0.2))
    P(F, f"{g} Master", f"Mastering starting point for {g}: spectral width {int(round(w * 100))} %, guard on"
      + (f", mono below {mono} Hz." if mono else "."), "Full mix", f"A {g.lower()} master with a safe image", SUBTLE,
      "Starting point: adjust Width to the mix.", params, wider=1 if w > 1.0 else (-1 if w < 1.0 else 0))

# =================================================================================================
# G. Creative Stereo
# =================================================================================================
G = "Creative Stereo"
P(G, "Ultra Wide", "Maximum Haas width with the guard: as wide as stereo gets.", "Synths, effects", "Extreme width", EXTREME,
  HAAS_LIMIT, merge(wide(2.0, "Haas", haasMax=15), guard(0.3, -0.3, 150)), mono_safe=False, wider=1)
P(G, "Ambient Spread", "Wide decorrelation, depth and tail widening.", "Pads, ambient", "A spacious field", STRONG, "",
  merge(wide(1.8, "Decorrelate"), shaper(depth=0.6), {"tailWidth": 0.6}), wider=1)
P(G, "Moving Stereo", "Slow auto-pan of the whole image.", "Synths, loops", "Gentle movement", MODERATE, "Movement can distract on leads.",
  motion("Auto-Pan", 0.25, 0.5))
P(G, "Stereo Motion", "Synced width LFO, half-note cycle.", "Pads, arps", "Breathing width", MODERATE, "",
  merge(wide(1.4, "Decorrelate"), motion("Width LFO", depth=0.7, sync=True, division="1/2")), wider=1)
P(G, "Animated Synth", "Synced rotation, quarter notes, triangle.", "Synths", "Animated image", STRONG, "",
  motion("Rotation", depth=0.6, shape="Triangle", sync=True, division="1/4"))
P(G, "Wide Texture", "Spectral width with a bright side.", "Textures, noise", "A wide, glittery texture", STRONG, "",
  merge(wide(1.9, "Spectral"), shaper(sideTilt=6.0)), wider=1)
P(G, "Shimmering Stereo", "Doubler with fast shimmering modulation plus width.", "Pads, guitars", "A shimmering stereo layer", STRONG,
  "Audible modulation by design.", merge(doubler(4, 0.5, 1.0, rate=3.0, depth=8.0, drift=0.6, hpf=300), wide(1.3, "Spectral")),
  mode="ZVDA", mono_safe=False, wider=1, gain="Doubles add level: use AUTO GAIN.")
P(G, "Cinematic Spread", "Large spread with depth and slow drift doubles.", "Cinematic pads, strings", "A cinematic width", STRONG, "",
  merge(wide(1.6, "Decorrelate"), shaper(depth=0.5), doubler(4, 0.35, 1.0, delay=1.6, drift=0.7, hpf=250)), mode="ZVDA",
  mono_safe=False, wider=1, gain="Doubles add level: use AUTO GAIN.")
P(G, "Experimental Field", "Smooth-random rotation and a Haas spread.", "Effects", "An unstable, experimental image", EXTREME, HAAS_LIMIT,
  merge(wide(1.5, "Haas"), motion("Rotation", 0.4, 0.8, "Smooth Random")), mono_safe=False, wider=1)
P(G, "Extreme Modulation", "Fast square tremolo between the channels.", "Synths, rhythmic parts", "Hard stereo chopping", EXTREME,
  "Rhythmic gating effect: the average level drops, in stereo and in mono.", motion("Tremolo", 4.0, 0.9, "Square", phase=180.0),
  mono_safe=False)
for name, mode, div, shape, depth in [("Pan Eighths", "Auto-Pan", "1/8", "Triangle", 0.7), ("Pan Sixteenths S&H", "Auto-Pan", "1/16", "Sample & Hold", 0.6),
                                      ("Tremolo Quarter Triplets", "Tremolo", "1/4 T", "Sine", 0.6), ("Width Pulse Bar", "Width LFO", "1 bar", "Saw", 0.8),
                                      ("Slow Rotation 2 Bars", "Rotation", "2 bars", "Sine", 0.5), ("Random Pan Drift", "Auto-Pan", "4 bars", "Smooth Random", 0.5),
                                      ("Dotted Eighth Pan", "Auto-Pan", "1/8 D", "Sine", 0.6), ("Ping-Pong Tremolo", "Tremolo", "1/8", "Square", 0.8),
                                      ("Breathing Width", "Width LFO", "1/2", "Sine", 0.5), ("Rotating Pad", "Rotation", "1 bar", "Triangle", 0.4)]:
    P(G, name, f"{mode}, synced to {div}, {shape.lower()} LFO.", "Synths, pads, loops", "Tempo-synced movement", MODERATE,
      "Needs the host tempo (free-running at the Rate otherwise)." + (" Level modulation: the average level drops." if mode == "Tremolo" else ""),
      motion(mode, depth=depth, shape=shape, sync=True, division=div, phase=180.0 if mode == "Tremolo" else 0.0),
      mono_safe=mode != "Tremolo")

# =================================================================================================
# H. Doubling & Ensemble (ZVDA)
# =================================================================================================
H = "Doubling & Ensemble"
P(H, "Four Voice Ensemble", "Four doubler voices with natural drift.", "Instruments, synths, voices", "An ensemble from one part", STRONG,
  "Simulated ensemble.", doubler(4, 0.5, 0.9, drift=0.5), mode="ZVDA", mono_safe=False, wider=1, gain="Doubles add level: use AUTO GAIN.")
P(H, "Eight Voice Ensemble", "Eight voices, wide, slow drift.", "Pads, strings, choirs", "A large ensemble", EXTREME, "Highest CPU of the doubler.",
  doubler(8, 0.45, 1.0, drift=0.6), mode="ZVDA", mono_safe=False, wider=1, gain="Doubles add level: use AUTO GAIN.")
P(H, "Micro-Pitch Ensemble", "Classic micro-pitch widening: two voices at -9/+9 cents, short delays.", "Vocals, synths, guitars",
  "Thick, wide micro-pitch", MODERATE, "Static detune can sound chorus-like on sustained notes.",
  doubler(2, 0.5, 1.0, detune=1.0, delay=0.6, depth=0.0, drift=0.1, detunes=[-9, 9]), mode="ZVDA", mono_safe=False, wider=1,
  gain="Doubles add level: use AUTO GAIN.")
P(H, "Natural Chorus", "Two voices with slow periodic modulation.", "Guitars, keys", "A natural chorus", MODERATE, "",
  doubler(2, 0.5, 0.9, rate=0.8, depth=6.0, drift=0.2), mode="ZVDA", mono_safe=False, wider=1, gain="Doubles add level: use AUTO GAIN.")
P(H, "Tight Ensemble", "Four close voices, short delays, low drift.", "Rhythm parts", "A tight ensemble", MODERATE, "",
  doubler(4, 0.45, 0.7, delay=0.5, drift=0.2, attack=0.8), mode="ZVDA", mono_safe=False, wider=1, gain="Doubles add level: use AUTO GAIN.")
P(H, "Wide Ensemble", "Four hard-spread voices.", "Pads, guitars", "A wide ensemble", STRONG, "",
  doubler(4, 0.5, 1.0, drift=0.4, pans=[-1, 1, -0.9, 0.9]), mode="ZVDA", mono_safe=False, wider=1, gain="Doubles add level: use AUTO GAIN.")
P(H, "Stereo Texture", "Six voices with long delays: a textural layer.", "Pads, ambient", "A stereo texture", STRONG, "",
  doubler(6, 0.4, 1.0, delay=1.8, drift=0.8, hpf=250), mode="ZVDA", mono_safe=False, wider=1, gain="Doubles add level: use AUTO GAIN.")
P(H, "Vintage Ensemble", "Darker voices, slow vibrato, 1970s ensemble flavour.", "Strings, organs", "A vintage ensemble", MODERATE,
  "Not an emulation of any hardware.", doubler(4, 0.5, 0.9, rate=0.6, depth=8.0, drift=0.3, tone=-0.5), mode="ZVDA", mono_safe=False, wider=1,
  gain="Doubles add level: use AUTO GAIN.")
for name, v, mix, spread, det, dly, drift, note in [("Guitar Doubler Tight", 2, 0.55, 1.0, 0.5, 0.5, 0.3, "Tight double for rhythm guitars."),
                                                    ("Guitar Doubler Loose", 2, 0.55, 1.0, 1.0, 1.4, 0.7, "Loose double for open strumming."),
                                                    ("Synth Unison 6", 6, 0.5, 1.0, 1.6, 0.4, 0.2, "Unison-style detuned voices."),
                                                    ("Keys Ensemble", 3, 0.45, 0.8, 0.7, 0.8, 0.4, "Subtle ensemble for keys.")]:
    P(H, name, note, "Instruments", note.rstrip("."), MODERATE, "Simulated doubling.", doubler(v, mix, spread, detune=det, delay=dly, drift=drift),
      mode="ZVDA", mono_safe=False, wider=1, gain="Doubles add level: use AUTO GAIN.")

# =================================================================================================
# I. Utility (neutral or single-purpose; MONITOR selects the listening mode, it is not stored)
# =================================================================================================
I = "Utility"
P(I, "Analyzer Only", "Neutral: an exact identity; use the scope, meters and report.", "Anything", "Analysis without processing",
  SUBTLE, "Processes nothing.", {"imagerOn": True})
P(I, "Mono Check", "Neutral settings for checking the mono fold-down: set MONITOR to Mono.", "Anything", "Mono listening", SUBTLE,
  "MONITOR is not stored in presets: select Mono after loading.", {})
P(I, "Stereo Check", "Neutral settings: compare MONITOR Stereo, Side and Mono.", "Anything", "Stereo inspection", SUBTLE, "", {})
P(I, "Correlation Analysis", "Neutral settings for the correlation meter and history.", "Anything", "Correlation inspection", SUBTLE, "", {})
P(I, "Mid/Side Monitor", "Neutral settings: listen to MONITOR Mid and Side.", "Anything", "M/S inspection", SUBTLE, "", {})
P(I, "Delta Monitor", "Neutral settings for delta listening of the processing you add.", "Anything", "Delta inspection", SUBTLE, "", {})
P(I, "Reference Matching", "Neutral settings with AUTO GAIN on, for level-matched comparisons.", "Anything", "Level-matched A/B", SUBTLE,
  "", {"autoGain": True})
P(I, "Safe Widening", "+30 % decorrelated width with the guard at 0.2: mono fold-down unchanged.", "Anything", "Safe width", MODERATE,
  "", merge(wide(1.3, "Decorrelate"), guard(0.7, 0.2, 100)), wider=1)
P(I, "Phase Inspection", "Neutral settings: watch the vectorscope and correlation for phase problems.", "Anything", "Phase inspection",
  SUBTLE, "", {})
for name, params, desc, w in [("Mono Below 80 Hz", {"monoBelow": 80}, "Bass mono at 80 Hz.", -1), ("Mono Below 150 Hz", {"monoBelow": 150}, "Bass mono at 150 Hz.", -1),
                              ("Full Mono", {"width": 0.0}, "Folds the signal to mono.", -1), ("Swap-Free Narrow 50", {"width": 0.5}, "Half the side.", -1)]:
    P(I, name, desc, "Anything", desc.rstrip("."), MODERATE, "", params, wider=w, repairs="bass" if "Below" in name else "")

# =================================================================================================
# J. Genre (one bus starting point and one vocal starting point per genre)
# =================================================================================================
J = "Genre"
GENRES = {
    "EDM": (1.5, "Spectral", 120, 0.3, 3.0), "Pop": (1.3, "Spectral", 110, 0.3, 2.0), "Rock": (1.2, "Decorrelate", 110, 0.2, 0.0),
    "Indie": (1.25, "Decorrelate", 100, 0.1, 1.0), "Metal": (1.15, "Classic", 120, 0.2, 0.0), "Hip-Hop": (1.1, "Spectral", 150, 0.35, 0.0),
    "Trap": (1.15, "Spectral", 160, 0.3, 2.0), "R&B": (1.3, "Spectral", 120, 0.2, 2.0), "Cinematic": (1.6, "Decorrelate", 100, 0.0, 1.0),
    "Ambient": (1.7, "Decorrelate", 90, 0.0, 2.0), "Electronic": (1.4, "Spectral", 120, 0.2, 2.0), "Acoustic": (1.15, "Spectral", 90, 0.1, 0.0),
    "Orchestral": (1.1, "Classic", 70, 0.0, 0.0), "Podcast": (0.6, "Classic", 150, 0.5, 0.0), "Broadcast": (0.8, "Classic", 150, 0.4, 0.0),
}
for g, (w, mode, mono, focus, tilt) in GENRES.items():
    params = merge(wide(w, mode), guard(0.5, 0.1 if w > 1 else 0.3, mono))
    if focus or tilt:
        params.update(shaper(centerFocus=focus, sideTilt=tilt))
    P(J, f"{g} Bus", f"{g} bus starting point: width {int(round(w * 100))} % ({mode}), mono below {mono} Hz"
      + (f", centre focus {int(focus * 100)} %" if focus else "") + (f", side tilt {tilt:+.0f} dB" if tilt else "") + ".",
      "Instrument or mix bus", f"A {g.lower()} stereo bus", MODERATE, "Starting point: adjust to the material.", params,
      wider=1 if w > 1 else -1)
    vstyle = {"EDM": ("Wide Double", 2, 0.45, 1.0, 0.2), "Pop": ("Pop Double", 2, 0.4, 0.9, 0.1), "Rock": ("Rock Double", 2, 0.45, 1.0, 0.0),
              "Indie": ("Natural Double", 2, 0.35, 0.8, -0.1), "Metal": ("Aggressive Ensemble", 4, 0.45, 1.0, 0.1),
              "Hip-Hop": ("Tight Double", 2, 0.35, 0.7, 0.0), "Trap": ("Stereo Vocal Layer", 2, 0.4, 1.0, 0.2),
              "R&B": ("Soft Backing Vocal", 2, 0.35, 0.9, -0.1), "Cinematic": ("Cinematic Vocal", 4, 0.45, 1.0, 0.0),
              "Ambient": ("Choir-Like", 4, 0.4, 1.0, -0.2), "Electronic": ("Stereo Vocal Layer", 4, 0.4, 1.0, 0.3),
              "Acoustic": ("Intimate Double", 2, 0.3, 0.6, -0.1), "Orchestral": ("Choir-Like", 6, 0.4, 0.9, -0.3),
              "Podcast": None, "Broadcast": None}[g]
    if vstyle:
        st, nv, vm, vs, vt = vstyle
        P(J, f"{g} Vocal", f"{g} vocal: {st} profile, {nv} doubles, with a focused, dry centre.", "Lead vocal (mono)", f"A {g.lower()} vocal stack",
          MODERATE, "Simulated doubles.", merge(vocal(st, nv, vm, vs, tone=vt), shaper(centerFocus=0.3), guard(0.3, 0.1, 120)),
          mode="ZVPI", mono_safe=False, wider=1, gain="Doubles add level: use AUTO GAIN.")
    else:
        P(J, f"{g} Voice", f"{g} voice: centred, narrow, mono below 150 Hz, centre recovered.", "Spoken voice",
          "An intelligible centred voice", MODERATE, "Narrows stereo room tone.",
          merge({"width": 0.4 if g == "Podcast" else 0.25, "monoBelow": 150 if g == "Podcast" else 200},
                repair(centerRecovery=0.6, balanceFix=0.6 if g == "Podcast" else 0.8)), wider=-1)


# =================================================================================================
# Additional curated presets (each fills a distinct use case)
# =================================================================================================
P(A, "Rap Vocal Center", "Rap lead: very centred and focused, stereo effects narrowed, mono low end.", "Rap or spoken lead",
  "A dead-centre, punchy lead", MODERATE, "Narrows printed stereo effects.", merge({"width": 0.6}, shaper(centerFocus=0.4), guard(0.4, 0.3, 160)), wider=-1)
P(A, "Spoken Word Center", "Narration: narrow, recovered centre, no stereo room smear.", "Spoken word, voice-over",
  "A clean centred voice", MODERATE, "", merge({"width": 0.5}, repair(centerRecovery=0.7)), wider=-1)
P(A, "Stereo FX Tamer", "Keeps a lead centred while its stereo delays stay wide only in the tails.", "Lead vocal with stereo FX",
  "Dry centre, wide FX tails", MODERATE, "", merge({"transientCenter": 0.8, "tailWidth": 0.3}, repair(centerRecovery=0.4)))
P(A, "Vocal Bus Width", "Vocal bus: mids and top widened, low mids narrowed.", "Vocal bus (lead + backings)", "A wide but solid vocal bus",
  MODERATE, "", merge(bands(3, [300, 3000], [0.8, 1.2, 1.35]), guard(0.5, 0.1, 130)), wider=1)
P(A, "Ad-Lib Width", "Ad-libs pushed wide with Haas spread.", "Ad-lib vocals", "Wide, out-of-the-way ad-libs", STRONG, HAAS_LIMIT,
  merge(wide(1.7, "Haas", haasMax=10), guard(0.3, -0.2, 150)), mono_safe=False, wider=1)
P(A, "Falsetto Air", "Falsetto and breathy highs: width only in the air band, darker side below.", "Falsetto, breathy vocals",
  "Air without hiss in the centre", SUBTLE, "", merge(bands(2, [7000], [0.95, 1.5]), shaper(sideTilt=-2.0)), wider=1)
P(B, "Doubles Without Consonants", "Natural doubles with full consonant anchoring: no doubled S or T at all.", "Lead vocal (mono)",
  "Doubles that vanish on consonants", MODERATE, "Doubles thin out on very consonant-heavy lyrics.",
  vocal("Natural Double", 2, 0.45, 0.85, cons=1.0), mode="ZVPI", mono_safe=False, wider=1, gain="Doubles add level: use AUTO GAIN.")
P(B, "Doubles Keep Breaths", "Natural doubles that keep the breaths (for breathy, intimate styles).", "Breathy lead vocal",
  "Doubles that breathe with the lead", SUBTLE, "Breaths are doubled too.", vocal("Natural Double", 2, 0.4, 0.85, breaths=0.0, seed=3),
  mode="ZVPI", mono_safe=False, wider=1, gain="Doubles add level: use AUTO GAIN.")
P(B, "Phrase-Locked Double", "One fixed variation for the whole take (phrase and note variation off): a consistent double.", "Lead vocal (mono)",
  "A double that never changes character", MODERATE, "No new variation per phrase or note.",
  merge(vocal("Natural Double", 2, 0.45, 0.85, phrase=False, seed=4), {"vocalNotes": 0.0}),
  mode="ZVPI", mono_safe=False, wider=1, gain="Doubles add level: use AUTO GAIN.")
P(B, "Low Voice Double", "Doubles for baritone and bass voices: lower high-pass, darker.", "Low male lead vocal", "A full low double",
  MODERATE, "", vocal("Natural Double", 2, 0.45, 0.85, hpf=80, tone=-0.2, seed=5), mode="ZVPI", mono_safe=False, wider=1,
  gain="Doubles add level: use AUTO GAIN.")
P(B, "High Voice Double", "Doubles for high voices: higher high-pass, brighter.", "Soprano, high lead vocal", "A light, airy double",
  MODERATE, "", vocal("Pop Double", 2, 0.4, 0.9, hpf=250, tone=0.3, seed=6), mode="ZVPI", mono_safe=False, wider=1,
  gain="Doubles add level: use AUTO GAIN.")
P(C, "Gang Vocals", "Eight loose rock voices: a shouted crowd from one take.", "Shouted backing vocals", "A gang-vocal stack", EXTREME,
  "Simulated crowd; very loose timing.", merge(vocal("Rock Double", 8, 0.6, 1.0, 0.8, 0.7), {"outputGain": -2.0}), mode="ZVPI", mono_safe=False, wider=1,
  gain="Doubles add level (+4 dB or more): use AUTO GAIN.")
P(C, "Whisper Backings", "Whispered backings: soft, dark, consonants anchored.", "Whispered vocals", "Soft whisper layers", SUBTLE, "",
  vocal("Soft Backing Vocal", 4, 0.4, 0.9, cons=0.9, tone=-0.4, seed=7), mode="ZVPI", mono_safe=False, wider=1,
  gain="Doubles add level: use AUTO GAIN.")
P(C, "Harmony Pair Tight", "Two tight doubles for a harmony line.", "Harmony vocal", "A tight harmony pair", MODERATE, "",
  vocal("Tight Double", 2, 0.45, 0.9, seed=8), mode="ZVPI", mono_safe=False, wider=1, gain="Doubles add level: use AUTO GAIN.")
P(C, "Backing Pad Wide", "Sustained backings turned into a wide pad: six voices and tail width.", "Sustained ooh/aah backings",
  "A wide vocal pad", STRONG, "", merge(vocal("Choir-Like", 6, 0.5, 1.0, seed=9), {"tailWidth": 0.4}), mode="ZVPI", mono_safe=False,
  wider=1, gain="Doubles add level: use AUTO GAIN.")
P(D, "Clean Guitar Chorus", "Clean guitar with a gentle two-voice chorus (periodic modulation by design).", "Clean electric guitar",
  "A classic clean chorus", MODERATE, "Audible modulation by design.", doubler(2, 0.5, 0.9, rate=0.7, depth=5.0, drift=0.2, hpf=150),
  mode="ZVDA", mono_safe=False, wider=1, gain="Doubles add level: use AUTO GAIN.")
P(D, "Mandolin & Banjo Spread", "Bright plucked strings widened above 1 kHz, attacks centred.", "Mandolin, banjo, bouzouki",
  "A wide, articulate pluck", MODERATE, "", merge(bands(2, [1000], [1.0, 1.4]), {"transientCenter": 0.5}), wider=1)
P(D, "Haas Guitar Spread", "A mono guitar spread with a short Haas delay.", "Mono rhythm guitar", "Wide guitar", STRONG, HAAS_LIMIT,
  merge(wide(1.8, "Haas", haasMax=14), {"monoBelow": 150}), mono_safe=False, wider=1)
P(F, "Vinyl Master Safe", "Vinyl pre-master: mono below 150 Hz and a side ceiling.", "Full mix for vinyl", "A cuttable stereo image",
  MODERATE, "Follow the cutting engineer's own limits.", merge({"monoBelow": 150}, repair(sideReduction=0.5, sideCeiling=-6)), wider=-1,
  repairs="bass")
P(F, "Streaming Mono-Safe", "Guard at a 0.3 correlation floor and mono bass: safe on phones and smart speakers.", "Full mix",
  "A master that survives mono playback", SUBTLE, "", guard(0.8, 0.3, 110), wider=-1, repairs="side")
P(G, "Rotating Doubles", "Doubles plus a slow rotation of the whole image.", "Pads, synths", "Moving doubled layer", STRONG,
  "Audible movement by design.", merge(doubler(3, 0.45, 1.0, drift=0.5), motion("Rotation", 0.15, 0.4, "Smooth Random")), mode="ZVDA",
  mono_safe=False, wider=1, gain="Doubles add level: use AUTO GAIN.")
P(G, "Depth Field", "Strong depth pattern with a darker side: distance impression.", "Pads, ambient, effects", "A deeper field",
  STRONG, "An impression of depth, not a 3D scene.", merge(shaper(depth=0.9, sideTilt=-3.0), wide(1.2, "Decorrelate")), wider=1)


# =================================================================================================
# v0.1 additions: phase-aware bass fold, frequency placement, ASCE Auto, transient-safe widening
# =================================================================================================
P(E, "Out-of-Phase Bass Rescue", "Folds an out-of-phase or very wide bass into the centre and keeps its energy (Fold), "
  "where a plain bass mono would delete it.", "Mixes or stems whose bass cancels in mono",
  "A solid mono bass that survives mono playback", MODERATE, "Folding moves the bass to the centre: intended stereo bass is lost.",
  {"monoBelow": 150, "monoAmount": 1.0, "monoMode": "Fold"}, wider=-1, mono_safe=False, repairs="fold",
  gain="The bass can come back up to +5 dB in mono; stereo level about the same.")
P(E, "Auto Stereo Repair", "ASCE Auto: polarity, delay-free re-centring, bass mono (fold), side ceiling and the "
  "integrity guard engage by themselves while a defect is measured, and release when it is gone.",
  "Problem recordings, unknown material", "Defects corrected without settings", MODERATE,
  "Waits for 1 s of confident detection before acting; a moving image is never corrected.",
  {"asceMode": "Auto"}, mono_safe=False, repairs="polarity")
P(F, "Vinyl Fold Master", "Vinyl pre-master with the bass folded (energy kept) below 150 Hz and a side ceiling.",
  "Full mix for vinyl", "A cuttable low end without losing bass", MODERATE, "Follow the cutting engineer's own limits.",
  merge({"monoBelow": 150, "monoMode": "Fold"}, repair(sideReduction=0.5, sideCeiling=-6)), wider=-1, mono_safe=False, repairs="fold")
P(G, "Frequency Placement", "Low band left of centre, highs to the right: a frequency-dependent placement for "
  "sound design.", "Pads, textures, effects", "A spectrum spread across the image", STRONG,
  "Moves parts of one sound to different places: not for lead elements. A moved band is up to 3 dB lower in mono.",
  merge(bands(3, [400, 3000], [1.0, 1.0, 1.0]), {"bandPan1": -0.5, "bandPan3": 0.6}), mono_safe=False)
P(D, "Keys Low Left High Right", "Piano-like placement: low register to the left, high register to the right.",
  "Mono keys, mono piano", "A keyboard spread by register", MODERATE,
  "Works with sources that span many octaves. Moved bands are up to 1 dB lower in mono.",
  merge(bands(4, [250, 1000, 4000], [1.0, 1.0, 1.0, 1.0]), {"bandPan1": -0.45, "bandPan2": -0.15, "bandPan3": 0.15, "bandPan4": 0.45}), wider=1,
  mono_safe=False)
P(D, "Transient-Safe Wide Pad", "Decorrelated width with the transient guard at 100 %: wide sustain, unsmeared attacks.",
  "Plucked pads, keys, guitars", "Width without smeared attacks", STRONG, "",
  merge(wide(1.8, "Decorrelate"), {"decorrelationGuard": 1.0}, guard(0.5, 0.0, 120)), wider=1)
P(D, "Drum Bus Wide Safe", "Drum bus widened only between the hits: transient guard at 100 %, mono kick.",
  "Drum bus", "Wide room, punchy centred hits", MODERATE, "",
  merge(wide(1.5, "Spectral"), {"decorrelationGuard": 1.0, "transientCenter": 0.4}, guard(0.5, 0.0, 120)), wider=1)
P(B, "Note-Level Double", "Natural doubles with a new pitch miss for every sung note (Notes 100 %).", "Lead vocal (mono)",
  "Doubles that differ note by note like a real second take", MODERATE, "Simulated variation.",
  merge(vocal("Natural Double", 2, 0.45, 0.85, seed=11), {"vocalNotes": 1.0}), mode="ZVPI", mono_safe=False, wider=1,
  gain="Doubles add level: use AUTO GAIN.")
P(B, "Locked Pitch Double", "Natural doubles with the note-level pitch variation off: one pitch offset per phrase.",
  "Lead vocal (mono)", "A steadier double", SUBTLE, "Simulated variation.",
  merge(vocal("Tight Double", 2, 0.4, 0.8, seed=12), {"vocalNotes": 0.0}), mode="ZVPI", mono_safe=False, wider=1,
  gain="Doubles add level: use AUTO GAIN.")


# =================================================================================================
# v0.2 additions: the doubles' own vibrato
# =================================================================================================
P(B, "Two Singers", "Two doubles that perform on their own: vibrato with its own depth, phase and rate, every note missed "
  "differently.", "Lead vocal with vibrato (mono)", "Doubles that read as other takes, not as a chorus effect", MODERATE,
  "Simulated performances, not a second take. Loose by design: use Tight Double for fast lyrics.",
  merge(vocal("Natural Double", 2, 0.45, 0.9, seed=21), {"vocalNotes": 0.7, "vocalVibrato": 1.0}), mode="ZVPI", mono_safe=False,
  wider=1, gain="Doubles add level: use AUTO GAIN.")
P(B, "Same Vibrato Double", "Tight doubles that keep the lead's vibrato exactly: a layer rather than another singer.",
  "Lead vocal with vibrato (mono)", "A locked layer around the lead", SUBTLE, "Reads as one voice, thicker.",
  merge(vocal("Tight Double", 2, 0.4, 0.85, seed=22), {"vocalVibrato": 0.0}), mode="ZVPI", mono_safe=False, wider=1,
  gain="Doubles add level: use AUTO GAIN.")


# =================================================================================================
# v0.3 additions: doubles that vanish in mono, centre extraction, phase alignment, guard per band, bass slopes
# =================================================================================================
VANISH = "In stereo the doubles sit at the sides whatever their pan; in mono they are gone, so the width is all there is to them."
EXTRACT = "Adds 21 ms of latency (11 ms in Eco and Low Latency). What shares the centre with the lead moves with it; separation is partial, not a stem."

P(B, "Vanishing Double", "Two natural doubles in opposite polarity left and right: in mono only the lead is left, untouched.",
  "Lead vocal (mono) for radio, phones, clubs", "Doubled in stereo, the lead alone in mono, no comb filtering", MODERATE, VANISH,
  merge(vocal("Natural Double", 2, 0.45, 0.9, seed=31), {"vocalVanish": 1.0}), mode="ZVPI", wider=1, gain="Doubles add level: use AUTO GAIN.")
P(B, "Wide Hook, Clean Mono", "Four loose doubles for a hook, all of them outside the mono fold-down.", "Hooks and choruses, mono lead",
  "A wall of voices in stereo, one clear voice in mono", STRONG, VANISH,
  merge(vocal("Wide Double", 4, 0.4, 1.0, cons=0.8, seed=32), {"vocalVanish": 1.0}), mode="ZVPI", wider=1, gain="Doubles add level: use AUTO GAIN.")
P(C, "Backings Outside Mono", "Soft backing layers that support the stereo image and leave the mono mix to the lead.", "Backing vocals (mono)",
  "Air around the lead that costs nothing in mono", SUBTLE, VANISH,
  merge(vocal("Soft Backing Vocal", 4, 0.5, 1.0, breaths=0.8, seed=33), {"vocalVanish": 1.0}), mode="ZVPI", wider=1, gain="Gain-matched within 1.5 dB.")
P(H, "Mono-Proof Guitar Double", "Two detuned copies of a mono guitar that cancel in mono.", "Mono electric or acoustic guitar",
  "Double-tracked width, unchanged mono", MODERATE, VANISH,
  merge(doubler(2, 0.55, 1.0, 1.0, 1.0, drift=0.4, attack=0.6, seed=34), {"doublerVanish": 1.0}), wider=1, gain="Doubles add level: use AUTO GAIN.")
P(H, "Slow Wander Double", "Two copies whose pitch wanders by 15 cents either way over half a minute: they are never twice in the same place.",
  "Pads, drones, sustained guitars", "A slow, unrepeating thickness", MODERATE, "Audible detune on exposed solo notes.",
  doubler(2, 0.45, 0.9, 0.5, 1.2, rate=0.03, depth=15.0, drift=0.2, seed=35), mono_safe=False, wider=1, gain="Doubles add level: use AUTO GAIN.")
P(I, "Center Removed", "Takes out what both channels have in common and keeps the rest in stereo.", "Finished stereo mixes: karaoke, practice, checking the sides",
  "A mix without its centred voice, bass and kick", EXTREME, EXTRACT, {"extractOn": True, "extractCenter": -60.0}, mono_safe=False, wider=1,
  gain="Much quieter than the input: use AUTO GAIN to compare.")
P(I, "Center Only", "Keeps what both channels have in common, nothing else.", "Finished stereo mixes: checking the lead, transcription",
  "The centred voice, bass and kick in mono", EXTREME, EXTRACT, {"extractOn": True, "extractSides": -60.0}, mono_safe=False, wider=-1,
  gain="Quieter than the input: use AUTO GAIN to compare.")
P(F, "Lead Lift", "Raises the centre of a finished mix by 2.5 dB without touching what is at the sides.", "Stereo master with a buried lead",
  "A lead closer to the listener", MODERATE, EXTRACT, {"extractOn": True, "extractCenter": 2.5}, mono_safe=False, wider=-1, gain="Adds about 1.5 dB: use AUTO GAIN.")
P(F, "Lead Tuck", "Lowers the centre of a finished mix by 2.5 dB: the band comes forward around the lead.", "Stereo master with a lead too loud",
  "A lead that sits in the mix", MODERATE, EXTRACT, {"extractOn": True, "extractCenter": -2.5}, mono_safe=False, wider=1, gain="Loses about 1.5 dB: use AUTO GAIN.")
P(F, "Real Sides Up", "Raises everything that is not in the centre by 2 dB: panned instruments as well as ambience, not only the difference signal.",
  "Stereo master", "A wider mix whose centre has not moved", MODERATE, EXTRACT, merge({"extractOn": True, "extractSides": 2.0}, guard(0.5, 0.0, 100)), wider=1,
  gain="Adds about 1 dB: use AUTO GAIN.")
P(E, "Two Microphones Aligned", "Delay, polarity and the phase rotations between two microphones on one source, undone.", "Stereo pair, spot and overhead, snare top and bottom",
  "Channels that add up instead of cancelling", MODERATE, "Needs a few seconds of sound to settle. Channels with nothing in common are left alone.",
  repair(phaseAlign=True), repairs="delay")
P(E, "DI And Amp Aligned", "Phase alignment of a direct and a miked channel, then the image brought back to the centre.", "Bass or guitar: DI on one channel, amplifier on the other",
  "A solid sum of both sounds", MODERATE, "Needs a few seconds of sound to settle. The spectrum of each channel does not change.",
  repair(phaseAlign=True, balanceFix=0.6), repairs="delay")
P(E, "Mono Loss Per Band", "The guard works in six bands: only the range that would vanish in mono is narrowed.", "Mixes with wide synths, inverted air or fake-stereo highs",
  "A safe mono fold-down, the rest of the width untouched", MODERATE, "Narrows a band only as far as its correlation asks.",
  merge(guard(1.0, 0.2), {"guardPerBand": True}), wider=-1, repairs="side")
P(F, "Club Low End", "Bass mono below 100 Hz with a slope of 48 dB per octave: nothing of the side reaches the subwoofers, the low mids keep their width.",
  "Masters for clubs", "One solid bass, unchanged width above it", MODERATE, "A steep crossover rings a little longer than the usual one.",
  {"monoBelow": 100, "monoSlope": "48 dB/oct"}, wider=0, repairs="bass")


# =================================================================================================
def slug(s: str) -> str:
    return re.sub(r"[^a-z0-9]+", "-", s.lower()).strip("-")


def main():
    names = [p["name"] for p in PRESETS]
    dupes = {n for n in names if names.count(n) > 1}
    if dupes:
        raise SystemExit(f"duplicate preset names: {sorted(dupes)}")
    seen = {}
    for p in PRESETS:
        key = json.dumps(p["parameters"], sort_keys=True)
        if key in seen and len(p["parameters"]) > 1 and p["category"] != "Utility":
            raise SystemExit(f"identical parameters: {p['name']} and {seen[key]}")
        seen.setdefault(key, p["name"])
    if OUT.exists():
        shutil.rmtree(OUT)
    for p in PRESETS:
        folder = OUT / slug(p["category"])
        folder.mkdir(parents=True, exist_ok=True)
        doc = {"schema": "zygote-stereo-preset", "schemaVersion": 3, "name": p["name"], "category": p["category"],
               "description": p["description"], "intendedSource": p["intendedSource"], "expectedBehavior": p["expectedBehavior"],
               "intensity": p["intensity"], "processingMode": p["processingMode"], "limitations": p["limitations"],
               "gainMatching": p["gainMatching"], "author": "ZygoteCode", "version": "1.0.0",
               "validation": {"monoSafe": p["monoSafe"], "wider": p["wider"], "repairs": p["repairs"]}, "parameters": p["parameters"]}
        (folder / f"{slug(p['category'])}--{slug(p['name'])}.json").write_text(json.dumps(doc, indent=2) + "\n", encoding="utf-8")
    cats = {}
    for p in PRESETS:
        cats[p["category"]] = cats.get(p["category"], 0) + 1
    print(f"{len(PRESETS)} presets: " + ", ".join(f"{k} {v}" for k, v in cats.items()))


if __name__ == "__main__":
    main()
