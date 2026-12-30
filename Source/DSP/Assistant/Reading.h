#pragma once

#include "DSP/Assistant/FieldCells.h"

namespace zygote::stereo::assistant
{
/** What is made of the signals of some FieldCells: a real gain for the mid of each, and one per band for its side; then, if
    floor is above -1, the integrity guard in the six analysis bands (docs/dsp/integrity.md), as it acts on powers. */
struct Mixture
{
    std::array<double, FieldCells::kMaxSignals> mid {};
    std::array<std::array<double, Grid::kBands>, FieldCells::kMaxSignals> side {};
    double floor = -2.0;

    /** One of the signals as it is. */
    [[nodiscard]] static Mixture only (int signal) noexcept
    {
        Mixture m;
        m.mid[(std::size_t) signal] = 1.0;
        m.side[(std::size_t) signal].fill (1.0);
        return m;
    }
};

/** The statistics of one stereo signal, step by step and band by band. */
struct Field
{
    Grid grid;
    std::vector<double> mm, ss, ms, heardM, heardS; // [step * kBands + band]
    std::vector<unsigned char> guarded; // [step] one bit for each analysis band that can be heard and whose side the integrity guard lowers by more than 1 dB
    double attackMid = 0.0, attackSide = 0.0;
    int onsets = 0;

    /** The statistics of a mixture, without making it. Keeps its memory from call to call. */
    void make (const FieldCells& cells, const Mixture& mixture);
    /** What the guard of the engine did, noted during a trial: [step] one bit for each analysis band, heard or not. */
    void noteGuard (const std::vector<unsigned char>& bands);

    /** Powers of the analysis bands in one step, and which of them are heard: not those 25 dB under everything above 150 Hz. */
    struct Moment
    {
        std::array<double, kAnalysisBands> mid {}, side {};
        double wide = 1.0e-14; // everything from 150 Hz up
        [[nodiscard]] bool heard (std::size_t group) const noexcept { return mid[group] + side[group] >= 0.00316 * wide; }
    };
    [[nodiscard]] Moment moment (int step) const noexcept;
};

/** What a proposal may cost. The windows are the worst ones, never the average; where the sound already came worse than a
    limit, the limit is what it came with. */
struct Limits
{
    double foldLossDb = 1.0;    // what the mono fold-down loses against the stereo, more than at the input, over any 3 s
    double sideDb = -5.0;       // side against mid over any 3 s, as loudness
    double correlation = 0.0;   // of each band above 150 Hz over a second, for 95 % of the time; never more than 0.4 lower
    double attackDb = -10.0;    // side against mid in the first 30 ms of the attacks
    double colourDb = 1.5;      // of each channel: RMS deviation of the spectrum by band
    double foldColourDb = 1.5;  // the same for the mono fold-down
    double bassSideDb = -20.0;  // side against mid under 150 Hz, unless it came wider
    double guardShare = 0.25;   // of the loud steps: the integrity guard is a net, not a way of working
};

/** The numbers of one stereo signal against the input it was made from. */
struct Reading
{
    double loudness = -120.0;                  // LUFS, integrated and gated
    double widthDeg = 0.0;                     // angle between mid and side, averaged over the bands from 150 Hz up by loudness: 0 mono, 45 as much side as mid
    std::array<double, kAnalysisBands> sideDb {}; // side against mid in the six bands
    double foldGapDb = 0.0;                    // fold-down against stereo, loudness of the whole
    double foldLossDb = 0.0;                   // worst 3 s against the input (Limits::foldLossDb)
    double widestDb = -60.0, narrowestDb = -60.0; // side against mid over 3 s, as loudness: the range of the recording
    double lowestCorrelation = 1.0;            // worst second of the worst band
    int lowestBand = -1;
    double attackDb = -60.0;                   // side against mid in the attacks
    double colourDb = 0.0, foldColourDb = 0.0;
    double balanceDb = 0.0;                    // left against right, as loudness
    double centreDb = 0.0, centreShare = 0.0;  // where the centre of the image stands (left against right), and how much of the sound says so
    double truePeakDb = -120.0;                // measured on the samples, by the trial
    double guardShare = 0.0;                   // share of the loud steps in which the integrity guard lowers a band by more than 1 dB
    double takenShare = 0.0;                   // the same, where the guard leaves a band with 1.5 dB less side than it came with

    // how far beyond the limits that depend on the window (<= 0: within)
    double sideOverDb = -60.0, correlationShort = -1.0, bassOverDb = -60.0;
    double lowShare = 0.0;      // of the loud seconds: a band is under Limits::correlation, and lower than it came in
    double negativeShare = 0.0; // of the loud seconds: the correlation of a band is under -0.2
};

/** What holds a proposal back. */
enum class Bound
{
    None = 0,
    Fold,        // the mono fold-down
    Side,        // more side than sounds stable
    Correlation, // of one band, or the guard would work all the time
    Bass,        // wider than it was
    Attack,
    Colour,
    FoldColour,
    Range,       // the end of the controls
    Count
};

/** How far a reading is beyond each limit: above 0 it is, in units of a clearly audible step. */
using Excess = std::array<double, (std::size_t) Bound::Count>;

/** Compares signals with their input. Which moments count and how much each band weighs are decided once, from the input. */
class Reader
{
public:
    Reader() = default;
    explicit Reader (Field inputField);

    [[nodiscard]] const Field& input() const noexcept { return in; }
    [[nodiscard]] Reading read (const Field& out, const Limits& limits) const;
    [[nodiscard]] static Excess excess (const Reading& r, const Limits& limits) noexcept;
    /** The largest of them, and whose it is. */
    [[nodiscard]] static double worst (const Excess& e, Bound& which) noexcept;
    /** Share of each band in what is heard: loudness by Stevens' power law, bands from first up, sum 1. */
    [[nodiscard]] const std::array<double, Grid::kBands>& weights() const noexcept { return wide; }
    /** Mean powers of the loud moments, by band; heard: K-weighted, mid and side together. */
    struct Average
    {
        std::array<double, Grid::kBands> mm {}, ss {}, ms {}, heard {};
    };
    [[nodiscard]] Average average (const Field& f) const;
    /** The first steps, in which the engine is still settling, are left out. */
    static constexpr int kSettling = 3;

private:
    void findCentre (const Field& f, double& db, double& share) const;
    [[nodiscard]] static double integrated (const Field& f, double* gate = nullptr);

    Field in;
    std::vector<char> loud, sounding; // [step] part of a 400 ms block that counts for the loudness; loud enough by itself
    std::array<double, Grid::kBands> wide {}, all {};
    double gate = 0.0; // K-weighted power under which a moment does not count
};

} // namespace zygote::stereo::assistant
