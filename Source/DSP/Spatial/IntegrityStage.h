#pragma once

#include "DSP/Core/Filters.h"
#include "DSP/Core/LinearCrossover.h"
#include "DSP/Core/Modulation.h"
#include "DSP/Core/Pair.h"
#include "DSP/Engine/Parameters.h"

#include <array>

namespace zygote::stereo
{
/** One crossover for a pair of signals with a choice of slope: Linkwitz-Riley 2, 4 or 8 (12, 24, 48 dB per octave).
    low + high is an all-pass of the input: first order for LR 2 (its low band is inverted, so that the bands add up and
    everything above keeps its polarity), second for LR 4, fourth for LR 8. Switched while the signal is heard, the
    crossover comes in from below the audio band and leaves there: no notch, as in BandTree. */
class BassSplit
{
public:
    void prepare (double sampleRate) noexcept
    {
        fs = sampleRate;
        joinStep = 1.0 / (0.003 * fs);
        slide = 90.0 * kTick / fs;
        wanted = moving = false;
        weight = 0.0;
        position = kParked;
        place (std::exp2 (kParked));
        reset();
    }

    void reset() noexcept
    {
        for (auto* bank : { &low, &high })
            for (auto& f : *bank)
                f.reset();
        for (auto& f : shadow)
            f.reset();
        first.reset();
        count = 0;
    }

    void set (bool on, double hz, BassSlope newSlope, bool glide) noexcept
    {
        if (on && ! wanted && weight <= 0.0)
            reset();
        if (newSlope != slope)
        {
            slope = newSlope;
            place (std::exp2 (position));
            reset();
        }
        wanted = on;
        if (on)
            targetHz = std::clamp (hz, 20.0, 500.0);
        if (glide)
        {
            moving = moving || needsWork();
            return;
        }
        weight = on ? 1.0 : 0.0;
        position = on ? std::log2 (targetHz) : kParked;
        place (on ? targetHz : std::exp2 (kParked));
        moving = false;
    }

    [[nodiscard]] bool isIdle() const noexcept { return ! wanted && weight <= 0.0; }

    void process (Pair x, Pair& lowOut, Pair& highOut) noexcept
    {
        if (++count >= kTick)
            work();
        const auto o = first.process (x, c[0]);
        if (slope == BassSlope::Db12)
        {
            lowOut = Pair() - o.lp;
            highOut = o.hp;
        }
        else if (slope == BassSlope::Db24)
        {
            lowOut = low[0].process (o.lp, c[0]).lp;
            highOut = high[0].process (o.hp, c[0]).hp;
        }
        else
        {
            lowOut = low[2].process (low[1].process (low[0].process (o.lp, c[1]).lp, c[0]).lp, c[1]).lp;
            highOut = high[2].process (high[1].process (high[0].process (o.hp, c[1]).hp, c[0]).hp, c[1]).hp;
        }
        if (weight < 1.0)
        {
            lowOut = weight * lowOut;
            highOut = x + weight * (highOut - x);
        }
    }

    /** The phase of low + high alone, with its own states (for the dry signal of the mix). */
    Pair allPass (Pair x) noexcept
    {
        Pair y;
        if (slope == BassSlope::Db12)
        {
            const auto o = shadow[0].process (x, c[0]);
            y = o.hp - o.lp;
        }
        else
        {
            y = shadow[0].allPass (x, c[0]);
            if (slope == BassSlope::Db48)
                y = shadow[1].allPass (y, c[1]);
        }
        return weight < 1.0 ? x + weight * (y - x) : y;
    }

private:
    static constexpr int kTick = 16;
    static constexpr double kParked = 1.3; // log2 Hz: 2.5 Hz

    void place (double hz) noexcept
    {
        const double g = std::tan (kPi * hz / fs);
        // Q of the sections: LR 2 is a first-order pair (0.5), LR 4 a Butterworth pair, LR 8 a fourth-order Butterworth pair.
        c[0].setTangent (g, slope == BassSlope::Db12 ? 0.5 : (slope == BassSlope::Db24 ? kButterworthQ : 0.5411961001461970));
        c[1].setTangent (g, 1.3065629648763764);
    }

    [[nodiscard]] bool needsWork() const noexcept
    {
        return wanted ? weight < 1.0 || std::abs (position - std::log2 (targetHz)) > 1.0e-9 : weight > 0.0;
    }

    void work() noexcept
    {
        count = 0;
        first.flush();
        for (auto* bank : { &low, &high })
            for (auto& f : *bank)
                f.flush();
        for (auto& f : shadow)
            f.flush();
        if (! moving)
            return;
        const double target = wanted ? std::log2 (targetHz) : kParked;
        if (wanted && weight < 1.0)
            weight = std::min (1.0, weight + kTick * joinStep);
        else if (position != target)
        {
            position = std::abs (target - position) <= slide ? target : position + (target > position ? slide : -slide);
            place (position == target && wanted ? targetHz : std::exp2 (position));
        }
        else if (! wanted)
            weight = std::max (0.0, weight - kTick * joinStep);
        moving = needsWork();
    }

    double fs = 48000.0, joinStep = 0.007, slide = 0.03, weight = 0.0, position = kParked, targetHz = 120.0;
    bool wanted = false, moving = false;
    int count = 0;
    BassSlope slope = BassSlope::Db24;
    std::array<SvfCoefficients, 2> c;
    PairSvf first;
    std::array<PairSvf, 3> low, high;
    std::array<PairSvf, 2> shadow;
};

/** Spatial Integrity, engine 0.3 (docs/dsp/integrity.md): IntegrityGuard with a choice of slope, linear phase and a guard
    that works band by band. Also used by engine 0.2 when one of these is asked for.

    1. Bass mono, Cut or Fold, as in IntegrityGuard. In linear phase the mid is only delayed: with Cut the mono fold-down is
       the input's, sample for sample.
    2. Correlation floor. Over the whole band as in IntegrityGuard, or per band: the powers of mid and side in the six bands
       of the analysis (50 ms) give six side gains by the same law, and a chain of high shelves on the side alone, one per
       band edge, draws that curve. The shelves are gentle, and what they leave in a band depends on where its energy lies:
       the side is measured again behind them, and the gains are corrected until each band is where it should be. At rest
       every shelf is flat and the chain is exactly transparent, without any phase rotation; the mid is never touched, so
       the mono fold-down does not change. A band is left alone while its side is
       45 dB under the whole signal, and no band is lowered by more than 24 dB (12 dB below 150 Hz): what lives in the side
       alone, an out-of-phase bass above all, would be deleted, and that is a job for Fold. */
class IntegrityStage
{
public:
    static constexpr int kGuardBands = 6;
    static constexpr std::array<double, kGuardBands - 1> kEdgesHz { 150.0, 500.0, 1500.0, 4000.0, 10000.0 };

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        split.prepare (fs);
        bank.prepare (fs, 2048.0 / 48000.0, 1);
        lowAmount.prepare (fs, 0.02);
        lowAmount.reset (1.0);
        selectFade.prepare (fs, 0.10);
        aFold = onePoleCoefficient (0.300, fs);
        aMakeup = onePoleCoefficient (0.200, fs);
        aPower = onePoleCoefficient (0.050, fs);
        aDown = onePoleCoefficient (0.020, fs);
        aUp = onePoleCoefficient (0.250, fs);
        aBandDown = onePoleCoefficient (0.020, fs / kTick);
        aBandUp = onePoleCoefficient (0.250, fs / kTick);
        trimStep = 1.0 - onePoleCoefficient (0.200, fs / (8 * kTick));
        for (int j = 0; j < kGuardBands - 1; ++j)
        {
            edges[(std::size_t) j].set (kEdgesHz[(std::size_t) j], kButterworthQ, fs);
            leftFilters[(std::size_t) j].setParameters (std::min (kEdgesHz[(std::size_t) j], 0.49 * fs), kButterworthQ, fs);
            tangent[(std::size_t) j] = std::tan (kPi * std::min (kEdgesHz[(std::size_t) j], 0.45 * fs) / fs);
        }
        linear = false;
        reset();
    }

    void reset() noexcept
    {
        split.reset();
        bank.reset();
        eLowM = eLowS = switchTimer = 0.0;
        useSide = false;
        selectFade.reset (0.0);
        makeup = gain = 1.0;
        eM = eS = 0.0;
        for (auto& f : bandFilters)
            f.reset();
        bandPower.fill (Pair());
        bandGain.fill (1.0);
        for (auto& f : leftFilters)
            f.reset();
        leftPower.fill (0.0);
        trimDb.fill (0.0);
        shelf = {};
        shelving = false;
        tick = trimTick = 0;
    }

    [[nodiscard]] static bool linearIn (const StereoParameters& p) noexcept { return p.linearPhase && p.monoBelowHz >= 20.0; }
    [[nodiscard]] int linearLatency() const noexcept { return bank.latency(); }
    [[nodiscard]] bool worksPerBand() const noexcept { return perBand; }

    /** glide: the signal is being heard. linearBass: linear-phase crossover (the engine decides when that changes);
        background: its responses are computed over the next blocks instead of now (see isReady()). */
    void setParameters (const StereoParameters& p, bool glide, bool linearBass, bool background = false) noexcept
    {
        fold = p.monoMode == BassMonoMode::Fold;
        bassOn = p.monoBelowHz >= 20.0;
        const bool wasLinear = linear;
        linear = linearBass;
        if (linear && ! wasLinear)
            bank.reset();
        const bool audible = glide && linear == wasLinear;
        if (linear)
        {
            LinearCrossover::Spec spec;
            spec.splits = 1;
            spec.power = p.monoSlope == BassSlope::Db12 ? 1 : (p.monoSlope == BassSlope::Db24 ? 2 : 4);
            spec.hz[0] = std::clamp (p.monoBelowHz, 20.0, 500.0);
            bank.setSpec (spec, ! audible && ! background);
        }
        split.set (bassOn && ! linear, p.monoBelowHz, p.monoSlope, audible);
        glideTo (lowAmount, clamp01 (p.monoBelowAmount), ! audible);
        amount = clamp01 (p.integrity);
        const double floor = std::clamp (p.correlationFloor, -0.999, 0.95);
        ratioMax = (1.0 - floor) / (1.0 + floor);
        perBand = p.guardPerBand;
    }

    /** False while the responses of a linear-phase crossover are being computed. */
    [[nodiscard]] bool isReady() const noexcept { return ! linear || bank.isReady(); }

    [[nodiscard]] bool needsProcessing() const noexcept
    {
        return amount > 0.0 || linear || ! split.isIdle() || gain < 1.0 || shelving;
    }

    void process (double& m, double& s) noexcept
    {
        // 1. Bass mono.
        if (linear || ! split.isIdle())
        {
            Pair low, high;
            if (linear)
            {
                std::array<double, 2> a, b;
                bank.process (m, s, a.data(), b.data());
                low = { a[0], b[0] };
                high = { a[1], b[1] };
            }
            else
            {
                split.process (Pair (m, s), low, high);
            }
            const double take = lowAmount.next(), ml = low.first(), sl = low.second();
            m = high.first() + (fold ? ml + take * (folded (ml, sl) - ml) : ml);
            s = high.second() + (1.0 - take) * sl;
        }

        // 2. Correlation floor.
        const double whole = perBand ? 0.0 : amount;
        if (whole > 0.0)
        {
            eM = flushTiny (m * m + aPower * (eM - m * m));
            eS = flushTiny (s * s + aPower * (eS - s * s));
        }
        if (whole > 0.0 || gain < 1.0)
        {
            double target = 1.0;
            if (whole > 0.0 && eS > 1.0e-14 && eS > ratioMax * eM)
                target = 1.0 - whole * (1.0 - std::sqrt (ratioMax * eM / eS));
            gain = target + (target < gain ? aDown : (whole > 0.0 ? aUp : aDown)) * (gain - target);
            if (gain > 1.0 - 1.0e-6)
                gain = target >= 1.0 ? 1.0 : gain;
            s *= gain;
        }
        if ((perBand && amount > 0.0) || shelving)
            guardBands (m, s);
    }

    /** The phase of the bass crossover alone, for the dry signal of the mix. */
    [[nodiscard]] Pair matchPhase (Pair x) noexcept { return split.isIdle() ? x : split.allPass (x); }

    /** Lowest side gain at work (1 = no reduction). */
    [[nodiscard]] double sideGain() const noexcept
    {
        double g = gain;
        for (double b : bandGain)
            g = std::min (g, b);
        return g;
    }
    [[nodiscard]] double sideGain (int band) const noexcept { return bandGain[(std::size_t) band] * gain; }
    [[nodiscard]] bool bassMonoActive() const noexcept { return bassOn; }
    [[nodiscard]] bool foldUsesSide() const noexcept { return fold && useSide; }
    [[nodiscard]] double foldMakeup() const noexcept { return fold ? makeup : 1.0; }

private:
    static constexpr int kTick = 16;
    static constexpr double kMaxMakeup = 1.7782794100389228; // +5 dB

    /** The folded low band: see IntegrityGuard. */
    double folded (double ml, double sl) noexcept
    {
        eLowM = flushTiny (ml * ml + aFold * (eLowM - ml * ml));
        eLowS = flushTiny (sl * sl + aFold * (eLowS - sl * sl));
        const bool wantSide = useSide ? ! (eLowM > eLowS) : (eLowS > 2.0 * eLowM && eLowS > 1.0e-12);
        switchTimer = wantSide != useSide ? switchTimer + 1.0 / fs : 0.0;
        if (switchTimer >= 0.4)
        {
            useSide = wantSide;
            switchTimer = 0.0;
            selectFade.setTarget (useSide ? 1.0 : 0.0);
        }
        const double t = selectFade.next(), selected = (1.0 - t) * eLowM + t * eLowS;
        const double target = selected > 1.0e-14 ? std::clamp (std::sqrt ((eLowM + eLowS) / selected), 1.0, kMaxMakeup) : 1.0;
        makeup = target + aMakeup * (makeup - target);
        return makeup * ((1.0 - t) * ml + t * sl);
    }

    void guardBands (double m, double& s) noexcept
    {
        // Powers of mid and side in the bands (12 dB per octave, as the analysis above 150 Hz).
        Pair rest (m, s);
        for (int b = 0; b < kGuardBands; ++b)
        {
            const auto i = (std::size_t) b;
            Pair band = rest;
            if (b < kGuardBands - 1)
            {
                const auto o = bandFilters[i].process (rest, edges[i]);
                band = o.lp;
                rest = o.hp;
            }
            bandPower[i] = band * band + aPower * (bandPower[i] - band * band);
        }
        if (++tick >= kTick)
        {
            tick = 0;
            retune();
        }
        if (! shelving)
            return;
        s *= bandGain[0];
        for (auto& f : shelf)
        {
            const double v3 = s - f.s2, v1 = f.a1 * f.s1 + f.a2 * v3, v2 = f.s2 + f.a2 * f.s1 + f.a3 * v3;
            f.s1 = 2.0 * v1 - f.s1;
            f.s2 = 2.0 * v2 - f.s2;
            s = f.m0 * s + f.m1 * v1 + f.m2 * v2;
        }
        // What is left of the side in each band.
        double above = s;
        for (int b = 0; b < kGuardBands; ++b)
        {
            const auto i = (std::size_t) b;
            double band = above;
            if (b < kGuardBands - 1)
            {
                const auto o = leftFilters[i].process (above);
                band = o.lp;
                above = o.hp;
            }
            leftPower[i] = band * band + aPower * (leftPower[i] - band * band);
        }
    }

    void retune() noexcept
    {
        double total = 1.0e-14;
        for (int b = 0; b < kGuardBands; ++b)
        {
            flushTiny (bandPower[(std::size_t) b]);
            total += bandPower[(std::size_t) b].first() + bandPower[(std::size_t) b].second();
        }
        const double strength = perBand ? amount : 0.0;
        bool any = false;
        const bool correct = ++trimTick >= 8;
        if (correct)
            trimTick = 0;
        const bool measured = shelving; // otherwise nothing has been measured behind the shelves
        for (int b = 0; b < kGuardBands; ++b)
        {
            const double mid = bandPower[(std::size_t) b].first(), side = bandPower[(std::size_t) b].second();
            double target = 1.0;
            if (strength > 0.0 && side > ratioMax * mid)
            {
                const double heard = clamp01 ((side / total - 1.0e-5) / (3.0e-5)); // 50 to 44 dB under the whole signal
                target = 1.0 - strength * heard * (1.0 - std::sqrt (ratioMax * mid / side));
            }
            auto& trim = trimDb[(std::size_t) b];
            auto& left = leftPower[(std::size_t) b];
            left = flushTiny (left);
            if (correct)
            {
                const double error = target < 1.0 && measured ? std::clamp (powerToDb (target * target * side) - powerToDb (left), -6.0, 6.0) : -trim;
                trim = std::clamp (trim + trimStep * error, -9.0, 6.0);
            }
            if (target < 1.0)
                target = std::clamp (target * std::exp (0.11512925464970229 * trim), b == 0 ? 0.25118864315 : 0.06309573445, 1.0);
            auto& g = bandGain[(std::size_t) b];
            g = target + (target < g ? aBandDown : aBandUp) * (g - target);
            if (g > 1.0 - 1.0e-5 && target >= 1.0)
                g = 1.0;
            any = any || g < 1.0;
        }
        shelving = any;
        for (int j = 0; j < kGuardBands - 1; ++j)
        {
            // State-variable high shelf (Simper): gain A^2 above the edge.
            auto& f = shelf[(std::size_t) j];
            const double A = std::sqrt (std::max (1.0e-3, bandGain[(std::size_t) (j + 1)]) / std::max (1.0e-3, bandGain[(std::size_t) j]));
            const double g = tangent[(std::size_t) j] * std::sqrt (A), k = 1.0 / kButterworthQ;
            f.a1 = 1.0 / (1.0 + g * (g + k));
            f.a2 = g * f.a1;
            f.a3 = g * f.a2;
            f.m0 = A * A;
            f.m1 = k * (1.0 - A) * A;
            f.m2 = 1.0 - A * A;
            f.s1 = flushTiny (f.s1);
            f.s2 = flushTiny (f.s2);
        }
    }

    struct Shelf
    {
        double a1 = 0.0, a2 = 0.0, a3 = 0.0, m0 = 1.0, m1 = 0.0, m2 = 0.0, s1 = 0.0, s2 = 0.0;
    };

    double fs = 48000.0;
    bool fold = false, bassOn = false, linear = false, perBand = false, useSide = false, shelving = false;
    BassSplit split;
    LinearCrossover bank;
    LinearSmoother lowAmount, selectFade;
    double aFold = 0.0, aMakeup = 0.0, eLowM = 0.0, eLowS = 0.0, switchTimer = 0.0, makeup = 1.0;
    double amount = 0.0, ratioMax = 1.0, aPower = 0.0, aDown = 0.0, aUp = 0.0, aBandDown = 0.0, aBandUp = 0.0, eM = 0.0, eS = 0.0, gain = 1.0;
    int tick = 0, trimTick = 0;
    double trimStep = 0.01;
    std::array<Svf, kGuardBands - 1> leftFilters;
    std::array<double, kGuardBands> leftPower {}, trimDb {};
    std::array<SvfCoefficients, kGuardBands - 1> edges;
    std::array<double, kGuardBands - 1> tangent {};
    std::array<PairSvf, kGuardBands - 1> bandFilters;
    std::array<Pair, kGuardBands> bandPower;
    std::array<double, kGuardBands> bandGain {};
    std::array<Shelf, kGuardBands - 1> shelf {};
};

} // namespace zygote::stereo
