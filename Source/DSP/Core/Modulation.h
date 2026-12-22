#pragma once

#include "DSP/Core/MathUtils.h"

#include <cstdint>

namespace zygote::stereo
{
/** SplitMix64: small, fast, statistically good deterministic generator (Steele et al. 2014).
    Every random behaviour of the engine draws from seeded instances: a render is repeatable. */
class Rng
{
public:
    explicit Rng (std::uint64_t seed = 0x9e3779b97f4a7c15ull) noexcept : state (seed) {}
    void seed (std::uint64_t s) noexcept { state = s; }
    std::uint64_t next() noexcept
    {
        std::uint64_t z = (state += 0x9e3779b97f4a7c15ull);
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
        return z ^ (z >> 31);
    }
    /** Uniform in [0, 1). */
    double uniform() noexcept { return (double) (next() >> 11) * (1.0 / 9007199254740992.0); }
    /** Uniform in [-1, 1). */
    double bipolar() noexcept { return 2.0 * uniform() - 1.0; }

private:
    std::uint64_t state;
};

/** Mixes a seed with stream identifiers into an independent seed (no correlation between voices). */
[[nodiscard]] inline std::uint64_t mixSeed (std::uint64_t a, std::uint64_t b, std::uint64_t c = 0) noexcept
{
    Rng r (a * 0x100000001b3ull ^ (b + 0x9e3779b97f4a7c15ull) ^ (c << 17));
    r.next();
    return r.next();
}

/** Smooth bounded random motion in [-1, 1]: new random targets at `rate` Hz, joined by a cosine
    ramp (continuous value and slope at the knots: no clicks, no corners). Deterministic per seed. */
class SmoothRandom
{
public:
    void prepare (double sampleRate, std::uint64_t seed) noexcept
    {
        fs = sampleRate;
        rng.seed (seed);
        from = rng.bipolar();
        to = rng.bipolar();
        phase = rng.uniform();
    }
    void setRate (double hz) noexcept { increment = std::max (0.0, hz) / fs; }

    double next() noexcept
    {
        phase += increment;
        if (phase >= 1.0)
        {
            phase -= 1.0;
            from = to;
            to = rng.bipolar();
        }
        // Smoothstep easing (C1 like the cosine easing it replaces, within 0.02 of it, no cos per sample).
        const double w = phase * phase * (3.0 - 2.0 * phase);
        return from + w * (to - from);
    }
    /** Advances n samples at once (control-rate use): same sequence as n calls of next(). */
    double advance (int n) noexcept
    {
        double v = 0.0;
        for (int i = 0; i < n; ++i)
            v = next();
        return v;
    }

private:
    Rng rng;
    double fs = 48000.0, increment = 0.0, phase = 0.0, from = 0.0, to = 0.0;
};

/** LFO shapes. Random shapes are seeded (deterministic). */
enum class LfoShape
{
    Sine = 0,
    Triangle,
    Saw,
    Square,
    SmoothRandom,
    SampleAndHold
};

/** Phase-accumulator LFO in [-1, 1] with band-limited corners where it matters: the square and saw
    are softened over 2 % of the cycle, so a modulated gain does not click. */
class Lfo
{
public:
    void prepare (double sampleRate, std::uint64_t seed) noexcept
    {
        fs = sampleRate;
        rng.seed (seed);
        held = rng.bipolar();
        from = held;
        to = rng.bipolar();
    }
    void setRate (double hz) noexcept { increment = std::max (0.0, hz) / fs; }
    void setPhase (double p01) noexcept { phase = p01 - std::floor (p01); }
    [[nodiscard]] double getPhase() const noexcept { return phase; }

    double next (LfoShape shape) noexcept
    {
        const double p = phase;
        phase += increment;
        if (phase >= 1.0)
        {
            phase -= 1.0;
            held = rng.bipolar();
            from = to;
            to = rng.bipolar();
        }
        return valueAt (shape, p);
    }

    /** Value of the shape at phase p (no state change except the random sources). */
    [[nodiscard]] double valueAt (LfoShape shape, double p) const noexcept
    {
        constexpr double edge = 0.02;
        switch (shape)
        {
            case LfoShape::Sine: return std::sin (kTwoPi * p);
            case LfoShape::Triangle: return p < 0.5 ? 4.0 * p - 1.0 : 3.0 - 4.0 * p;
            case LfoShape::Saw:
            {
                // Rising ramp with a short falling edge instead of a jump.
                if (p < 1.0 - edge)
                    return -1.0 + 2.0 * p / (1.0 - edge);
                return 1.0 - 2.0 * (p - (1.0 - edge)) / edge;
            }
            case LfoShape::Square:
            {
                const double s = std::sin (kTwoPi * p);
                return std::clamp (s / std::sin (kTwoPi * edge), -1.0, 1.0);
            }
            case LfoShape::SmoothRandom:
            {
                const double w = 0.5 - 0.5 * std::cos (kPi * p);
                return from + w * (to - from);
            }
            case LfoShape::SampleAndHold: return held;
        }
        return 0.0;
    }

private:
    Rng rng;
    double fs = 48000.0, increment = 0.0, phase = 0.0;
    double held = 0.0, from = 0.0, to = 0.0;
};

/** Envelope follower on power with separate attack and release (one-pole each). */
class EnvelopeFollower
{
public:
    void setTimes (double attackS, double releaseS, double fs) noexcept
    {
        aAttack = onePoleCoefficient (attackS, fs);
        aRelease = onePoleCoefficient (releaseS, fs);
    }
    double process (double power) noexcept
    {
        const double a = power > value ? aAttack : aRelease;
        value = flushTiny (power + a * (value - power));
        return value;
    }
    void reset (double v = 0.0) noexcept { value = v; }
    [[nodiscard]] double get() const noexcept { return value; }

private:
    double aAttack = 0.0, aRelease = 0.0, value = 0.0;
};

/** Linear parameter ramp reaching the target in a fixed time (click-free parameter changes). */
class LinearSmoother
{
public:
    void prepare (double fs, double seconds) noexcept
    {
        steps = std::max (1, (int) std::lround (seconds * fs));
        reset (target);
    }
    void reset (double v) noexcept
    {
        current = target = v;
        remaining = 0;
    }
    void setTarget (double v) noexcept
    {
        if (v == target)
            return;
        target = v;
        delta = (target - current) / steps;
        remaining = steps;
    }
    double next() noexcept
    {
        if (remaining > 0)
        {
            current += delta;
            if (--remaining == 0)
                current = target;
        }
        return current;
    }
    [[nodiscard]] bool isSmoothing() const noexcept { return remaining > 0; }
    [[nodiscard]] double value() const noexcept { return current; }
    [[nodiscard]] double targetValue() const noexcept { return target; }

private:
    double current = 0.0, target = 0.0, delta = 0.0;
    int steps = 1, remaining = 0;
};

/** Moves an amount to v: ramped when a control jumps while the stage is heard, at once while it is idle or when the
    change is under 5 % (what slow automation and ASCE Auto do from block to block). */
inline void glideTo (LinearSmoother& amount, double v, bool idle) noexcept
{
    if (idle || (! amount.isSmoothing() && std::abs (v - amount.value()) < 0.05))
        amount.reset (v);
    else
        amount.setTarget (v);
}

/** Raised entry (10 ms) of a signal into a delay line that has just been cleared in the middle of the stream:
    without it the line would begin with a step, heard one delay later. At the start of a stream open() leaves
    the signal untouched, sample for sample. */
class LineEntry
{
public:
    void prepare (double fs) noexcept { step = 1.0 / (0.010 * fs); }
    void open (bool midStream) noexcept { position = midStream ? 0.0 : 1.0; }
    double process (double x) noexcept
    {
        if (position >= 1.0)
            return x;
        position = std::min (1.0, position + step);
        return x * position * position * (3.0 - 2.0 * position);
    }

private:
    double position = 1.0, step = 1.0;
};

} // namespace zygote::stereo
