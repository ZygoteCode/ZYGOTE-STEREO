#pragma once

#include "DSP/Core/Filters.h"

#include <array>

namespace zygote::stereo
{
/** All-pass decorrelator (docs/dsp/imager.md, "Decorrelate"): a cascade of second-order all-pass
    sections with alternating damping (Q 0.55 / 1.6). |H| = 1 at every frequency, so the decorrelated
    copy has the spectrum of its input; each section turns the phase by 360 degrees around its
    frequency, so the copy is only partly correlated with the input, differently at each frequency.
    Added to the side (L = M + gD, R = M - gD) it leaves the mono fold-down exact but colours each channel
    by |1 +- g D|: the denser the phase turns, the finer that ripple and the less an auditory filter
    hears it. The sections are therefore placed sparsely below 1 kHz (where the group delay, hence the
    smearing of attacks, is long and the auditory filters are wide) and densely above (15 % of them
    between lowHz and 900 Hz, the rest between 1 kHz and highHz, log-spaced). With 20 sections the
    per-channel colouration seen through ERB-wide filters is half that of 8 log-spaced sections (3.5
    against 6.7 dB at g = 0.6) for the same decay of the copy in the 250-500 Hz band (21 ms to -30 dB):
    see docs/dsp/imager.md. No delay taps and no feedback delay lines: an attack is not smeared into
    echoes (a Schroeder all-pass with long delays would ring). Up to 32 sections (quality mode). */
class Decorrelator
{
public:
    static constexpr int kMaxSections = 32;

    void prepare (double sampleRate, int sections, double lowHz, double highHz, double offset) noexcept
    {
        fs = sampleRate;
        numSections = std::clamp (sections, 1, kMaxSections);
        const int low = std::max (1, (int) std::lround (0.15 * numSections));
        const int high = std::max (1, numSections - low);
        auto place = [] (double from, double to, int count, int k, double shift) {
            return count <= 1 ? from : from * std::pow (to / from, (k + shift) / (double) (count - 1));
        };
        for (int i = 0; i < numSections; ++i)
        {
            // offset (0..1) shifts each grid by a fraction of one step: two decorrelators with
            // different offsets are decorrelated from each other as well.
            const double hz = i < low ? place (lowHz, std::max (lowHz * 1.5, 900.0), low, i, offset)
                                      : place (1000.0, std::max (highHz, 2000.0), high, i - low, offset);
            const double q = (i % 2 == 0) ? 0.55 : 1.6;
            stages[(std::size_t) i].setParameters (std::min (hz, 0.45 * fs), q, fs);
        }
        reset();
    }

    double process (double x) noexcept
    {
        for (int i = 0; i < numSections; ++i)
            x = stages[(std::size_t) i].process (x);
        if (++flushCount >= 64)
        {
            // Denormal guard every 64 samples instead of two comparisons per section and sample.
            flushCount = 0;
            for (int i = 0; i < numSections; ++i)
                stages[(std::size_t) i].flushStates();
        }
        return x;
    }

    void reset() noexcept
    {
        for (auto& s : stages)
            s.reset();
    }

private:
    double fs = 48000.0;
    int numSections = 8, flushCount = 0;
    std::array<AllPass2, kMaxSections> stages {};
};

} // namespace zygote::stereo
