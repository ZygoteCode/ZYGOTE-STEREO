#pragma once

#include "DSP/Core/DelayLine.h"
#include "DSP/Core/FastFft.h"
#include "DSP/Core/Modulation.h"
#include "DSP/Core/Pair.h"

#include <array>
#include <vector>

namespace zygote::stereo
{
/** Delay, polarity and phase of one channel against the other, corrected at every frequency (docs/dsp/repair.md, "Phase
    align"): two microphones, a DI and its amplifier, a subwoofer crossover wired backwards. Zero latency.

    Why not band by band. Each band given its own delay and phase leaves the two channels aligned inside the bands and
    cancels where bands with different corrections meet: measured, the mono fold-down got worse. What makes two channels
    differ in phase (a filter, a distance, a transducer) is smooth, and all-pass to a good approximation. So the
    correction is an all-pass too: a delay, a polarity and up to four all-pass sections of the first or second order, each
    on the channel that needs to be turned back. Flat in magnitude on both channels, nothing is split.

    Measure. Spectra of 85 ms averaged over 1.2 s; the lag of the strongest peak, of either sign, of the generalised
    cross-correlation is taken out; what is left is averaged into 48 points from 40 Hz to 16 kHz, a little over a sixth of
    an octave apart: at each the relative phase u and, as weight, the coherence.
    Fit (matching pursuit). J = |sum W Re (u F)| / sum W, F the phase of the correction. In turn, the section out of a
    dictionary (24 frequencies, one first-order and four second-order shapes, on either channel) and the delay that raise J
    most are added, until the gain is under 0.004; then every section is chosen again with the others in place, and the
    frequencies and Q are refined. The work is spread over about a second of audio, a few microseconds at a time.
    A new fit replaces the one in use only if it does better on what is being heard now, and only a trusted one is applied:
    J above 0.6 with half of the points coherent. Sections slide in from the top of the spectrum and out again. */
class PhaseAligner
{
public:
    static constexpr int kMaxSections = 4;

    struct Report
    {
        bool engaged = false, inverted = false;
        double lagMs = 0.0;       // right behind left (positive: the left channel is delayed)
        int sections = 0;
        double fitBefore = 0.0;   // J without the correction, -1 .. 1
        double fitAfter = 0.0;    // J with it
    };

    void prepare (double sampleRate);
    void reset() noexcept;
    /** glide: the signal is being heard. */
    void setEnabled (bool shouldAlign, bool glide) noexcept;
    [[nodiscard]] bool isActive() const noexcept { return enabled || busy; }
    void process (double& l, double& r) noexcept;
    [[nodiscard]] const Report& report() const noexcept { return shown; }

private:
    static constexpr int kPoints = 48, kFrequencies = 24, kShapes = 5, kCandidates = kFrequencies * kShapes, kLags = 73, kTick = 16;

    /** An all-pass section: order 1 (corner hz) or 2 (hz, q). */
    struct Section
    {
        int order = 2;
        double hz = 1000.0, q = 0.7;
        bool onLeft = false;
    };
    struct Solution
    {
        double lag = 0.0, sign = 1.0, fit = 0.0; // lag in seconds: how late the right channel is
        int count = 0;
        std::array<Section, kMaxSections> sections {};
    };
    using Points = std::array<double, kPoints>;
    struct Phasors
    {
        Points re {}, im {};
    };

    /** A section in the path of one channel, sliding to its place. */
    struct Slot
    {
        bool live = false, wanted = false;
        int order = 2;
        double position = 14.0, target = 10.0, q = 0.7, targetQ = 0.7, weight = 0.0; // log2 Hz
        double b0 = 0.0, b1 = 0.0, z1 = 0.0, z2 = 0.0;
        double process (double x) noexcept
        {
            // (b0 + z^-1) / (1 + b0 z^-1), or (b0 + b1 z^-1 + z^-2) / (1 + b1 z^-1 + b0 z^-2)
            const double y = b0 * x + z1, last = x - b0 * y;
            z1 = order == 2 ? b1 * (x - y) + z2 : last;
            z2 = last;
            return y;
        }
    };
    struct Channel
    {
        DelayLine line;
        LinearSmoother delay;
        std::array<Slot, 2 * kMaxSections> slots {};
        bool any = false;
    };

    void analyse() noexcept;
    void work() noexcept;
    void takePoints() noexcept;
    void lagTable (double span, int count, Phasors* table) const noexcept;
    void bestLag (const Phasors& z, double& lag, double& sign, double& fit) const noexcept;
    void searchCandidate (int c) noexcept;
    void applyTo (Phasors& z, const Section& s, bool undo) const noexcept;
    [[nodiscard]] Section candidate (int c) const noexcept;
    [[nodiscard]] double evaluate (const Solution& s) const noexcept;
    void refineStep() noexcept;
    void finish() noexcept;
    void adopt (const Solution& s) noexcept;
    void moveSlots() noexcept;
    void tune (Slot& s) const noexcept;

    double fs = 48000.0, parked = 14.5;
    bool enabled = false, busy = false;
    std::array<Channel, 2> channels; // left, right
    LinearSmoother polarity;
    Report shown;

    // measure
    int frame = 4096, hop = 2048, write = 0, sinceHop = 0, filled = 0, hops = 0, maxLag = 240;
    double aStat = 0.0;
    FastFft fft;
    std::vector<double> histL, histR, window, re, im, powerL, powerR, crossRe, crossIm;
    std::array<int, kPoints + 1> edges {};
    Points hz {}, weight {};
    double weightSum = 0.0, coherentShare = 0.0;
    Phasors relative; // e^(j (phase of the right channel - phase of the left one)), the main lag taken out
    double mainLag = 0.0;

    // fit
    enum class Stage
    {
        Idle,
        Greedy,
        Again, // every section chosen again
        Refine
    };
    Stage stage = Stage::Idle;
    std::array<Phasors, kCandidates> dictionary;
    std::array<Phasors, kLags> lags, fineLags;
    Phasors base; // relative, with the sections found so far
    Solution now, working;
    int candidateIndex = 0, replacing = 0, refineIndex = 0;
    struct Leader
    {
        double fit = 0.0;
        int candidate = -1;
        bool onLeft = false;
    };
    std::array<Leader, 5> leaders {};
    int tick = 0;
};

} // namespace zygote::stereo
