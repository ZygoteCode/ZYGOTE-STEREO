#pragma once

#include "DSP/Core/Modulation.h"
#include "DSP/Engine/Parameters.h"

namespace zygote::stereo
{
/** ZYGOTE MOTION (docs/dsp/motion.md): one LFO (sine, triangle, saw, square, smooth random,
    sample & hold; corners softened over 2 % of the cycle) free-running or locked to the host tempo
    (cycle = beats x quarter notes, phase from the song position while playing). Modes:
      Auto-Pan   L x sqrt2 cos((1 + d u) pi/4), R x sqrt2 sin(...): equal power, unity at rest
      Width LFO  S x max(0, 1 + d u)
      Rotation   L/R rotation by d u 45 degrees
      Tremolo    L x (1 - d (1 + u)/2), R the same with the LFO advanced by the phase offset.
    Depth ramps over 30 ms; at depth 0 the stage is skipped (identity). */
class Motion
{
public:
    void prepare (double sampleRate, std::uint64_t seed) noexcept
    {
        fs = sampleRate;
        lfo.prepare (fs, seed);
        depth.prepare (fs, 0.03);
        depth.reset (0.0);
    }

    void reset() noexcept { lfo.setPhase (0.0); }

    void setTransport (double bpm, double ppqPosition, bool playing) noexcept
    {
        hostBpm = bpm;
        hostPpq = ppqPosition;
        hostPlaying = playing;
    }

    void setParameters (const StereoParameters& p) noexcept
    {
        mode = p.motionMode;
        shape = (LfoShape) std::clamp (p.motionShape, 0, 5);
        phaseOffset = p.motionPhaseDeg / 360.0;
        depth.setTarget (p.motionOn ? clamp01 (p.motionDepth) : 0.0);
        double rate = std::clamp (p.motionRateHz, 0.01, 20.0);
        if (p.motionSync && hostBpm > 1.0)
        {
            const double beats = std::clamp (p.motionBeats, 1.0 / 16.0, 64.0);
            rate = hostBpm / 60.0 / beats;
            if (hostPlaying)
                lfo.setPhase (hostPpq / beats + phaseOffset);
        }
        lfo.setRate (rate);
        active = depth.value() > 0.0 || depth.isSmoothing();
    }

    [[nodiscard]] bool isActive() const noexcept { return active; }

    void process (double& l, double& r) noexcept
    {
        const double d = depth.next();
        const double phase = lfo.getPhase();
        const double u = lfo.next (shape);
        lastValue = u;
        switch (mode)
        {
            case MotionMode::AutoPan:
            {
                double gl, gr;
                equalPowerPan (d * u, gl, gr);
                l *= gl * kSqrt2;
                r *= gr * kSqrt2;
                break;
            }
            case MotionMode::WidthLfo:
            {
                const double m = (l + r) * kSqrtHalf, s = (l - r) * kSqrtHalf * std::max (0.0, 1.0 + d * u);
                l = (m + s) * kSqrtHalf;
                r = (m - s) * kSqrtHalf;
                break;
            }
            case MotionMode::Rotation:
            {
                const double phi = d * u * 0.25 * kPi, c = std::cos (phi), sn = std::sin (phi);
                const double l2 = l * c - r * sn, r2 = l * sn + r * c;
                l = l2;
                r = r2;
                break;
            }
            case MotionMode::Tremolo:
            {
                const double ur = lfo.valueAt (shape, phase + phaseOffset - std::floor (phase + phaseOffset));
                l *= 1.0 - d * 0.5 * (1.0 + u);
                r *= 1.0 - d * 0.5 * (1.0 + ur);
                break;
            }
        }
    }

    [[nodiscard]] double lfoValue() const noexcept { return lastValue; }

private:
    double fs = 48000.0;
    bool active = false;
    Lfo lfo;
    LfoShape shape = LfoShape::Sine;
    MotionMode mode = MotionMode::AutoPan;
    LinearSmoother depth;
    double phaseOffset = 0.0, lastValue = 0.0;
    double hostBpm = 0.0, hostPpq = 0.0;
    bool hostPlaying = false;
};

} // namespace zygote::stereo
