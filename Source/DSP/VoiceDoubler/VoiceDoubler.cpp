#include "DSP/VoiceDoubler/VoiceDoubler.h"

namespace zygote::stereo
{
namespace
{
    // name, base, spread, timing var, pitch var, drift, detune, pan spread, level, level var, tone, timbre
    constexpr VoiceStyleProfile kStyles[] = {
        { "Tight Double",              12.0, 4.0, 6.0, 6.0, 3.0, 0.0, 0.70, -2.0, 0.5, 0.0, 1.0 },
        { "Natural Double",            22.0, 8.0, 15.0, 9.0, 4.0, 0.0, 0.85, -1.0, 1.0, 0.0, 1.5 },
        { "Wide Double",               25.0, 10.0, 15.0, 10.0, 5.0, 0.0, 1.00, -1.0, 1.0, 0.1, 1.5 },
        { "Intimate Double",           15.0, 5.0, 8.0, 5.0, 3.0, 0.0, 0.50, -6.0, 0.5, -0.3, 1.0 },
        { "Soft Backing Vocal",        30.0, 12.0, 20.0, 8.0, 5.0, 0.0, 0.90, -8.0, 1.0, -0.4, 2.0 },
        { "Pop Double",                18.0, 6.0, 10.0, 7.0, 3.0, 6.0, 0.90, -2.0, 0.5, 0.1, 1.0 },
        { "Rock Double",               28.0, 10.0, 18.0, 12.0, 6.0, 0.0, 1.00, 0.0, 1.5, 0.0, 2.0 },
        { "Thick Vocal",               16.0, 6.0, 8.0, 6.0, 4.0, 9.0, 0.60, -3.0, 0.5, 0.0, 1.0 },
        { "Choir-Like",                30.0, 20.0, 25.0, 15.0, 8.0, 0.0, 1.00, -6.0, 2.0, -0.1, 2.5 },
        { "Subtle Ensemble",           20.0, 8.0, 10.0, 6.0, 3.0, 5.0, 0.60, -8.0, 0.5, 0.0, 1.0 },
        { "Aggressive Ensemble",       15.0, 10.0, 12.0, 12.0, 6.0, 15.0, 1.00, -3.0, 1.5, 0.2, 2.0 },
        { "Cinematic Vocal",           40.0, 20.0, 30.0, 10.0, 6.0, 8.0, 1.00, -6.0, 1.5, 0.2, 2.0 },
        { "Stereo Vocal Layer",        13.0, 3.0, 4.0, 4.0, 2.0, 4.0, 1.00, -3.0, 0.5, 0.0, 0.5 },
        { "Artificial Double Tracking",25.0, 5.0, 6.0, 3.0, 8.0, 0.0, 0.50, -2.0, 0.5, 0.0, 0.5 },
        { "Creative Pitch Double",     18.0, 6.0, 8.0, 0.0, 2.0, 25.0, 1.00, -4.0, 0.5, 0.0, 1.0 },
    };
    static_assert (std::size (kStyles) == (std::size_t) VoiceStyle::Count);

    constexpr double kOffsets[kMaxVoices] = { -0.5, 0.5, -1.0, 1.0, -0.25, 0.75, -0.75, 0.25 };
    constexpr double kPans[kMaxVoices] = { -1.0, 1.0, -0.6, 0.6, -0.85, 0.85, -0.3, 0.3 };
    constexpr int kTick = 32;
    constexpr double kMinDoubleMs = 10.0, kMaxCents = 50.0;

    Interpolation interpolationFor (Quality q) noexcept
    {
        switch (q)
        {
            case Quality::Eco: return Interpolation::Hermite; // linear loses 5 dB at 15 kHz and adds AM under modulation
            case Quality::LowLatency:
            case Quality::Balanced: return Interpolation::Hermite;
            case Quality::High: return Interpolation::Lagrange5;
            case Quality::Ultra: return Interpolation::Lagrange7;
        }
        return Interpolation::Hermite;
    }
} // namespace

const VoiceStyleProfile& voiceStyleProfile (VoiceStyle style) noexcept
{
    const int i = std::clamp ((int) style, 0, (int) VoiceStyle::Count - 1);
    return kStyles[i];
}

//==================================================================================================
void VocalAnalyzer::prepare (double sampleRate) noexcept
{
    fs = sampleRate;
    body.setParameters (700.0, 0.6, fs);
    high.setParameters (4000.0, kButterworthQ, fs);
    aEnv = onePoleCoefficient (0.005, fs);
    aFloorUp = onePoleCoefficient (2.0, fs / kTick);
    aPhrase = onePoleCoefficient (1.0, fs / kTick);
    reset();
}

void VocalAnalyzer::reset() noexcept
{
    body.reset();
    high.reset();
    eBody = eHigh = eAll = 0.0;
    floorDb = -90.0;
    phraseDb = -60.0;
    voicedValue = consonantValue = breathValue = 0.0;
    pauseTime = 0.0;
    unvoicedTime = 1.0;
    pause = true;
    phraseOpen = false;
    voicedState = false;
    phrase = 0;
    syllable = 0;
    counter = 0;
}

void VocalAnalyzer::push (double x) noexcept
{
    const double b = body.bandPassNormalised (x);
    const double h = high.process (x).hp;
    eBody = flushTiny (b * b + aEnv * (eBody - b * b));
    eHigh = flushTiny (h * h + aEnv * (eHigh - h * h));
    eAll = flushTiny (x * x + aEnv * (eAll - x * x));
    if (++counter < kTick)
        return;
    counter = 0;

    const double level = powerToDb (eAll), bodyDb = powerToDb (eBody), highDb = powerToDb (eHigh);
    floorDb = (level < floorDb) ? level : level + aFloorUp * (floorDb - level);
    floorDb = std::max (floorDb, -100.0);
    const double above = level - floorDb;
    voicedValue = smoothstep (bodyDb - highDb, 0.0, 10.0) * smoothstep (above, 12.0, 20.0);
    consonantValue = smoothstep (highDb - bodyDb, -6.0, 4.0) * smoothstep (above, 8.0, 16.0);
    if (voicedValue > 0.5)
        phraseDb = level + aPhrase * (phraseDb - level);
    breathValue = (1.0 - voicedValue) * (1.0 - consonantValue) * smoothstep (above, 4.0, 10.0)
                  * smoothstep (phraseDb - level, 12.0, 18.0);

    if (voicedState)
    {
        if (voicedValue < 0.3)
        {
            voicedState = false;
            unvoicedTime = 0.0;
        }
    }
    else
    {
        unvoicedTime += kTick / fs;
        if (voicedValue > 0.6)
        {
            voicedState = true;
            if (unvoicedTime >= 0.030)
                ++syllable; // a new voiced onset: a new syllable, usually a new note
        }
    }

    pause = above < 12.0; // within 12 dB of the floor (research/vocal_doubling 4.4)
    if (pause)
    {
        pauseTime += kTick / fs;
        if (phraseOpen && pauseTime >= 0.12)
        {
            phraseOpen = false;
            ++phrase; // the phrase ended: the next one gets new variation, drawn now, in the pause
        }
    }
    else
    {
        pauseTime = 0.0;
        phraseOpen = true;
    }
}

//==================================================================================================
void VoiceDoubler::prepare (double sampleRate)
{
    fs = sampleRate;
    analyzer.prepare (fs);
    line.prepare ((int) std::ceil (0.25 * fs) + 64);
    mixGain.prepare (fs, 0.03);
    mixGain.reset (0.0);
    for (int v = 0; v < kMaxVoices; ++v)
    {
        voice[(std::size_t) v].prepare (fs);
        timing[(std::size_t) v].prepare (fs, 0.10);
        pitch[(std::size_t) v].prepare (fs, 0.20);
        level[(std::size_t) v].prepare (fs, 0.20);
        notePitch[(std::size_t) v].prepare (fs, 0.04);
        appliedTimbre[(std::size_t) v] = 1.0e9;
    }
    aConsAttack = onePoleCoefficient (0.002, fs);
    aConsRelease = onePoleCoefficient (0.040, fs);
    aSourceGain = onePoleCoefficient (0.020, fs);
    appliedHpf = -1.0;
    appliedTone = appliedConsonantDb = 1.0e9;
    appliedStyle = VoiceStyle::Count;
    reset();
}

void VoiceDoubler::reset() noexcept
{
    analyzer.reset();
    line.reset();
    hpf.reset();
    toneLow.reset();
    toneHigh.reset();
    consonantShelf.reset();
    for (int v = 0; v < kMaxVoices; ++v)
    {
        voice[(std::size_t) v].reset();
        timbre[(std::size_t) v].reset();
        drift[(std::size_t) v].prepare (fs, mixSeed (params.vocalSeed, (std::uint64_t) v, 7));
        drift[(std::size_t) v].setRate (0.4);
    }
    consonantDb = 0.0;
    sourceGain = sourceTarget = 1.0;
    controlCount = 0;
    levelGain.fill (-1.0);
    drawnPhrase = -1;
    drawPhrase (0, true);
    drawnSyllable = -1;
    drawNotes (0, true);
}

void VoiceDoubler::drawNotes (int syllableIndex, bool immediate) noexcept
{
    drawnSyllable = syllableIndex;
    const auto& st = voiceStyleProfile (params.vocalStyle);
    const double range = 0.7 * st.pitchVarCents * 2.0 * clamp01 (params.vocalNotes);
    for (int v = 0; v < kMaxVoices; ++v)
    {
        const auto i = (std::size_t) v;
        Rng rng (mixSeed (params.vocalSeed, (std::uint64_t) v, (std::uint64_t) syllableIndex + 1000003));
        const double c = range * rng.bipolar();
        if (immediate)
            notePitch[i].reset (c);
        else
            notePitch[i].setTarget (c);
    }
}

void VoiceDoubler::drawPhrase (int phraseIndex, bool immediate) noexcept
{
    drawnPhrase = phraseIndex;
    const auto& st = voiceStyleProfile (params.vocalStyle);
    const double timingScale = 2.0 * clamp01 (params.vocalTiming);
    const double pitchScale = 2.0 * clamp01 (params.vocalPitch);
    const double timbreScale = 2.0 * clamp01 (params.vocalTimbre);
    const int index = params.vocalPhraseAware ? phraseIndex : 0;
    for (int v = 0; v < kMaxVoices; ++v)
    {
        const auto i = (std::size_t) v;
        Rng rng (mixSeed (params.vocalSeed, (std::uint64_t) v, (std::uint64_t) index + 100));
        const double u1 = rng.bipolar(), u2 = rng.bipolar(), u3 = rng.bipolar(), u4 = rng.bipolar();
        const double baseMs = st.baseDelayMs + st.delaySpreadMs * kOffsets[i];
        const double sign = (v % 2 == 0) ? -1.0 : 1.0;
        // Doubles stay at 10 ms or more (shorter reads as comb filtering): values under 10 ms are
        // reflected above it, so voices do not pile up on the limit.
        double t = baseMs + st.timingVarMs * timingScale * u1;
        if (t < kMinDoubleMs)
            t = kMinDoubleMs + (kMinDoubleMs - t);
        const double c = sign * st.detuneCents + st.pitchVarCents * pitchScale * u2;
        const double g = st.levelDb - 1.0 * (v / 2) + st.levelVarDb * u3;
        if (immediate)
        {
            timing[i].reset (t);
            pitch[i].reset (c);
            level[i].reset (g);
        }
        else
        {
            timing[i].setTarget (t);
            pitch[i].setTarget (c);
            level[i].setTarget (g);
        }
        timbreDb[i] = st.timbreDb * timbreScale * u4;
    }
}

void VoiceDoubler::setParameters (const StereoParameters& p) noexcept
{
    const bool redraw = p.vocalStyle != appliedStyle || p.vocalSeed != appliedSeed || p.vocalTiming != params.vocalTiming
                        || p.vocalPitch != params.vocalPitch || p.vocalTimbre != params.vocalTimbre
                        || p.vocalPhraseAware != params.vocalPhraseAware;
    params = p;
    appliedStyle = p.vocalStyle;
    if (p.vocalSeed != appliedSeed)
    {
        appliedSeed = p.vocalSeed;
        for (int v = 0; v < kMaxVoices; ++v)
        {
            drift[(std::size_t) v].prepare (fs, mixSeed (appliedSeed, (std::uint64_t) v, 7));
            drift[(std::size_t) v].setRate (0.4);
        }
    }
    const bool redrawNotes = redraw || p.vocalNotes != notesApplied;
    notesApplied = p.vocalNotes;
    if (redraw)
        drawPhrase (std::max (0, analyzer.phraseIndex()));
    if (redrawNotes)
        drawNotes (std::max (0, analyzer.syllableIndex()));
    interp = interpolationFor (p.quality);
    numVoices = std::clamp (p.vocalVoices, 1, kMaxVoices);
    const double hz = std::clamp (p.vocalHpfHz, 20.0, 1000.0);
    if (hz != appliedHpf)
    {
        appliedHpf = hz;
        hpf.setParameters (hz, kButterworthQ, fs);
    }
    const auto& st = voiceStyleProfile (p.vocalStyle);
    const double tone = std::clamp (p.vocalTone + st.tone, -1.0, 1.0);
    if (tone != appliedTone)
    {
        appliedTone = tone;
        toneLow.setLowShelf (900.0, -3.0 * tone, fs, 0.6);
        toneHigh.setHighShelf (2500.0, 6.0 * tone, fs, 0.6);
    }
    mixGain.setTarget (p.vocalOn ? clamp01 (p.vocalMix) : 0.0);
    const double spread = clamp01 (p.vocalSpread) * st.spread; // the style's own pan width, scaled
    for (int v = 0; v < kMaxVoices; ++v)
        equalPowerPan (kPans[v] * spread, panL[(std::size_t) v], panR[(std::size_t) v]); // once per block
    active = p.vocalOn || mixGain.value() > 0.0 || mixGain.isSmoothing();
}

void VoiceDoubler::process (double l, double r, double& outL, double& outR) noexcept
{
    const double mono = 0.5 * (l + r);
    analyzer.push (mono);
    if (params.vocalPhraseAware && analyzer.phraseIndex() != drawnPhrase)
        drawPhrase (analyzer.phraseIndex());
    if (analyzer.syllableIndex() != drawnSyllable)
        drawNotes (analyzer.syllableIndex());

    // Doubles' source: high-pass, tone, consonant shelf, consonant / breath duck.
    double src = hpf.process (mono).hp;
    if (appliedTone != 0.0)
        src = toneHigh.process (toneLow.process (src));
    const double cons = analyzer.consonant(), breath = analyzer.breath();
    const double consAmount = clamp01 (params.vocalConsonants), breathAmount = clamp01 (params.vocalBreaths);
    const double shelfTarget = -18.0 * consAmount * cons;
    consonantDb = shelfTarget + (shelfTarget < consonantDb ? aConsAttack : aConsRelease) * (consonantDb - shelfTarget);
    if (std::abs (consonantDb - appliedConsonantDb) > 0.5 || (consonantDb == 0.0 && appliedConsonantDb != 0.0))
    {
        appliedConsonantDb = std::abs (consonantDb) < 0.25 ? 0.0 : consonantDb;
        consonantShelf.setHighShelf (3000.0, appliedConsonantDb, fs, 0.7);
    }
    if (appliedConsonantDb != 0.0)
        src = consonantShelf.process (src);
    const bool controlTick = ++controlCount >= kControl;
    if (controlTick)
    {
        // Control rate (every 16 samples): the analysis itself changes every 32.
        controlCount = 0;
        sourceTarget = dbToGain (-6.0 * consAmount * cons - 20.0 * breathAmount * breath);
    }
    sourceGain = sourceTarget + aSourceGain * (sourceGain - sourceTarget);
    line.push (src * sourceGain);

    const double mix = mixGain.next();
    const auto& st = voiceStyleProfile (params.vocalStyle);
    const double pitchScale = 2.0 * clamp01 (params.vocalPitch);
    const bool pause = analyzer.inPause();
    const double voiced = analyzer.voiced();
    double sumL = 0.0, sumR = 0.0;
    for (int v = 0; v < kMaxVoices; ++v)
    {
        const auto i = (std::size_t) v;
        // Timing moves only in pauses; pitch and level glide everywhere (slowly).
        const double tMs = pause ? timing[i].next() : timing[i].value();
        // Static detune + phrase and note offsets + voiced drift, kept within +-50 cents (the delay-line
        // shifter moves formants by the same ratio: 50 cents = 2.9 %).
        const double cents = std::clamp (pitch[i].next() + notePitch[i].next() + st.driftCents * pitchScale * voiced * drift[i].next(),
                                         -kMaxCents, kMaxCents);
        const double lvl = level[i].next();
        if (controlTick || levelGain[i] < 0.0)
            levelGain[i] = dbToGain (lvl); // level glides over 200 ms: control rate is inaudible
        if (v >= numVoices || mix <= 0.0)
            continue;
        if (timbreDb[i] != appliedTimbre[i])
        {
            appliedTimbre[i] = timbreDb[i];
            timbre[i].setHighShelf (2000.0, timbreDb[i], fs, 0.7);
        }
        const double base = tMs * 1.0e-3 * fs;
        const double windowSamples = std::clamp (2.0 * (base - 0.001 * fs), 0.004 * fs, 0.040 * fs);
        double y = voice[i].process (line, std::max (base, 0.5 * windowSamples + 0.001 * fs), 0.0, centsToRatioFast (cents), windowSamples,
                                     pause, interp);
        if (timbreDb[i] != 0.0)
            y = timbre[i].process (y);
        sumL += y * levelGain[i] * panL[i];
        sumR += y * levelGain[i] * panR[i];
    }
    const double k = mix * kSqrt2;
    outL += k * sumL;
    outR += k * sumR;
}

} // namespace zygote::stereo
