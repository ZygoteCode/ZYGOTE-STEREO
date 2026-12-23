#pragma once

#include "DSP/Core/Modulation.h"
#include "DSP/Core/Pair.h"
#include "DSP/Engine/Parameters.h"

namespace zygote::stereo
{
/** Loudspeakers simulated after the monitor (docs/dsp/monitoring.md), to hear what is left of a mix there. Not models of a
    product: the few traits that decide the question.
      Phone  mono fold-down; nothing below 400 Hz (24 dB per octave), a broad +4 dB around 2.2 kHz, falling above 10 kHz.
      Club   the subwoofers get one signal, the mono sum below 100 Hz; the tops stay stereo, 4 dB lower (the usual weight of
             a club system, without driving the converter into clipping).
    Switched with a 20 ms crossfade. */
class SpeakerStage
{
public:
    void prepare (double sampleRate) noexcept
    {
        phoneHigh.set (400.0, kButterworthQ, sampleRate);
        phoneLow.set (10000.0, kButterworthQ, sampleRate);
        clubSplit.set (100.0, kButterworthQ, sampleRate);
        presence.setPeak (2200.0, 4.0, 0.8, sampleRate);
        fade.prepare (sampleRate, 0.02);
        fade.reset (1.0);
        current = previous = Speaker::Full;
        reset();
    }

    void reset() noexcept
    {
        for (auto* f : { &h1, &h2, &l1, &low1, &low2, &high1, &high2 })
            f->reset();
        presence.reset();
    }

    void setSpeaker (Speaker s) noexcept
    {
        if (s == current)
            return;
        previous = current;
        current = s;
        fade.reset (0.0);
        fade.setTarget (1.0);
    }

    [[nodiscard]] bool isActive() const noexcept { return current != Speaker::Full || fade.isSmoothing(); }

    void process (double& l, double& r) noexcept
    {
        const double f = fade.next();
        const Pair x (l, r);
        Pair y = through (current, x);
        if (f < 1.0)
        {
            const Pair old = previous == current ? y : through (previous, x);
            y = old + f * (y - old);
        }
        l = y.first();
        r = y.second();
    }

private:
    [[nodiscard]] Pair through (Speaker s, Pair x) noexcept
    {
        if (s == Speaker::Full)
            return x;
        if (s == Speaker::Phone)
        {
            const Pair mono (0.5 * (x.first() + x.second()));
            const Pair y = l1.process (h2.process (h1.process (mono, phoneHigh).hp, phoneHigh).hp, phoneLow).lp;
            return Pair (presence.process (y.first()));
        }
        const Pair low = low2.process (low1.process (x, clubSplit).lp, clubSplit).lp;
        const Pair high = high2.process (high1.process (x, clubSplit).hp, clubSplit).hp;
        return Pair (0.5 * (low.first() + low.second())) + 0.63095734448 * high;
    }

    Speaker current = Speaker::Full, previous = Speaker::Full;
    LinearSmoother fade;
    SvfCoefficients phoneHigh, phoneLow, clubSplit;
    PairSvf h1, h2, l1, low1, low2, high1, high2;
    Biquad presence;
};

} // namespace zygote::stereo
