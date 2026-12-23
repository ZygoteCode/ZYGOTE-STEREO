#pragma once

#include "DSP/Core/DelayLine.h"
#include "DSP/Core/Filters.h"
#include "DSP/Core/MathUtils.h"

#include <array>
#include <vector>

namespace zygote::stereo
{
/** The doubles' source: the full-rate delay line every voice reads, and a decimated copy (about 12 kHz) for
    the first pass of the splice search. Both hold the same signal; storage is allocated in prepare(). */
class SpliceSource
{
public:
    void prepare (double sampleRate, double maxDelaySeconds)
    {
        fs = sampleRate;
        decimation = std::max (1, (int) std::lround (fs / 12000.0));
        line.prepare ((int) std::ceil (maxDelaySeconds * fs) + 64);
        int size = 16;
        while (size < (int) std::ceil (maxDelaySeconds * fs / decimation) + 64)
            size <<= 1;
        coarse.assign ((std::size_t) size, 0.0f);
        mask = size - 1;
        lowPass.setParameters (3500.0, kButterworthQ, fs);
        reset();
    }

    void reset() noexcept
    {
        line.reset();
        std::fill (coarse.begin(), coarse.end(), 0.0f);
        write = phase = 0;
        lowPass.reset();
    }

    void push (double x) noexcept
    {
        line.push (x);
        const double y = lowPass.process (x).lp;
        if (++phase >= decimation)
        {
            phase = 0;
            coarse[(std::size_t) write] = (float) y;
            write = (write + 1) & mask;
        }
    }

    [[nodiscard]] const DelayLine& full() const noexcept { return line; }

    /** Where to continue reading instead of `from` (delays in samples, larger = further in the past): the delay
        within `range` of `target` whose waveform matches the present one best, i.e. the maximum of the
        normalised correlation over a window around the read position (12 ms before it, up to 5 ms after:
        that signal is already in the line). First at the decimated rate over the whole range, then to the
        sample. Returns the delay (same fractional part as `from`) and the correlation there.
        Cost: about 25 000 multiply-adds, only when a voice is about to splice. */
    struct Match
    {
        double delay = 0.0, correlation = 0.0;
        double level = 1.0; // level at the present position over the level at the new one
    };

    [[nodiscard]] Match match (double from, double target, double range, double minDelay) const noexcept
    {
        const double M = decimation;
        const int before = (int) (0.012 * fs / M);
        const double newest = std::min (from, std::max (minDelay, target - range));
        const int after = std::clamp ((int) ((newest - 1.0) / M) - 1, 0, (int) (0.005 * fs / M));
        // decimated sample j steps ago was written about phase + j M samples ago
        const int a = (int) std::lround ((from - phase) / M);
        const int lo = std::max (after + 1, (int) std::floor ((std::max (minDelay, target - range) - phase) / M));
        const int hi = std::max (lo, (int) std::ceil ((target + range - phase) / M));
        double best = -2.0;
        int bestLag = a;
        double ea = 0.0;
        for (int i = -after; i <= before; ++i)
            ea += sq (tap (a + i));
        if (ea < 1.0e-12)
            return { std::max (minDelay, target), 0.0 };
        const double span = std::max (1.0, (double) (hi - lo));
        const double centre = (target - phase) / M;
        for (int b = lo; b <= hi; ++b)
        {
            double ab = 0.0, eb = 0.0;
            for (int i = -after; i <= before; ++i)
            {
                const double u = tap (a + i), w = tap (b + i);
                ab += u * w;
                eb += w * w;
            }
            // A slight preference for the target breaks ties between equally good periods.
            const double c = ab / std::sqrt (ea * eb + 1.0e-20) - 0.04 * std::abs (b - centre) / span;
            if (c > best)
            {
                best = c;
                bestLag = b;
            }
        }

        // To the sample, at the full rate.
        const int shift = (bestLag - a) * decimation;
        const int fullBefore = (int) (0.008 * fs), stride = std::max (1, (int) (fs / 24000.0));
        const int fromWhole = (int) from;
        double fine = -2.0;
        int fineShift = shift;
        double fineLevel = 1.0;
        for (int d = shift - decimation; d <= shift + decimation; ++d)
        {
            if (from + d < minDelay)
                continue;
            const int fullAfter = std::min ({ fromWhole, fromWhole + d, (int) (0.004 * fs) });
            double ab = 0.0, e1 = 0.0, e2 = 0.0;
            for (int i = -fullAfter; i <= fullBefore; i += stride)
            {
                const double u = line.at (fromWhole + i), w = line.at (fromWhole + d + i);
                ab += u * w;
                e1 += u * u;
                e2 += w * w;
            }
            const double c = ab / std::sqrt (e1 * e2 + 1.0e-20);
            if (c > fine)
            {
                fine = c;
                fineShift = d;
                fineLevel = std::sqrt ((e1 + 1.0e-20) / (e2 + 1.0e-20));
            }
        }
        return { std::max (minDelay, from + fineShift), std::clamp (fine, 0.0, 1.0), fineLevel };
    }

private:
    [[nodiscard]] static double sq (double x) noexcept { return x * x; }
    [[nodiscard]] double tap (int d) const noexcept { return (double) coarse[(std::size_t) ((write - 1 - std::max (d, 0)) & mask)]; }

    double fs = 48000.0;
    int decimation = 4, mask = 0, write = 0, phase = 0;
    DelayLine line;
    std::vector<float> coarse;
    Svf lowPass;
};

/** One read position in a SpliceSource whose speed can differ from the writing speed (that is the pitch change:
    ratio = 1 - d(delay)/dt) and that can move to another delay without being heard: the jump lands where the
    waveform continues in phase (SpliceSource::match), and the crossfade keeps constant power for the
    correlation r measured there, g1^2 + g2^2 + 2 r g1 g2 = 1 (r = 1: a linear fade, r = 0: an equal-power
    one), so a splice inside a held vowel has neither the dip nor the bump of a blind crossfade.
    Engine 0.3 also carries the level across (keepLevel): the sound a few milliseconds away may be louder or softer, and the
    difference, at most 3 dB, is taken up slowly (80 ms) instead of within the crossfade. */
class SyncTap
{
public:
    void prepare (double sampleRate) noexcept
    {
        fs = sampleRate;
        relax = 1.0 - onePoleCoefficient (0.080, fs);
    }

    void reset (double delaySamples) noexcept
    {
        delay = other = delaySamples;
        trim = otherTrim = 1.0;
        fading = false;
        position = 0.0;
        splices = 0;
    }

    /** Next sample; step = 1 - ratio, in samples of delay per sample. */
    double process (const SpliceSource& source, double step, Interpolation interp) noexcept
    {
        delay += step;
        const double y = trim * source.full().read (std::max (1.0, delay), interp);
        trim += relax * (1.0 - trim);
        if (! fading)
            return y;
        other += step;
        const double z = otherTrim * source.full().read (std::max (1.0, other), interp);
        otherTrim += relax * (1.0 - otherTrim);
        position = std::min (1.0, position + increment);
        const double b = position * position * (3.0 - 2.0 * position), a = 1.0 - b;
        const double g = 1.0 / std::sqrt (a * a + b * b + 2.0 * correlation * a * b);
        if (position >= 1.0)
        {
            delay = other;
            trim = otherTrim;
            fading = false;
            return z;
        }
        return g * (a * y + b * z);
    }

    /** Starts moving to m.delay over fadeSamples. */
    void splice (const SpliceSource::Match& m, double fadeSamples, bool keepLevel = false) noexcept
    {
        other = m.delay;
        otherTrim = keepLevel ? std::clamp (trim * m.level, 0.70794578, 1.41253754) : 1.0;
        correlation = m.correlation;
        position = 0.0;
        increment = 1.0 / std::max (8.0, fadeSamples);
        fading = true;
        ++splices;
    }

    [[nodiscard]] bool isFading() const noexcept { return fading; }
    /** Delay the tap reads at, or is moving to. */
    [[nodiscard]] double currentDelay() const noexcept { return fading ? other : delay; }
    [[nodiscard]] int spliceCount() const noexcept { return splices; }

private:
    double fs = 48000.0;
    double delay = 0.0, other = 0.0, position = 0.0, increment = 0.0, correlation = 0.0;
    double trim = 1.0, otherTrim = 1.0, relax = 0.0;
    bool fading = false;
    int splices = 0;
};

/** The instrument doubler's voice with splices in phase (engine 0.2 of DoubleVoice): the read position wanders
    from the base delay as the detune accumulates, and jumps back across it before it leaves the window W.
    Engine 0.1 jumped to the mirrored position whatever the waveform was doing there; here the landing point is
    the best continuation within +-R of it, chords included, and a voice that finds none waits while there is
    room left: the correlation it asks for falls from 0.97 at 0.35 W to nothing at W/2. A base delay that
    changes faster than any modulation does (a control was moved) is reached by a splice too. */
class SyncVoice
{
public:
    void prepare (double sampleRate) noexcept
    {
        fs = sampleRate;
        tap.prepare (fs);
        reset();
    }

    void reset() noexcept { started = false; }
    /** Engine 0.3: splices carry the level across. */
    void setKeepLevel (bool keep) noexcept { keepLevel = keep; }

    /** Once every `ticks` samples: base delay with its modulation, pitch ratio, splice window (samples); quiet:
        the input is in a pause (preferred splice point). */
    void control (const SpliceSource& source, double centre, double ratio, double window, bool quiet, int ticks) noexcept
    {
        if (! started)
        {
            started = true;
            tap.reset (centre);
            last = centre;
            recentre = false;
            wait = 0.0;
        }
        const double moved = centre - last, half = 0.5 * window;
        last = centre;
        const bool jump = std::abs (moved) > 0.05 * ticks; // 5 %: no modulation is that fast
        recentre = recentre || jump;
        step = 1.0 - ratio + (jump ? 0.0 : moved / ticks);
        wait -= ticks;
        if (tap.isFading())
            return;
        const double offset = tap.currentDelay() - centre, wander = std::abs (offset);
        const double range = std::clamp (0.5 * half, 0.002 * fs, 0.008 * fs), minimum = 0.001 * fs;
        if (recentre || (ratio == 1.0 && quiet && wander > 1.0))
        {
            recentre = false;
            splice (source.match (tap.currentDelay(), centre, range, minimum));
            return;
        }
        if (ratio == 1.0)
            return;
        const bool pause = quiet && wander > 0.5 * half;
        if (! pause && (wander <= 0.7 * half || wait > 0.0))
            return;
        const double needed = pause ? 0.0 : 0.97 * clamp01 ((half - wander) / (0.3 * half));
        const auto m = source.match (tap.currentDelay(), centre - (offset > 0.0 ? 0.6 : -0.6) * half, range, minimum);
        if (m.correlation >= needed)
            splice (m);
        else
            wait = 0.004 * fs;
    }

    double process (const SpliceSource& source, Interpolation interp) noexcept { return tap.process (source, step, interp); }

    [[nodiscard]] int spliceCount() const noexcept { return tap.spliceCount(); }

private:
    void splice (const SpliceSource::Match& m) noexcept
    {
        tap.splice (m, (0.010 + 0.015 * clamp01 ((0.95 - m.correlation) / 0.45)) * fs, keepLevel); // 10 ms in phase, 25 ms blind
        wait = 0.0;
    }

    double fs = 48000.0, last = 0.0, step = 0.0, wait = 0.0;
    bool started = false, recentre = false, keepLevel = false;
    SyncTap tap;
};

} // namespace zygote::stereo
