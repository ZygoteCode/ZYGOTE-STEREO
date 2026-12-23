#include "DSP/VoiceDoubler/VocalPerformer.h"

#include <iterator>

namespace zygote::stereo
{
namespace
{
    // base, spread | phrase, note timing | phrase, note, attack, drift cents | detune | vibrato depth, phase | beat |
    // pan spread, level, phrase level, note level, tone, timbre
    constexpr PerformanceProfile kProfiles[] = {
        /* Tight Double     */ { 14.0, 3.0, 2.0, 4.0, 2.0, 4.0, 8.0, 2.0, 0.0, 0.80, 50.0, 1.5, 0.70, -2.0, 0.3, 0.5, 0.0, 1.0 },
        /* Natural Double   */ { 22.0, 6.0, 5.0, 10.0, 3.0, 7.0, 16.0, 4.0, 0.0, 0.55, 110.0, 2.0, 0.85, -1.0, 0.7, 0.8, 0.0, 1.5 },
        /* Wide Double      */ { 25.0, 8.0, 5.0, 9.0, 3.5, 8.0, 18.0, 5.0, 0.0, 0.60, 100.0, 2.2, 1.00, -1.0, 0.7, 0.8, 0.1, 1.5 },
        /* Intimate Double  */ { 16.0, 4.0, 2.5, 5.0, 2.0, 4.5, 10.0, 3.0, 0.0, 0.75, 60.0, 1.5, 0.50, -6.0, 0.4, 0.5, -0.3, 1.0 },
        /* Soft Backing     */ { 30.0, 10.0, 6.0, 12.0, 3.0, 7.0, 16.0, 5.0, 0.0, 0.50, 110.0, 2.0, 0.90, -8.0, 0.8, 0.9, -0.4, 2.0 },
        /* Pop Double       */ { 18.0, 5.0, 3.0, 6.0, 2.5, 5.0, 11.0, 3.0, 5.0, 0.70, 70.0, 1.8, 0.90, -2.0, 0.4, 0.5, 0.1, 1.0 },
        /* Rock Double      */ { 28.0, 9.0, 6.0, 13.0, 4.0, 10.0, 24.0, 6.0, 0.0, 0.50, 120.0, 3.0, 1.00, 0.0, 1.0, 1.2, 0.0, 2.0 },
        /* Thick Vocal      */ { 17.0, 5.0, 3.0, 6.0, 2.0, 5.0, 10.0, 4.0, 8.0, 0.70, 80.0, 2.0, 0.60, -3.0, 0.4, 0.5, 0.0, 1.0 },
        /* Choir-Like       */ { 30.0, 14.0, 8.0, 18.0, 5.0, 12.0, 28.0, 8.0, 0.0, 0.40, 180.0, 3.0, 1.00, -6.0, 1.5, 1.5, -0.1, 2.5 },
        /* Subtle Ensemble  */ { 20.0, 7.0, 3.0, 6.0, 2.0, 5.0, 10.0, 3.0, 4.0, 0.70, 90.0, 1.8, 0.60, -8.0, 0.4, 0.5, 0.0, 1.0 },
        /* Aggressive Ens.  */ { 17.0, 8.0, 4.0, 9.0, 4.0, 10.0, 24.0, 6.0, 14.0, 0.50, 140.0, 3.0, 1.00, -3.0, 1.0, 1.2, 0.2, 2.0 },
        /* Cinematic Vocal  */ { 38.0, 15.0, 8.0, 16.0, 4.0, 8.0, 18.0, 6.0, 7.0, 0.50, 160.0, 2.2, 1.00, -6.0, 1.0, 1.0, 0.2, 2.0 },
        /* Stereo Layer     */ { 13.0, 2.5, 1.5, 3.0, 1.5, 3.0, 6.0, 2.0, 4.0, 0.85, 40.0, 1.5, 1.00, -3.0, 0.3, 0.4, 0.0, 0.5 },
        /* ADT (a machine)  */ { 25.0, 4.0, 2.0, 0.0, 2.0, 0.0, 0.0, 8.0, 0.0, 1.00, 0.0, 4.0, 0.50, -2.0, 0.3, 0.0, 0.0, 0.5 },
        /* Creative Pitch   */ { 18.0, 5.0, 3.0, 4.0, 0.0, 0.0, 0.0, 2.0, 25.0, 1.00, 0.0, 50.0, 1.00, -4.0, 0.3, 0.3, 0.0, 1.0 },
    };
    static_assert (std::size (kProfiles) == (std::size_t) VoiceStyle::Count);

    constexpr double kOffsets[kMaxVoices] = { -0.5, 0.5, -1.0, 1.0, -0.25, 0.75, -0.75, 0.25 };
    constexpr double kPans[kMaxVoices] = { -1.0, 1.0, -0.6, 0.6, -0.85, 0.85, -0.3, 0.3 };
    constexpr double kMinDoubleMs = 10.0, kMaxDoubleMs = 90.0, kMaxCents = 50.0, kMaxOwnVibrato = 40.0;
    constexpr double kVibratoHz = 5.6, kNoteChangeCents = 75.0, kNoteChangeSeconds = 0.060;
    constexpr double kPitchAge = 0.014;     // the pitch frame describes the signal this long ago
    constexpr double kGuardAge = 0.008;     // consonant envelopes (5 ms) plus 3 ms of anticipation
    constexpr double kAttackSeconds = 0.10;
    constexpr double kSlackSeconds = 0.008; // how far a detuned voice may drift from its delay
    // Engine 0.3 (tuned on the development voices of benchmarks/doublers.py, docs/benchmarks/DOUBLERS.md)
    constexpr double kOwnShare = 1.1;       // of the lead's own movement replaced, in the Natural style at Vibrato 50 % (at most 1)
    constexpr double kOwnPhase = 2.4;       // phase range of the voice's vibrato against the style's figure
    constexpr double kOwnLimit = 85.0;      // cents, for the movement alone
    constexpr double kMaxCents3 = 90.0;     // cents, for everything together (5 % on the formants, for instants)
    constexpr double kFlutterHz = 5.0;
    constexpr double kOwnMeanSeconds = 0.5;

    Interpolation interpolationFor (Quality q) noexcept
    {
        switch (q)
        {
            case Quality::Eco:
            case Quality::LowLatency:
            case Quality::Balanced: return Interpolation::Hermite;
            case Quality::High: return Interpolation::Lagrange5;
            case Quality::Ultra: return Interpolation::Lagrange7;
        }
        return Interpolation::Hermite;
    }

    /** Normal deviate limited to +-2.2 standard deviations. */
    double gaussian (Rng& rng) noexcept
    {
        const double u = std::max (rng.uniform(), 1.0e-12), v = rng.uniform();
        return std::clamp (std::sqrt (-2.0 * std::log (u)) * std::cos (kTwoPi * v), -2.2, 2.2);
    }

    /** Draw k of (seed, voice, stream, index). The voices of a pair (0-1, 2-3 ...) are drawn with correlation
        -0.5: their mean, the tonal centre between left and right, stays steadier than either. */
    double paired (std::uint32_t seed, int v, int stream, int index, int k) noexcept
    {
        auto draw = [seed, stream, index, k] (int voice) {
            Rng rng (mixSeed (seed, (std::uint64_t) (voice + 16 * stream), (std::uint64_t) index + 77));
            double g = 0.0;
            for (int i = 0; i <= k; ++i)
                g = gaussian (rng);
            return g;
        };
        return v % 2 == 0 ? draw (v) : -0.5 * draw (v - 1) + 0.8660254037844386 * draw (v);
    }

    double sq (float x) noexcept { return (double) x * (double) x; }

    double softLimit (double x, double limit) noexcept
    {
        const double a = std::abs (x), knee = 0.7 * limit;
        if (a <= knee)
            return x;
        const double y = knee + (limit - knee) * std::tanh ((a - knee) / (limit - knee));
        return x < 0.0 ? -y : y;
    }
} // namespace

const PerformanceProfile& performanceProfile (VoiceStyle style) noexcept
{
    return kProfiles[std::clamp ((int) style, 0, (int) VoiceStyle::Count - 1)];
}

//==================================================================================================
void VocalPerformer::prepare (double sampleRate)
{
    fs = sampleRate;
    analyzer.prepare (fs);
    tracker.prepare (fs);
    source.prepare (fs, 0.16);
    entry.prepare (fs);
    mixGain.prepare (fs, 0.03);
    mixGain.reset (0.0);
    frameSeconds = tracker.hopSamples() / fs;
    vibratoBand.setParameters (kVibratoHz, 1.1, 1.0 / frameSeconds);
    vibratoQuadrature.setCoefficient (AllPass1::coefficientFor (kVibratoHz, 1.0 / frameSeconds));
    shelfG = std::tan (kPi * std::min (3000.0, 0.45 * fs) / fs);
    aAttack = onePoleCoefficient (0.002, fs / kTick);
    aRelease = onePoleCoefficient (0.030, fs / kTick);
    aLevel = onePoleCoefficient (0.012, fs);
    eq.prepare (fs);
    appliedStyle = VoiceStyle::Count;
    reset();
}

void VocalPerformer::reset() noexcept
{
    analyzer.reset();
    tracker.reset();
    source.reset();
    eq.reset();
    vibratoBand.reset();
    vibratoQuadrature.reset();
    reference = steadyCents = noteAge = changeTime = 0.0;
    gapTime = 1.0;
    voicedNow = false;
    note = 0;
    wholePower = sourcePower = 0.0;
    makeup = 1.0;
    makeupSlope = 0.0;
    track.fill ({});
    frames = now = 0;
    tick = 0;
    for (int v = 0; v < kMaxVoices; ++v)
    {
        auto& x = voice[(std::size_t) v];
        x = {};
        x.tap.prepare (fs);
        x.drift.prepare (fs / kTick, mixSeed (params.vocalSeed, (std::uint64_t) v, 7));
        x.drift.setRate (1.3);
        x.flutter.prepare (fs / kTick, mixSeed (params.vocalSeed, (std::uint64_t) v, 11));
        x.flutter.setRate (kFlutterHz);
        startPhrase (v, 0);
        setTimbre (x, x.timbreTarget);
        startNote (v, 0);
        x.age = 1.0;
        x.wantsMove = false;
        x.tap.reset (x.targetDelay);
        x.presence = v < numVoices ? 1.0 : 0.0; // the mix fades in, the voices are already there
        x.panL = panL[(std::size_t) v];
        x.panR = panR[(std::size_t) v];
        setShelf (x, 0.0);
    }
}

void VocalPerformer::setParameters (const StereoParameters& p, bool midStream) noexcept
{
    const bool reseed = p.vocalSeed != params.vocalSeed;
    const bool redraw = reseed || p.vocalStyle != appliedStyle || p.vocalTiming != params.vocalTiming || p.vocalPitch != params.vocalPitch
                        || p.vocalNotes != params.vocalNotes || p.vocalTimbre != params.vocalTimbre || p.vocalVibrato != params.vocalVibrato
                        || p.vocalPhraseAware != params.vocalPhraseAware;
    const bool wasThird = third;
    third = doublingEngineOf (p) == DoublingEngine::V03;
    params = p;
    appliedStyle = p.vocalStyle;
    interp = interpolationFor (p.quality);
    numVoices = std::clamp (p.vocalVoices, 1, kMaxVoices);
    if (redraw || third != wasThird)
        for (int v = 0; v < kMaxVoices; ++v)
        {
            auto& x = voice[(std::size_t) v];
            if (reseed)
            {
                x.drift.prepare (fs / kTick, mixSeed (p.vocalSeed, (std::uint64_t) v, 7));
                x.flutter.prepare (fs / kTick, mixSeed (p.vocalSeed, (std::uint64_t) v, 11));
            }
            startPhrase (v, std::max (0, x.phrase));
            const double age = x.age;
            startNote (v, std::max (0, x.note));
            x.age = age; // the note goes on: only its draws change
        }
    const auto& st = performanceProfile (p.vocalStyle);
    eq.set (p.vocalHpfHz, p.vocalTone + st.tone, midStream && active);
    mixGain.setTarget (p.vocalOn ? clamp01 (p.vocalMix) : 0.0);
    const double spread = clamp01 (p.vocalSpread) * st.spread;
    for (int v = 0; v < kMaxVoices; ++v)
    {
        equalPowerPan (kPans[v] * spread, panL[(std::size_t) v], panR[(std::size_t) v]);
        vanishInMono (v, clamp01 (p.vocalVanish), panL[(std::size_t) v], panR[(std::size_t) v]);
    }
    const bool on = p.vocalOn || mixGain.value() > 0.0 || mixGain.isSmoothing();
    if (on && ! active)
    {
        reset(); // switched on: the delay line must not start with what it held when it was switched off
        entry.open (midStream);
    }
    active = on;
}

//==================================================================================================
void VocalPerformer::analyseFrame() noexcept
{
    const auto& f = tracker.frame();
    Control c;
    if (f.voiced)
    {
        const bool onset = ! voicedNow;
        if (onset)
        {
            // A voiced onset. After at least 30 ms without pitch it is a new note; a shorter hole is the same note.
            if (gapTime >= 0.030 || std::abs (f.cents - reference - steadyCents) > kNoteChangeCents)
            {
                ++note;
                noteAge = 0.0;
                c.legato = gapTime < 0.030;
            }
            slowCents = 0.0;
            reference = f.cents;
            vibratoBand.reset();
            vibratoQuadrature.reset();
            changeTime = 0.0;
        }
        const double deviation = f.cents - reference;
        const double band = vibratoBand.bandPassNormalised (deviation);
        const double quadrature = vibratoQuadrature.process (band);
        const double steady = deviation - band;
        steadyCents = steady;
        // The note's reference pitch: fast at first, then a slow average (0.3 s).
        const double tau = std::clamp (noteAge, 0.04, 0.30);
        reference += frameSeconds / (tau + frameSeconds) * steady;
        // A legato change of note: the contour without its vibrato stays away from the reference.
        changeTime = std::abs (steady) > kNoteChangeCents ? changeTime + frameSeconds : 0.0;
        noteAge += frameSeconds;
        if (changeTime >= kNoteChangeSeconds)
        {
            ++note;
            c.legato = true;
            noteAge = 0.0;
            changeTime = 0.0;
            slowCents = 0.0;
            reference = f.cents;
            vibratoBand.reset();
            vibratoQuadrature.reset();
        }
        if (third)
        {
            // The contour without what is slower than about 1 Hz: vibrato, jitter, everything a second take would do otherwise.
            slowCents += frameSeconds / (0.16 + frameSeconds) * (deviation - slowCents);
            const double fast = std::clamp (deviation - slowCents, -120.0, 120.0) * smoothstep (noteAge, 0.03, 0.10);
            const double rest = fast - smoothstep (noteAge, 0.05, 0.16) * band;
            unsteady += frameSeconds / (0.25 + frameSeconds) * (std::min (rest * rest, 900.0) - unsteady);
            c.fluctuation = (float) fast;
            c.unsteadiness = (float) std::sqrt (std::max (0.0, unsteady));
        }
        const double settled = smoothstep (noteAge, 0.05, 0.16); // the band-pass needs half a cycle to mean something
        c.vibrato = (float) (settled * std::clamp (band, -100.0, 100.0));
        c.quadrature = (float) (settled * std::clamp (quadrature, -100.0, 100.0));
        gapTime = 0.0;
    }
    else
    {
        gapTime += frameSeconds;
    }
    voicedNow = f.voiced;
    c.voiced = f.voiced;
    c.hz = (float) f.hz;
    c.note = note;
    c.phrase = params.vocalPhraseAware ? analyzer.phraseIndex() : 0;
    c.consonant = (float) analyzer.consonant();
    c.breath = (float) analyzer.breath();
    track[(std::size_t) (frames % kTrack)] = c;
    ++frames;
}

const VocalPerformer::Control& VocalPerformer::controlAt (double sampleTime) const noexcept
{
    // frame k was written at sample (k + 1) hop
    const auto k = (long long) (sampleTime / tracker.hopSamples());
    const long long newest = frames - 1;
    const long long i = std::clamp (k, std::max<long long> (0, newest - (kTrack - 2)), std::max<long long> (0, newest));
    return track[(std::size_t) (i % kTrack)];
}

double VocalPerformer::drawDelay (int v, int index) const noexcept
{
    const auto& st = performanceProfile (params.vocalStyle);
    const auto& x = voice[(std::size_t) v];
    // The note share of the timing follows both controls: Timing sets how loose, Notes how much changes per note.
    const double scale = 2.0 * clamp01 (params.vocalTiming) * std::min (1.0, 2.0 * clamp01 (params.vocalNotes));
    double ms = st.baseDelayMs + st.delaySpreadMs * kOffsets[v] + x.phraseTiming + st.noteTimingMs * scale * paired (params.vocalSeed, v, 3, index, 0);
    if (ms < kMinDoubleMs)
        ms = 2.0 * kMinDoubleMs - ms; // reflected: under 10 ms a copy combs, and voices must not pile up on the limit
    return std::clamp (ms, kMinDoubleMs, kMaxDoubleMs) * 1.0e-3 * fs;
}

void VocalPerformer::startPhrase (int v, int index) noexcept
{
    auto& x = voice[(std::size_t) v];
    const auto& st = performanceProfile (params.vocalStyle);
    x.phrase = index;
    x.phraseTiming = st.phraseTimingMs * 2.0 * clamp01 (params.vocalTiming) * paired (params.vocalSeed, v, 1, index, 0);
    x.phraseCents = st.phraseCents * 2.0 * clamp01 (params.vocalPitch) * paired (params.vocalSeed, v, 1, index, 1);
    x.phraseLevel = st.levelDb - 1.0 * (v / 2) + st.phraseLevelDb * paired (params.vocalSeed, v, 1, index, 2);
    x.timbreTarget = st.timbreDb * 2.0 * clamp01 (params.vocalTimbre) * std::clamp (0.6 * paired (params.vocalSeed, v, 1, index, 3), -1.0, 1.0);
}

void VocalPerformer::setTimbre (Voice& x, double db) noexcept
{
    x.timbreDb = db;
    if (db != 0.0)
        x.timbre.setHighShelf (2000.0, db, fs, 0.7);
    else
        x.timbre.reset(); // out of the path: zero is the state a flat shelf would have
}

void VocalPerformer::startNote (int v, int index) noexcept
{
    auto& x = voice[(std::size_t) v];
    const auto& st = performanceProfile (params.vocalStyle);
    const double notes = 2.0 * clamp01 (params.vocalNotes), vib = 2.0 * clamp01 (params.vocalVibrato);
    x.note = index;
    x.age = 0.0;
    x.ownMean = 0.0;
    x.noteCents = st.noteCents * (third ? 0.8 : 1.0) * notes * paired (params.vocalSeed, v, 2, index, 0);
    x.attackCents = st.attackCents * notes * paired (params.vocalSeed, v, 2, index, 1);
    x.noteLevel = st.noteLevelDb * notes * paired (params.vocalSeed, v, 2, index, 2);
    Rng rng (mixSeed (params.vocalSeed, (std::uint64_t) (v + 64), (std::uint64_t) index + 77));
    const double lowest = std::max (0.0, 1.0 - vib * (1.0 - st.vibratoDepth));
    x.vibDepth = lowest + rng.uniform() * (1.0 + std::min (vib, 1.0) * 0.1 - lowest);
    x.vibPhase = std::clamp (vib * st.vibratoPhaseDeg, 0.0, 180.0) * kPi / 180.0 * rng.bipolar();
    x.vibRate = 0.5 * std::min (vib, 1.0) * rng.bipolar(); // Hz: two takes never keep exactly the same rate
    if (st.vibratoPhaseDeg <= 0.0)
        x.vibRate = 0.0;
    if (third)
    {
        // How much of the lead's own movement is taken out and replaced: nothing at Vibrato 0 %, most of it at 50 % in a
        // natural style, less in a tight one, never in a machine's copy.
        x.ownShare = std::min (1.0, kOwnShare * vib * std::pow ((1.0 - st.vibratoDepth) / 0.45, 0.7));
        x.vibDepth = 0.51 + 0.425 * rng.uniform();
        x.vibPhase = std::min (kPi, kOwnPhase * vib * st.vibratoPhaseDeg * kPi / 180.0) * rng.bipolar();
    }
    // The delay the next onset will find: the voice moves there during this note, or in the gap after it.
    x.targetDelay = drawDelay (v, index);
    x.wantsMove = true;
    x.moveWait = 0.0;
    x.moveAge = 0.0;
}

void VocalPerformer::setShelf (Voice& x, double db) noexcept
{
    x.shelfDb = db;
    if (db > -0.05)
    {
        x.m0 = 1.0;
        x.m1 = x.m2 = 0.0;
        db = 0.0;
    }
    const double A = std::exp (db * (2.302585092994046 / 40.0));
    const double g = shelfG * std::sqrt (A), k = 1.3;
    x.sa1 = 1.0 / (1.0 + g * (g + k));
    x.sa2 = g * x.sa1;
    x.sa3 = g * x.sa2;
    if (db != 0.0)
    {
        x.m0 = A * A;
        x.m1 = k * (1.0 - A) * A;
        x.m2 = 1.0 - A * A;
    }
}

void VocalPerformer::controlTick (int v) noexcept
{
    auto& x = voice[(std::size_t) v];
    const auto& st = performanceProfile (params.vocalStyle);
    const double dt = kTick / fs;
    const double playing = (double) now - x.tap.currentDelay(); // the moment of the source this voice is at
    const auto& c = controlAt (playing + kPitchAge * fs);
    const auto& g = controlAt (playing + kGuardAge * fs);

    if (c.phrase > x.phrase)
        startPhrase (v, c.phrase);
    if (c.note > x.note)
    {
        startNote (v, c.note);
        if (c.legato)
            x.attackCents *= 0.6;
    }
    x.age += dt;
    if (x.timbreDb != x.timbreTarget)
        setTimbre (x, x.timbreDb + std::clamp (x.timbreTarget - x.timbreDb, -0.1, 0.1)); // 2 dB in 7 ms, in inaudible steps

    // Pitch: held offset under the beat ceiling, attack, drift, own vibrato. Nothing on unvoiced sound.
    const double pitchScale = 2.0 * clamp01 (params.vocalPitch);
    const double ceiling = 1731.0 * st.beatHz * std::max (1.0, std::max (pitchScale, 2.0 * clamp01 (params.vocalNotes))) / std::max (80.0, (double) c.hz);
    const double wanted = std::clamp (x.phraseCents + x.noteCents, -ceiling, ceiling);
    const double glide = c.voiced ? dt / (0.030 + dt) : 1.0;
    x.held += glide * (wanted - x.held);
    x.voicing += ((c.voiced ? 1.0 : 0.0) - x.voicing) * dt / (0.008 + dt);
    const double phase = x.vibPhase + kTwoPi * x.vibRate * std::min (x.age, 3.0);
    const double inPhase = x.vibDepth * std::cos (phase) - 1.0, across = x.vibDepth * std::sin (phase);
    double own = inPhase * (double) c.vibrato + across * (double) c.quadrature;
    // A wide vibrato would need more than the shifter may do: the voice then goes part of the way towards its own
    // vibrato (a smaller difference in depth and phase, still a vibrato) instead of having its peaks cut.
    const double extent = std::sqrt (sq (c.vibrato) + sq (c.quadrature)) * std::sqrt (inPhase * inPhase + across * across);
    if (third)
    {
        // The lead's movement is taken out and the voice moves by itself: the vibrato with its own depth, phase and rate,
        // the rest (jitter, small slides) replaced by a random movement of the same size.
        const double rotated = x.vibDepth * (std::cos (phase) * (double) c.vibrato + std::sin (phase) * (double) c.quadrature);
        const double flutter = x.vibDepth * (double) c.unsteadiness * x.flutter.next();
        const double largest = x.ownShare * (extent + 2.0 * (double) c.unsteadiness);
        own = x.ownShare * (rotated + flutter - (double) c.fluctuation) * (largest > kOwnLimit ? kOwnLimit / largest : 1.0);
        // Movement, not detune: what stays belongs to the held offset, which is drawn on purpose.
        x.ownMean += dt / (kOwnMeanSeconds + dt) * (own - x.ownMean);
        own -= x.ownMean;
    }
    else if (extent > kMaxOwnVibrato)
    {
        own *= kMaxOwnVibrato / extent;
    }
    const double drift = st.driftCents * pitchScale * x.drift.next();
    const double detune = (v % 2 == 0 ? -1.0 : 1.0) * st.detuneCents;
    const double cents = softLimit (detune + x.held + x.attackCents * std::exp (-x.age / kAttackSeconds) + drift + own, third ? kMaxCents3 : kMaxCents) * x.voicing;
    const double step = 1.0 - centsToRatioFast (cents);
    x.stepSlope = (step - x.step) / kTick;

    // Consonants and breaths, read ahead of the play position. A breath has no pitch: the soft tail of a note, which
    // by its level alone could pass for one, stays.
    const double cons = clamp01 (params.vocalConsonants) * (double) g.consonant;
    const double breath = c.voiced ? 0.0 : clamp01 (params.vocalBreaths) * (double) g.breath;
    const double shelfTarget = -18.0 * cons, duckTarget = -6.0 * cons - 20.0 * breath;
    const double shelf = shelfTarget + (shelfTarget < x.shelfDb ? aAttack : aRelease) * (x.shelfDb - shelfTarget);
    if (std::abs (shelf - x.shelfDb) > 1.0e-3 || (shelf > -0.05 && x.shelfDb <= -0.05))
        setShelf (x, shelf);
    x.duckDb = duckTarget + (duckTarget < x.duckDb ? aAttack : aRelease) * (x.duckDb - duckTarget);
    x.presence = std::clamp (x.presence + (v < numVoices ? dt : -dt) / 0.030, 0.0, 1.0);
    const double move = dt / (0.005 + dt);
    x.panL += move * (panL[(std::size_t) v] - x.panL);
    x.panR += move * (panR[(std::size_t) v] - x.panR);
    const double gain = x.presence * dbToGain (x.phraseLevel + x.noteLevel * std::min (1.0, x.age / 0.05) + x.duckDb);
    x.slopeL = (gain * x.panL - x.gainL) / kTick;
    x.slopeR = (gain * x.panR - x.gainR) / kTick;

    // Timing: towards the delay drawn for the next onset, or back to it when a detuned voice has drifted away.
    if (x.tap.isFading())
        return;
    const double delay = x.tap.currentDelay(), away = std::abs (delay - x.targetDelay);
    const bool quiet = ! c.voiced || g.consonant > 0.6f;
    if (! x.wantsMove && away > kSlackSeconds * fs)
    {
        x.wantsMove = true;
        x.moveAge = 0.0;
    }
    if (! x.wantsMove)
        return;
    if (away < 0.0005 * fs)
    {
        x.wantsMove = false;
        return;
    }
    x.moveAge += dt;
    x.moveWait -= dt;
    if (x.moveWait > 0.0 || (! quiet && x.age < 0.07))
        return; // never inside an attack
    const double minimum = 0.003 * fs;
    if (quiet)
    {
        x.tap.splice (source.match (delay, x.targetDelay, 0.0025 * fs, minimum), 0.008 * fs);
        x.wantsMove = false;
        return;
    }
    const double period = fs / std::max (70.0, (double) c.hz);
    const auto m = source.match (delay, x.targetDelay, std::clamp (0.6 * period, 0.002 * fs, 0.009 * fs), minimum);
    const double needed = 0.97 - 0.10 * clamp01 ((x.moveAge - 0.15) / 0.6);
    if (m.correlation >= needed || away > 2.5 * kSlackSeconds * fs)
    {
        x.tap.splice (m, std::clamp (1.3 * period, 0.003 * fs, 0.012 * fs));
        x.wantsMove = false;
    }
    else
    {
        x.moveWait = 0.010;
    }
}

void VocalPerformer::process (double l, double r, double& outL, double& outR) noexcept
{
    const double mono = 0.5 * (l + r);
    analyzer.push (mono);
    ++now;
    if (tracker.push (mono))
        analyseFrame();

    double src = eq.process (mono);
    const bool control = ++tick >= kTick;
    if (control)
        tick = 0;
    if (third)
    {
        // A high-passed or darker double is as loud as the voice it doubles (up to 3 dB made up): a low note would
        // otherwise lose its fundamental and drop back.
        wholePower = mono * mono + aLevel * (wholePower - mono * mono);
        sourcePower = src * src + aLevel * (sourcePower - src * src);
        if (control)
        {
            const double wanted = sourcePower > 1.0e-10 ? std::clamp (std::sqrt (wholePower / sourcePower), 0.70794578, 1.41253754) : 1.0;
            makeupSlope = (makeup + 0.2 * (wanted - makeup) - makeup) / kTick;
            wholePower = flushTiny (wholePower);
            sourcePower = flushTiny (sourcePower);
        }
        makeup += makeupSlope;
        src *= makeup;
    }
    source.push (entry.process (src));

    const double mix = mixGain.next();
    double sumL = 0.0, sumR = 0.0;
    for (int v = 0; v < kMaxVoices; ++v)
    {
        auto& x = voice[(std::size_t) v];
        if (v >= numVoices && x.presence <= 0.0)
            continue;
        if (control)
            controlTick (v);
        x.step += x.stepSlope;
        x.gainL += x.slopeL;
        x.gainR += x.slopeR;
        double y = x.tap.process (source, x.step, interp);
        // Consonant shelf (exactly transparent at 0 dB), timbre.
        const double v3 = y - x.s2, v1 = x.sa1 * x.s1 + x.sa2 * v3, v2 = x.s2 + x.sa2 * x.s1 + x.sa3 * v3;
        x.s1 = flushTiny (2.0 * v1 - x.s1);
        x.s2 = flushTiny (2.0 * v2 - x.s2);
        y = x.m0 * y + x.m1 * v1 + x.m2 * v2;
        if (x.timbreDb != 0.0)
            y = x.timbre.process (y);
        sumL += y * x.gainL;
        sumR += y * x.gainR;
    }
    const double k = mix * kSqrt2;
    outL += k * sumL;
    outR += k * sumR;
}

} // namespace zygote::stereo
