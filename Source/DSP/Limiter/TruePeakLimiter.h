#pragma once

#include "DSP/Core/MathUtils.h"
#include "DSP/Core/Pair.h"

#include <array>
#include <vector>

namespace zygote::stereo
{
/** Look-ahead true-peak limiter (docs/dsp/limiter.md): one gain for both channels, so the image does not move. Optional,
    with a declared latency (2 ms at 48 kHz: 72 samples of look-ahead and 24 of interpolation).

    Demand. Every interval between two samples is interpolated at 7 points (8 x; 4 x at 88.2-96 kHz, 2 x above) with
    48-tap windowed sincs; a sample asks for r = min (1, ceiling / p), p the largest value on it or on either side of it.
    Gain. e = the lowest demand of the last W + H samples, released exponentially; g = e averaged over W + 1 samples by
    two cascaded moving averages. The signal leaves W samples late, so every value that the average contains has already
    seen the demand of the sample it is applied to: g <= r there, whatever the signal does. H (10 ms) holds the gain
    between the two halves of a low note's cycle, which would otherwise be modulated.
    Unity gain is exact: until the ceiling is reached the output is the input, delayed. */
class TruePeakLimiter
{
public:
    void prepare (double sampleRate);
    void reset() noexcept;
    [[nodiscard]] int latency() const noexcept { return look + kTaps / 2; }

    void setParameters (double ceilingDb, double releaseMs) noexcept;
    void process (double& l, double& r) noexcept;

    /** Gain applied to the last sample (1 = none). */
    [[nodiscard]] double gain() const noexcept { return applied; }

private:
    static constexpr int kTaps = 48, kMaxPhases = 7;

    /** Largest |value| of either channel between the two middle samples of the window. */
    [[nodiscard]] double between() const noexcept;

    double fs = 48000.0;
    int look = 72, hold = 480, phases = 7;
    double ceiling = 0.89, aRelease = 0.0;
    // The interpolators at k / 8 and 1 - k / 8 mirror each other: their sum and difference need half the window each.
    struct Fold
    {
        std::array<Pair, (kMaxPhases + 1) / 2> even, odd;
    };
    std::array<Fold, kTaps / 2> folds;
    std::vector<Pair> history;                // left and right, the last kTaps samples twice in a row (no wrapping in the sums)
    std::vector<double> delayL, delayR;
    int histWrite = 0, delayWrite = 0, delayMask = 0, sinceLoud = 0;
    double lastInterval = 0.0;
    // sliding minimum: a queue of candidates, values rising
    std::vector<double> queueValue;
    std::vector<long long> queueTime;
    int queueMask = 0, queueHead = 0, queueTail = 0;
    long long now = 0;
    double released = 1.0;
    // two moving averages of the released gain's reduction (1 - gain): exact zero without reduction
    std::vector<double> boxA, boxB;
    int positionA = 0, positionB = 0, busy = 0;
    double sumA = 0.0, sumB = 0.0, applied = 1.0;
};

} // namespace zygote::stereo
