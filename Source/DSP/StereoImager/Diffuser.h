#pragma once

#include "DSP/Core/DelayLine.h"
#include "DSP/Core/Filters.h"
#include "DSP/Core/Modulation.h"
#include "DSP/Core/Pair.h"

#include <array>

namespace zygote::stereo
{
/** The decorrelated copy of the mid of engine 0.3 (docs/dsp/imager.md): x -> low shelf -> gate -> delay -> all-pass chain.

    Design. The constants below are the result of a numerical search (differential evolution over the delay, the shelf and
    the frequency and Q of every section) that minimises the colour each channel gets, the largest sixth-of-an-octave
    deviation plus the ripple through ERB-wide filters, with the decay of the copy bounded in every band by that of
    version 0.2. A short pure delay does above 3 kHz what 12 sections did: its comb is finer than the ear's filters there.
      Short (Eco, Low Latency): 2.04 ms, 8 sections; dense (Balanced and up): 3.25 ms, 12 sections.
    Transient gate. The copy is late by 2 ms by construction, and that delay is look-ahead: the gate watches the mid as it
    comes in and closes on the way into the chain before the attack gets there. The attack is not smeared at all, while
    what already rings in the chain goes on ringing; it opens again after about 10 ms, for the body of the sound.
    Cost. The sections run as a pipeline: each takes the previous sample's output of the one before it (one sample of delay
    per section, part of the delay above), so all of them are computed at once, two at a time. */
class Diffuser
{
public:
    static constexpr double kShortGain = 0.80, kDenseGain = 0.766; // the same width as 0.2 at the same setting

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        line.prepare ((int) std::ceil (0.0040 * fs) + 16);
        aRise = onePoleCoefficient (0.0002, fs);
        aFall = onePoleCoefficient (0.0040, fs);
        const double step = fs / kInterval;
        aSmooth = onePoleCoefficient (0.0003, step);
        aFastFall = onePoleCoefficient (0.0050, step);
        aSlowUp = onePoleCoefficient (0.0080, step);
        aSlowDown = onePoleCoefficient (0.0600, step);
        entry.prepare (fs);
        configure (false);
    }

    /** dense: the design for the qualities from Balanced up. */
    void configure (bool dense) noexcept
    {
        constexpr double kShort[][2] = { { 380, 0.36 }, { 756, 1.51 }, { 805, 1.26 }, { 1271, 1.90 }, { 1771, 1.36 }, { 3426, 1.50 }, { 7328, 0.74 }, { 8946, 0.44 } };
        constexpr double kDense[][2] = { { 291, 0.83 }, { 342, 2.18 }, { 512, 0.57 }, { 778, 2.06 }, { 871, 1.04 }, { 894, 1.61 },
                                         { 1160, 1.39 }, { 1989, 0.50 }, { 2422, 1.09 }, { 3076, 1.15 }, { 3352, 0.39 }, { 8834, 1.04 } };
        sections = dense ? 12 : 8;
        for (int i = 0; i < sections; ++i)
        {
            const double* s = dense ? kDense[i] : kShort[i];
            const double k = std::tan (kPi * std::min (s[0], 0.45 * fs) / fs), norm = 1.0 / (1.0 + k / s[1] + k * k);
            a1[(std::size_t) i] = 2.0 * (k * k - 1.0) * norm;
            a2[(std::size_t) i] = (1.0 - k / s[1] + k * k) * norm;
        }
        delay = std::max (1, (int) std::lround ((dense ? 3.25e-3 : 2.04e-3) * fs) - (sections - 1));
        gain = dense ? kDenseGain : kShortGain;
        holdSteps = (int) std::ceil ((delay + 0.0007 * fs) / kInterval);
        const double g = dbToGain (dense ? -3.4 : -3.5), t = std::tan (kPi * (dense ? 556.0 : 969.0) / fs);
        b0 = (1.0 + g * t) / (1.0 + t);
        b1 = (g * t - 1.0) / (1.0 + t);
        c1 = (t - 1.0) / (1.0 + t);
        reset();
    }

    void reset() noexcept
    {
        line.reset();
        s1.fill (0.0);
        s2.fill (0.0);
        input.fill (0.0);
        shelfState = power = smooth = fast = slow = 0.0;
        target = opening = 1.0;
        count = detector = hold = 0;
        held = 0.0;
        entry.open (true); // the line is empty: the signal fades into it, or its first sample would be a step
    }

    /** x: the high-passed mid; mid: the mid the gate watches; guard 0..1: how far the gate closes on an attack (30 dB at
        50 %, 60 dB at 100 %). Returns the copy, with the gain that makes a width setting as wide as in version 0.2. */
    double process (double x, double mid, double guard) noexcept
    {
        const double shelved = b0 * x + shelfState;
        shelfState = flushTiny (b1 * x - c1 * shelved);

        if (guard > 0.0)
        {
            power += mid * mid;
            if (++detector >= kInterval)
            {
                detector = 0;
                watch (guard);
            }
            opening = target + (target < opening ? aRise : aFall) * (opening - target);
        }
        else
        {
            opening = 1.0;
        }
        line.push (entry.process (shelved));
        input[0] = line.at (delay) * opening;

        // From the last pair of sections to the first: each writes the input of the next one for the next sample.
        for (int i = sections - 2; i >= 0; i -= 2)
        {
            const auto k = (std::size_t) i;
            const Pair in (input[k], input[k + 1]), c1Pair (a1[k], a1[k + 1]), c2Pair (a2[k], a2[k + 1]);
            const Pair y = c2Pair * in + Pair (s1[k], s1[k + 1]);
            const Pair n1 = c1Pair * (in - y) + Pair (s2[k], s2[k + 1]), n2 = in - c2Pair * y;
            s1[k] = n1.first();
            s1[k + 1] = n1.second();
            s2[k] = n2.first();
            s2[k + 1] = n2.second();
            input[k + 1] = y.first();
            input[k + 2] = y.second();
        }
        if (++count >= 64)
        {
            count = 0;
            for (int i = 0; i < sections; ++i)
            {
                s1[(std::size_t) i] = flushTiny (s1[(std::size_t) i]);
                s2[(std::size_t) i] = flushTiny (s2[(std::size_t) i]);
            }
        }
        return gain * input[(std::size_t) sections];
    }

private:
    static constexpr int kInterval = 8, kMaxSections = 12;

    /** Onset detector, every 8 samples: the power (0.3 ms, falling in 5 ms) against a follower that needs 8 ms to rise. */
    void watch (double guard) noexcept
    {
        const double p = power / kInterval;
        power = 0.0;
        smooth = flushTiny (p + aSmooth * (smooth - p));
        fast = smooth > fast ? smooth : flushTiny (smooth + aFastFall * (fast - smooth));
        slow = flushTiny (fast + (fast > slow ? aSlowUp : aSlowDown) * (slow - fast));
        const double attack = fast > 1.9 * slow && fast > 1.0e-10 ? smoothstep (powerToDb (fast) - powerToDb (slow), 3.0, 8.0) : 0.0;
        // What was seen now passes the gate one delay later: the gate holds its deepest position until then.
        if (attack >= held)
        {
            held = attack;
            hold = holdSteps;
        }
        else if (hold > 0)
        {
            --hold;
        }
        else
        {
            held = attack;
        }
        target = held > 0.0 ? dbToGain (-60.0 * guard * held) : 1.0;
    }

    double fs = 48000.0;
    int sections = 8, delay = 91, count = 0, detector = 0, hold = 0, holdSteps = 16;
    double held = 0.0;
    double gain = kShortGain, b0 = 1.0, b1 = 0.0, c1 = 0.0, shelfState = 0.0;
    double power = 0.0, smooth = 0.0, fast = 0.0, slow = 0.0, target = 1.0, opening = 1.0;
    double aRise = 0.0, aFall = 0.0, aSmooth = 0.0, aFastFall = 0.0, aSlowUp = 0.0, aSlowDown = 0.0;
    DelayLine line;
    LineEntry entry;
    std::array<double, kMaxSections> a1 {}, a2 {}, s1 {}, s2 {};
    std::array<double, kMaxSections + 1> input {};
};

} // namespace zygote::stereo
