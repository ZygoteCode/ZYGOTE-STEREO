#pragma once

#include "DSP/Core/Filters.h"

#include <array>

namespace zygote::stereo
{
/** All-pass decorrelator (docs/dsp/IMAGER.md, "Decorrelate"): a cascade of second-order all-pass
    sections at log-spaced frequencies with alternating damping. |H| = 1 at every frequency, so the
    decorrelated copy has the spectrum of its input; its phase turns by about 180 degrees per section
    across the band, so it is only partly correlated with the input, differently at each frequency.
    No delay taps and no feedback delay lines: an attack is not smeared into echoes (a Schroeder
    all-pass with long delays would ring). Up to 16 sections (quality mode). */
class Decorrelator
{
public:
    static constexpr int kMaxSections = 16;

    void prepare (double sampleRate, int sections, double lowHz, double highHz, double offset) noexcept
    {
        fs = sampleRate;
        numSections = std::clamp (sections, 1, kMaxSections);
        const double ratio = std::pow (highHz / lowHz, 1.0 / std::max (1, numSections - 1));
        for (int i = 0; i < numSections; ++i)
        {
            // offset (0..1) shifts the grid by a fraction of one step: two decorrelators with
            // different offsets are decorrelated from each other as well.
            const double hz = lowHz * std::pow (ratio, i + offset);
            const double q = (i % 2 == 0) ? 0.55 : 1.6;
            stages[(std::size_t) i].setParameters (std::min (hz, 0.45 * fs), q, fs);
        }
        reset();
    }

    double process (double x) noexcept
    {
        for (int i = 0; i < numSections; ++i)
            x = stages[(std::size_t) i].allPass (x);
        return x;
    }

    void reset() noexcept
    {
        for (auto& s : stages)
            s.reset();
    }

private:
    double fs = 48000.0;
    int numSections = 8;
    std::array<Svf, kMaxSections> stages {};
};

} // namespace zygote::stereo
