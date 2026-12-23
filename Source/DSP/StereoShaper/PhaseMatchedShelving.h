#pragma once

#include "DSP/Core/Pair.h"

namespace zygote::stereo
{
/** Mid and side equalised in opposite directions with exactly the same phase, at zero latency (docs/dsp/shaper.md).

    A mid / side equaliser wants the ratio M / S to have a magnitude and no phase. Two minimum-phase filters cannot do it:
    the phase of each follows from its magnitude, and the ratio is turned. But zeros may lie outside the unit circle.
    Let B = N / D be a minimum-phase filter and N~ (s) = N (-s), D~ (s) = D (-s) its polynomials with the zeros reflected (the
    same magnitudes). Then
      M = N~ / D,  S = D~ / N       |M| = |B|,  |S| = 1 / |B|,  M / S = (N N~) / (D D~)
    and N N~ and D D~ are even polynomials: their ratio is real and positive at every frequency. Mid and side share the
    phase of an all-pass, and nothing else.
      Focus  B: a bell at 2.5 kHz, Q 0.7, +4.5 f dB (the curves of version 0.2). With N = s^2 + kN s + 1 and
             D = s^2 + kD s + 1, both M and S are x - (kN + kD) times the band-pass of a section, damped by kD for the mid
             and by kN for the side.
      Tilt   only the side is shaped: with h = (q s + 1) / (s + q), one first-order tilt of half the amount, S = h . (1 - q s) / (s + q)
             and M = (q - s) / (q + s), an all-pass of the first order with the same phase.
    State-variable sections: at low frequencies their states are the signal itself, whatever the corner, so the corners can
    move while the signal is heard. The common all-pass must not appear at once: it joins at the top of the spectrum, where it
    is transparent, slides into place at neutral gains, and leaves the same way (as in BandTree). */
class PhaseMatchedShelving
{
public:
    void prepare (double sampleRate) noexcept
    {
        fs = sampleRate;
        slide = 90.0 * kTick / fs;
        depthStep = kTick / (0.020 * fs);
        joinStep = kTick / (0.003 * fs);
        parked = std::log2 (0.49 * fs / kTiltHz); // where both corners are at the top
        wanted = live = false;
        depth = weight = 0.0;
        shift = parked;
        reset();
    }

    void reset() noexcept
    {
        bell1 = bell2 = tilt1 = shadowBell1 = shadowBell2 = shadowTilt = Pair();
        tilt2 = 0.0;
        settleWet = settleDry = false;
        count = kTick;
        appliedFocus = 1.0e9;
    }

    void setWanted (bool on, bool glide) noexcept
    {
        if (on && ! live)
        {
            reset();
            live = true;
            depth = weight = 0.0;
            shift = parked;
            settleWet = settleDry = glide;
        }
        wanted = on;
        if (glide)
            return;
        live = on;
        depth = weight = on ? 1.0 : 0.0;
        shift = on ? 0.0 : parked;
        count = kTick;
    }

    [[nodiscard]] bool isIdle() const noexcept { return ! live; }

    /** focus -1 .. 1, tiltDb: difference between the ends of the side's tilt. */
    void process (double& m, double& s, double focus, double tiltDb) noexcept
    {
        if (++count >= kTick)
            work (focus, tiltDb);
        const Pair x (m, s);
        if (settleWet)
        {
            // As if the signal had always been where it is now: the sections start without a transient.
            settleWet = false;
            bell2 = tilt1 = x;
            tilt2 = s;
        }
        const Pair v3 = x - bell2, v1 = a1 * bell1 + a2 * v3, v2 = bell2 + a2 * bell1 + a3 * v3;
        bell1 = v1 + v1 - bell1;
        bell2 = v2 + v2 - bell2;
        const Pair belled = x - bandGain * v1;

        const Pair v = cornerGain * (belled - tilt1), low = v + tilt1;
        tilt1 = low + v;
        const Pair y = lowGain * low + highGain * (belled - low);
        const double side = y.second(), w = cornerGain * (side - tilt2), sideLow = w + tilt2;
        tilt2 = sideLow + w;
        const double m2 = y.first(), s2 = lowGain.second() * sideLow - highGain.second() * (side - sideLow);
        m = weight < 1.0 ? m + weight * (m2 - m) : m2;
        s = weight < 1.0 ? s + weight * (s2 - s) : s2;
    }

    /** The common phase: the all-passes of the neutral bell and of the neutral tilt. */
    [[nodiscard]] Pair matchPhase (Pair x) noexcept
    {
        if (! live)
            return x;
        if (settleDry)
        {
            settleDry = false;
            shadowBell2 = shadowTilt = x;
        }
        const Pair v3 = x - shadowBell2, v1 = neutral.a1 * shadowBell1 + neutral.a2 * v3, v2 = shadowBell2 + neutral.a2 * shadowBell1 + neutral.a3 * v3;
        shadowBell1 = v1 + v1 - shadowBell1;
        shadowBell2 = v2 + v2 - shadowBell2;
        const Pair a = x - (2.0 * neutral.k) * v1;
        const Pair v = neutralCorner * (a - shadowTilt), low = v + shadowTilt;
        shadowTilt = low + v;
        const Pair y = low + low - a;
        return weight < 1.0 ? x + weight * (y - x) : y;
    }

private:
    static constexpr int kTick = 16;
    static constexpr double kFocusHz = 2500.0, kFocusQ = 0.7, kTiltHz = 1000.0;

    /** Every 16 samples: the way in and out, denormals, and the coefficients when something has moved. */
    void work (double focus, double tiltDb) noexcept
    {
        count = 0;
        for (auto* state : { &bell1, &bell2, &tilt1, &shadowBell1, &shadowBell2, &shadowTilt })
            flushTiny (*state);
        tilt2 = flushTiny (tilt2);
        if (wanted)
        {
            if (weight < 1.0)
                weight = std::min (1.0, weight + joinStep); // joins at the top before it slides
            else if (shift > 0.0)
                shift = std::max (0.0, shift - slide);
            else
                depth = std::min (1.0, depth + depthStep);
        }
        else if (depth > 0.0)
        {
            depth = std::max (0.0, depth - depthStep);
        }
        else if (shift < parked)
        {
            shift = std::min (parked, shift + slide);
        }
        else if ((weight = std::max (0.0, weight - joinStep)) <= 0.0)
        {
            live = false;
            return;
        }
        focus *= depth;
        tiltDb *= depth;
        if (focus == appliedFocus && tiltDb == appliedTilt && shift == appliedShift)
            return;
        appliedFocus = focus;
        appliedTilt = tiltDb;
        appliedShift = shift;
        const double up = std::exp2 (shift);

        const double A = std::pow (10.0, 4.5 * focus / 40.0), kD = 1.0 / (kFocusQ * A), kN = A / kFocusQ;
        const double g = std::tan (kPi * std::min (kFocusHz * up, 0.49 * fs) / fs);
        SvfCoefficients mid, side;
        mid.setTangent (g, 1.0 / kD);
        side.setTangent (g, 1.0 / kN);
        neutral.setTangent (g, kFocusQ);
        a1 = { mid.a1, side.a1 };
        a2 = { mid.a2, side.a2 };
        a3 = { mid.a3, side.a3 };
        bandGain = kD + kN;

        const double q = std::pow (10.0, 0.25 * tiltDb / 20.0), k = std::tan (kPi * std::min (kTiltHz * up, 0.49 * fs) / fs);
        cornerGain = q * k / (1.0 + q * k);
        neutralCorner = k / (1.0 + k);
        lowGain = { 1.0, 1.0 / q };
        highGain = { -1.0, q };
    }

    double fs = 48000.0, slide = 0.03, depthStep = 0.016, joinStep = 0.1, parked = 4.5, shift = 4.5, depth = 0.0, weight = 0.0;
    double appliedFocus = 1.0e9, appliedTilt = 0.0, appliedShift = 0.0;
    bool wanted = false, live = false, settleWet = false, settleDry = false;
    int count = kTick;
    Pair a1, a2, a3, lowGain, highGain, bell1, bell2, tilt1, shadowBell1, shadowBell2, shadowTilt;
    double bandGain = 0.0, cornerGain = 0.0, neutralCorner = 0.0, tilt2 = 0.0;
    SvfCoefficients neutral;
};

} // namespace zygote::stereo
