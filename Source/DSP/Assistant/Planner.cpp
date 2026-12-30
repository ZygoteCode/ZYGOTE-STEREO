#include "DSP/Assistant/Planner.h"

#include <mutex>

namespace zygote::stereo::assistant
{
namespace
{
    constexpr int kBands = Grid::kBands, kMaxSignals = FieldCells::kMaxSignals;
    constexpr double kBassHz = 120.0;     // bass mono, where the assistant takes the side away
    constexpr double kKeepHz = 150.0;     // where it only takes back what a raise would add

    //==============================================================================================
    // The crossovers of the engine: what they do to the side, against the mid, is a real gain that depends on the frequency.

    /** The share of a frequency that a Linkwitz-Riley 4 crossover sends down, or up. */
    double shareOf (double hz, double crossover, double fs, bool up) noexcept
    {
        const double w = std::tan (kPi * std::min (hz, 0.49 * fs) / fs), k = std::tan (kPi * crossover / fs);
        const double a = w * w * w * w, b = k * k * k * k;
        return (up ? a : b) / (a + b);
    }

    /** Bass mono, Cut, taking a share of the side below a frequency. */
    double bassGain (double hz, double below, double take, double fs) noexcept { return take > 0.0 ? 1.0 - take * shareOf (hz, below, fs, false) : 1.0; }

    /** Six bands of the imager, crossovers at the edges of the analysis bands. */
    double bandGain (double hz, const std::array<double, kAnalysisBands>& width, double fs) noexcept
    {
        double sum = 0.0, rest = 1.0;
        for (int j = 0; j < kAnalysisBands - 1; ++j)
        {
            const double f = kAnalysisEdgesHz[(std::size_t) j];
            sum += width[(std::size_t) j] * rest * shareOf (hz, f, fs, false);
            rest *= shareOf (hz, f, fs, true);
        }
        return sum + width[(std::size_t) (kAnalysisBands - 1)] * rest;
    }

    /** RMS over a band of a gain that depends on the frequency. */
    template <typename F>
    double overBand (int band, double fs, F&& gain)
    {
        const double lo = std::max (30.0, Grid::kEdgesHz[(std::size_t) band]), hi = std::min ({ Grid::kEdgesHz[(std::size_t) band + 1], 20000.0, 0.49 * fs });
        double sum = 0.0;
        for (int i = 0; i < 5; ++i)
        {
            const double g = gain (lo * std::pow (std::max (1.0, hi / lo), (i + 0.5) / 5.0));
            sum += g * g;
        }
        return std::sqrt (sum / 5.0);
    }

    //==============================================================================================
    /** What the engine can add to a sound; each has one amount, in which the engine is linear. */
    enum class Ingredient
    {
        Own = 0,      // the side the sound has
        Spectral,     // decorrelated copy of the mid, 300 Hz up, more in the treble
        Decorrelate,  // the same at every frequency from low hz up
        VoiceNatural, // voice doubler, two secondary performances
        VoiceTight,
        Double,       // doubler, two voices
        DoubleTight,
        Depth         // early pattern in the side
    };

    struct Part
    {
        Ingredient what = Ingredient::Own;
        double most = 1.0;  // end of its control
        double hz = 250.0;  // Decorrelate: from here up
        double guard = 0.5; // how far the attacks are kept out of the decorrelated copy
    };

    bool isWidthMode (Ingredient i) noexcept { return i == Ingredient::Spectral || i == Ingredient::Decorrelate; }

    void put (StereoParameters& p, const Part& part, double amount) noexcept
    {
        switch (part.what)
        {
            case Ingredient::Own: p.width = 1.0 + amount; break;
            case Ingredient::Spectral:
            case Ingredient::Decorrelate:
                p.widthMode = part.what == Ingredient::Spectral ? WidthMode::Spectral : WidthMode::Decorrelate;
                p.width = 1.0 + amount;
                p.decorrelationGuard = part.guard;
                if (part.what == Ingredient::Decorrelate)
                    p.decorrelationLowHz = part.hz;
                break;
            case Ingredient::VoiceNatural:
            case Ingredient::VoiceTight:
                p.vocalOn = true;
                p.vocalStyle = part.what == Ingredient::VoiceNatural ? VoiceStyle::NaturalDouble : VoiceStyle::TightDouble;
                p.vocalVoices = 2;
                p.vocalMix = amount;
                p.vocalSpread = 1.0;
                p.vocalConsonants = 0.7;
                p.vocalBreaths = 0.6;
                break;
            case Ingredient::Double:
            case Ingredient::DoubleTight:
                p.doublerOn = true;
                p.doublerVoices = 2;
                p.doublerMix = amount;
                p.doublerSpread = 1.0;
                p.doublerDrift = 0.4;
                p.doublerHpfHz = 220.0; // the bass and the lowest notes stay with the original
                p.doublerAttack = part.what == Ingredient::Double ? 0.6 : 0.8;
                p.doublerDelayScale = part.what == Ingredient::Double ? 1.0 : 0.7;
                break;
            case Ingredient::Depth:
                p.shaperOn = true;
                p.depth = amount;
                break;
        }
    }

    /** Everything the assistant turns, in amounts. */
    struct Dose
    {
        double ownDb = 0.0;    // the sound's own side
        double bassTake = 0.0, bassHz = kBassHz; // share of the side below that frequency that is taken away
        bool byBand = false;
        std::array<double, kAnalysisBands> bandWidth { 1, 1, 1, 1, 1, 1 };
        std::array<double, kMaxSignals> part {}; // of the ingredients, by signal; of a decorrelated copy, what arrives at the output
        double floor = -2.0;   // integrity guard per band
    };

    double clamp (double x, double lo, double hi) noexcept { return std::clamp (x, lo, hi); }

    /** Correlation of the bands from 150 Hz up, taken together. */
    double upperCorrelation (const Reader::Average& a) noexcept
    {
        double mm = 0.0, ss = 0.0, ms = 0.0;
        for (int b = Grid::kFirstWide; b < kBands; ++b)
        {
            mm += a.mm[(std::size_t) b];
            ss += a.ss[(std::size_t) b];
            ms += a.ms[(std::size_t) b];
        }
        const double product = (mm + ss) * (mm + ss) - 4.0 * ms * ms;
        return product > 0.0 ? clamp ((mm - ss) / std::sqrt (product), -1.0, 1.0) : 1.0;
    }
} // namespace

//==================================================================================================
struct Planner::Work
{
    enum class Way
    {
        Added, // more side: that of the sound, and what the engine can add
        Solid,
        Match,
        Mend
    };

    Request rq;
    std::unique_ptr<Trial> trial;
    Facts facts;
    Source source = Source::Instrument;
    Character character = Character::CleanToDoubled;
    Way way = Way::Added;
    Limits limits;
    Reader reader;
    Reading original, before;
    StereoParameters neutral;
    bool nothing = false;
    bool plain = false;       // no crossover in the bass: its phase rotation would push the peaks of a loud master over the top

    FieldCells cells;         // signal 0: the input; then one signal per ingredient
    std::vector<Part> parts;  // parts[k]: signal k + 1
    int clean = -1, rich = -1; // signals of the two ends of the character axis (Way::Added; Match uses clean)
    std::array<double, kMaxSignals> power {}; // side of each ingredient at full amount, against the mid of the input
    std::vector<Finding> faults;              // Mend, the worst first

    mutable std::mutex onPaper;
    mutable Field paperField;
    mutable std::atomic<long long> weighed { 0 };

    void progress (double x) const
    {
        if (rq.progress)
            rq.progress (x);
    }

    //==============================================================================================
    [[nodiscard]] Mixture mixtureOf (const Dose& d) const
    {
        Mixture m;
        m.mid[0] = 1.0;
        const double own = dbToGain (d.ownDb), fs = trial->grid().fs;
        for (int b = 0; b < kBands; ++b)
        {
            const auto i = (std::size_t) b;
            const double bass = d.bassTake > 0.0 ? overBand (b, fs, [&] (double hz) { return bassGain (hz, d.bassHz, d.bassTake, fs); }) : 1.0;
            const double bands = d.byBand ? overBand (b, fs, [&] (double hz) { return bandGain (hz, d.bandWidth, fs); }) : 1.0;
            m.side[0][i] = own * bands * bass;
            for (std::size_t k = 1; k <= parts.size(); ++k)
                m.side[k][i] = d.part[k] * bass;
        }
        for (std::size_t k = 1; k <= parts.size(); ++k)
            m.mid[k] = isWidthMode (parts[k - 1].what) ? 0.0 : d.part[k];
        m.floor = d.floor;
        return m;
    }

    [[nodiscard]] StereoParameters settingsOf (const Dose& d) const
    {
        StereoParameters p = neutral;
        const double own = dbToGain (d.ownDb);
        bool widthTaken = false;
        for (std::size_t k = 1; k <= parts.size(); ++k)
        {
            if (d.part[k] <= 0.0)
                continue;
            const auto& part = parts[k - 1];
            put (p, part, isWidthMode (part.what) ? d.part[k] / own : d.part[k]);
            widthTaken = widthTaken || isWidthMode (part.what);
        }
        if (d.ownDb != 0.0)
        {
            // Width while it can do it alone; Side for the rest, or when Width is busy with the decorrelation.
            if (! widthTaken)
                p.width = std::min (2.0, own);
            p.sideGainDb = widthTaken ? d.ownDb : (own > 2.0 ? d.ownDb - gainToDb (2.0) : 0.0);
        }
        if (d.bassTake > 0.0)
        {
            p.monoBelowHz = d.bassHz;
            p.monoBelowAmount = d.bassTake;
        }
        if (d.byBand)
        {
            p.bands = kAnalysisBands;
            for (std::size_t j = 0; j < kAnalysisBands - 1; ++j)
                p.crossoverHz[j] = kAnalysisEdgesHz[j];
            for (std::size_t b = 0; b < kAnalysisBands; ++b)
                p.bandWidth[b] = d.bandWidth[b];
        }
        if (d.floor > -1.0)
        {
            p.integrity = 1.0;
            p.guardPerBand = true;
            p.correlationFloor = d.floor;
        }
        return p;
    }

    [[nodiscard]] Reading paper (const Dose& d) const
    {
        const Mixture m = mixtureOf (d);
        const std::lock_guard<std::mutex> lock (onPaper);
        ++weighed;
        paperField.make (cells, m);
        return reader.read (paperField, limits);
    }

    //==============================================================================================
    /** 0 .. 1, with the ends reached before the edge of the map: a pure character moves fewer controls. */
    [[nodiscard]] double blendOf (double c) const noexcept
    {
        const bool exclusive = way == Way::Match || character == Character::AiryToFull; // no way to be halfway between the two
        return exclusive ? (c < 0.5 ? 0.0 : 1.0) : clamp ((c - 0.2) / 0.6, 0.0, 1.0);
    }

    /** Amount of an ingredient that adds this much side power (against the mid of the input). */
    [[nodiscard]] double amountFor (int signal, double added) const noexcept
    {
        const double x = added / power[(std::size_t) signal];
        // The sound's own side adds up with itself: (1 + a)^2 - 1; everything else is independent of what is there.
        return parts[(std::size_t) (signal - 1)].what == Ingredient::Own ? std::sqrt (1.0 + x) - 1.0 : std::sqrt (x);
    }

    [[nodiscard]] double addedAtMost (int signal) const noexcept
    {
        const auto& part = parts[(std::size_t) (signal - 1)];
        return power[(std::size_t) signal] * (part.what == Ingredient::Own ? (1.0 + part.most) * (1.0 + part.most) - 1.0 : part.most * part.most);
    }

    /** The strength at which every control is at its end. */
    [[nodiscard]] double mostOf (double c) const
    {
        if (way != Way::Added)
            return 1.0;
        const double blend = blendOf (c);
        double most = 0.0;
        if (clean > 0 && blend < 1.0)
            most = std::max (most, addedAtMost (clean) / (1.0 - blend));
        if (rich > 0 && blend > 0.0)
            most = std::max (most, addedAtMost (rich) / blend);
        return std::sqrt (most);
    }

    /** What to turn for a strength at a place of the character axis. The strength is, for Way::Added, the root of the added side power. */
    [[nodiscard]] Dose doseOf (double strength, double c) const
    {
        Dose d;
        const double blend = blendOf (c);
        switch (way)
        {
            case Way::Added:
            {
                // An ingredient at the end of its control leaves the rest to the other; a trace of one is left out.
                auto amount = [&] (int signal, double share) {
                    if (signal <= 0 || share <= 0.0)
                        return 0.0;
                    const double a = amountFor (signal, share * strength * strength);
                    return a < 0.02 ? 0.0 : std::min (parts[(std::size_t) (signal - 1)].most, a);
                };
                const double a = amount (clean, 1.0 - blend), b = amount (rich, blend);
                if (clean > 0 && parts[(std::size_t) (clean - 1)].what == Ingredient::Own)
                {
                    d.ownDb = gainToDb (1.0 + a);
                    keepBass (d);
                }
                else if (clean > 0)
                    d.part[(std::size_t) clean] = a;
                if (rich > 0)
                    d.part[(std::size_t) rich] = b;
                // The guard holds, band by band, the moments that were at the edge already: they do not have to hold back the rest.
                if (! facts.narrow)
                    d.floor = std::min (limits.correlation, original.lowestCorrelation - 0.02);
                break;
            }
            case Way::Solid:
            {
                const double narrow = strength * blend, guard = strength * (1.0 - blend), from = std::min (0.6, original.lowestCorrelation);
                d.ownDb = narrow > 0.01 ? gainToDb (1.0 - 0.6 * narrow) : 0.0;
                d.floor = guard > 0.01 ? from + guard * (0.6 - from) : -2.0;
                d.bassTake = original.sideDb[0] > (plain ? -10.0 : -20.0) ? 1.0 : 0.0;
                break;
            }
            case Way::Match: return matched (strength, blend);
            case Way::Mend: break;
        }
        return d;
    }

    /** The bass stays as wide as it was: what the raise of the side would add there is taken away. */
    void keepBass (Dose& d) const noexcept
    {
        if (! plain && d.ownDb > 0.3 && original.sideDb[0] + d.ownDb > limits.bassSideDb)
        {
            d.bassTake = 1.0 - dbToGain (-d.ownDb);
            d.bassHz = kKeepHz;
        }
    }

    //==============================================================================================
    /** Goal::Reference: the settings that bring the width of every band a share of the way to that of the other recording: the
        sound's own side, whole or in six bands, and a decorrelated copy for what is missing (all there is, for a mono sound). */
    [[nodiscard]] Dose matched (double share, double blend) const
    {
        const int copy = facts.narrow && blend >= 0.5 ? rich : clean;
        const auto mean = reader.average (reader.input());
        const auto& weights = reader.weights();
        std::array<double, kBands> wanted {}, added {};
        for (std::size_t b = 0; b < kBands; ++b)
        {
            const double from = std::atan2 (std::sqrt (mean.ss[b]), std::sqrt (mean.mm[b]) + 1.0e-12), to = std::atan (std::sqrt (std::max (0.0, rq.reference.ratio[b])));
            wanted[b] = from + share * (to - from);
        }
        const int steps = cells.grid().steps - Reader::kSettling;
        if (copy > 0 && steps > 0)
            for (int t = Reader::kSettling; t < cells.grid().steps; ++t)
                for (int b = 0; b < kBands; ++b)
                    added[(std::size_t) b] += cells.value (FieldCells::SideSide, t, b, copy, copy) / steps;

        auto distance = [&] (const Dose& d) {
            const Mixture m = mixtureOf (d);
            double sum = 0.0;
            for (std::size_t b = 1; b < kBands; ++b)
            {
                const double own = m.side[0][b], extra = copy > 0 ? m.side[(std::size_t) copy][b] : 0.0;
                const double e = std::atan2 (std::sqrt (own * own * mean.ss[b] + extra * extra * added[b]), std::sqrt (mean.mm[b]) + 1.0e-12) - wanted[b];
                sum += (b < Grid::kFirstWide ? 0.01 : weights[b]) * e * e;
            }
            return sum;
        };

        Dose d;
        d.byBand = ! facts.narrow && blend >= 0.5;
        // One control after the other, each to its best place (golden section), a few rounds: the distance is smooth and the
        // controls hardly disturb each other.
        auto settle = [&] (double lo, double hi, auto&& set) {
            constexpr double golden = 0.6180339887498949;
            const double first = lo, last = hi;
            auto at = [&] (double v) {
                Dose x = d;
                set (x, v);
                return distance (x);
            };
            double x = hi - golden * (hi - lo), y = lo + golden * (hi - lo), fx = at (x), fy = at (y);
            for (int i = 0; i < 14; ++i)
            {
                if (fx < fy)
                {
                    hi = y;
                    y = x;
                    fy = fx;
                    x = hi - golden * (hi - lo);
                    fx = at (x);
                }
                else
                {
                    lo = x;
                    x = y;
                    fx = fy;
                    y = lo + golden * (hi - lo);
                    fy = at (y);
                }
            }
            const double place = 0.5 * (lo + hi), edge = 0.005 * (last - first);
            set (d, place < first + edge ? first : (place > last - edge ? last : place));
        };
        for (int round = 0; round < 3; ++round)
        {
            if (d.byBand)
            {
                for (std::size_t b = 0; b < kAnalysisBands; ++b)
                    settle (0.0, 2.0, [b] (Dose& x, double v) { x.bandWidth[b] = v; });
            }
            else if (! facts.narrow)
            {
                settle (-12.0, 9.0, [] (Dose& x, double v) { x.ownDb = v; });
            }
            if (copy > 0)
                settle (0.0, 1.0, [copy] (Dose& x, double v) { x.part[(std::size_t) copy] = v; });
        }
        if (std::abs (d.ownDb) < 0.2)
            d.ownDb = 0.0;
        if (copy > 0 && d.part[(std::size_t) copy] < 0.03)
            d.part[(std::size_t) copy] = 0.0;
        if (! d.byBand)
            keepBass (d);
        return d;
    }

    //==============================================================================================
    /** How far beyond its limits a reading is; for a goal that narrows: how much of the width it has lost beyond three fifths. */
    [[nodiscard]] Excess excessOf (const Reading& r) const
    {
        if (way != Way::Solid)
            return Reader::excess (r, limits);
        Excess e;
        e.fill (-1.0e6);
        e[(std::size_t) Bound::Range] = 0.4 * original.widthDeg - r.widthDeg;
        return e;
    }

    /** What the engine measured beyond the paper, at a strength; it goes to nothing with the strength. */
    struct Offset
    {
        Excess by {};
        double degrees = 0.0, strength = 1.0;
        [[nodiscard]] double share (double s) const noexcept { return clamp (s / std::max (1.0e-9, strength), 0.0, 1.5); }
    };

    /** The strength at which the first limit is met, on paper. */
    [[nodiscard]] double strongest (double c, Bound& which, const Offset& offset = {}) const
    {
        auto over = [&] (double strength, Bound& b) {
            Excess e = excessOf (paper (doseOf (strength, c)));
            const double share = offset.share (strength);
            for (std::size_t i = 0; i < e.size(); ++i)
                e[i] += share * offset.by[i];
            return Reader::worst (e, b);
        };
        double lo = 0.0, hi = mostOf (c);
        Bound b = Bound::Range;
        which = Bound::Range;
        if (over (hi, b) <= 0.0)
            return hi;
        which = b;
        for (int i = 0; i < 13; ++i)
        {
            const double mid = 0.5 * (lo + hi);
            if (over (mid, b) <= 0.0)
            {
                lo = mid;
                continue;
            }
            hi = mid;
            which = b;
        }
        return lo;
    }

    /** The strength that gives a width, between 0 and most, on paper. */
    [[nodiscard]] double strengthFor (double degrees, double c, double most, const Offset& offset = {}) const
    {
        double lo = 0.0, hi = most;
        const bool rising = way != Way::Solid;
        for (int i = 0; i < 13; ++i)
        {
            const double mid = 0.5 * (lo + hi);
            ((paper (doseOf (mid, c)).widthDeg + offset.share (mid) * offset.degrees < degrees) == rising ? lo : hi) = mid;
        }
        return 0.5 * (lo + hi);
    }

    //==============================================================================================
    [[nodiscard]] StereoParameters legal (const StereoParameters& p) const { return rq.legal ? rq.legal (p) : Planner::rounded (p); }

    /** One setting through the real engine. */
    bool measure (const StereoParameters& p, Reading& reading, Trial::Extras& extras) const
    {
        FieldCells one;
        const bool slow = p.repairOn && (p.phaseAlign || p.delayAlign || p.polarity == PolarityMode::Auto || p.balanceCorrection > 0.0);
        if (! trial->run ({ p }, false, 1.5, one, &extras, slow))
            return false;
        Field f;
        f.make (one, Mixture::only (0));
        reading = reader.read (f, limits);
        reading.truePeakDb = extras.truePeakDb;
        reading.guardShare = extras.guardShare;
        return true;
    }

    /** As loud as the present settings, with the output gain. */
    bool matchLoudness (Proposal& result) const
    {
        const double wanted = before.loudness > -70.0 ? before.loudness : original.loudness;
        const double gain = clamp (std::round (10.0 * (wanted - result.reading.loudness)) / 10.0, -12.0, 12.0);
        result.settings.outputGainDb = gain;
        result.settings = legal (result.settings);
        if (result.settings.limiterOn || result.settings.ceilingOn)
        {
            Trial::Extras extras; // what protects the output hears the gain
            return measure (result.settings, result.reading, extras);
        }
        result.reading.loudness += gain;
        result.reading.truePeakDb += gain;
        return true;
    }

    /** Which of two settings with the same width costs less: the colour of the channels, of the fold-down, and side in the attacks. */
    [[nodiscard]] static double costOf (const Reading& r) noexcept
    {
        return r.colourDb + 0.4 * r.foldColourDb + 0.08 * std::max (0.0, r.attackDb + 30.0);
    }

    void chooseLimits();
    bool learnParts();
    [[nodiscard]] int cheapest (int first, int count) const;
    [[nodiscard]] StereoParameters mended (const std::vector<Finding>& cures, double strength) const;
    bool diagnose();
};

//==================================================================================================
void Planner::Work::chooseLimits()
{
    // A side s times the mid adds 10 log10 (1 + s) dB to the stereo that the mono does not have: 1 dB is a side of -5.9 dB,
    // 1.5 dB of -3.8 (docs/dsp/assistant.md, "Limits").
    switch (source)
    {
        case Source::Voice: limits = { 1.0, -5.0, 0.0, -10.0, 1.5, 1.5, -9.0 }; break;
        case Source::Drums: limits = { 0.8, -6.0, 0.1, -12.0, 1.5, 1.0, -20.0 }; break;
        case Source::Mix: limits = { 0.7, -5.5, 0.1, -12.0, 1.0, 0.3, -20.0 }; break;
        case Source::Instrument:
        case Source::Auto: limits = { 1.5, -3.5, 0.0, -7.0, 2.0, 2.0, -15.0 }; break;
    }
}

/** Of several ingredients that could do the same job, the one that costs least at the same width; one that is near the end of its
    control by then costs more. */
int Planner::Work::cheapest (int first, int count) const
{
    if (count <= 1)
        return count == 1 ? first : -1;
    auto alone = [this] (int k, double amount) {
        Dose d;
        d.part[(std::size_t) k] = amount;
        return paper (d);
    };
    double common = 90.0;
    for (int k = first; k < first + count; ++k)
        common = std::min (common, alone (k, parts[(std::size_t) (k - 1)].most).widthDeg);
    const double target = original.widthDeg + 0.6 * std::max (0.0, common - original.widthDeg);
    int best = first;
    double least = 1.0e9;
    for (int k = first; k < first + count; ++k)
    {
        double lo = 0.0, hi = parts[(std::size_t) (k - 1)].most;
        for (int i = 0; i < 12; ++i)
        {
            const double mid = 0.5 * (lo + hi);
            (alone (k, mid).widthDeg < target ? lo : hi) = mid;
        }
        const double amount = 0.5 * (lo + hi), used = amount / parts[(std::size_t) (k - 1)].most;
        if (const double cost = costOf (alone (k, amount)) + 0.5 * used; cost < least)
        {
            least = cost;
            best = k;
        }
    }
    return best;
}

/** Lets the engine play the ingredients one by one, and decides between those that could do the same job. */
bool Planner::Work::learnParts()
{
    const double percussive = clamp ((facts.decayDb - 6.0) / 10.0, 0.0, 1.0); // how much of the sound is attacks
    const double guard = source == Source::Drums ? 1.0 : 0.5 + 0.4 * percussive;
    const Part spectral { Ingredient::Spectral, 1.0, 250.0, guard };
    auto copyFrom = [guard] (double hz) { return Part { Ingredient::Decorrelate, 1.0, hz, guard }; };
    const std::vector<Part> performances { { Ingredient::VoiceNatural, 0.8 }, { Ingredient::VoiceTight, 0.8 } };

    std::vector<Part> cleanOnes, richOnes;
    if (way == Way::Added && ! facts.narrow)
    {
        cleanOnes = { { Ingredient::Own, 1.8 } };
        richOnes = source == Source::Voice ? performances : std::vector<Part> { spectral };
    }
    else if (way == Way::Added)
    {
        cleanOnes = { spectral };
        if (source == Source::Voice)
        {
            cleanOnes.push_back (copyFrom (500.0));
            richOnes = performances;
        }
        else if (source == Source::Drums)
        {
            cleanOnes.push_back (copyFrom (300.0));
            richOnes = { { Ingredient::Depth, 1.0 } };
        }
        else if (source == Source::Mix)
        {
            richOnes = { copyFrom (300.0) };
        }
        else
        {
            cleanOnes.push_back (copyFrom (250.0));
            richOnes = { { Ingredient::Double, 0.8 }, { Ingredient::DoubleTight, 0.8 } };
        }
    }
    else if (way == Way::Match && facts.narrow)
    {
        cleanOnes = { spectral };
        richOnes = { copyFrom (200.0) };
    }
    else if (way == Way::Match && original.widthDeg < rq.reference.widthDeg)
    {
        cleanOnes = { spectral }; // for the side that is missing
    }
    parts.insert (parts.end(), cleanOnes.begin(), cleanOnes.end());
    parts.insert (parts.end(), richOnes.begin(), richOnes.end());

    std::vector<StereoParameters> probes { neutral };
    for (const auto& part : parts)
    {
        probes.push_back (neutral);
        put (probes.back(), part, 1.0);
    }
    if (! trial->run (probes, true, 1.5, cells))
        return false;
    for (std::size_t k = 1; k <= parts.size(); ++k)
    {
        double side = 0.0, mid = 0.0;
        for (int t = Reader::kSettling; t < cells.grid().steps; ++t)
            for (int b = Grid::kFirstWide; b < kBands; ++b)
            {
                side += cells.value (FieldCells::HeardSide, t, b, (int) k, (int) k);
                mid += cells.value (FieldCells::HeardMid, t, b, 0, 0);
            }
        power[k] = std::max (1.0e-9, side / std::max (1.0e-20, mid));
    }
    if (cleanOnes.empty() && richOnes.empty())
        return true;

    // Only the chosen ones stay: every sum over the signals gets shorter.
    clean = cheapest (1, (int) cleanOnes.size());
    rich = cheapest (1 + (int) cleanOnes.size(), (int) richOnes.size());
    std::vector<int> kept;
    std::vector<Part> chosen;
    std::array<double, kMaxSignals> powers {};
    for (int* k : { &clean, &rich })
        if (*k > 0)
        {
            kept.push_back (*k);
            chosen.push_back (parts[(std::size_t) (*k - 1)]);
            powers[kept.size()] = power[(std::size_t) *k];
            *k = (int) kept.size();
        }
    cells = cells.only (kept);
    parts = chosen;
    power = powers;
    return true;
}

//==================================================================================================
/** The corrections of these faults, all of them on top of neutral settings. */
StereoParameters Planner::Work::mended (const std::vector<Finding>& cures, double strength) const
{
    StereoParameters p = neutral;
    for (const auto& f : cures)
        switch (f.fault)
        {
            case Fault::Polarity:
                p.repairOn = true;
                p.polarity = PolarityMode::InvertRight;
                break;
            case Fault::Phase:
                p.repairOn = true;
                p.phaseAlign = true;
                break;
            case Fault::Balance: // the louder channel comes down
                p.balance = (f.before > 0.0 ? 1.0 : -1.0) * (1.0 - dbToGain (-std::abs (f.before) * strength));
                break;
            case Fault::BassSide:
                p.monoBelowHz = kBassHz;
                p.monoBelowAmount = strength;
                p.monoMode = f.band < 0 ? BassMonoMode::Fold : BassMonoMode::Cut;
                break;
            case Fault::Unstable:
                p.integrity = strength;
                p.guardPerBand = true;
                p.correlationFloor = 0.05;
                break;
        }
    return p;
}

/** Looks for what is wrong, and keeps a fault only if the engine can show that its correction makes it better. */
bool Planner::Work::diagnose()
{
    faults.clear();
    if (facts.narrow)
        return true; // one signal: nothing between the channels can be wrong
    std::vector<std::pair<double, Finding>> found; // with how bad it is
    std::vector<Finding> cures;
    Reading now = original;
    Trial::Extras extras;
    auto cured = [&] (Finding f, auto&& measureOf, double least, double severity) {
        auto with = cures;
        with.push_back (f);
        Reading after;
        if (! measure (legal (mended (with, 1.0)), after, extras))
            return false;
        if (measureOf (after) >= measureOf (now) + least && after.foldGapDb > now.foldGapDb - 0.3)
        {
            f.after = f.fault == Fault::Balance ? after.centreDb : measureOf (after) * (f.fault == Fault::BassSide ? -1.0 : 1.0);
            cures = with;
            cures.back() = f;
            found.push_back ({ severity, f });
            now = after;
        }
        return true;
    };

    const double upper = upperCorrelation (reader.average (reader.input()));
    auto fold = [] (const Reading& r) { return r.foldGapDb; };
    if (upper < 0.9 && original.foldGapDb < -0.5)
    {
        const std::size_t none = found.size();
        if (! cured ({ Fault::Phase, original.foldGapDb, 0.0, -1 }, fold, 0.7, 10.0))
            return false;
        const bool simple = extras.alignment.engaged && extras.alignment.inverted && extras.alignment.sections == 0 && std::abs (extras.alignment.lagMs) < 0.03;
        if (found.size() > none && (simple || ! extras.alignment.engaged))
        {
            found.pop_back(); // only upside down (or a coincidence): the plain switch does it
            cures.pop_back();
            now = original;
        }
        if (found.size() == none && upper < -0.3)
            if (! cured ({ Fault::Polarity, original.foldGapDb, 0.0, -1 }, fold, 0.7, 10.0))
                return false;
    }
    const double lean = now.centreDb;
    if (std::abs (lean) > 0.8 && std::abs (lean) < 6.0 && now.centreShare > 0.12)
        if (! cured ({ Fault::Balance, lean, 0.0, -1 }, [] (const Reading& r) { return -std::abs (r.centreDb); }, 0.4, std::abs (lean) / 1.5))
            return false;
    if (now.sideDb[0] > -12.0 && facts.levelDb[0] > -25.0)
    {
        const auto mean = reader.average (reader.input());
        const double mm = mean.mm[0] + mean.mm[1] + mean.mm[2], ss = mean.ss[0] + mean.ss[1] + mean.ss[2];
        const bool upsideDown = ss > 1.5 * mm; // cutting the side would delete it: it is folded into the centre
        if (! cured ({ Fault::BassSide, now.sideDb[0], 0.0, upsideDown ? -1 : 0 }, [] (const Reading& r) { return -r.sideDb[0]; }, 3.0, (now.sideDb[0] + 12.0) / 4.0))
            return false;
    }
    if (now.lowestCorrelation < -0.2)
        if (! cured ({ Fault::Unstable, now.lowestCorrelation, 0.0, now.lowestBand }, [] (const Reading& r) { return r.lowestCorrelation; }, 0.05, -3.0 * now.lowestCorrelation))
            return false;
    std::stable_sort (found.begin(), found.end(), [] (const auto& a, const auto& b) { return a.first > b.first; });
    for (const auto& f : found)
        faults.push_back (f.second);
    return true;
}

//==================================================================================================
Planner::Planner() = default;
Planner::~Planner() = default;
Planner::Planner (Planner&&) noexcept = default;
Planner& Planner::operator= (Planner&&) noexcept = default;

const Facts& Planner::facts() const noexcept { return work->facts; }
Source Planner::source() const noexcept { return work->source; }
Character Planner::character() const noexcept { return work->character; }
const Limits& Planner::limits() const noexcept { return work->limits; }
const Reading& Planner::original() const noexcept { return work->original; }
const Reading& Planner::before() const noexcept { return work->before; }
bool Planner::nothingToDo() const noexcept { return work->nothing; }
long long Planner::settingsWeighed() const noexcept { return work->weighed.load(); }
int Planner::settingsPlayed() const noexcept { return work->trial != nullptr ? work->trial->runs() : 0; }

StereoParameters Planner::neutralFor (const StereoParameters& present) noexcept
{
    StereoParameters p;
    p.bypass = present.bypass;
    p.inputGainDb = present.inputGainDb;
    p.quality = present.quality;
    p.monitor = present.monitor;
    p.speaker = present.speaker;
    p.inputMode = present.inputMode;
    p.outputMode = present.outputMode;
    p.swapChannels = present.swapChannels;
    p.matchedBypass = present.matchedBypass;
    p.linearPhase = present.linearPhase;
    p.limiterOn = present.limiterOn;
    p.limiterCeilingDb = present.limiterCeilingDb;
    p.limiterReleaseMs = present.limiterReleaseMs;
    p.ceilingOn = present.ceilingOn;
    p.ceilingDb = present.ceilingDb;
    return p;
}

StereoParameters Planner::rounded (const StereoParameters& p) noexcept
{
    StereoParameters r = p;
    auto to = [] (double& x, double step) { x = (double) (float) (std::round (x / step) * step); };
    for (double* x : { &r.width, &r.monoBelowAmount, &r.integrity, &r.decorrelationGuard, &r.vocalMix, &r.vocalSpread, &r.vocalConsonants, &r.vocalBreaths, &r.doublerMix,
                       &r.doublerSpread, &r.doublerDrift, &r.doublerAttack, &r.doublerDelayScale, &r.depth, &r.tailWidth, &r.transientCenter, &r.balance })
        to (*x, 0.001);
    for (double* x : { &r.outputGainDb, &r.sideGainDb, &r.sideTiltDb })
        to (*x, 0.1);
    for (double& x : r.bandWidth)
        to (x, 0.001);
    to (r.correlationFloor, 0.01);
    return r;
}

bool Planner::prepare (Request request)
{
    work = std::make_unique<Work>();
    auto& w = *work;
    w.rq = std::move (request);
    if (! w.rq.executor)
        w.rq.executor = oneAfterTheOther();
    const Grid grid = Grid::of (w.rq.clip.sampleRate, w.rq.clip.samples);
    if (grid.steps < 10)
        return false;
    w.neutral = neutralFor (w.rq.present);
    w.facts = listenTo (w.rq.clip, w.rq.present);
    w.trial = std::make_unique<Trial> (w.rq.clip, grid, w.facts.onsets, w.rq.executor, w.rq.cancel);
    w.progress (0.15);

    // The input, as the chain receives it: neutral settings are an exact identity.
    Trial::Extras extras;
    {
        FieldCells one;
        if (! w.trial->run ({ w.neutral }, false, 0.0, one, &extras))
            return false;
        Field f;
        f.make (one, Mixture::only (0));
        w.reader = Reader (std::move (f));
    }
    w.original = w.reader.read (w.reader.input(), w.limits);
    w.original.truePeakDb = extras.truePeakDb;
    if (w.original.loudness < -65.0)
        return false; // nothing but silence
    judge (w.facts, w.reader, w.original);
    w.source = w.rq.source == Source::Auto ? w.facts.guess : w.rq.source;
    w.chooseLimits();
    if (! w.facts.narrow) // the limit is for copies that smear the attacks, not for a side that was recorded with them
        w.limits.attackDb = w.source == Source::Voice ? std::max (w.limits.attackDb, w.original.attackDb + 3.0) : 30.0;
    w.original = w.reader.read (w.reader.input(), w.limits);
    w.original.truePeakDb = extras.truePeakDb;
    w.progress (0.3);

    w.before = w.original;
    if (! (Trial::asHeard (w.rq.present) == Trial::asHeard (w.neutral)))
        if (! w.measure (w.rq.present, w.before, extras))
            return false;
    w.progress (0.45);

    switch (w.rq.goal)
    {
        case Goal::Wider:
            w.way = Work::Way::Added;
            w.character = Character::CleanToDoubled;
            if (! w.facts.narrow && w.source != Source::Voice)
                w.character = Character::EvenToAiry;
            else if (w.facts.narrow && w.source == Source::Drums)
                w.character = Character::TightToRoomy;
            else if (w.facts.narrow && w.source == Source::Mix)
                w.character = Character::AiryToFull;
            break;
        case Goal::Solid:
            w.way = Work::Way::Solid;
            w.character = Character::WhereNeededToEverywhere;
            w.nothing = w.facts.narrow;
            break;
        case Goal::Repair:
            w.way = Work::Way::Mend;
            w.character = Character::EssentialToThorough;
            break;
        case Goal::Reference:
            w.way = Work::Way::Match;
            w.character = w.facts.narrow ? Character::AiryToFull : Character::WholeToByBand;
            if (! w.rq.reference.valid)
                return false;
            break;
    }
    if (w.way == Work::Way::Mend)
    {
        if (! w.diagnose())
            return false;
        w.nothing = w.faults.empty();
    }
    else if (! w.nothing)
    {
        if (! w.learnParts())
            return false;
        if (w.way != Work::Way::Match && ! w.facts.narrow && w.original.sideDb[0] > w.limits.bassSideDb - 6.0)
        {
            // Would a crossover in the bass raise the peaks? A clipped master loses its flat tops to any all-pass.
            StereoParameters p = w.neutral;
            p.monoBelowHz = kKeepHz;
            p.monoBelowAmount = 0.3;
            Reading r;
            if (! w.measure (p, r, extras))
                return false;
            w.plain = r.truePeakDb > std::max (-1.0, w.original.truePeakDb + 1.0);
        }
        if (w.way != Work::Way::Match && w.way != Work::Way::Solid)
        {
            // Already as far as the limits allow, whichever way it goes?
            Bound b;
            double room = 0.0;
            for (double c : { 0.0, 1.0 })
                room = std::max (room, w.paper (w.doseOf (w.strongest (c, b), c)).widthDeg - w.original.widthDeg);
            w.nothing = room < 1.0;
        }
    }
    w.progress (0.7);
    return true;
}

Planner::Sketch Planner::sketch (Point p) const
{
    const auto& w = *work;
    Sketch s;
    s.point = p;
    const double c = clamp (p.character, 0.0, 1.0), amount = clamp (p.amount, 0.0, 1.0);
    if (w.way == Work::Way::Mend)
    {
        s.settings = w.neutral;
        s.reading = w.original;
        return s;
    }
    const double most = w.strongest (c, s.heldBy);
    if (w.way == Work::Way::Match)
    {
        s.strength = amount * most;
    }
    else
    {
        const double end = w.paper (w.doseOf (most, c)).widthDeg;
        s.targetDeg = w.original.widthDeg + amount * (end - w.original.widthDeg);
        s.strength = w.strengthFor (s.targetDeg, c, most);
    }
    const Dose d = w.doseOf (s.strength, c);
    s.reading = w.paper (d);
    if (w.way == Work::Way::Match)
        s.targetDeg = s.reading.widthDeg;
    s.settings = w.settingsOf (d);
    s.settings.outputGainDb = clamp (std::round (10.0 * ((w.before.loudness > -70.0 ? w.before.loudness : w.original.loudness) - s.reading.loudness)) / 10.0, -12.0, 12.0);
    s.settings = w.legal (s.settings);
    s.reading.loudness += s.settings.outputGainDb;
    return s;
}

bool Planner::tryOut (Point p, Proposal& result) const
{
    const auto& w = *work;
    result = {};
    result.point = p;
    Trial::Extras extras;
    if (w.way == Work::Way::Mend)
    {
        // Thorough: everything, in full. Essential: the worst alone, or, if there is one fault only, corrected by half.
        const bool thorough = p.amount >= 0.5;
        std::vector<Finding> cures = w.faults;
        if (! thorough && cures.size() > 1)
            cures.resize (1);
        const double strength = ! thorough && w.faults.size() == 1 ? 0.6 : 1.0;
        result.settings = w.legal (w.mended (cures, strength));
        if (! w.measure (result.settings, result.reading, extras))
            return false;
        result.repaired = cures;
        result.within = true;
        result.predictedWidthDeg = result.reading.widthDeg;
        result.predictedFoldLossDb = result.reading.foldLossDb;
        return w.matchLoudness (result);
    }

    const Sketch start = sketch (p);
    const double c = clamp (p.character, 0.0, 1.0);
    double strength = start.strength;
    result.heldBy = start.heldBy;
    bool have = false;
    for (int attempt = 0; attempt < 12; ++attempt)
    {
        const Dose d = w.doseOf (strength, c);
        Proposal tried = result;
        tried.settings = w.legal (w.settingsOf (d));
        if (! w.measure (tried.settings, tried.reading, extras))
            return false;
        const Reading said = w.paper (d);
        tried.predictedWidthDeg = said.widthDeg;
        tried.predictedFoldLossDb = said.foldLossDb;
        Bound by = Bound::None;
        const Excess measured = w.excessOf (tried.reading);
        tried.within = Reader::worst (measured, by) <= 0.05;
        // Within the limits beats nearer to the target.
        const double miss = std::abs (tried.reading.widthDeg - start.targetDeg);
        if (! have || (tried.within && ! result.within) || (tried.within == result.within && miss < std::abs (result.reading.widthDeg - start.targetDeg)))
            result = tried;
        have = true;
        if (tried.within && miss <= std::max (0.25, 0.02 * start.targetDeg))
            break;
        if (attempt >= 3)
        {
            if (result.within)
                break;
            strength *= 0.75; // no more finesse: down until the limits hold (at zero the sound is as it came)
            continue;
        }
        // The paper is wrong by a little (the guard, the steps of the controls): the same question again, with the difference.
        Work::Offset offset;
        offset.strength = strength;
        offset.degrees = tried.reading.widthDeg - said.widthDeg;
        const Excess onPaper = w.excessOf (said);
        for (std::size_t i = 0; i < offset.by.size(); ++i)
            offset.by[i] = onPaper[i] > -1.0e5 ? std::max (0.0, measured[i] - onPaper[i]) + 0.01 : 0.0;
        Bound unused = Bound::None;
        const double most = w.strongest (c, unused, offset);
        const double next = std::min (most, w.way == Work::Way::Match ? strength : w.strengthFor (start.targetDeg, c, w.mostOf (c), offset));
        if (std::abs (next - strength) < 0.004 * std::max (0.05, strength) && result.within)
            break;
        strength = next;
    }
    return w.matchLoudness (result);
}

Reading Planner::elsewhere (const Clip& clip, const StereoParameters& settings, const Limits& limits, const Executor& executor, Reading* input)
{
    const Grid grid = Grid::of (clip.sampleRate, clip.samples);
    const Facts facts = listenTo (clip, settings);
    Trial trial (clip, grid, facts.onsets, executor ? executor : oneAfterTheOther(), nullptr);
    FieldCells one;
    Field in, out;
    Trial::Extras extras;
    (void) trial.run ({ neutralFor (settings) }, false, 0.0, one, &extras);
    in.make (one, Mixture::only (0));
    const Reader reader (std::move (in));
    if (input != nullptr)
    {
        *input = reader.read (reader.input(), limits);
        input->truePeakDb = extras.truePeakDb;
    }
    (void) trial.run ({ settings }, false, 1.5, one, &extras);
    out.make (one, Mixture::only (0));
    Reading r = reader.read (out, limits);
    r.truePeakDb = extras.truePeakDb;
    r.guardShare = extras.guardShare;
    return r;
}

SideProfile Planner::profileOf (const Clip& clip, const Executor& executor, const std::atomic<bool>* cancel)
{
    SideProfile profile;
    const Grid grid = Grid::of (clip.sampleRate, clip.samples);
    if (grid.steps < 10)
        return profile;
    Trial trial (clip, grid, {}, executor ? executor : oneAfterTheOther(), cancel);
    FieldCells one;
    if (! trial.run ({ StereoParameters() }, false, 0.0, one))
        return profile;
    Field f;
    f.make (one, Mixture::only (0));
    const Reader reader (std::move (f));
    const Reading r = reader.read (reader.input(), Limits());
    if (r.loudness < -65.0)
        return profile;
    const auto mean = reader.average (reader.input());
    for (std::size_t b = 0; b < kBands; ++b)
        profile.ratio[b] = mean.ss[b] / std::max (1.0e-14, mean.mm[b]);
    profile.widthDeg = r.widthDeg;
    profile.valid = true;
    return profile;
}

} // namespace zygote::stereo::assistant
