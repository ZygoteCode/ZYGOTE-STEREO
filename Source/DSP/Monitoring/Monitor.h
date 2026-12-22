#pragma once

#include "DSP/Core/Modulation.h"
#include "DSP/Engine/Parameters.h"

namespace zygote::stereo
{
/** Monitoring outputs (docs/dsp/monitoring.md), switched with a 20 ms crossfade:
      Stereo; Mono = Mid = (L+R)/2 on both channels (the fold-down a mono speaker plays; the mid of the
      orthonormal M/S scaled by 1/sqrt2); Side = (L-R)/2 on both; Left / Right on both;
      Delta = output - input (what the plug-in adds or removes, at the same gain staging);
      Mono Delta = fold-down of the output - fold-down of the input. */
class MonitorStage
{
public:
    void prepare (double sampleRate) noexcept
    {
        fade.prepare (sampleRate, 0.02);
        fade.reset (1.0);
    }

    void setMode (Monitor m) noexcept
    {
        if (m != target)
        {
            previous = current;
            target = m;
            current = m;
            fade.reset (0.0);
            fade.setTarget (1.0);
        }
    }

    [[nodiscard]] bool isActive() const noexcept { return current != Monitor::Stereo || fade.isSmoothing(); }

    void process (double& l, double& r, double inL, double inR) noexcept
    {
        const double f = fade.next();
        double al, ar;
        apply (current, l, r, inL, inR, al, ar);
        if (f < 1.0)
        {
            double bl, br;
            apply (previous, l, r, inL, inR, bl, br);
            al = bl + f * (al - bl);
            ar = br + f * (ar - br);
        }
        l = al;
        r = ar;
    }

private:
    static void apply (Monitor m, double l, double r, double inL, double inR, double& ol, double& orr) noexcept
    {
        switch (m)
        {
            case Monitor::Stereo: ol = l; orr = r; return;
            case Monitor::Mono:
            case Monitor::Mid: ol = orr = 0.5 * (l + r); return;
            case Monitor::Side: ol = orr = 0.5 * (l - r); return;
            case Monitor::Left: ol = orr = l; return;
            case Monitor::Right: ol = orr = r; return;
            case Monitor::Delta: ol = l - inL; orr = r - inR; return;
            case Monitor::MonoDelta: ol = orr = 0.5 * (l + r) - 0.5 * (inL + inR); return;
        }
        ol = l;
        orr = r;
    }

    Monitor current = Monitor::Stereo, previous = Monitor::Stereo, target = Monitor::Stereo;
    LinearSmoother fade;
};

} // namespace zygote::stereo
