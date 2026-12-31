#include "DSP/Assistant/Planner.h"

#include <mutex>
#include <optional>
#include <tuple>

namespace zygote::stereo::assistant
{
namespace
{
    constexpr int kBands = Grid::kBands, kMaxSignals = FieldCells::kMaxSignals;
    constexpr double kBassHz = 120.0;     // bass mono, where the assistant takes the side away
    constexpr double kKeepHz = 200.0;     // where it only takes back what a raise would add: high enough to hold everything up to 150 Hz

    //==============================================================================================
    // The crossovers of the engine: what they do to the side, against the mid, is a real gain that depends on the frequency.

    /** The share of a frequency that a Linkwitz-Riley 4 crossover sends down, or up. */
    double shareOf (double hz, double crossover, double fs, bool up) noexcept
    {
        const double w = std::tan (kPi * std::min (hz, 0.49 * fs) / fs), k = std::tan (kPi * crossover / fs);
        const double a = w * w * w * w, b = k * k * k * k;
        return (up ? a : b) / (a + b);
    }

    /** What they let through at five places of every band of the grid: worked out once, asked thousands of times. */
    struct Crossovers
    {
        static constexpr std::size_t kPlaces = 5;
        using Places = std::array<double, kPlaces>;
        std::array<Places, kBands> cut {}, keep {};                     // the bass mono at kBassHz and kKeepHz
        std::array<std::array<Places, kAnalysisBands>, kBands> band {}; // the six bands of the imager, crossovers at the edges of the analysis bands

        void prepare (double fs) noexcept
        {
            for (std::size_t b = 0; b < kBands; ++b)
            {
                const double lo = std::max (30.0, Grid::kEdgesHz[b]), hi = std::min ({ Grid::kEdgesHz[b + 1], 20000.0, 0.49 * fs });
                for (std::size_t i = 0; i < kPlaces; ++i)
                {
                    const double hz = lo * std::pow (std::max (1.0, hi / lo), ((double) i + 0.5) / (double) kPlaces);
                    cut[b][i] = shareOf (hz, kBassHz, fs, false);
                    keep[b][i] = shareOf (hz, kKeepHz, fs, false);
                    double rest = 1.0;
                    for (std::size_t j = 0; j < kAnalysisBands - 1; ++j)
                    {
                        band[b][j][i] = rest * shareOf (hz, kAnalysisEdgesHz[j], fs, false);
                        rest *= shareOf (hz, kAnalysisEdgesHz[j], fs, true);
                    }
                    band[b][kAnalysisBands - 1][i] = rest;
                }
            }
        }

        /** Bass mono, Cut, taking a share of the side below a frequency: RMS of the gain over a band. */
        [[nodiscard]] double bass (std::size_t b, double hz, double take) const noexcept
        {
            const Places& below = hz < 0.5 * (kBassHz + kKeepHz) ? cut[b] : keep[b];
            double sum = 0.0;
            for (double share : below)
                sum += (1.0 - take * share) * (1.0 - take * share);
            return std::sqrt (sum / (double) kPlaces);
        }

        /** Six bands of the imager with these widths. */
        [[nodiscard]] double bands (std::size_t b, const std::array<double, kAnalysisBands>& width) const noexcept
        {
            double sum = 0.0;
            for (std::size_t i = 0; i < kPlaces; ++i)
            {
                double g = 0.0;
                for (std::size_t j = 0; j < kAnalysisBands; ++j)
                    g += width[j] * band[b][j][i];
                sum += g * g;
            }
            return std::sqrt (sum / (double) kPlaces);
        }
    };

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
    /** A second performance, never the same twice. */
    bool isPerformance (Ingredient i) noexcept
    {
        return i == Ingredient::VoiceNatural || i == Ingredient::VoiceTight || i == Ingredient::Double || i == Ingredient::DoubleTight;
    }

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
    double guardFloor = 0.0;  // Way::Added: correlation at which the integrity guard holds a band (chooseFloor)
    double blendFrom = 0.0, blendTo = 1.0; // Way::Added: the part of the character axis that has room (chooseBlend)

    Crossovers crossovers;
    FieldCells cells;         // signal 0: the input; then one signal per ingredient
    std::vector<Part> parts;  // parts[k]: signal k + 1
    int clean = -1, rich = -1; // signals of the two ends of the character axis (Way::Added; Match uses clean)
    std::array<double, kMaxSignals> power {}; // side of each ingredient at full amount, against the mid of the input
    std::array<std::array<double, kBands>, kMaxSignals> copySide {}; // Match: the same by band, as a mean power of the loud moments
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
        const double own = dbToGain (d.ownDb);
        for (std::size_t i = 0; i < kBands; ++i)
        {
            const double bass = d.bassTake > 0.0 ? crossovers.bass (i, d.bassHz, d.bassTake) : 1.0, bands = d.byBand ? crossovers.bands (i, d.bandWidth) : 1.0;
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
        return exclusive ? (c < 0.5 ? 0.0 : 1.0) : blendFrom + (blendTo - blendFrom) * clamp ((c - 0.2) / 0.6, 0.0, 1.0);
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

    /** What to turn for a strength at a place of the character axis. The strength is, for Way::Added, the root of the added side power.
        lower: of the guard's floor. */
    [[nodiscard]] Dose doseOf (double strength, double c, double lower = 0.0) const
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
                    d.floor = std::max (-0.95, guardFloor - lower);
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
        const auto& added = copySide[(std::size_t) std::max (0, copy)];
        std::array<double, kBands> wanted {};
        for (std::size_t b = 0; b < kBands; ++b)
        {
            const double from = std::atan2 (std::sqrt (mean.ss[b]), std::sqrt (mean.mm[b]) + 1.0e-12), to = std::atan (std::sqrt (std::max (0.0, rq.reference.ratio[b])));
            wanted[b] = from + share * (to - from);
        }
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
                // Width carries the copy, Side what is left of the sound's own: the copy cannot be more than that.
                settle (-12.0, 9.0, [copy] (Dose& x, double v) {
                    x.ownDb = v;
                    if (copy > 0)
                        x.part[(std::size_t) copy] = std::min (x.part[(std::size_t) copy], dbToGain (v));
                });
            }
            if (copy > 0)
                settle (0.0, std::min (1.0, dbToGain (d.ownDb)), [copy] (Dose& x, double v) { x.part[(std::size_t) copy] = v; });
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
        {
            Excess e = Reader::excess (r, limits);
            if (way == Way::Added) // who asks for more does not want to lose anything on the way
                e[(std::size_t) Bound::Correlation] = std::max (e[(std::size_t) Bound::Correlation], (r.takenShare - 0.05) / 0.05);
            return e;
        }
        Excess e;
        e.fill (-1.0e6);
        e[(std::size_t) Bound::Range] = 0.4 * original.widthDeg - r.widthDeg;
        return e;
    }

    /** The same for a setting, with some room for what changes from one time to the next: the loss of a double in the fold-down varies
        by a tenth of a dB or so. */
    [[nodiscard]] Excess excessOf (const Reading& r, const Dose& d) const
    {
        Excess e = excessOf (r);
        for (std::size_t k = 1; k <= parts.size(); ++k)
            if (d.part[k] > 0.0 && isPerformance (parts[k - 1].what))
                e[(std::size_t) Bound::Fold] += 0.15;
        return e;
    }

    /** What the engine measured beyond the paper, at a strength; it goes to nothing with the strength. */
    struct Offset
    {
        Excess by {};
        double degrees = 0.0, strength = 1.0, lower = 0.0; // lower: see doseOf()
        [[nodiscard]] double share (double s) const noexcept { return clamp (s / std::max (1.0e-9, strength), 0.0, 1.5); }
    };

    /** The strength at which the first limit is met, on paper. */
    [[nodiscard]] double strongest (double c, Bound& which, const Offset& offset = {}) const
    {
        auto over = [&] (double strength, Bound& b) {
            const Dose d = doseOf (strength, c, offset.lower);
            Excess e = excessOf (paper (d), d);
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
            ((paper (doseOf (mid, c, offset.lower)).widthDeg + offset.share (mid) * offset.degrees < degrees) == rising ? lo : hi) = mid;
        }
        return 0.5 * (lo + hi);
    }

    //==============================================================================================
    [[nodiscard]] StereoParameters legal (const StereoParameters& p) const { return rq.legal ? rq.legal (p) : Planner::rounded (p); }

    /** Settings that listen before they act. */
    [[nodiscard]] static bool findsItsPlace (const StereoParameters& p) noexcept
    {
        return p.asce == AsceMode::Auto || (p.repairOn && (p.phaseAlign || p.delayAlign || p.polarity == PolarityMode::Auto || p.balanceCorrection > 0.0));
    }

    /** One setting through the real engine. */
    static bool play (const Trial& t, const Reader& against, const Limits& allowed, const StereoParameters& p, Reading& reading, Trial::Extras& extras)
    {
        FieldCells one;
        if (! t.run ({ p }, false, 1.5, one, &extras, findsItsPlace (p)))
            return false;
        Field f;
        f.make (one, Mixture::only (0));
        f.noteGuard (extras.guarded);
        reading = against.read (f, allowed);
        reading.truePeakDb = extras.truePeakDb;
        return true;
    }
    bool measure (const StereoParameters& p, Reading& reading, Trial::Extras& extras) const { return play (*trial, reader, limits, p, reading, extras); }

    /** The user's limiter and clip act on the result of the settings: the search goes on without them, the last word is with them. */
    [[nodiscard]] static StereoParameters unprotected (StereoParameters p) noexcept
    {
        p.limiterOn = p.ceilingOn = false;
        return p;
    }
    [[nodiscard]] StereoParameters asProtected (StereoParameters p) const noexcept
    {
        p.limiterOn = rq.present.limiterOn;
        p.ceilingOn = rq.present.ceilingOn;
        return p;
    }

    /** Does the image keep its limits? Not asked about the colour: a repair changes it on purpose, and that of a clip is the user's. */
    [[nodiscard]] bool imageHolds (const Reading& r) const
    {
        // A repair is not to be compared band by band with what was broken: no passage may lose in mono more than it did, that is all.
        if (way == Way::Mend)
            return r.foldLossDb <= limits.foldLossDb + 0.05;
        Excess e = excessOf (r);
        for (Bound b : { Bound::Attack, Bound::Colour, Bound::FoldColour })
            e[(std::size_t) b] = -1.0e6;
        Bound which = Bound::None;
        return Reader::worst (e, which) <= 0.05;
    }

    /** Nobody waits for the answer any more. Only for the worker: sketch() may be asked at any time. */
    [[nodiscard]] bool stopped() const noexcept { return rq.cancel != nullptr && rq.cancel->load (std::memory_order_relaxed); }

    [[nodiscard]] double wantedLoudness() const noexcept { return before.loudness > -70.0 ? before.loudness : original.loudness; }
    [[nodiscard]] static double outputGain (double db) noexcept { return clamp (std::round (10.0 * db) / 10.0, -24.0, 24.0); }

    /** As loud as the present settings, with the output gain and through what protects the output. */
    bool finish (Proposal& result) const
    {
        auto& p = result.settings;
        auto& r = result.reading;
        const double had = p.outputGainDb;
        p.outputGainDb = outputGain (had + wantedLoudness() - r.loudness);
        p = legal (asProtected (p));
        if (! (p.limiterOn || p.ceilingOn))
        {
            r.loudness += p.outputGainDb - had;
            r.truePeakDb += p.outputGainDb - had;
            return true;
        }
        // They take back a part of the gain, the more the louder: played again until it is as loud as it should be.
        struct Tried
        {
            double gain = 0.0, loudness = 0.0;
        };
        std::optional<Tried> low, high, last; // nearest below and above, and the one before
        StereoParameters best = p;
        Reading bestReading;
        double least = 1.0e9;
        for (int i = 0; i < 8; ++i)
        {
            Trial::Extras extras;
            if (! measure (p, r, extras))
                return false;
            const double missing = wantedLoudness() - r.loudness;
            const Tried now { p.outputGainDb, r.loudness };
            if (std::abs (missing) < least)
            {
                least = std::abs (missing);
                best = p;
                bestReading = r;
            }
            if (least < 0.06)
                break;
            (missing > 0.0 ? low : high) = now;
            double next = now.gain + missing;
            if (low && high)
                next = low->gain + (wantedLoudness() - low->loudness) * (high->gain - low->gain) / std::max (0.01, high->loudness - low->loudness);
            else if (last)
                next = now.gain + 1.3 * missing / clamp ((now.loudness - last->loudness) / (now.gain - last->gain), 0.05, 1.0);
            last = now;
            next = outputGain (next);
            if (std::abs (next - now.gain) < 0.05 || (low && std::abs (next - low->gain) < 0.05) || (high && std::abs (next - high->gain) < 0.05))
                break; // between two steps of the control
            p.outputGainDb = next;
            p = legal (p);
        }
        p = best;
        r = bestReading;
        result.within = result.within && imageHolds (r);
        return true;
    }

    /** Which of two settings with the same width costs less: the colour of the channels, of the fold-down, and side in the attacks. */
    [[nodiscard]] static double costOf (const Reading& r) noexcept
    {
        return r.colourDb + 0.4 * r.foldColourDb + 0.08 * std::max (0.0, r.attackDb + 30.0);
    }

    void chooseLimits();
    void chooseFloor();
    void chooseBlend();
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

/** Where the guard holds while the side goes up. At the limit itself it firms up the moments that came in beyond it, and they no
    longer hold back all the others. But it works on tenths of a second, the limit on seconds: a sound with much side in its short
    pauses would keep it busy for nothing, and one that is beyond the limit all the time would lose its width (takenShare). Then
    lower: the highest place that leaves about as much room as the best one, at both ends of the character. */
void Planner::Work::chooseFloor()
{
    guardFloor = limits.correlation;
    if (facts.narrow)
        return;
    const std::array<double, 4> places { limits.correlation, limits.correlation - 0.2, limits.correlation - 0.4, std::min (limits.correlation - 0.6, original.lowestCorrelation - 0.02) };
    std::array<double, 4> room {};
    for (std::size_t i = 0; i < places.size() && ! stopped(); ++i)
    {
        guardFloor = std::max (-0.95, places[i]);
        for (double c : { 0.0, 1.0 })
        {
            Bound unused = Bound::None;
            const double strength = strongest (c, unused);
            room[i] += strength > 0.0 ? std::max (0.0, paper (doseOf (strength, c)).widthDeg - original.widthDeg) : 0.0;
        }
    }
    const double most = *std::max_element (room.begin(), room.end());
    for (std::size_t i = 0; i < places.size(); ++i)
        if (room[i] >= 0.9 * most - 0.3)
        {
            guardFloor = std::max (-0.95, places[i]);
            break;
        }
}

/** A sound may have no room at one end of the character axis (a mix whose widest moment is at the limit takes no more of its own side,
    but air on top it takes): the axis then begins where there is some, so that no place on the map is a place where nothing happens. */
void Planner::Work::chooseBlend()
{
    if (clean <= 0 || rich <= 0 || blendOf (0.0) == blendOf (0.4)) // no axis, or one with nothing in between
        return;
    constexpr int places = 5;
    std::array<double, places> room {};
    for (int i = 0; i < places && ! stopped(); ++i)
    {
        blendFrom = blendTo = (double) i / (places - 1);
        Bound unused = Bound::None;
        room[(std::size_t) i] = paper (doseOf (strongest (0.5, unused), 0.5)).widthDeg - original.widthDeg;
    }
    const double enough = std::max (1.0, 0.3 * *std::max_element (room.begin(), room.end()));
    int first = 0, last = places - 1;
    while (first < places - 1 && room[(std::size_t) first] < enough)
        ++first;
    while (last > 0 && room[(std::size_t) last] < enough)
        --last;
    blendFrom = 0.0;
    blendTo = 1.0;
    if (first > last)
        return; // nowhere: nothing to do
    blendFrom = (double) std::min (first, places - 2) / (places - 1);
    blendTo = std::max (blendFrom + 1.0 / (places - 1), (double) last / (places - 1));
}

/** Of several ingredients that could do the same job, the one that costs least at the same width; one that is near the end of its
    control by then costs more, and one that ends long before the limits is no use to somebody who asks for more. */
int Planner::Work::cheapest (int first, int count) const
{
    if (count <= 1)
        return count == 1 ? first : -1;
    auto alone = [this] (int k, double amount) {
        Dose d;
        d.part[(std::size_t) k] = amount;
        return paper (d);
    };
    double common = 90.0, furthest = 0.0;
    std::array<double, kMaxSignals> reach {}; // width at the first limit, or at the end of the control
    for (int k = first; k < first + count && ! stopped(); ++k)
    {
        const double most = parts[(std::size_t) (k - 1)].most;
        Bound which = Bound::None;
        auto within = [&] (double x) { return Reader::worst (excessOf (alone (k, x)), which) <= 0.0; };
        double amount = most;
        if (! within (most))
        {
            double lo = 0.0, hi = most;
            for (int i = 0; i < 10; ++i)
                (within (0.5 * (lo + hi)) ? lo : hi) = 0.5 * (lo + hi);
            amount = lo;
        }
        reach[(std::size_t) k] = alone (k, amount).widthDeg;
        furthest = std::max (furthest, reach[(std::size_t) k]);
        common = std::min (common, alone (k, most).widthDeg);
    }
    const double target = original.widthDeg + 0.6 * std::max (0.0, common - original.widthDeg);
    int best = first;
    double least = 1.0e9;
    for (int k = first; k < first + count; ++k)
    {
        if (reach[(std::size_t) k] < 0.8 * furthest)
            continue;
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
    if (way == Way::Match)
        for (std::size_t k = 1; k <= parts.size(); ++k)
        {
            Field copy;
            copy.make (cells, Mixture::only ((int) k));
            copySide[k] = reader.average (copy).ss;
        }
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

/** The measure that shows a fault. */
static double evidenceOf (Fault fault, const Reading& r) noexcept
{
    switch (fault)
    {
        case Fault::Polarity:
        case Fault::Phase: return r.foldGapDb;
        case Fault::Balance: return r.centreDb;
        case Fault::BassSide: return r.sideDb[0];
        case Fault::Unstable: return r.lowestCorrelation;
    }
    return 0.0;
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
    // least: by how much the measure has to get better, on a scale where more is better.
    auto cured = [&] (Fault fault, int band, double least, double severity) {
        Finding f { fault, evidenceOf (fault, now), 0.0, band };
        auto with = cures;
        with.push_back (f);
        Reading after;
        if (! measure (legal (mended (with, 1.0)), after, extras))
            return false;
        auto good = [fault] (const Reading& r) {
            const double x = evidenceOf (fault, r);
            return fault == Fault::Balance ? -std::abs (x) : (fault == Fault::BassSide ? -x : x);
        };
        if (good (after) >= good (now) + least && after.foldGapDb > now.foldGapDb - 0.3)
        {
            cures = with;
            found.push_back ({ severity, f });
            now = after;
        }
        return true;
    };

    const double upper = upperCorrelation (reader.average (reader.input()));
    if (upper < 0.9 && original.foldGapDb < -0.5)
    {
        // Upside down: the plain switch, unless an alignment at every frequency does clearly better.
        if (upper < -0.3)
            if (! cured (Fault::Polarity, -1, 0.7, 10.0))
                return false;
        if (now.foldGapDb < -0.3)
        {
            const auto turned = std::make_tuple (found, cures, now);
            found.clear();
            cures.clear();
            now = original;
            if (! cured (Fault::Phase, -1, 0.3, 10.0))
                return false;
            const auto& report = extras.alignment; // a little is enough if the aligner has found something to align
            const bool real = report.engaged && (report.inverted || report.sections > 0 || std::abs (report.lagMs) > 0.04);
            const bool better = ! found.empty() && real && now.foldGapDb > std::get<2> (turned).foldGapDb + (std::get<0> (turned).empty() ? 0.0 : 0.5);
            if (! better)
                std::tie (found, cures, now) = turned;
        }
    }
    const double lean = now.centreDb;
    if (std::abs (lean) > 0.8 && std::abs (lean) < 6.0 && now.centreShare > 0.12)
        if (! cured (Fault::Balance, -1, 0.4, std::abs (lean) / 1.5))
            return false;
    if (now.sideDb[0] > -8.0 && facts.levelDb[0] > -25.0) // 0.6 dB of the bass are lost in mono, and on every system with one subwoofer
    {
        const bool upsideDown = now.sideDb[0] > 1.8; // cutting the side would delete it: it is folded into the centre
        if (! cured (Fault::BassSide, upsideDown ? -1 : 0, 3.0, (now.sideDb[0] + 8.0) / 3.0))
            return false;
    }
    if (now.negativeShare > 0.05 && now.lowestCorrelation < -0.3) // not one second in half a minute
        if (! cured (Fault::Unstable, now.lowestBand, 0.05, -3.0 * now.lowestCorrelation))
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
bool Planner::oneWay() const noexcept
{
    const auto& f = work->faults;
    return work->way == Work::Way::Mend && f.size() == 1 && (f[0].fault == Fault::Polarity || f[0].fault == Fault::Phase);
}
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
    w.neutral = Work::unprotected (neutralFor (w.rq.present));
    w.facts = listenTo (w.rq.clip, w.rq.present);
    w.trial = std::make_unique<Trial> (w.rq.clip, grid, w.facts.onsets, w.rq.executor, w.rq.cancel);
    w.crossovers.prepare (grid.fs);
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
            w.chooseFloor();
            w.chooseBlend();
            if (w.stopped())
                return false;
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
    s.settings.outputGainDb = Work::outputGain (w.wantedLoudness() - s.reading.loudness);
    s.settings = w.legal (w.asProtected (s.settings));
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
        result.within = w.imageHolds (result.reading);
        result.predictedWidthDeg = result.reading.widthDeg;
        result.predictedFoldLossDb = result.reading.foldLossDb;
        if (! w.finish (result))
            return false;
        for (auto& f : cures)
            f.after = evidenceOf (f.fault, result.reading);
        result.repaired = std::move (cures);
        return true;
    }

    const Sketch start = sketch (p);
    const double c = clamp (p.character, 0.0, 1.0), close = std::max (0.25, 0.02 * start.targetDeg);
    result.heldBy = start.heldBy;
    // The largest strength found within the limits and the smallest found beyond, with how far.
    double strength = start.strength, lo = 0.0, hi = 1.0e9, underLo = 1.0, overHi = 1.0, lower = 0.0;
    bool have = false;
    for (int attempt = 0; attempt < 12; ++attempt)
    {
        const Dose d = w.doseOf (strength, c, lower);
        Proposal tried = result;
        tried.settings = w.legal (w.settingsOf (d));
        if (! w.measure (tried.settings, tried.reading, extras))
            return false;
        const Reading said = w.paper (d);
        tried.predictedWidthDeg = said.widthDeg;
        tried.predictedFoldLossDb = said.foldLossDb;
        Bound by = Bound::None;
        const Excess measured = w.excessOf (tried.reading, d);
        const double over = Reader::worst (measured, by);
        tried.within = over <= 0.05;
        if (w.rq.trace)
            w.rq.trace (strength, tried.reading, over);
        // Within the limits beats nearer to the target.
        const double miss = std::abs (tried.reading.widthDeg - start.targetDeg);
        if (! have || (tried.within && ! result.within) || (tried.within == result.within && miss < std::abs (result.reading.widthDeg - start.targetDeg)))
            result = tried;
        have = true;
        if (tried.within && miss <= close)
            break;
        if (tried.within && strength > lo)
        {
            lo = strength;
            underLo = std::max (0.05, -over);
        }
        if (! tried.within && strength < hi)
        {
            hi = strength;
            overHi = over;
        }
        if (attempt >= 5 && result.within)
            break;
        const bool busy = tried.reading.guardShare > w.limits.guardShare || tried.reading.takenShare > 0.05;
        if (w.way == Work::Way::Added && ! result.within && busy && strength < 0.7 * start.strength && lower < 1.0)
        {
            // Less does not help: it is the net that hangs too high for this sound. Lower, and from the beginning.
            lower += 0.4;
            strength = start.strength;
            lo = 0.0;
            hi = 1.0e9;
            continue;
        }
        if (attempt >= 7)
        {
            strength *= 0.5; // no more finesse: down until the limits hold; at zero the sound is as it came
            continue;
        }
        // The paper is wrong by a little (the guard, the steps of the controls): the same question again, with the difference.
        Work::Offset offset;
        offset.strength = strength;
        offset.lower = lower;
        offset.degrees = tried.reading.widthDeg - said.widthDeg;
        const Excess onPaper = w.excessOf (said, d);
        for (std::size_t i = 0; i < offset.by.size(); ++i)
            offset.by[i] = onPaper[i] > -1.0e5 ? std::max (0.0, measured[i] - onPaper[i]) + 0.01 : 0.0;
        Bound unused = Bound::None;
        const double most = w.strongest (c, unused, offset);
        double next = std::min (most, w.way == Work::Way::Match ? strength : w.strengthFor (start.targetDeg, c, w.mostOf (c), offset));
        // What the engine has shown counts more than the paper: between the two strengths, nearer to the one that is nearer to the limit.
        if (next >= hi || (lo > 0.0 && hi < 1.0e8))
            next = lo + (hi - lo) * clamp (0.95 * underLo / (underLo + overHi), 0.25, 0.8);
        if (result.within && (std::abs (next - strength) < 0.01 * std::max (0.05, strength) || hi - lo < 0.04 * hi))
            break;
        strength = next;
    }
    return w.finish (result);
}

Reading Planner::elsewhere (const Clip& clip, const StereoParameters& settings, const Limits& limits, const Executor& executor, Reading* input)
{
    const Grid grid = Grid::of (clip.sampleRate, clip.samples);
    const Facts facts = listenTo (clip, settings);
    Trial trial (clip, grid, facts.onsets, executor ? executor : oneAfterTheOther(), nullptr);
    FieldCells one;
    Field in;
    Trial::Extras extras;
    (void) trial.run ({ Work::unprotected (neutralFor (settings)) }, false, 0.0, one, &extras);
    in.make (one, Mixture::only (0));
    const Reader reader (std::move (in));
    if (input != nullptr)
    {
        *input = reader.read (reader.input(), limits);
        input->truePeakDb = extras.truePeakDb;
    }
    Reading r;
    (void) Work::play (trial, reader, limits, settings, r, extras);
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
