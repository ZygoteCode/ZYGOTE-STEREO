#pragma once

#include "DSP/Analysis/StereoAnalyzer.h"
#include "DSP/Core/FastFft.h"

#include <array>
#include <vector>

namespace zygote::stereo::assistant
{
/** How a recording is cut: steps of about 100 ms by 24 bands (about a third of an octave, with the edges of the six analysis
    bands among theirs). Behind them, frames of about 43 ms with a sine window, half overlapped: the powers of the
    frames add up to the power of the signal. */
struct Grid
{
    static constexpr int kBands = 24;
    static constexpr std::array<double, kBands + 1> kEdgesHz { 0,    60,   100,  150,  200,  250,  315,  400,  500,  630,   800,   1000, 1200,
                                                               1500, 1900, 2400, 3100, 4000, 5000, 6300, 8000, 10000, 12500, 16000, 1.0e9 };
    /** The analysis band (kAnalysisEdgesHz) a band belongs to. */
    static constexpr std::array<int, kBands> kGroup { 0, 0, 0, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5 };
    /** Bands from 150 Hz up: where the width of a sound is heard. */
    static constexpr int kFirstWide = 3;

    double fs = 48000.0;
    int size = 2048, hop = 1024, framesPerStep = 5, steps = 0;

    [[nodiscard]] static Grid of (double sampleRate, int samples) noexcept
    {
        Grid g;
        g.fs = sampleRate;
        g.size = 1 << std::clamp ((int) std::lround (std::log2 (0.0427 * sampleRate)), 8, 14); // the same time at every rate
        g.hop = g.size / 2;
        g.framesPerStep = std::max (1, (int) std::lround (0.1 * sampleRate / g.hop));
        const int frames = samples >= g.size ? (samples - g.size) / g.hop + 1 : 0;
        g.steps = frames / g.framesPerStep;
        return g;
    }

    [[nodiscard]] double stepSeconds() const noexcept { return framesPerStep * hop / fs; }
    /** Steps that make up a stretch of time, no more than there are. */
    [[nodiscard]] int stepsIn (double seconds) const noexcept { return std::clamp ((int) std::lround (seconds / stepSeconds()), 1, std::max (1, steps)); }
};

/** Second-order statistics of a few stereo signals at once, step by step and band by band: for every pair of signals i, j
    the real parts of E[M_i M_j], E[S_i S_j] and E[M_i S_j], as mean powers, and the first two once more with the K-weighting of
    BS.1770 (what they add to the loudness).

    With them the statistics of any mixture of those signals, with real gains that may depend on the band, are known exactly
    without making it: E|sum a_i M_i|^2 = sum a_i a_j E[M_i M_j]. The amounts of the engine are gains of this kind (docs/dsp/assistant.md),
    so a few runs of the real engine tell what every setting in between would measure. */
class FieldCells
{
public:
    static constexpr int kBands = Grid::kBands, kMaxSignals = 5;

    void prepare (const Grid& g, int numSignals);
    [[nodiscard]] const Grid& grid() const noexcept { return shape; }
    [[nodiscard]] int signals() const noexcept { return count; }
    /** Signal 0 and some of the others, in this order. */
    [[nodiscard]] FieldCells only (const std::vector<int>& others) const;

    enum Part
    {
        MidMid = 0,
        SideSide,
        MidSide, // mid of signal i, side of signal j
        HeardMid,
        HeardSide,
        kParts
    };
    [[nodiscard]] double value (Part part, int step, int band, int i, int j) const noexcept { return data[at (step, band, i, j) + (std::size_t) (part * square)]; }
    /** What the six bands of the integrity guard let through of a band of the grid, as power: its filters are gentle (12 dB per octave,
        one after the other), and a loud bass is heard in the band above it. */
    [[nodiscard]] double guardHears (std::size_t guardBand, std::size_t band) const noexcept { return guardWeights[guardBand][band]; }
    /** The parts of one cell, each signals() x signals() values. */
    [[nodiscard]] const double* cell (int step, int band) const noexcept { return data.data() + at (step, band, 0, 0); }

    /** In the first 30 ms after the onsets, above 150 Hz, each onset counted alike (its mid power in signal 0 = 1). */
    struct Attack
    {
        std::array<std::array<double, kMaxSignals>, kMaxSignals> mm {}, ss {}, ms {};
        int onsets = 0;
    };
    Attack attack;

    /** Frames to cells: one per thread. */
    class Analyser
    {
    public:
        void prepare (const Grid& g, int numSignals);
        /** Adds frame number frame; mid[i], side[i]: size() samples of each signal. */
        void add (FieldCells& cells, int frame, const double* const* mid, const double* const* side) noexcept;

    private:
        FastFft fft;
        std::vector<double> window, kWeight, re, im;
        std::array<std::vector<double>, kMaxSignals> mr, mi, sr, si;
        struct Band
        {
            int first = 0, last = -1;
            double firstShare = 1.0, lastShare = 1.0; // how much of the bins at the edges belongs to it
        };
        std::array<Band, kBands> bands {};
        int count = 1;
        double scale = 1.0;
    };

private:
    [[nodiscard]] std::size_t at (int step, int band, int i, int j) const noexcept { return (std::size_t) ((step * kBands + band) * kParts * square + i * count + j); }

    Grid shape;
    int count = 1, square = 1;
    std::array<std::array<double, kBands>, kAnalysisBands> guardWeights {};
    std::vector<double> data;
};

} // namespace zygote::stereo::assistant
