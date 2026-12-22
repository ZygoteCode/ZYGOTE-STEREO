#pragma once

#include "DSP/Core/DelayLine.h"
#include "DSP/Core/Filters.h"
#include "DSP/Core/Modulation.h"
#include "DSP/Doubler/DoubleVoice.h"
#include "DSP/Doubler/SourceEq.h"
#include "DSP/Engine/Parameters.h"

#include <array>

namespace zygote::stereo
{
/** Causal, low-cost vocal analysis for ZVPI (docs/dsp/voice_doubler.md, "Vocal analysis").
    Bands: body (band-pass 700 Hz, Q 0.6: first formants and voicing), high (high-pass 4 kHz:
    fricatives, sibilants, bursts); envelopes 5 ms; level floor by a slow minimum follower.
      voiced    = S(body - high; 0, 10) S(level - floor; 12, 20)
      consonant = S(high - body; -6, 4) S(level - floor; 8, 16)   (unvoiced, high-frequency)
      breath    = (1 - voiced)(1 - consonant) S(level - floor; 4, 10) (level 15 dB under the phrase)
      pause     = level within 12 dB of the floor; a pause of 120 ms or more ends a phrase
                  (research/vocal_doubling, 4.4).
      syllable  = a voiced onset (voiced > 0.6) after at least 30 ms without voicing (voiced < 0.3):
                  in singing a new syllable is, most of the time, a new note.
    Probabilities in [0, 1], not a phonetic transcription: the engine only needs to know where
    pitch variation is safe (sustained voiced sound), where copies would flam (consonants) and where
    a change of variation is inaudible (pauses). */
class VocalAnalyzer
{
public:
    void prepare (double sampleRate) noexcept;
    void reset() noexcept;
    void push (double x) noexcept;

    [[nodiscard]] double voiced() const noexcept { return voicedValue; }
    [[nodiscard]] double consonant() const noexcept { return consonantValue; }
    [[nodiscard]] double breath() const noexcept { return breathValue; }
    [[nodiscard]] bool inPause() const noexcept { return pause; }
    /** Incremented at the start of every phrase. */
    [[nodiscard]] int phraseIndex() const noexcept { return phrase; }
    /** Incremented at every voiced onset (a new sung syllable, usually a new note). */
    [[nodiscard]] int syllableIndex() const noexcept { return syllable; }

private:
    double fs = 48000.0;
    Svf body, high;
    double eBody = 0.0, eHigh = 0.0, eAll = 0.0, aEnv = 0.0;
    double floorDb = -90.0, phraseDb = -60.0, aFloorUp = 0.0, aPhrase = 0.0;
    double voicedValue = 0.0, consonantValue = 0.0, breathValue = 0.0;
    double pauseTime = 0.0, unvoicedTime = 1.0;
    bool pause = true, phraseOpen = false, voicedState = false;
    int phrase = 0, syllable = 0, counter = 0;
};

/** Style profile of the Voice Doubler (one row per VoiceStyle; values and reasons in
    docs/dsp/voice_doubler.md). Times in ms, pitch in cents, levels in dB. */
struct VoiceStyleProfile
{
    const char* name;
    double baseDelayMs, delaySpreadMs;   // voice k sits at base +- spread (alternating)
    double timingVarMs;                  // new random offset per phrase, +- this
    double pitchVarCents;                // new random pitch offset per phrase, +- this
    double driftCents;                   // slow micro-pitch drift inside the phrase (voiced only)
    double detuneCents;                  // static detune, alternating sign
    double spread;                       // pan spread of the style (x the Spread control)
    double levelDb, levelVarDb;
    double tone, timbreDb;               // tone: added to the Tone control; timbre: per-voice tilt range
};

const VoiceStyleProfile& voiceStyleProfile (VoiceStyle style) noexcept;

/** ZYGOTE VOICE DOUBLER, ZVPI - Vocal Performance Independence (docs/dsp/voice_doubler.md).
    Secondary performances from one take, deterministic per seed:
      per phrase   every voice draws a new timing offset, pitch offset, level and timbre at each new
                   phrase (seed, voice, phrase index); the change is made during the pause, where it
                   cannot be heard (phrase-aware), or once (fixed) when phrase awareness is off;
      in a phrase  slow micro-pitch drift only on voiced sound (scaled by
                   the voiced probability): consonants and breaths get no pitch movement;
      consonants   the doubles' source loses up to 18 dB above 3 kHz and up to 6 dB broadband while a
                   consonant is detected (x the Consonants control): doubled "s" and "t" do not flam,
                   the lead keeps them intact;
      breaths      the doubles' source is lowered by up to 20 dB during breaths (x the Breaths control);
      timbre       each voice gets its own fixed tilt (+-timbre dB) per phrase: two singers never
                   share the exact spectral balance.
      notes        at every sung syllable each voice draws a new pitch offset (+- 0.7 x the style's
                   pitch variation x 2 x Notes), glided in over 40 ms at the onset, where the attack
                   masks it: real double-trackers miss each note differently (research/vocal_doubling:
                   per-note scatter of 4-7 cents SD is the preferred range);
    Pitch shifts are small (<= 50 cents): the delay-line shifter moves formants by the same <= 3 %,
    below the just-noticeable difference of formant frequency; no formant processing is claimed. */
class VoiceDoubler
{
public:
    void prepare (double sampleRate);
    void reset() noexcept;
    /** midStream: audio has been running; a module switched on now fades its source into the empty line. */
    void setParameters (const StereoParameters& p, bool midStream = false) noexcept;
    [[nodiscard]] bool isActive() const noexcept { return active; }

    void process (double l, double r, double& outL, double& outR) noexcept;

    [[nodiscard]] const VocalAnalyzer& analysis() const noexcept { return analyzer; }

private:
    void drawPhrase (int phraseIndex, bool immediate = false) noexcept;
    void drawNotes (int syllableIndex, bool immediate = false) noexcept;

    double fs = 48000.0;
    bool active = false;
    StereoParameters params {};
    int numVoices = 2;
    Interpolation interp = Interpolation::Hermite;
    VoiceStyle appliedStyle = VoiceStyle::Count;
    std::uint32_t appliedSeed = 0;
    int drawnPhrase = -1, drawnSyllable = -1;
    double notesApplied = -1.0;

    VocalAnalyzer analyzer;
    DelayLine line;
    LineEntry entry;
    SourceEq eq;
    Biquad consonantShelf;
    double consonantDb = 0.0, appliedConsonantDb = 1.0e9, aConsAttack = 0.0, aConsRelease = 0.0;
    double sourceGain = 1.0, sourceTarget = 1.0, aSourceGain = 0.0;
    static constexpr int kControl = 16;
    int controlCount = 0;
    std::array<double, kMaxVoices> panL {}, panR {}, levelGain {};
    LinearSmoother mixGain;

    std::array<DoubleVoice, kMaxVoices> voice {};
    std::array<SmoothRandom, kMaxVoices> drift {};
    std::array<LinearSmoother, kMaxVoices> timing {}, pitch {}, level {}, notePitch {};
    std::array<double, kMaxVoices> timbreDb {};
    std::array<Biquad, kMaxVoices> timbre {};
    std::array<double, kMaxVoices> appliedTimbre {};
};

} // namespace zygote::stereo
