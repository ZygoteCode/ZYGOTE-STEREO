#include "DSP/Engine/StereoEngine.h"

#include <algorithm>

namespace zygote::stereo
{
namespace
{
    // ASCE Auto: per-defect engagement, rising over ~1 s, falling over ~3 s (per-block one-pole steps);
    // corrections of detections measured on the output (the processing's own) are held 10 s, so that
    // the correction does not switch itself off by removing what triggered it.
    constexpr double kAutoRise = 1.0, kAutoFall = 3.0, kAutoHold = 10.0;
    constexpr double kAutoBassMonoHz = 120.0;

    bool measuredOnOutput (int defect) noexcept
    {
        return defect == (int) DefectType::MonoCancellation || defect == (int) DefectType::OverDecorrelated;
    }

    /** Soft clip: linear up to the knee (1.5 dB under the ceiling), then a tanh curve that reaches the
        ceiling asymptotically. Continuous value and slope. */
    double softClip (double x, double ceiling, double knee) noexcept
    {
        const double a = std::abs (x);
        if (a <= knee)
            return x;
        const double room = ceiling - knee;
        const double y = knee + room * std::tanh ((a - knee) / room);
        return x < 0.0 ? -y : y;
    }
} // namespace

void StereoEngine::prepare (double sampleRate, int /*maxBlockSize*/)
{
    fs = sampleRate > 0.0 ? sampleRate : 48000.0;
    analyzerIn.prepare (fs);
    analyzerOut.prepare (fs);
    repair.prepare (fs);
    centre.prepare (fs);
    limiter.prepare (fs);
    integrity.prepare (fs);
    speaker.prepare (fs);
    autoMatch.prepare (fs);
    bypassMatch.prepare (fs);
    bypassGain = 1.0;
    imager.prepare (fs, params.quality);
    shaper.prepare (fs);
    doubler.prepare (fs);
    vocal.prepare (fs);
    performer.prepare (fs);
    motion.prepare (fs, 0x5a17);
    guard.prepare (fs);
    monitor.prepare (fs);
    loudIn.prepare (fs);
    loudOut.prepare (fs);
    truePeak.prepare();
    watch.prepare (fs);
    for (auto* s : { &inputGain, &outputGain, &mix, &bypassFade, &decodeInput, &swapInput, &encodeOutput, &ceilingMix })
        s->prepare (fs, 0.02);
    for (auto* s : { &structureFade, &latencyGate })
    {
        s->prepare (fs, 0.008);
        s->reset (1.0);
    }
    for (auto* s : { &gateCentre, &gateImager, &gateDoubles })
    {
        s->prepare (fs, 0.003);
        s->reset (1.0);
    }
    dryMatch.prepare (fs, 0.02);
    dryMatch.reset (params.mix > 0.0 ? 1.0 : 0.0);
    controlPeriod = (int) std::lround (0.010 * fs);
    {
        StereoParameters longest;
        longest.linearPhase = longest.centreOn = longest.limiterOn = true;
        longest.bands = 2;
        longest.monoBelowHz = 100.0;
        const int most = latencyFor (longest);
        inputLine.prepare (most);
        rawLine.prepare (most);
    }
    swap = Swap::None;
    inputGain.reset (dbToGain (params.inputGainDb));
    outputGain.reset (dbToGain (params.outputGainDb));
    mix.reset (params.mix);
    bypassFade.reset (params.bypass ? 1.0 : 0.0);
    decodeInput.reset (params.inputMode == ChannelMode::MidSide ? 1.0 : 0.0);
    swapInput.reset (params.swapChannels ? 1.0 : 0.0);
    encodeOutput.reset (params.outputMode == ChannelMode::MidSide ? 1.0 : 0.0);
    ceilingMix.reset (params.ceilingOn ? 1.0 : 0.0);
    aAuto = onePoleCoefficient (3.0, fs);
    aAutoGain = onePoleCoefficient (0.5, fs);
    prepared = true;
    streaming = false;
    setParameters (params);
    reset();
}

StereoEngine::Structure StereoEngine::structureOf (const StereoParameters& p) noexcept
{
    Structure s;
    s.routing = p.routing;
    s.quality = p.quality;
    s.motion = p.motionMode;
    s.monoMode = p.monoMode;
    s.engine = p.engine;
    s.monoSlope = p.monoSlope;
    s.linearBands = Imager::linearBandsIn (p);
    s.linearBass = IntegrityStage::linearIn (p);
    s.newGuard = p.engine == EngineVersion::V03 || s.linearBass || p.monoSlope != BassSlope::Db24 || p.guardPerBand;
    s.centre = p.centreOn;
    s.limiter = p.limiterOn;
    return s;
}

StereoEngine::Latency StereoEngine::latencyOf (const Structure& s) const noexcept
{
    Latency l;
    l.centre = s.centre ? centre.latency (s.quality == Quality::Eco || s.quality == Quality::LowLatency) : 0;
    l.imager = s.linearBands > 1 ? imager.linearLatency() : 0;
    l.guard = s.linearBass ? integrity.linearLatency() : 0;
    l.limiter = s.limiter ? limiter.latency() : 0;
    l.chain = l.centre + l.imager + l.guard;
    l.total = l.chain + l.limiter;
    return l;
}

/** The new structure takes over; heard: audio is running (the output has faded, see Swap). */
void StereoEngine::adopt (const Structure& s, bool heard) noexcept
{
    const Latency before = latency;
    Structure chainBefore = structure, chainAfter = s;
    chainBefore.limiter = chainAfter.limiter = false;
    const bool chainStays = chainBefore == chainAfter, versionChanges = s.engine != structure.engine;
    const bool sameCentre = structure.centre && s.centre && before.centre == latencyOf (s).centre;
    if (s.newGuard != structure.newGuard)
    {
        guard.reset();
        integrity.reset();
    }
    if (s.limiter && ! structure.limiter)
        limiter.reset();
    structure = s;
    latency = latencyOf (s);
    if (s.centre && ! sameCentre)
        centre.configure (s.quality == Quality::Eco || s.quality == Quality::LowLatency);
    if (before.total == 0 && latency.total > 0)
    {
        inputLine.reset();
        rawLine.reset();
    }
    if (versionChanges)
        autoMatch.begin (autoGain); // the two versions measure in their own way: the gain goes on from where it is
    applyModules (effectiveParameters(), heard && chainStays, heard);
}

void StereoEngine::shutWhatChanges (const Structure& next) noexcept
{
    const bool centreMoves = next.centre != structure.centre || latencyOf (next).centre != latency.centre;
    const bool imagerMoves = next.engine != structure.engine || next.quality != structure.quality || next.linearBands != structure.linearBands;
    if (centreMoves)
        gateCentre.setTarget (0.0);
    if (imagerMoves)
        gateImager.setTarget (0.0);
    if (centreMoves || imagerMoves || next.routing != structure.routing)
        gateDoubles.setTarget (0.0);
}

/** One sample of a change of structure. */
void StereoEngine::stepSwap() noexcept
{
    switch (swap)
    {
        case Swap::Closing:
            if (! structureFade.isSmoothing() && ! latencyGate.isSmoothing() && std::min (structureFade.value(), latencyGate.value()) <= 0.0)
            {
                shutWhatChanges (structureOf (params));
                swap = Swap::Emptying;
            }
            break;
        case Swap::Emptying:
            if (gateCentre.isSmoothing() || gateImager.isSmoothing() || gateDoubles.isSmoothing() || latencyGate.isSmoothing())
                break;
            {
                const Structure next = structureOf (params);
                const Latency late = latencyOf (next);
                const bool timelineMoves = late.total != latency.total || late.chain != latency.chain;
                if (timelineMoves && latencyGate.value() > 0.0)
                {
                    latencyGate.setTarget (0.0); // asked for in the meantime
                    break;
                }
                adopt (next, true);
                // A look-ahead stage that has just been switched on is silent until its first sample has come through.
                waiting = timelineMoves ? latency.centre + latency.imager : 0;
                filling = timelineMoves ? latency.guard + latency.limiter : latency.chain;
                swap = Swap::Loading;
            }
            break;
        case Swap::Loading:
            if (--waiting < 0 && imager.isReady() && integrity.isReady())
            {
                for (auto* s : { &gateCentre, &gateImager, &gateDoubles })
                    s->setTarget (1.0);
                swap = Swap::Filling;
            }
            break;
        case Swap::Filling:
            if (! gateCentre.isSmoothing() && ! gateImager.isSmoothing() && ! gateDoubles.isSmoothing() && --filling < 0)
            {
                structureFade.setTarget (1.0);
                latencyGate.setTarget (1.0);
                swap = Swap::None;
            }
            break;
        case Swap::None: break;
    }
}

void StereoEngine::reset() noexcept
{
    analyzerIn.reset();
    analyzerOut.reset();
    outputMirrorsInput = false;
    defects.reset();
    repair.reset();
    imager.reset();
    shaper.reset();
    doubler.reset();
    vocal.reset();
    performer.reset();
    motion.reset();
    guard.reset();
    integrity.reset();
    centre.reset();
    limiter.reset();
    speaker.reset();
    autoMatch.reset();
    bypassMatch.reset();
    inputLine.reset();
    rawLine.reset();
    structureFade.reset (1.0);
    latencyGate.reset (1.0);
    for (auto* s : { &gateCentre, &gateImager, &gateDoubles })
        s->reset (1.0);
    openImager = openDoubles = 1.0;
    swap = Swap::None;
    controlCount = 0;
    bypassGain = 1.0;
    loudIn.reset();
    loudOut.reset();
    truePeak.reset();
    watch.reset();
    streaming = false;
    pDry = pWet = 0.0;
    autoGain = 1.0;
    autoAmount = {};
    autoHold = {};
    tele = {};
}

void StereoEngine::setParameters (const StereoParameters& p) noexcept
{
    // Engine 0.3 hands the parameters to the modules when they change, and every 10 ms (controlTick()): what the modules decide
    // on that occasion does not depend on the host's block size.
    if (streaming && swap == Swap::None && structure.engine == EngineVersion::V03 && p == params && structureOf (p) == structure)
        return;
    params = p;
    if (! prepared)
        return; // stored: prepare() hands them to the modules once the sample rate is known
    inputGain.setTarget (dbToGain (std::clamp (p.inputGainDb, -24.0, 24.0)));
    outputGain.setTarget (dbToGain (std::clamp (p.outputGainDb, -24.0, 24.0)));
    mix.setTarget (clamp01 (p.mix));
    bypassFade.setTarget (p.bypass ? 1.0 : 0.0);
    decodeInput.setTarget (p.inputMode == ChannelMode::MidSide ? 1.0 : 0.0);
    swapInput.setTarget (p.swapChannels ? 1.0 : 0.0);
    encodeOutput.setTarget (p.outputMode == ChannelMode::MidSide ? 1.0 : 0.0);
    ceilingMix.setTarget (p.ceilingOn ? 1.0 : 0.0);
    ceilingGain = dbToGain (std::clamp (p.ceilingDb, -12.0, 0.0));
    ceilingKnee = ceilingGain * dbToGain (-1.5);
    dryMatch.setTarget (p.mix > 0.0 ? 1.0 : 0.0);
    const Structure wanted = structureOf (p);
    const Latency late = latencyOf (wanted);
    const bool sameLatency = late.total == latency.total && late.chain == latency.chain;
    if (wanted == structure)
    {
        if (swap == Swap::None || swap == Swap::Closing) // also a change taken back before anything has happened
        {
            swap = Swap::None;
            structureFade.setTarget (1.0);
            latencyGate.setTarget (1.0);
        }
        applyModules (effectiveParameters(), streaming);
    }
    else if (! streaming || (swap == Swap::None && sameLatency && chainIsIdentity()))
    {
        adopt (wanted, false); // nothing is being processed: nothing to fade
    }
    else
    {
        if (swap == Swap::None || swap == Swap::Closing)
        {
            swap = Swap::Closing; // process() goes on from here
            (sameLatency ? structureFade : latencyGate).setTarget (0.0);
        }
        else if (swap == Swap::Emptying)
        {
            shutWhatChanges (wanted);
        }
        applyModules (effectiveParameters(), true);
    }
    centre.setParameters (p.centreDb, p.sidesDb, p.centreFocus, ! streaming);
    limiter.setParameters (p.limiterCeilingDb, p.limiterReleaseMs);
    monitor.setMode (p.monitor);
    speaker.setSpeaker (p.speaker);
}

bool StereoEngine::chainIsIdentity() const noexcept
{
    return ! repair.isActive() && ! imager.isActive() && ! shaper.isActive() && ! doubler.isActive() && ! vocal.isActive()
           && ! performer.isActive() && ! motion.isActive() && ! guardActive && ! structure.centre;
}

void StereoEngine::applyModules (const StereoParameters& p, bool glide, bool background) noexcept
{
    repair.setParameters (p, glide);
    imager.setParameters (p, glide, structure.linearBands, background);
    shaper.setParameters (p, glide);
    doubler.setParameters (p, streaming);
    // One doubling engine sounds; switching crossfades them through their mix ramps (30 ms).
    StereoParameters silent = p;
    silent.vocalOn = false;
    const bool first = doublingEngineOf (p) == DoublingEngine::V01;
    vocal.setParameters (first ? p : silent, streaming);
    performer.setParameters (first ? silent : p, streaming);
    motion.setParameters (p);
    if (structure.newGuard)
        integrity.setParameters (p, glide, structure.linearBass, background);
    else
        guard.setParameters (p.integrity, p.correlationFloor, p.monoBelowHz, p.monoBelowAmount, p.monoMode == BassMonoMode::Fold);
    guardActive = structure.newGuard ? integrity.needsProcessing() : guard.needsProcessing();
}

StereoParameters StereoEngine::effectiveParameters() const noexcept
{
    StereoParameters e = params;
    e.routing = structure.routing;
    e.quality = structure.quality;
    e.motionMode = structure.motion;
    e.monoMode = structure.monoMode;
    e.engine = structure.engine;
    e.monoSlope = structure.monoSlope;
    auto amount = [this] (DefectType t) { return autoAmount[(std::size_t) t]; };
    constexpr double on = 1.0e-3;

    // Side energy in the bass: bass mono at 120 Hz, folded (energy kept), as far as the detection goes.
    if (const double a = amount (DefectType::LowFrequencySide); a > on)
    {
        if (e.monoBelowHz < 20.0)
        {
            e.monoBelowHz = kAutoBassMonoHz;
            e.monoBelowAmount = a;
            e.monoMode = BassMonoMode::Fold;
        }
        else
        {
            e.monoBelowAmount = std::max (e.monoBelowAmount, a);
        }
    }

    // Negative correlation at the input, or mono loss / artificial width made by the processing:
    // the integrity guard, with a floor that suits the cause.
    const double phase = amount (DefectType::PhaseProblem);
    const double loss = amount (DefectType::MonoCancellation), artificial = amount (DefectType::OverDecorrelated);
    if (const double a = std::max ({ phase, 0.9 * loss, 0.8 * artificial }); a > on)
    {
        e.integrity = std::max (e.integrity, a);
        const double floor = loss > on ? 0.2 : (artificial > on ? 0.15 : 0.0);
        e.correlationFloor = std::max (e.correlationFloor, floor);
        // Engine 0.3: a loss found in one band is corrected in that band, not by narrowing everything.
        if (e.engine == EngineVersion::V03 && loss > on)
            e.guardPerBand = true;
    }

    // Repair: an inverted channel, an off-centre coherent image, a side louder than the mid.
    const double polarity = amount (DefectType::PolarityInverted);
    const double imbalance = amount (DefectType::Imbalance), side = amount (DefectType::ExcessiveSide);
    if (polarity > on || imbalance > on || side > on)
    {
        if (! e.repairOn)
        {
            // The repair stage is switched on for the correction only: the user's stored repair
            // settings stay out of it.
            e.repairOn = true;
            e.balanceCorrection = e.centerRecovery = e.sideReduction = 0.0;
            e.delayAlign = false;
            e.polarity = PolarityMode::Off;
        }
        e.balanceCorrection = std::max (e.balanceCorrection, 0.7 * imbalance);
        if (side > on)
        {
            e.sideReduction = std::max (e.sideReduction, 0.6 * side);
            e.sideCeilingDb = std::min (e.sideCeilingDb, -1.0);
        }
        if (polarity > 0.3 && e.polarity == PolarityMode::Off)
            e.polarity = PolarityMode::Auto;
    }
    return e;
}

bool StereoEngine::updateAuto (double dt) noexcept
{
    const bool autoMode = params.asce == AsceMode::Auto;
    const auto& d = defects.get();
    const double up = 1.0 - std::exp (-dt / kAutoRise), down = 1.0 - std::exp (-dt / kAutoFall);
    bool changed = false;
    for (int i = 0; i < kNumDefects; ++i)
    {
        const auto k = (std::size_t) i;
        if (i == (int) DefectType::UnstableImage)
            continue; // a moving image is usually intended: never corrected automatically
        double target = (autoMode && d[k].active) ? (double) d[k].confidence : 0.0;
        if (autoMode && measuredOnOutput (i))
        {
            if (target > 0.0)
                autoHold[k] = kAutoHold;
            else if (autoHold[k] > 0.0)
            {
                autoHold[k] -= dt;
                target = autoAmount[k];
            }
        }
        const double before = autoAmount[k];
        autoAmount[k] += (target > autoAmount[k] ? up : down) * (target - autoAmount[k]);
        if (autoAmount[k] < 1.0e-3 && target == 0.0)
            autoAmount[k] = 0.0;
        changed = changed || std::abs (autoAmount[k] - before) > 1.0e-4 || (before != 0.0 && autoAmount[k] == 0.0);
    }
    return changed;
}

void StereoEngine::setTransport (double bpm, double ppqPosition, bool playing) noexcept
{
    motion.setTransport (bpm, ppqPosition, playing, latency.centre + latency.imager);
}

void StereoEngine::runChain (double& l, double& r, double dryL, double dryR) noexcept
{
    auto doubles = [this] (double srcL, double srcR, double& addL, double& addR) {
        if (openDoubles < 1.0)
        {
            srcL *= openDoubles;
            srcR *= openDoubles;
        }
        if (doubler.isActive())
            doubler.process (srcL, srcR, addL, addR);
        if (vocal.isActive())
            vocal.process (srcL, srcR, addL, addR);
        if (performer.isActive())
            performer.process (srcL, srcR, addL, addR);
        if (openDoubles < 1.0)
        {
            addL *= openDoubles;
            addR *= openDoubles;
        }
    };
    auto shaping = [this] (double& a, double& b) {
        if (imager.isActive())
            imager.process (a, b);
        if (openImager < 1.0)
        {
            a *= openImager;
            b *= openImager;
        }
        if (shaper.isActive())
            shaper.process (a, b);
    };
    auto imaging = [this, &shaping] (double& a, double& b) {
        if (repair.isActive())
            repair.process (a, b);
        shaping (a, b);
    };

    switch (structure.routing)
    {
        case Routing::Standard:
        {
            imaging (l, r);
            double al = 0.0, ar = 0.0;
            doubles (l, r, al, ar);
            l += al;
            r += ar;
            break;
        }
        case Routing::DoubleThenImage:
        {
            if (repair.isActive())
                repair.process (l, r);
            double al = 0.0, ar = 0.0;
            doubles (l, r, al, ar);
            l += al;
            r += ar;
            shaping (l, r);
            break;
        }
        case Routing::DoubleFirst:
        {
            double al = 0.0, ar = 0.0;
            doubles (l, r, al, ar);
            l += al;
            r += ar;
            imaging (l, r);
            break;
        }
        case Routing::ParallelDoubles:
        {
            double al = 0.0, ar = 0.0;
            doubles (dryL, dryR, al, ar);
            imaging (l, r);
            if (motion.isActive())
                motion.process (l, r);
            l += al;
            r += ar;
            return;
        }
    }
    if (motion.isActive())
        motion.process (l, r);
}

/** Engine 0.3, every 10 ms of audio whatever the host's block size: measures, detections, automatic corrections, and the
    modules' view of their parameters (a stage that has faded out leaves the path here). */
void StereoEngine::controlTick (bool analyse) noexcept
{
    const double dt = controlPeriod / fs;
    if (analyse)
    {
        analyzerIn.refreshField();
        if (! identity)
            analyzerOut.refreshField();
        defects.update (analyzerIn.stats(), identity ? analyzerIn.stats() : analyzerOut.stats(), dt, std::exp (-dt / 0.048));
    }
    if (params.asce == AsceMode::Auto || std::any_of (autoAmount.begin(), autoAmount.end(), [] (double a) { return a > 0.0; }))
        updateAuto (dt);
    applyModules (effectiveParameters(), true);
}

void StereoEngine::process (float* left, float* right, int numSamples) noexcept
{
    if (loudnessReset.exchange (false))
    {
        loudIn.resetIntegrated();
        loudOut.resetIntegrated();
    }
    Peaks peaks;
    clipReduction = limiterGain = 1.0;

    // While the whole chain is an exact identity, the output analysis would see the input sample for
    // sample: it is skipped and mirrors the input's (half the analysis cost at rest). When processing
    // starts, the output analysers take the input analysers' state, which is the output's history.
    const bool analyse = analysisWanted.load (std::memory_order_relaxed) || params.asce == AsceMode::Auto;
    if (analyse && ! analysisRunning)
    {
        analyzerIn.reset(); // resuming: start afresh rather than from minutes-old statistics
        analyzerOut.reset();
        defects.reset();
        outputMirrorsInput = false;
    }
    analysisRunning = analyse;
    identity = chainIsIdentity() && ! params.autoGain && autoGain == 1.0
               && outputGain.value() == 1.0 && ! outputGain.isSmoothing() && ceilingMix.value() == 0.0
               && ! ceilingMix.isSmoothing() && ! structure.limiter
               && ! (structure.engine == EngineVersion::V03 && params.asce == AsceMode::Auto);
    if (! identity && outputMirrorsInput)
    {
        analyzerOut = analyzerIn;
        loudOut = loudIn;
    }
    outputMirrorsInput = identity;
    for (int done = 0; done < numSamples;)
    {
        if (! isPlain())
        {
            runFull (left + done, right + done, numSamples - done, analyse, peaks);
            break;
        }
        const bool ticks = structure.engine == EngineVersion::V03;
        const int count = ticks ? std::min (numSamples - done, controlPeriod - controlCount) : numSamples - done;
        runPlain (left + done, right + done, count, analyse, peaks);
        done += count;
        if (ticks && (controlCount += count) >= controlPeriod)
        {
            controlCount = 0;
            controlTick (analyse);
        }
    }

    streaming = streaming || numSamples > 0;
    const double dt = numSamples / fs;
    if (analyse)
    {
        analyzerIn.refreshField();
        if (! identity)
            analyzerOut.refreshField();
    }
    const auto& outStats = identity ? analyzerIn.stats() : analyzerOut.stats();
    if (structure.engine == EngineVersion::V02)
    {
        if (analyse)
            defects.update (analyzerIn.stats(), outStats, dt);
        if (params.asce == AsceMode::Auto || std::any_of (autoAmount.begin(), autoAmount.end(), [] (double a) { return a > 0.0; }))
            if (updateAuto (dt))
                applyModules (effectiveParameters(), true);
    }

    tele.input = analyzerIn.stats();
    tele.output = outStats;
    tele.defects = defects.get();
    tele.guardSideGainDb = (float) gainToDb (structure.newGuard ? integrity.sideGain() : guard.sideGain());
    tele.bassMonoActive = structure.newGuard ? integrity.bassMonoActive() : guard.bassMonoActive();
    tele.bassFoldFromSide = structure.newGuard ? integrity.foldUsesSide() : guard.foldUsesSide();
    tele.bassFoldMakeupDb = (float) gainToDb (structure.newGuard ? integrity.foldMakeup() : guard.foldMakeup());
    tele.guardPerBand = structure.newGuard && integrity.worksPerBand();
    for (int b = 0; b < IntegrityStage::kGuardBands; ++b)
        tele.guardBandGainDb[(std::size_t) b] = structure.newGuard ? (float) gainToDb (integrity.sideGain (b)) : tele.guardSideGainDb;
    tele.imagerDynamicGainDb = (float) gainToDb (imager.dynamicSideGain());
    tele.repairSideReductionDb = (float) repair.sideReductionDb();
    tele.repairAlignmentMs = (float) repair.alignmentMs();
    tele.repairPolarityFlipped = repair.polarityFlipped();
    for (int b = 0; b < 3; ++b)
        tele.repairBalanceDb[(std::size_t) b] = (float) repair.balanceCorrectionDb (b);
    tele.phaseAlignOn = params.repairOn && params.phaseAlign;
    tele.phaseAlignment = repair.phaseAlignment();
    tele.doublerDuckDb = (float) gainToDb (doubler.duckGain());
    const auto& voice = doublingEngineOf (params) == DoublingEngine::V01 ? vocal.analysis() : performer.analysis();
    tele.vocalVoiced = (float) voice.voiced();
    tele.vocalConsonant = (float) voice.consonant();
    tele.vocalBreath = (float) voice.breath();
    tele.vocalPhrase = voice.phraseIndex();
    tele.motionLfo = (float) motion.lfoValue();
    tele.autoGainDb = (float) gainToDb (autoGain);
    tele.bypassMatchDb = (float) gainToDb (bypassGain);
    tele.peakInL = peaks.inL;
    tele.peakInR = peaks.inR;
    tele.peakOutL = peaks.outL;
    tele.peakOutR = peaks.outR;
    tele.loudnessIn = loudIn.get();
    tele.loudnessOut = identity ? loudIn.get() : loudOut.get();
    tele.truePeakOutDb = (float) gainToDb (truePeak.takePeak());
    tele.ceilingReductionDb = (float) -gainToDb (clipReduction);
    tele.limiterReductionDb = (float) -gainToDb (limiterGain);
    tele.latencySamples = latency.total;
    tele.centreShare = structure.centre ? (float) centre.centreShare() : 0.0f;
    tele.asceAuto = params.asce == AsceMode::Auto;
    for (int i = 0; i < kNumDefects; ++i)
        tele.autoAmount[(std::size_t) i] = (float) autoAmount[(std::size_t) i];
}

bool StereoEngine::isPlain() const noexcept
{
    auto rests = [] (const LinearSmoother& s, double v) { return s.value() == v && ! s.isSmoothing(); };
    return swap == Swap::None && latency.total == 0 && ! inputGain.isSmoothing() && ! outputGain.isSmoothing() && rests (decodeInput, 0.0)
           && rests (swapInput, 0.0) && rests (encodeOutput, 0.0) && rests (mix, 1.0) && rests (bypassFade, 0.0) && rests (ceilingMix, 0.0)
           && rests (structureFade, 1.0) && rests (latencyGate, 1.0) && ! params.autoGain && autoGain == 1.0 && ! params.matchedBypass
           && bypassGain == 1.0 && ! monitor.isActive() && ! speaker.isActive();
}

void StereoEngine::runPlain (float* left, float* right, int numSamples, bool analyse, Peaks& peaks) noexcept
{
    const double gIn = inputGain.value(), gOut = outputGain.value();
    const bool nothing = chainIsIdentity(), watched = watch.isOn();
    Peaks p = peaks;
    for (int n = 0; n < numSamples; ++n)
    {
        const double rawL = sanitise ((double) left[n]), rawR = sanitise ((double) right[n]);
        double l = rawL * gIn, r = rawR * gIn;
        const Pair in (l, r);
        if (analyse)
        {
            analyzerIn.push (l, r);
            loudIn.push (l, r);
        }
        p.inL = std::max (p.inL, (float) std::abs (rawL));
        p.inR = std::max (p.inR, (float) std::abs (rawR));
        if (! nothing)
        {
            runChain (l, r, l, r);
            if (guardActive)
                runGuard (l, r);
        }
        l *= gOut;
        r *= gOut;
        if (analyse)
        {
            if (! identity)
            {
                analyzerOut.push (l, r);
                loudOut.push (l, r);
            }
            truePeak.push (l, r);
        }
        if (watched)
            watch.push (in, Pair (l, r));
        left[n] = (float) l;
        right[n] = (float) r;
        p.outL = std::max (p.outL, (float) std::abs (l));
        p.outR = std::max (p.outR, (float) std::abs (r));
    }
    peaks = p;
}

void StereoEngine::runGuard (double& l, double& r) noexcept
{
    double m = (l + r) * kSqrtHalf, s = (l - r) * kSqrtHalf;
    if (structure.newGuard)
        integrity.process (m, s);
    else
        guard.process (m, s);
    l = (m + s) * kSqrtHalf;
    r = (m - s) * kSqrtHalf;
    guardActive = structure.newGuard ? integrity.needsProcessing() : guard.needsProcessing(); // a finished fade-out returns to the exact identity
}

void StereoEngine::runFull (float* left, float* right, int numSamples, bool analyse, Peaks& peaks) noexcept
{
    const bool watched = watch.isOn();
    for (int n = 0; n < numSamples; ++n)
    {
        const double rawL = sanitise ((double) left[n]), rawR = sanitise ((double) right[n]);
        const double gIn = inputGain.next();
        double inL = rawL * gIn, inR = rawR * gIn;

        // Input format: M/S decoding and channel swap, crossfaded when switched.
        if (const double dec = decodeInput.next(); dec > 0.0)
        {
            const double dl = (inL + inR) * kSqrtHalf, dr = (inL - inR) * kSqrtHalf;
            inL += dec * (dl - inL);
            inR += dec * (dr - inR);
        }
        if (const double sw = swapInput.next(); sw > 0.0)
        {
            const double a = inL, b = inR;
            inL = a + sw * (b - a);
            inR = b + sw * (a - b);
        }
        if (analyse)
        {
            analyzerIn.push (inL, inR);
            loudIn.push (inL, inR);
        }
        peaks.inL = std::max (peaks.inL, (float) std::abs (rawL));
        peaks.inR = std::max (peaks.inR, (float) std::abs (rawR));

        // The look-ahead stages make the chain late; what does not go through it waits.
        double l = inL, r = inR, dryL = inL, dryR = inR, parallelL = inL, parallelR = inR;
        if (latency.total > 0)
        {
            inputLine.push (Pair (inL, inR));
            rawLine.push (Pair (rawL, rawR));
            const Pair d = inputLine.at (latency.chain), q = inputLine.at (latency.centre + latency.imager);
            dryL = d.first();
            dryR = d.second();
            parallelL = q.first();
            parallelR = q.second();
        }
        if (structure.centre)
            centre.process (l, r);
        if (swap != Swap::None)
        {
            const double open = gateCentre.next();
            l *= open;
            r *= open;
            openImager = gateImager.next();
            openDoubles = gateDoubles.next();
        }
        runChain (l, r, parallelL, parallelR);

        if (guardActive)
            runGuard (l, r);

        const double wet = mix.next();
        if (wet < 1.0 || mix.isSmoothing())
        {
            double againstL = dryL, againstR = dryR;
            if (structure.engine == EngineVersion::V03)
            {
                // The crossovers in the path turn the phase of the processed signal: mixed with the plain input it would
                // cancel around each of them. The dry signal gets the same phase (at Mix 0 % it is the input itself).
                const double match = dryMatch.next();
                Pair d = shaper.matchPhase (imager.matchPhase (repair.matchPhase (Pair (dryL, dryR))));
                if (structure.newGuard)
                    d = integrity.matchPhase (d);
                againstL += match * (d.first() - againstL);
                againstR += match * (d.second() - againstR);
            }
            l = againstL + wet * (l - againstL);
            r = againstR + wet * (r - againstR);
        }
        if (structureFade.isSmoothing() || structureFade.value() < 1.0)
        {
            const double open = structureFade.next();
            l = dryL + open * (l - dryL);
            r = dryR + open * (r - dryR);
        }

        if (params.autoGain)
        {
            if (structure.engine == EngineVersion::V03)
            {
                autoMatch.push (Pair (dryL, dryR), Pair (l, r));
                autoGain = autoMatch.next();
            }
            else
            {
                const double md = 0.5 * (dryL + dryR), mw = 0.5 * (l + r);
                pDry = flushTiny (md * md + aAuto * (pDry - md * md));
                pWet = flushTiny (mw * mw + aAuto * (pWet - mw * mw));
                const double target = (pWet > 1.0e-12 && pDry > 1.0e-12) ? std::clamp (std::sqrt (pDry / pWet), 0.25, 4.0) : autoGain;
                autoGain = target + aAutoGain * (autoGain - target);
            }
            l *= autoGain;
            r *= autoGain;
        }
        else if (autoGain != 1.0)
        {
            autoGain = 1.0 + aAutoGain * (autoGain - 1.0);
            if (std::abs (autoGain - 1.0) < 1.0e-6)
                autoGain = 1.0;
            autoMatch.begin (autoGain); // switched on again, it starts from here
            l *= autoGain;
            r *= autoGain;
        }

        const double gOut = outputGain.next();
        l *= gOut;
        r *= gOut;

        if (structure.limiter)
        {
            limiter.process (l, r);
            limiterGain = std::min (limiterGain, limiter.gain());
        }

        // Output safety: soft clip towards the ceiling (zero latency), crossfaded when switched.
        if (const double cm = ceilingMix.next(); cm > 0.0)
        {
            const double cl = softClip (l, ceilingGain, ceilingKnee), cr = softClip (r, ceilingGain, ceilingKnee);
            const double peakBefore = std::max (std::abs (l), std::abs (r));
            l += cm * (cl - l);
            r += cm * (cr - r);
            const double peakAfter = std::max (std::abs (l), std::abs (r));
            if (peakBefore > 1.0e-9 && peakAfter < peakBefore)
                clipReduction = std::min (clipReduction, peakAfter / peakBefore);
        }

        if (analyse)
        {
            if (! identity)
            {
                analyzerOut.push (l, r);
                loudOut.push (l, r);
            }
            truePeak.push (l, r);
        }
        if (watched)
            watch.push (Pair (inL, inR), Pair (l, r));

        // What bypass plays: the raw input, on time, and at the loudness of the processed signal if that is asked for.
        double offL = rawL, offR = rawR;
        if (latency.total > 0)
        {
            const Pair d = rawLine.at (latency.total);
            offL = d.first();
            offR = d.second();
        }
        if (params.matchedBypass)
        {
            bypassMatch.push (Pair (l, r), Pair (offL, offR));
            bypassGain = bypassMatch.next();
        }
        else if (bypassGain != 1.0)
        {
            bypassGain = 1.0 + aAutoGain * (bypassGain - 1.0);
            if (std::abs (bypassGain - 1.0) < 1.0e-6)
                bypassGain = 1.0;
            bypassMatch.begin (bypassGain);
        }
        offL *= bypassGain;
        offR *= bypassGain;

        if (monitor.isActive())
        {
            const Pair reference = latency.total > 0 ? inputLine.at (latency.total) : Pair (inL, inR);
            monitor.process (l, r, reference.first() * gOut, reference.second() * gOut);
        }
        if (speaker.isActive())
            speaker.process (l, r);

        // Output format: M/S encoding.
        if (const double enc = encodeOutput.next(); enc > 0.0)
        {
            const double el = (l + r) * kSqrtHalf, er = (l - r) * kSqrtHalf;
            l += enc * (el - l);
            r += enc * (er - r);
        }

        const double b = bypassFade.next();
        if (b >= 1.0)
        {
            l = offL;
            r = offR;
        }
        else if (b > 0.0)
        {
            l += b * (offL - l);
            r += b * (offR - r);
        }

        // Around a change of latency the output is silent.
        if (latencyGate.isSmoothing() || latencyGate.value() < 1.0)
        {
            const double open = latencyGate.next();
            l *= open;
            r *= open;
        }
        if (swap != Swap::None)
            stepSwap();
        left[n] = (float) l;
        right[n] = (float) r;
        peaks.outL = std::max (peaks.outL, (float) std::abs (l));
        peaks.outR = std::max (peaks.outR, (float) std::abs (r));
        if (structure.engine == EngineVersion::V03 && ++controlCount >= controlPeriod)
        {
            controlCount = 0;
            controlTick (analyse);
        }
    }
}

} // namespace zygote::stereo
