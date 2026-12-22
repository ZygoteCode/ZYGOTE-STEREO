#include "DSP/Engine/StereoEngine.h"

namespace zygote::stereo
{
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
    motion.prepare (fs, 0x5a17);
    guard.prepare (fs);
    monitor.prepare (fs);
    for (auto* s : { &inputGain, &outputGain, &mix, &bypassFade })
        s->prepare (fs, 0.02);
    inputGain.reset (dbToGain (params.inputGainDb));
    outputGain.reset (dbToGain (params.outputGainDb));
    mix.reset (params.mix);
    bypassFade.reset (params.bypass ? 1.0 : 0.0);
    aAuto = onePoleCoefficient (3.0, fs);
    aAutoGain = onePoleCoefficient (0.5, fs);
    prepared = true;
    setParameters (params);
    reset();
}

void StereoEngine::reset() noexcept
{
    analyzerIn.reset();
    analyzerOut.reset();
    defects.reset();
    repair.reset();
    imager.reset();
    shaper.reset();
    doubler.reset();
    vocal.reset();
    motion.reset();
    guard.reset();
    pDry = pWet = 0.0;
    autoGain = 1.0;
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
    repair.setParameters (p);
    imager.setParameters (p);
    shaper.setParameters (p);
    doubler.setParameters (p);
    vocal.setParameters (p);
    motion.setParameters (p);
    guard.setParameters (p.integrity, p.correlationFloor, p.monoBelowHz, p.monoBelowAmount);
    guardActive = p.integrity > 0.0 || p.monoBelowHz >= 20.0 || guard.sideGain() < 1.0;
    monitor.setMode (p.monitor);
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
    };
    auto imaging = [this] (double& a, double& b) {
        if (repair.isActive())
            repair.process (a, b);
        if (imager.isActive())
            imager.process (a, b);
        if (shaper.isActive())
            shaper.process (a, b);
    };

    switch (params.routing)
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
    float pkInL = 0.0f, pkInR = 0.0f, pkOutL = 0.0f, pkOutR = 0.0f;
    for (int n = 0; n < numSamples; ++n)
    {
        const double rawL = sanitise ((double) left[n]), rawR = sanitise ((double) right[n]);
        const double gIn = inputGain.next();
        const double inL = rawL * gIn, inR = rawR * gIn;
        analyzerIn.push (inL, inR);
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
        }

        const double wet = mix.next();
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
        analyzerOut.push (l, r);

        if (monitor.isActive())
            monitor.process (l, r, inL * gOut, inR * gOut);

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

    defects.update (analyzerIn.stats(), analyzerOut.stats(), numSamples / fs);
    tele.input = analyzerIn.stats();
    tele.output = analyzerOut.stats();
    tele.defects = defects.get();
    tele.guardSideGainDb = (float) gainToDb (guard.sideGain());
    tele.bassMonoActive = guard.bassMonoActive();
    tele.imagerDynamicGainDb = (float) gainToDb (imager.dynamicSideGain());
    tele.repairSideReductionDb = (float) repair.sideReductionDb();
    tele.repairAlignmentMs = (float) repair.alignmentMs();
    tele.repairPolarityFlipped = repair.polarityFlipped();
    for (int b = 0; b < 3; ++b)
        tele.repairBalanceDb[(std::size_t) b] = (float) repair.balanceCorrectionDb (b);
    tele.doublerDuckDb = (float) gainToDb (doubler.duckGain());
    tele.vocalVoiced = (float) vocal.analysis().voiced();
    tele.vocalConsonant = (float) vocal.analysis().consonant();
    tele.vocalBreath = (float) vocal.analysis().breath();
    tele.vocalPhrase = vocal.analysis().phraseIndex();
    tele.motionLfo = (float) motion.lfoValue();
    tele.autoGainDb = (float) gainToDb (autoGain);
    tele.peakInL = pkInL;
    tele.peakInR = pkInR;
    tele.peakOutL = pkOutL;
    tele.peakOutR = pkOutR;
}

} // namespace zygote::stereo
