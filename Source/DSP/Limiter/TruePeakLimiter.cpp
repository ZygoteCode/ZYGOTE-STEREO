#include "DSP/Limiter/TruePeakLimiter.h"

namespace zygote::stereo
{
void TruePeakLimiter::prepare (double sampleRate)
{
    fs = sampleRate;
    look = 2 * (int) std::lround (0.00075 * fs);
    hold = (int) std::lround (0.010 * fs);
    phases = fs < 60000.0 ? 7 : (fs < 120000.0 ? 3 : 1);

    // Interpolators at the fractions k / (phases + 1): sinc under a Kaiser window (beta 7), unity at DC.
    auto bessel0 = [] (double x) {
        double sum = 1.0, term = 1.0;
        for (int k = 1; k < 40; ++k)
        {
            term *= (x / (2.0 * k)) * (x / (2.0 * k));
            sum += term;
        }
        return sum;
    };
    constexpr double beta = 7.0, half = kTaps / 2;
    folds = {};
    for (int k = 0; k < (phases + 1) / 2; ++k)
    {
        const double fraction = (k + 1.0) / (phases + 1.0);
        double norm = 0.0;
        std::array<double, kTaps> t {};
        for (int i = 0; i < kTaps; ++i)
        {
            const double x = i - (half - 1.0) - fraction, u = x / half;
            t[(std::size_t) i] = std::sin (kPi * x) / (kPi * x) * (std::abs (u) < 1.0 ? bessel0 (beta * std::sqrt (1.0 - u * u)) : 0.0);
            norm += t[(std::size_t) i];
        }
        for (int i = 0; i < kTaps / 2; ++i)
        {
            const double a = t[(std::size_t) i] / norm, b = t[(std::size_t) (kTaps - 1 - i)] / norm;
            folds[(std::size_t) i].even[(std::size_t) k] = Pair (0.5 * (a + b));
            folds[(std::size_t) i].odd[(std::size_t) k] = Pair (0.5 * (a - b));
        }
    }

    history.assign (2 * kTaps, Pair());
    int size = 1;
    while (size < latency() + 1)
        size <<= 1;
    delayL.assign ((std::size_t) size, 0.0);
    delayR.assign ((std::size_t) size, 0.0);
    delayMask = size - 1;
    size = 1;
    while (size < look + hold + 4)
        size <<= 1;
    queueValue.assign ((std::size_t) size, 1.0);
    queueTime.assign ((std::size_t) size, 0);
    queueMask = size - 1;
    boxA.assign ((std::size_t) (look / 2 + 1), 0.0);
    boxB.assign ((std::size_t) (look - look / 2 + 1), 0.0);
    setParameters (-1.0, 120.0);
    reset();
}

void TruePeakLimiter::reset() noexcept
{
    std::fill (history.begin(), history.end(), Pair());
    for (auto* v : { &delayL, &delayR, &boxA, &boxB })
        std::fill (v->begin(), v->end(), 0.0);
    sinceLoud = 2 * kTaps;
    histWrite = delayWrite = queueHead = queueTail = positionA = positionB = busy = 0;
    now = 0;
    lastInterval = sumA = sumB = 0.0;
    released = applied = 1.0;
}

void TruePeakLimiter::setParameters (double ceilingDb, double releaseMs) noexcept
{
    // 0.02 dB in reserve: what the moving gain and the finite interpolation leave (measured, docs/dsp/limiter.md).
    ceiling = dbToGain (std::clamp (ceilingDb, -24.0, 0.0) - 0.02);
    aRelease = onePoleCoefficient (std::clamp (releaseMs, 5.0, 2000.0) * 1.0e-3, fs);
}

double TruePeakLimiter::between() const noexcept
{
    const Pair* x = history.data() + histWrite; // oldest first
    Pair a0, a1, a2, a3, b0, b1, b2, b3;
    for (int i = 0; i < kTaps / 2; ++i)
    {
        const Fold& f = folds[(std::size_t) i];
        const Pair sum = x[i] + x[kTaps - 1 - i], difference = x[i] - x[kTaps - 1 - i];
        a0 = a0 + f.even[0] * sum;
        a1 = a1 + f.even[1] * sum;
        a2 = a2 + f.even[2] * sum;
        a3 = a3 + f.even[3] * sum;
        b0 = b0 + f.odd[0] * difference;
        b1 = b1 + f.odd[1] * difference;
        b2 = b2 + f.odd[2] * difference;
        b3 = b3 + f.odd[3] * difference;
    }
    // a + b at the fraction, a - b at one minus the fraction: the larger magnitude is |a| + |b|.
    const Pair peak = larger (larger (magnitude (a0) + magnitude (b0), magnitude (a1) + magnitude (b1)),
                              larger (magnitude (a2) + magnitude (b2), magnitude (a3) + magnitude (b3)));
    return std::max (peak.first(), peak.second());
}

void TruePeakLimiter::process (double& l, double& r) noexcept
{
    history[(std::size_t) histWrite] = history[(std::size_t) (histWrite + kTaps)] = Pair (l, r);
    histWrite = histWrite + 1 < kTaps ? histWrite + 1 : 0;
    // With every sample of the window under 0.4 of the ceiling no interpolated value can reach it (the absolute sum of the
    // interpolators is below 2.5): nothing to compute.
    sinceLoud = std::max (std::abs (l), std::abs (r)) >= 0.4 * ceiling ? 0 : std::min (sinceLoud + 1, 2 * kTaps);

    // The window's middle interval lies between the samples of kTaps / 2 and kTaps / 2 - 1 ago; the demand is that of the
    // older one: its own value, the interval before it and the one after it.
    const auto middle = (std::size_t) (histWrite + kTaps / 2 - 1);
    const double interval = sinceLoud < kTaps ? between() : 0.0;
    const double p = std::max ({ std::abs (history[middle].first()), std::abs (history[middle].second()), interval, lastInterval });
    lastInterval = interval;
    const double demand = p > ceiling ? ceiling / p : 1.0;

    // Lowest demand of the last look + hold + 1 samples.
    ++now;
    while (queueTail != queueHead && queueValue[(std::size_t) ((queueTail - 1) & queueMask)] >= demand)
        --queueTail;
    queueValue[(std::size_t) (queueTail & queueMask)] = demand;
    queueTime[(std::size_t) (queueTail & queueMask)] = now;
    ++queueTail;
    while (queueTime[(std::size_t) (queueHead & queueMask)] < now - (look + hold))
        ++queueHead;
    const double lowest = queueValue[(std::size_t) (queueHead & queueMask)];

    released = std::min (lowest, 1.0 - aRelease * (1.0 - released));
    if (released > 1.0 - 1.0e-6)
        released = 1.0;

    // Averages of the reduction; after a full window without any the sums restart from exact zeros.
    const double reduction = 1.0 - released;
    busy = reduction > 0.0 ? (int) (boxA.size() + boxB.size()) : std::max (0, busy - 1);
    if (busy > 0)
    {
        sumA += reduction - boxA[(std::size_t) positionA];
        boxA[(std::size_t) positionA] = reduction;
        positionA = positionA + 1 < (int) boxA.size() ? positionA + 1 : 0;
        const double a = sumA / (double) boxA.size();
        sumB += a - boxB[(std::size_t) positionB];
        boxB[(std::size_t) positionB] = a;
        positionB = positionB + 1 < (int) boxB.size() ? positionB + 1 : 0;
        applied = 1.0 - std::max (0.0, sumB / (double) boxB.size());
    }
    else if (applied != 1.0 || sumA != 0.0 || sumB != 0.0)
    {
        std::fill (boxA.begin(), boxA.end(), 0.0);
        std::fill (boxB.begin(), boxB.end(), 0.0);
        sumA = sumB = 0.0;
        applied = 1.0;
    }

    delayL[(std::size_t) delayWrite] = l;
    delayR[(std::size_t) delayWrite] = r;
    const auto from = (std::size_t) ((delayWrite - latency()) & delayMask);
    delayWrite = (delayWrite + 1) & delayMask;
    l = delayL[from] * applied;
    r = delayR[from] * applied;
}

} // namespace zygote::stereo
