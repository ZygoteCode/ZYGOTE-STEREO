#include "DSP/Assistant/Reading.h"

#include "DSP/Analysis/Loudness.h"

namespace zygote::stereo::assistant
{
namespace
{
    constexpr int kBands = Grid::kBands, kGroups = kAnalysisBands;
    constexpr double kTiny = 1.0e-14;

    double levelDb (double power) noexcept { return 10.0 * std::log10 (power + kTiny); }
    /** Side against mid, between -60 and +30 dB. */
    double ratioDb (double side, double mid) noexcept { return std::clamp (levelDb (side) - levelDb (mid), -60.0, 30.0); }
    /** Mono fold-down against stereo: 0 dB when both channels are the same. */
    double gapDb (double mid, double side) noexcept { return std::max (-60.0, -10.0 * std::log10 (1.0 + side / (mid + kTiny))); }
    double correlationOf (double mm, double ss, double ms) noexcept
    {
        const double total = mm + ss, product = total * total - 4.0 * ms * ms;
        return product > 1.0e-3 * total * total && total > kTiny ? std::clamp ((mm - ss) / std::sqrt (product), -1.0, 1.0) : 1.0; // one channel alone: a panned sound, not a wide one
    }
} // namespace

//==================================================================================================
Field::Moment Field::moment (int step) const noexcept
{
    Moment now;
    for (int b = 0; b < kBands; ++b)
    {
        const auto at = (std::size_t) (step * kBands + b), group = (std::size_t) Grid::kGroup[(std::size_t) b];
        now.mid[group] += mm[at];
        now.side[group] += ss[at];
        now.wide += b >= Grid::kFirstWide ? mm[at] + ss[at] : 0.0;
    }
    return now;
}

void Field::noteGuard (const std::vector<unsigned char>& bands)
{
    guarded.assign ((std::size_t) grid.steps, 0);
    for (int t = 0; t < std::min (grid.steps, (int) bands.size()); ++t)
    {
        if (bands[(std::size_t) t] == 0)
            continue;
        const Moment now = moment (t);
        for (std::size_t g = 0; g < (std::size_t) kGroups; ++g)
            if ((bands[(std::size_t) t] >> g & 1) != 0 && now.heard (g))
                guarded[(std::size_t) t] |= (unsigned char) (1u << g);
    }
}

void Field::make (const FieldCells& cells, const Mixture& mixture)
{
    grid = cells.grid();
    const int n = cells.signals(), square = n * n, steps = grid.steps;
    const auto size = (std::size_t) (steps * kBands);
    for (auto* v : { &mm, &ss, &ms, &heardM, &heardS })
        v->resize (size);

    for (int b = 0; b < kBands; ++b)
    {
        // Products of the gains, once per band.
        std::array<double, FieldCells::kMaxSignals * FieldCells::kMaxSignals> gmm {}, gss {}, gms {};
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j)
            {
                const auto k = (std::size_t) (i * n + j);
                gmm[k] = mixture.mid[(std::size_t) i] * mixture.mid[(std::size_t) j];
                gss[k] = mixture.side[(std::size_t) i][(std::size_t) b] * mixture.side[(std::size_t) j][(std::size_t) b];
                gms[k] = mixture.mid[(std::size_t) i] * mixture.side[(std::size_t) j][(std::size_t) b];
            }
        for (int t = 0; t < steps; ++t)
        {
            const double* c = cells.cell (t, b);
            double a = 0.0, d = 0.0, x = 0.0, ha = 0.0, hd = 0.0;
            for (int k = 0; k < square; ++k)
            {
                const auto i = (std::size_t) k;
                a += gmm[i] * c[FieldCells::MidMid * square + k];
                d += gss[i] * c[FieldCells::SideSide * square + k];
                x += gms[i] * c[FieldCells::MidSide * square + k];
                ha += gmm[i] * c[FieldCells::HeardMid * square + k];
                hd += gss[i] * c[FieldCells::HeardSide * square + k];
            }
            const auto at = (std::size_t) (t * kBands + b);
            mm[at] = std::max (0.0, a);
            ss[at] = std::max (0.0, d);
            ms[at] = x;
            heardM[at] = std::max (0.0, ha);
            heardS[at] = std::max (0.0, hd);
        }
    }

    guarded.assign ((std::size_t) steps, 0);
    if (mixture.floor > -1.0)
    {
        // The guard: in every analysis band the side is lowered to what the floor allows (at most 24 dB, 12 dB in the bass), unless
        // it is 50 dB under the whole and more (44 dB: in full). In time as IntegrityStage: it hears powers smoothed over 50 ms, so that a
        // loud stroke in the centre covers what follows it, goes down in 20 ms and up in a quarter of a second.
        const double most = (1.0 - mixture.floor) / (1.0 + mixture.floor), dt = grid.stepSeconds();
        struct Glide
        {
            double left, mean; // of the distance from the target: at the end of a step, and on average during it
            Glide (double tau, double step) : left (std::exp (-step / tau)), mean (tau / step * (1.0 - left)) {}
        };
        const Glide power (0.050, dt), down (0.020, dt), up (0.250, dt);
        std::array<double, kGroups> held, tailM {}, tailS {};
        held.fill (1.0);
        for (int t = 0; t < steps; ++t)
        {
            const Moment now = moment (t);
            std::array<double, kGroups> mid {}, side {}; // as the guard hears them
            double whole = kTiny;
            for (std::size_t g = 0; g < (std::size_t) kGroups; ++g)
            {
                double m = 0.0, s = 0.0;
                for (std::size_t b = 0; b < (std::size_t) kBands; ++b)
                {
                    const double w = cells.guardHears (g, b);
                    m += w * mm[(std::size_t) (t * kBands) + b];
                    s += w * ss[(std::size_t) (t * kBands) + b];
                }
                mid[g] = m + power.mean * (tailM[g] - m);
                side[g] = s + power.mean * (tailS[g] - s);
                tailM[g] = m + power.left * (tailM[g] - m);
                tailS[g] = s + power.left * (tailS[g] - s);
                whole += mid[g] + side[g];
            }
            for (int b = 0; b < kBands;)
            {
                const int first = b;
                const auto group = (std::size_t) Grid::kGroup[(std::size_t) b];
                while (b < kBands && (std::size_t) Grid::kGroup[(std::size_t) b] == group)
                    ++b;
                const double m = mid[group], s = side[group], share = std::clamp ((s / whole - 1.0e-5) / 3.0e-5, 0.0, 1.0);
                const double target = s > most * m ? std::max (group == 0 ? 0.2512 : 0.0631, 1.0 - share * (1.0 - std::sqrt (most * m / s))) : 1.0;
                const Glide& way = target < held[group] ? down : up;
                const double gain = target + way.mean * (held[group] - target);
                held[group] = target + way.left * (held[group] - target);
                if (gain > 0.9999)
                    continue;
                if (gain < 0.8913 && now.heard (group))
                    guarded[(std::size_t) t] |= (unsigned char) (1u << group);
                for (int i = first; i < b; ++i)
                {
                    const auto at = (std::size_t) (t * kBands + i);
                    ss[at] *= gain * gain;
                    heardS[at] *= gain * gain;
                    ms[at] *= gain;
                }
            }
        }
    }

    attackMid = attackSide = 0.0;
    onsets = cells.attack.onsets;
    if (onsets > 0)
    {
        std::array<double, FieldCells::kMaxSignals> side {};
        for (int i = 0; i < n; ++i)
        {
            for (int b = Grid::kFirstWide; b < kBands; ++b)
                side[(std::size_t) i] += mixture.side[(std::size_t) i][(std::size_t) b];
            side[(std::size_t) i] /= kBands - Grid::kFirstWide;
        }
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j)
            {
                const auto p = (std::size_t) i, q = (std::size_t) j;
                attackMid += mixture.mid[p] * mixture.mid[q] * cells.attack.mm[p][q];
                attackSide += side[p] * side[q] * cells.attack.ss[p][q];
            }
    }
}

//==================================================================================================
double Reader::integrated (const Field& f, double* gateOut)
{
    // BS.1770: blocks of 400 ms, three quarters overlapped; absolute gate at -70 LUFS, relative gate 10 LU under what passes it.
    const int steps = f.grid.steps, length = std::min (4, std::max (1, steps));
    const int from = steps > length + kSettling ? kSettling : 0;
    std::vector<double> blocks;
    for (int t = from; t + length <= steps; ++t)
    {
        double e = 0.0;
        for (int i = t * kBands; i < (t + length) * kBands; ++i)
            e += f.heardM[(std::size_t) i] + f.heardS[(std::size_t) i];
        blocks.push_back (e / length);
    }
    constexpr double silence = 1.1724e-7; // -70 LUFS
    auto meanAbove = [&blocks] (double threshold) {
        double sum = 0.0;
        int n = 0;
        for (double e : blocks)
            if (e > threshold)
            {
                sum += e;
                ++n;
            }
        return n > 0 ? sum / n : 0.0;
    };
    const double relative = std::max (silence, 0.1 * meanAbove (silence));
    if (gateOut != nullptr)
        *gateOut = relative;
    return LoudnessMeter::lufs (meanAbove (relative));
}

Reader::Reader (Field inputField) : in (std::move (inputField))
{
    (void) integrated (in, &gate);
    const int steps = in.grid.steps;
    loud.assign ((std::size_t) steps, 0);
    sounding = loud;
    std::vector<double> energy ((std::size_t) steps, 0.0);
    for (int t = 0; t < steps; ++t)
        for (int b = 0; b < kBands; ++b)
            energy[(std::size_t) t] += in.heardM[(std::size_t) (t * kBands + b)] + in.heardS[(std::size_t) (t * kBands + b)];
    const int length = std::min (4, std::max (1, steps)), from = steps > length + kSettling ? kSettling : 0;
    for (int t = from; t + length <= steps; ++t)
    {
        double e = 0.0;
        for (int i = t; i < t + length; ++i)
            e += energy[(std::size_t) i];
        if (e / length > gate)
            std::fill (loud.begin() + t, loud.begin() + t + length, (char) 1);
    }
    for (int t = from; t < steps; ++t)
        sounding[(std::size_t) t] = energy[(std::size_t) t] > gate ? 1 : 0;

    const auto heard = average (in).heard;
    double sumWide = 0.0, sumAll = 0.0, most = 0.0;
    for (double h : heard)
        most = std::max (most, h);
    for (int b = 0; b < kBands; ++b)
    {
        const auto i = (std::size_t) b;
        const double w = heard[i] > 1.0e-6 * most && most > 0.0 ? std::pow (heard[i] / most, 0.3) : 0.0;
        wide[i] = b >= Grid::kFirstWide ? w : 0.0;
        all[i] = b >= 1 ? w : 0.0;
        sumWide += wide[i];
        sumAll += all[i];
    }
    for (auto& w : wide)
        w = sumWide > 0.0 ? w / sumWide : 0.0;
    for (auto& w : all)
        w = sumAll > 0.0 ? w / sumAll : 0.0;
}

Reader::Average Reader::average (const Field& f) const
{
    Average a;
    int n = 0;
    for (int t = 0; t < std::min (f.grid.steps, in.grid.steps); ++t)
    {
        if (loud[(std::size_t) t] == 0)
            continue;
        ++n;
        for (int b = 0; b < kBands; ++b)
        {
            const auto at = (std::size_t) (t * kBands + b), i = (std::size_t) b;
            a.mm[i] += f.mm[at];
            a.ss[i] += f.ss[at];
            a.ms[i] += f.ms[at];
            a.heard[i] += f.heardM[at] + f.heardS[at];
        }
    }
    for (auto* v : { &a.mm, &a.ss, &a.ms, &a.heard })
        for (double& x : *v)
            x /= std::max (1, n);
    return a;
}

Reading Reader::read (const Field& out, const Limits& limits) const
{
    Reading r;
    const auto& g = in.grid;
    const int steps = std::min (g.steps, out.grid.steps);
    if (steps <= 0)
        return r;
    r.loudness = integrated (out);

    // By band, over the loud moments.
    const Average before = average (in), after = average (out);
    const auto &im = before.mm, &is = before.ss, &ix = before.ms, &om = after.mm, &os = after.ss, &ox = after.ms;
    double angle = 0.0;
    for (int b = Grid::kFirstWide; b < kBands; ++b)
        angle += wide[(std::size_t) b] * std::atan2 (std::sqrt (os[(std::size_t) b]), std::sqrt (om[(std::size_t) b]) + 1.0e-12);
    r.widthDeg = angle * 180.0 / kPi;
    std::array<double, kGroups> gim {}, gis {}, gom {}, gos {};
    for (int b = 0; b < kBands; ++b)
    {
        const auto i = (std::size_t) b, k = (std::size_t) Grid::kGroup[i];
        gim[k] += im[i];
        gis[k] += is[i];
        gom[k] += om[i];
        gos[k] += os[i];
    }
    for (int k = 0; k < kGroups; ++k)
        r.sideDb[(std::size_t) k] = ratioDb (gos[(std::size_t) k], gom[(std::size_t) k]);
    // The bass does not get wider than it was; where there is none (25 dB under the whole) there is nothing to protect.
    double whole = kTiny;
    for (int k = 0; k < kGroups; ++k)
        whole += gim[(std::size_t) k] + gis[(std::size_t) k];
    r.bassOverDb = gim[0] + gis[0] > 0.00316 * whole ? r.sideDb[0] - std::max (limits.bassSideDb, ratioDb (gis[0], gim[0])) : -60.0;

    // Colour: how the spectrum of each channel, and of the fold-down, has changed, apart from the level.
    {
        struct Change
        {
            double weight, db;
        };
        std::vector<Change> channels, fold;
        double sumL = 0.0, sumR = 0.0;
        for (int b = 1; b < kBands; ++b)
        {
            const auto i = (std::size_t) b;
            if (all[i] <= 0.0)
                continue;
            const double inL = im[i] + is[i] + 2.0 * ix[i], inR = im[i] + is[i] - 2.0 * ix[i], outL = om[i] + os[i] + 2.0 * ox[i], outR = om[i] + os[i] - 2.0 * ox[i];
            const double loudest = std::max (inL, inR);
            auto change = [] (double after, double before) { return std::clamp (levelDb (after) - levelDb (before), -24.0, 24.0); };
            // A channel 20 dB under the other in a band is not heard there, and neither are its changes.
            if (inL > 0.01 * loudest)
                channels.push_back ({ all[i], change (outL, inL) });
            if (inR > 0.01 * loudest)
                channels.push_back ({ all[i], change (outR, inR) });
            if (im[i] > 0.001 * loudest)
                fold.push_back ({ all[i], change (om[i], im[i]) });
            const double k = after.heard[i] / std::max (kTiny, om[i] + os[i]); // the K-weighting of this band
            sumL += k * std::max (0.0, outL);
            sumR += k * std::max (0.0, outR);
        }
        auto deviation = [] (const std::vector<Change>& v) {
            double w = 0.0, mean = 0.0, square = 0.0;
            for (const auto& c : v)
            {
                w += c.weight;
                mean += c.weight * c.db;
            }
            if (w <= 0.0)
                return 0.0;
            mean /= w;
            for (const auto& c : v)
                square += c.weight * (c.db - mean) * (c.db - mean);
            return std::sqrt (square / w);
        };
        r.colourDb = deviation (channels);
        r.foldColourDb = deviation (fold);
        r.balanceDb = std::clamp (levelDb (sumL) - levelDb (sumR), -40.0, 40.0);
    }

    // The worst three seconds of the fold-down, the worst second of each band.
    auto prefix = [steps] (const std::vector<double>& v, int first, int last) {
        std::vector<double> sum ((std::size_t) steps + 1, 0.0);
        for (int t = 0; t < steps; ++t)
        {
            double x = 0.0;
            for (int b = first; b <= last; ++b)
                x += v[(std::size_t) (t * kBands + b)];
            sum[(std::size_t) t + 1] = sum[(std::size_t) t] + x;
        }
        return sum;
    };
    const auto inM = prefix (in.heardM, 0, kBands - 1), inS = prefix (in.heardS, 0, kBands - 1), outM = prefix (out.heardM, 0, kBands - 1), outS = prefix (out.heardS, 0, kBands - 1);
    auto over = [] (const std::vector<double>& sum, int t, int n) { return std::max (0.0, sum[(std::size_t) (t + n)] - sum[(std::size_t) t]); };
    {
        const int n = std::min (g.stepsIn (3.0), std::max (1, steps - kSettling)), from = std::min (kSettling, steps - n);
        r.foldLossDb = -60.0;
        r.widestDb = -60.0;
        r.narrowestDb = 30.0;
        for (int t = from; t + n <= steps; ++t)
        {
            const double im3 = over (inM, t, n), is3 = over (inS, t, n), om3 = over (outM, t, n), os3 = over (outS, t, n);
            if ((im3 + is3) / n <= gate)
                continue;
            r.foldLossDb = std::max (r.foldLossDb, gapDb (im3, is3) - gapDb (om3, os3));
            const double side = ratioDb (os3, om3);
            r.widestDb = std::max (r.widestDb, side);
            r.narrowestDb = std::min (r.narrowestDb, side);
            r.sideOverDb = std::max (r.sideOverDb, side - std::max (limits.sideDb, ratioDb (is3, im3)));
        }
        if (r.foldLossDb <= -60.0)
            r.foldLossDb = r.sideOverDb = 0.0; // nothing loud enough to judge
        r.narrowestDb = std::min (r.narrowestDb, r.widestDb);
        r.foldGapDb = gapDb (over (outM, from, steps - from), over (outS, from, steps - from));
    }
    {
        const int n = std::min (g.stepsIn (1.0), std::max (1, steps - kSettling)), from = std::min (kSettling, steps - n);
        const auto wholeM = prefix (in.mm, Grid::kFirstWide, kBands - 1), wholeS = prefix (in.ss, Grid::kFirstWide, kBands - 1);
        std::vector<char> low ((std::size_t) steps, 0), negative = low;
        for (int first = Grid::kFirstWide; first < kBands;)
        {
            const int group = Grid::kGroup[(std::size_t) first];
            int last = first;
            while (last + 1 < kBands && Grid::kGroup[(std::size_t) (last + 1)] == group)
                ++last;
            const auto a = prefix (in.mm, first, last), b = prefix (in.ss, first, last), c = prefix (in.ms, first, last);
            const auto d = prefix (out.mm, first, last), e = prefix (out.ss, first, last), f = prefix (out.ms, first, last);
            for (int t = from; t + n <= steps; ++t)
            {
                if ((over (inM, t, n) + over (inS, t, n)) / n <= gate)
                    continue;
                const double power = over (a, t, n) + over (b, t, n);
                if (power < 0.00316 * (over (wholeM, t, n) + over (wholeS, t, n))) // 25 dB under the whole: not heard
                    continue;
                const auto i = (std::size_t) t, k = (std::size_t) (t + n);
                const double was = correlationOf (over (a, t, n), over (b, t, n), c[k] - c[i]), is1 = correlationOf (over (d, t, n), over (e, t, n), f[k] - f[i]);
                if (is1 < r.lowestCorrelation)
                {
                    r.lowestCorrelation = is1;
                    r.lowestBand = group;
                }
                // The lowest second of a few dozen is a matter of chance: under the limit one in twenty may be, a moment that came in
                // under it may lose a little, and none falls apart.
                if (is1 < std::min (limits.correlation, was - 0.02))
                    low[i] = 1;
                if (is1 < -0.2)
                    negative[i] = 1;
                r.correlationShort = std::max (r.correlationShort, std::min (limits.correlation - 0.4, was - 0.15) - is1);
            }
            first = last + 1;
        }
        int seconds = 0, under = 0, against = 0;
        for (int t = from; t + n <= steps; ++t)
            if ((over (inM, t, n) + over (inS, t, n)) / n > gate)
            {
                ++seconds;
                under += low[(std::size_t) t];
                against += negative[(std::size_t) t];
            }
        r.lowShare = seconds > 0 ? (double) under / seconds : 0.0;
        r.negativeShare = seconds > 0 ? (double) against / seconds : 0.0;
    }
    int moments = 0, held = 0, taken = 0;
    for (int t = 0; t < steps; ++t)
        if (sounding[(std::size_t) t] != 0) // what the guard does between the notes is not heard
        {
            ++moments;
            const unsigned bands = out.guarded.empty() ? 0u : out.guarded[(std::size_t) t];
            if (bands == 0)
                continue;
            ++held;
            const Field::Moment had = in.moment (t), has = out.moment (t);
            bool less = false;
            for (std::size_t k = 1; k < (std::size_t) kGroups; ++k)
                less = less || ((bands >> k & 1) != 0 && has.side[k] < 0.708 * had.side[k]);
            taken += less ? 1 : 0;
        }
    r.guardShare = moments > 0 ? (double) held / moments : 0.0;
    r.takenShare = moments > 0 ? (double) taken / moments : 0.0;
    findCentre (out, r.centreDb, r.centreShare);
    r.attackDb = out.onsets > 0 ? ratioDb (out.attackSide, out.attackMid) : -60.0;
    return r;
}

/** The centre of the image. Where one source alone sounds (both channels coherent), their ratio tells where it is; what sits in
    the middle of a mix (voice, bass, snare) always gives the same answer and piles up in one place, while a louder instrument on one
    side, which moves the balance of the whole, does not move that place. */
void Reader::findCentre (const Field& f, double& db, double& share) const
{
    constexpr int kPlaces = 97; // -12 .. +12 dB in quarters
    std::array<double, kPlaces + 2> pile {};
    double whole = 0.0;
    for (int t = 0; t < std::min (f.grid.steps, in.grid.steps); ++t)
    {
        if (loud[(std::size_t) t] == 0)
            continue;
        for (int b = Grid::kFirstWide; b < kBands; ++b)
        {
            const auto at = (std::size_t) (t * kBands + b);
            const double total = f.mm[at] + f.ss[at], heard = f.heardM[at] + f.heardS[at];
            if (heard <= 1.0e-10)
                continue;
            const double weight = std::pow (heard, 0.3), ll = 0.5 * total + f.ms[at], rr = 0.5 * total - f.ms[at], lr = 0.5 * (f.mm[at] - f.ss[at]);
            whole += weight;
            if (! (ll > 0.0 && rr > 0.0) || lr <= 0.0 || lr * lr < 0.9 * ll * rr) // one channel alone: panned, wherever the centre is
                continue;
            const double place = (10.0 * std::log10 (ll / rr) + 12.0) * 4.0 + 1.0;
            if (! (place > 0.0 && place < kPlaces + 1.0))
                continue;
            const int k = (int) place;
            pile[(std::size_t) k] += weight * (1.0 - (place - k));
            pile[(std::size_t) k + 1] += weight * (place - k);
        }
    }
    db = share = 0.0;
    if (whole <= 0.0)
        return;
    // The highest place counting its neighbours (within 0.75 dB), then its centre of gravity.
    double most = 0.0;
    int top = -1;
    for (int k = 3; k < kPlaces - 2; ++k)
    {
        double sum = 0.0;
        for (int i = -3; i <= 3; ++i)
            sum += pile[(std::size_t) (k + i)];
        if (sum > most)
        {
            most = sum;
            top = k;
        }
    }
    if (top < 0)
        return;
    double centre = 0.0;
    for (int i = -3; i <= 3; ++i)
        centre += pile[(std::size_t) (top + i)] * (top + i);
    db = (centre / most - 1.0) / 4.0 - 12.0;
    share = most / whole;
}

Excess Reader::excess (const Reading& r, const Limits& limits) noexcept
{
    Excess e;
    e.fill (-1.0e6);
    auto at = [&e] (Bound b) -> double& { return e[(std::size_t) b]; };
    at (Bound::Fold) = r.foldLossDb - limits.foldLossDb;
    at (Bound::Side) = r.sideOverDb / 2.0;
    at (Bound::Correlation) = std::max ({ r.correlationShort / 0.15, (r.lowShare - 0.05) / 0.05, (r.guardShare - limits.guardShare) / 0.1 });
    at (Bound::Bass) = (r.bassOverDb - 1.0) / 2.0; // 1 dB: a crossover is not a wall
    at (Bound::Attack) = (r.attackDb - limits.attackDb) / 2.0;
    at (Bound::Colour) = r.colourDb - limits.colourDb;
    at (Bound::FoldColour) = r.foldColourDb - limits.foldColourDb;
    return e;
}

double Reader::worst (const Excess& e, Bound& which) noexcept
{
    std::size_t most = 0;
    for (std::size_t i = 1; i < e.size(); ++i)
        if (e[i] > e[most])
            most = i;
    which = (Bound) most;
    return e[most];
}

} // namespace zygote::stereo::assistant
