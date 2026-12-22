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
    for (auto* s : { &inputGain, &outputGain, &mix, &bypassFade, &decodeInput, &swapInput, &encodeOutput, &ceilingMix })
        s->prepare (fs, 0.02);
    structureFade.prepare (fs, 0.008);
    structureFade.reset (1.0);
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
    loudIn.reset();
    loudOut.reset();
    truePeak.reset();
    streaming = false;
    pDry = pWet = 0.0;
    autoGain = 1.0;
    autoAmount = {};
    autoHold = {};
    tele = {};
}

void StereoEngine::setParameters (const StereoParameters& p) noexcept
{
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
    if (const bool heard = streaming && ! chainIsIdentity(); ! heard || wantedStructure() == structure)
    {
        structure = wantedStructure();
        structureFade.setTarget (1.0);
    }
    else
    {
        structureFade.setTarget (0.0); // process() swaps when the processed signal has faded out
    }
    applyModules (effectiveParameters());
    monitor.setMode (p.monitor);
}

bool StereoEngine::chainIsIdentity() const noexcept
{
    return ! repair.isActive() && ! imager.isActive() && ! shaper.isActive() && ! doubler.isActive() && ! vocal.isActive()
           && ! performer.isActive() && ! motion.isActive() && ! guardActive;
}

void StereoEngine::applyModules (const StereoParameters& p) noexcept
{
    repair.setParameters (p);
    imager.setParameters (p);
    shaper.setParameters (p);
    doubler.setParameters (p, streaming);
    // One doubling engine sounds; switching crossfades them through their mix ramps (30 ms).
    StereoParameters silent = p;
    silent.vocalOn = false;
    const bool first = p.doublingEngine == DoublingEngine::V01;
    vocal.setParameters (first ? p : silent, streaming);
    performer.setParameters (first ? silent : p, streaming);
    motion.setParameters (p);
    guard.setParameters (p.integrity, p.correlationFloor, p.monoBelowHz, p.monoBelowAmount, p.monoMode == BassMonoMode::Fold);
    guardActive = guard.needsProcessing();
}

StereoParameters StereoEngine::effectiveParameters() const noexcept
{
    StereoParameters e = params;
    e.routing = structure.routing;
    e.quality = structure.quality;
    e.motionMode = structure.motion;
    e.monoMode = structure.monoMode;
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
    motion.setTransport (bpm, ppqPosition, playing);
}

void StereoEngine::runChain (double& l, double& r, double dryL, double dryR) noexcept
{
    auto doubles = [this] (double srcL, double srcR, double& addL, double& addR) {
        if (doubler.isActive())
            doubler.process (srcL, srcR, addL, addR);
        if (vocal.isActive())
            vocal.process (srcL, srcR, addL, addR);
        if (performer.isActive())
            performer.process (srcL, srcR, addL, addR);
    };
    auto imaging = [this] (double& a, double& b) {
        if (repair.isActive())
            repair.process (a, b);
        if (imager.isActive())
            imager.process (a, b);
        if (shaper.isActive())
            shaper.process (a, b);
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
            if (imager.isActive())
                imager.process (l, r);
            if (shaper.isActive())
                shaper.process (l, r);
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

void StereoEngine::process (float* left, float* right, int numSamples) noexcept
{
    if (loudnessReset.exchange (false))
    {
        loudIn.resetIntegrated();
        loudOut.resetIntegrated();
    }
    float pkInL = 0.0f, pkInR = 0.0f, pkOutL = 0.0f, pkOutR = 0.0f;
    double clipReduction = 1.0;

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
    const bool identity = chainIsIdentity() && ! params.autoGain && autoGain == 1.0
                          && outputGain.value() == 1.0 && ! outputGain.isSmoothing() && ceilingMix.value() == 0.0
                          && ! ceilingMix.isSmoothing();
    if (! identity && outputMirrorsInput)
    {
        analyzerOut = analyzerIn;
        loudOut = loudIn;
    }
    outputMirrorsInput = identity;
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
        pkInL = std::max (pkInL, (float) std::abs (rawL));
        pkInR = std::max (pkInR, (float) std::abs (rawR));

        double l = inL, r = inR;
        runChain (l, r, inL, inR);

        if (guardActive)
        {
            double m = (l + r) * kSqrtHalf, s = (l - r) * kSqrtHalf;
            guard.process (m, s);
            l = (m + s) * kSqrtHalf;
            r = (m - s) * kSqrtHalf;
            guardActive = guard.needsProcessing(); // a finished fade-out returns to the exact identity
        }

        double wet = mix.next();
        if (structureFade.isSmoothing() || structureFade.value() < 1.0)
        {
            const double open = structureFade.next();
            if (open <= 0.0)
            {
                structure = wantedStructure();
                applyModules (effectiveParameters());
                structureFade.setTarget (1.0);
            }
            wet *= open;
        }
        if (wet < 1.0 || mix.isSmoothing())
        {
            l = inL + wet * (l - inL);
            r = inR + wet * (r - inR);
        }

        if (params.autoGain)
        {
            const double md = 0.5 * (inL + inR), mw = 0.5 * (l + r);
            pDry = flushTiny (md * md + aAuto * (pDry - md * md));
            pWet = flushTiny (mw * mw + aAuto * (pWet - mw * mw));
            const double target = (pWet > 1.0e-12 && pDry > 1.0e-12) ? std::clamp (std::sqrt (pDry / pWet), 0.25, 4.0) : autoGain;
            autoGain = target + aAutoGain * (autoGain - target);
            l *= autoGain;
            r *= autoGain;
        }
        else if (autoGain != 1.0)
        {
            autoGain = 1.0 + aAutoGain * (autoGain - 1.0);
            if (std::abs (autoGain - 1.0) < 1.0e-6)
                autoGain = 1.0;
            l *= autoGain;
            r *= autoGain;
        }

        const double gOut = outputGain.next();
        l *= gOut;
        r *= gOut;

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

        if (monitor.isActive())
            monitor.process (l, r, inL * gOut, inR * gOut);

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
            l = rawL;
            r = rawR;
        }
        else if (b > 0.0)
        {
            l += b * (rawL - l);
            r += b * (rawR - r);
        }
        left[n] = (float) l;
        right[n] = (float) r;
        pkOutL = std::max (pkOutL, (float) std::abs (l));
        pkOutR = std::max (pkOutR, (float) std::abs (r));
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
    if (analyse)
        defects.update (analyzerIn.stats(), outStats, dt);
    if (params.asce == AsceMode::Auto || std::any_of (autoAmount.begin(), autoAmount.end(), [] (double a) { return a > 0.0; }))
        if (updateAuto (dt))
            applyModules (effectiveParameters());

    tele.input = analyzerIn.stats();
    tele.output = outStats;
    tele.defects = defects.get();
    tele.guardSideGainDb = (float) gainToDb (guard.sideGain());
    tele.bassMonoActive = guard.bassMonoActive();
    tele.bassFoldFromSide = guard.foldUsesSide();
    tele.bassFoldMakeupDb = (float) gainToDb (guard.foldMakeup());
    tele.imagerDynamicGainDb = (float) gainToDb (imager.dynamicSideGain());
    tele.repairSideReductionDb = (float) repair.sideReductionDb();
    tele.repairAlignmentMs = (float) repair.alignmentMs();
    tele.repairPolarityFlipped = repair.polarityFlipped();
    for (int b = 0; b < 3; ++b)
        tele.repairBalanceDb[(std::size_t) b] = (float) repair.balanceCorrectionDb (b);
    tele.doublerDuckDb = (float) gainToDb (doubler.duckGain());
    const auto& voice = params.doublingEngine == DoublingEngine::V01 ? vocal.analysis() : performer.analysis();
    tele.vocalVoiced = (float) voice.voiced();
    tele.vocalConsonant = (float) voice.consonant();
    tele.vocalBreath = (float) voice.breath();
    tele.vocalPhrase = voice.phraseIndex();
    tele.motionLfo = (float) motion.lfoValue();
    tele.autoGainDb = (float) gainToDb (autoGain);
    tele.peakInL = pkInL;
    tele.peakInR = pkInR;
    tele.peakOutL = pkOutL;
    tele.peakOutR = pkOutR;
    tele.loudnessIn = loudIn.get();
    tele.loudnessOut = identity ? loudIn.get() : loudOut.get();
    tele.truePeakOutDb = (float) gainToDb (truePeak.takePeak());
    tele.ceilingReductionDb = (float) -gainToDb (clipReduction);
    tele.asceAuto = params.asce == AsceMode::Auto;
    for (int i = 0; i < kNumDefects; ++i)
        tele.autoAmount[(std::size_t) i] = (float) autoAmount[(std::size_t) i];
}

} // namespace zygote::stereo
