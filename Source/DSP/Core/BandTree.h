#pragma once

#include "DSP/Core/Pair.h"

#include <array>

namespace zygote::stereo
{
/** Linkwitz-Riley 4 crossover tree for a pair of signals, 1 to 8 bands (engine 0.3).

    Split j separates the lowest band from the rest; what has been accumulated below passes through the split's
    all-pass, so the bands share one phase and sum to an all-pass of the input, flat in magnitude:
      acc_j = AP_j (acc_j-1) + g_j low_j,   out = acc + g_N rest.
    One all-pass per split instead of one per split and band (the gains are applied before it: they move slowly).

    Switching without a notch. A crossfade between the direct signal and the tree would cancel at every crossover, where
    the two are in opposite phase. Here a new split joins at the very top of the spectrum, where its all-pass is
    transparent in the audio band, and slides down to its place; an abandoned one slides back up and leaves there. A
    moved crossover slides as well. The magnitude stays flat all the way. */
class BandTree
{
public:
    static constexpr int kMaxSplits = 7;

    void prepare (double sampleRate) noexcept
    {
        fs = sampleRate;
        parked = std::log2 (0.49 * fs);
        slide = kOctavesPerSecond * kTick / fs;
        joinStep = 1.0 / (0.003 * fs);
        live = wanted = count = 0;
        for (auto& s : splits)
            s = {};
        reset();
    }

    /** Clears the filters, keeps the crossovers. */
    void reset() noexcept
    {
        for (auto& s : splits)
        {
            s.first.reset();
            s.low.reset();
            s.high.reset();
            s.pass.reset();
            s.shadow.reset();
        }
    }

    /** numSplits ascending crossover frequencies. glide: the signal is being heard (see above); otherwise the crossovers
        are put in place at once. */
    void setSplits (int numSplits, const double* hz, bool glide) noexcept
    {
        wanted = std::clamp (numSplits, 0, kMaxSplits);
        for (int j = 0; j < wanted; ++j)
        {
            auto& s = splits[(std::size_t) j];
            s.targetHz = std::clamp (hz[j], 5.0, 0.49 * fs);
            if (j >= live)
            {
                s.first.reset();
                s.low.reset();
                s.high.reset();
                s.pass.reset();
                s.shadow.reset();
                s.weight = 0.0;
                s.settle = s.settleShadow = glide;
                place (s, 0.49 * fs, parked);
            }
        }
        live = std::max (live, wanted);
        if (glide)
        {
            moving = moving || needsWork();
            return;
        }
        live = wanted;
        for (int j = 0; j < live; ++j)
        {
            auto& s = splits[(std::size_t) j];
            s.weight = 1.0;
            place (s, s.targetHz, std::log2 (s.targetHz));
        }
        moving = false;
    }

    /** No split in the path: the output is the input. */
    [[nodiscard]] bool isIdle() const noexcept { return live == 0; }
    /** Every split is where it was asked to be. */
    [[nodiscard]] bool isSettled() const noexcept { return ! moving; }
    [[nodiscard]] int bands() const noexcept { return live + 1; }

    /** x through the tree; gain (band, signal) returns the band with its gains applied. */
    template <typename BandGain>
    Pair process (Pair x, BandGain&& gain) noexcept
    {
        if (moving || count >= kFlush)
            work();
        ++count;
        Pair rest = x, sum;
        for (int j = 0; j < live; ++j)
        {
            auto& s = splits[(std::size_t) j];
            if (s.settle)
            {
                // As if the signal had always been where it is now: the filters start without a transient.
                s.settle = false;
                s.first.ic2 = s.low.ic2 = rest;
                s.pass.ic2 = sum;
            }
            const auto o = s.first.process (rest, s.c);
            Pair low = s.low.process (o.lp, s.c).lp, high = s.high.process (o.hp, s.c).hp;
            Pair below = j > 0 ? s.pass.allPass (sum, s.c) : Pair();
            if (s.weight < 1.0)
            {
                low = s.weight * low;
                high = rest + s.weight * (high - rest);
                below = sum + s.weight * (below - sum);
            }
            sum = below + gain (j, low);
            rest = high;
        }
        return sum + gain (live, rest);
    }

    /** The tree's phase alone (what the bands sum to at unity gains), with its own states: the dry signal that is mixed
        with the processed one passes through it, or the mix would cancel at the crossovers. */
    Pair allPass (Pair x) noexcept
    {
        for (int j = 0; j < live; ++j)
        {
            auto& s = splits[(std::size_t) j];
            if (s.settleShadow)
            {
                s.settleShadow = false;
                s.shadow.ic2 = x;
            }
            const Pair y = s.shadow.allPass (x, s.c);
            x = s.weight < 1.0 ? x + s.weight * (y - x) : y;
        }
        return x;
    }

private:
    static constexpr int kTick = 16, kFlush = 256;
    static constexpr double kOctavesPerSecond = 90.0; // 20 kHz to 100 Hz in 85 ms

    struct Split
    {
        double targetHz = 1000.0, position = 0.0, weight = 0.0; // position: log2 of the present frequency
        SvfCoefficients c;
        PairSvf first, low, high, pass, shadow;
        bool settle = false, settleShadow = false;
    };

    void place (Split& s, double hz, double position) noexcept
    {
        s.position = position;
        s.c.set (hz, kButterworthQ, fs);
    }

    [[nodiscard]] bool needsWork() const noexcept
    {
        if (live != wanted)
            return true;
        for (int j = 0; j < live; ++j)
        {
            const auto& s = splits[(std::size_t) j];
            if (s.weight < 1.0 || std::abs (s.position - std::log2 (s.targetHz)) > 1.0e-9)
                return true;
        }
        return false;
    }

    /** Every 16 samples while something moves, every 256 otherwise (denormals). */
    void work() noexcept
    {
        if (count < kTick)
            return;
        const double elapsed = kTick * joinStep;
        count = 0;
        for (int j = 0; j < live; ++j)
        {
            auto& s = splits[(std::size_t) j];
            for (auto* f : { &s.first, &s.low, &s.high, &s.pass, &s.shadow })
                f->flush();
            if (! moving)
                continue;
            const bool leaving = j >= wanted;
            const double target = leaving ? parked : std::log2 (s.targetHz);
            if (! leaving && s.weight < 1.0)
            {
                s.weight = std::min (1.0, s.weight + elapsed); // joins at the top before it slides
                if (s.position == parked)
                    continue;
            }
            if (s.position != target)
            {
                const double p = std::abs (target - s.position) <= slide ? target : s.position + (target > s.position ? slide : -slide);
                place (s, p == target ? (leaving ? 0.49 * fs : s.targetHz) : std::exp2 (p), p);
            }
            else if (leaving)
            {
                s.weight = std::max (0.0, s.weight - elapsed);
            }
        }
        while (live > wanted && splits[(std::size_t) (live - 1)].weight <= 0.0)
            --live;
        moving = needsWork();
    }

    double fs = 48000.0, parked = 14.5, slide = 0.03, joinStep = 0.007;
    int live = 0, wanted = 0, count = 0;
    bool moving = false;
    std::array<Split, kMaxSplits> splits {};
};

} // namespace zygote::stereo
