#pragma once

#include "DSP/Core/FastFft.h"
#include "DSP/Core/Modulation.h"

#include <array>
#include <vector>

namespace zygote::stereo
{
/** Extraction of the phantom centre (docs/dsp/centre.md): the part of a stereo signal that is the same in both channels,
    with its own level, against everything else. Optional, with a declared latency.

    Model, per bin of a short-time spectrum: L = C + A, R = C + B, C the centre, A and B the sides. From the smoothed
    second-order statistics (50 ms, three bins) the power of the centre is
      P = min (Re E[L R*]+,  det Phi / (E|L|^2 + E|R|^2 - 2 Re E[L R*]))
    The first term is exact when the sides are uncorrelated. The second is the power that the best linear combination of
    the two channels lets through from the centre direction (Capon): a source panned away from the centre correlates the
    channels too, but it is alone in its bin, the determinant vanishes, and it is not mistaken for centre.
      C = ((L + R) / 2) (P / E|(L + R) / 2|^2)^e           e: focus
      L' = s L + (c - s) C,  R' = s R + (c - s) C          c: gain of the centre, s: gain of the rest
    Only the difference between the two gains goes through the spectrum: with c = s the output is the input, delayed,
    sample for sample.

    Latency. The analysis window is 85 ms long, for the resolution, but falls in the last few milliseconds; the synthesis
    window covers only that end (Mauler and Martin 2007). The latency is the length of the synthesis window, 21 ms (11 ms
    shortened), instead of the 85 ms of the usual pair, at the same separation within 0.2 dB (docs/dsp/centre.md). */
class CentreExtractor
{
public:
    void prepare (double sampleRate);
    void reset() noexcept;

    [[nodiscard]] int latency (bool shortened) const noexcept { return frame / (shortened ? 8 : 4); }
    /** Chooses the latency; the signal starts afresh. */
    void configure (bool shortened) noexcept;

    /** Levels in dB (-60 and below: silent), focus 0..1 (0.5: as measured best). atOnce: nothing is being heard. */
    void setParameters (double centreDb, double sidesDb, double focus, bool atOnce) noexcept;

    /** One frame of samples; the output is latency() samples late. */
    void process (double& l, double& r) noexcept;

    /** Power of the extracted centre against the whole, 0..1 (0.3 s). */
    [[nodiscard]] double centreShare() const noexcept { return share; }

private:
    void runFrame() noexcept;

    struct Windows
    {
        std::vector<double> analysis, synthesis;
    };

    double fs = 48000.0;
    int frame = 4096, hop = 512, late = 1024;
    int write = 0, sinceHop = 0;
    FastFft fft;
    std::array<Windows, 2> windows;
    const Windows* window = nullptr;
    std::vector<double> histL, histR, re, im, overlap, ready;
    std::vector<double> powerL, powerR, crossRe, crossIm, gain, smoothed;
    double aStat = 0.0, share = 0.0, aShare = 0.0;
    int focusStep = 2;
    double focusBlend = 0.0;
    bool primed = false;
    LinearSmoother centreGain, sideGain;
};

} // namespace zygote::stereo
