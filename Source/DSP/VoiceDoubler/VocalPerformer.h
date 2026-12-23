#pragma once

#include "DSP/Core/Modulation.h"
#include "DSP/Core/PitchTracker.h"
#include "DSP/Doubler/SourceEq.h"
#include "DSP/Doubler/SyncTap.h"
#include "DSP/Engine/Parameters.h"
#include "DSP/VoiceDoubler/VoiceDoubler.h"

#include <array>

namespace zygote::stereo
{
/** Profile of one style for the 0.2 engine (docs/dsp/voice_doubler.md). Timing and pitch figures are standard
    deviations of what changes from phrase to phrase and from note to note. */
struct PerformanceProfile
{
    double baseDelayMs, delaySpreadMs;
    double phraseTimingMs, noteTimingMs;
    double phraseCents, noteCents, attackCents, driftCents;
    double detuneCents;
    double vibratoDepth, vibratoPhaseDeg; // lowest depth factor of a voice's vibrato (highest 1.1), phase range +-
    double beatHz;                        // ceiling of the held offset, as beats per second on the fundamental
    double spread, levelDb, phraseLevelDb, noteLevelDb, tone, timbreDb;
};

const PerformanceProfile& performanceProfile (VoiceStyle style) noexcept;

/** ZYGOTE VOICE DOUBLER, ZVPI engine 0.2 (docs/dsp/voice_doubler.md): secondary performances of one take.

    What makes a second take a second take is that it misses differently on every note: measured on 54 pairs of
    real takes (benchmarks/real_doubles.py) the pitch offset changes by 26 cents (median) from one note to the
    next, the attacks differ by 44 cents, the slow contour inside a note by 19. A delayed copy has none of it,
    and it carries the lead's own vibrato, which reads as chorus. Here every voice has, for every note, its own
      pitch     held offset (limited so that it beats at most `beatHz` times a second against the lead), an
                attack that settles in about 100 ms, slow drift;
      vibrato   its own depth and phase: the lead's vibrato is measured (band-pass at 5.6 Hz on the pitch contour)
                with its quadrature, and the voice plays (k cos t - 1) v + k sin t v_q on top of it;
      timing    a new delay for the next note, reached by a splice that continues the waveform in phase (SyncTap);
      level     a small offset; per phrase also a timbre tilt and a timing offset.

    Zero latency: a double is late by at least 10 ms by nature, and that delay is the look-ahead. The analysis (pitch,
    notes, consonants, breaths) is written into a control track on the time line of the signal it describes, and each
    voice reads it at its own play position: consonants are lowered before the voice reaches them, a new note is
    known when the voice starts it. Unvoiced sound gets no pitch movement at all.

    Deterministic: every draw depends on (seed, voice, note or phrase index) only. No allocation after prepare(). */
class VocalPerformer
{
public:
    void prepare (double sampleRate);
    void reset() noexcept;
    /** midStream: audio has been running; a module switched on now fades its source into the empty line. */
    void setParameters (const StereoParameters& p, bool midStream = false) noexcept;
    [[nodiscard]] bool isActive() const noexcept { return active; }

    /** Adds the doubles generated from (l, r) into (outL, outR). */
    void process (double l, double r, double& outL, double& outR) noexcept;

    [[nodiscard]] const VocalAnalyzer& analysis() const noexcept { return analyzer; }
    [[nodiscard]] const PitchTracker::Frame& pitch() const noexcept { return tracker.frame(); }
    [[nodiscard]] int noteIndex() const noexcept { return note; }
    [[nodiscard]] int spliceCount (int v) const noexcept { return voice[(std::size_t) v].tap.spliceCount(); }

private:
    /** One frame (2.5 ms) of the control track. */
    struct Control
    {
        float vibrato = 0.0f, quadrature = 0.0f; // cents
        float fluctuation = 0.0f, unsteadiness = 0.0f; // engine 0.3: everything faster than 1 Hz; what of it is not vibrato (RMS)
        float hz = 0.0f;
        float consonant = 0.0f, breath = 0.0f;
        bool voiced = false;
        int note = 0, phrase = 0;
        bool legato = false;                     // the note began without a gap
    };

    struct Voice
    {
        SyncTap tap;
        SmoothRandom drift, flutter;
        Biquad timbre;
        // what the present phrase and note drew
        int note = -1, phrase = -1;
        double phraseTiming = 0.0, phraseCents = 0.0, phraseLevel = 0.0, timbreDb = 0.0, timbreTarget = 0.0;
        double noteCents = 0.0, attackCents = 0.0, noteLevel = 0.0, vibDepth = 1.0, vibPhase = 0.0, vibRate = 0.0, ownShare = 0.0, ownMean = 0.0;
        double targetDelay = 0.0;   // samples
        double age = 0.0;           // seconds since the voice reached the note
        bool wantsMove = false;
        double moveWait = 0.0, moveAge = 0.0;
        // running values
        double held = 0.0, voicing = 0.0, step = 0.0, stepSlope = 0.0;
        double presence = 0.0;      // 0..1: voices fade in and out when their number changes (30 ms)
        double panL = 0.0, panR = 0.0, gainL = 0.0, gainR = 0.0, slopeL = 0.0, slopeR = 0.0;
        double shelfDb = 0.0, duckDb = 0.0;
        // consonant shelf (state-variable high shelf at 3 kHz, gain moved at control rate)
        double sa1 = 0.0, sa2 = 0.0, sa3 = 0.0, m0 = 1.0, m1 = 0.0, m2 = 0.0, s1 = 0.0, s2 = 0.0;
    };

    void analyseFrame() noexcept;
    void startPhrase (int v, int index) noexcept;
    void startNote (int v, int index) noexcept;
    void controlTick (int v) noexcept;
    void setShelf (Voice& x, double db) noexcept;
    void setTimbre (Voice& x, double db) noexcept;
    [[nodiscard]] double drawDelay (int v, int index) const noexcept;
    [[nodiscard]] const Control& controlAt (double sampleTime) const noexcept;

    static constexpr int kTick = 16, kTrack = 512;
    double fs = 48000.0;
    bool active = false;
    int numVoices = 2;
    Interpolation interp = Interpolation::Hermite;
    StereoParameters params {};
    VoiceStyle appliedStyle = VoiceStyle::Count;
    bool third = true;                           // engine 0.3

    VocalAnalyzer analyzer;
    PitchTracker tracker;
    SpliceSource source;
    LineEntry entry;
    SourceEq eq;
    LinearSmoother mixGain;
    std::array<Voice, kMaxVoices> voice {};
    std::array<double, kMaxVoices> panL {}, panR {};
    double shelfG = 0.0, aAttack = 0.0, aRelease = 0.0;
    // engine 0.3: level of the voice before and after the doubles' high-pass and tone
    double wholePower = 0.0, sourcePower = 0.0, aLevel = 0.0, makeup = 1.0, makeupSlope = 0.0;

    // contour analysis (at the tracker's frame rate)
    Svf vibratoBand;
    AllPass1 vibratoQuadrature;
    double reference = 0.0, noteAge = 0.0, changeTime = 0.0, gapTime = 1.0, frameSeconds = 0.0025;
    double steadyCents = 0.0, slowCents = 0.0, unsteady = 0.0;
    bool voicedNow = false;
    int note = 0;
    std::array<Control, kTrack> track {};
    long long frames = 0, now = 0;
    int tick = 0;
};

} // namespace zygote::stereo
