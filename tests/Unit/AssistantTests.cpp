// The assistant (docs/dsp/assistant.md): statistics, trials with the real engine, search, taste, recorder, watch.
#include "DSP/Analysis/Loudness.h"
#include "DSP/Assistant/Planner.h"
#include "DSP/Assistant/Watch.h"
#include "Support/AllocationCounter.h"
#include "Support/Signals.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <thread>

using namespace zygote;
using namespace zygote::stereo;
using namespace zygote::stereo::assistant;
using Catch::Matchers::WithinAbs;

namespace
{
struct Sound
{
    double fs = 48000.0;
    std::vector<float> l, r;
    [[nodiscard]] Clip clip() const { return { fs, l.data(), r.data(), (int) l.size() }; }
};

/** A sung line: notes of about half a second with vibrato, consonants and short pauses. */
Sound voice (double seconds, double fs = 48000.0)
{
    Sound s { fs, {}, {} };
    const int n = (int) (seconds * fs);
    s.l.resize ((size_t) n);
    const auto hiss = test::noise (n, 7, 1.0f);
    double phase = 0.0;
    for (int i = 0; i < n; ++i)
    {
        const double t = i / fs, note = std::floor (t / 0.55), inNote = t - 0.55 * note;
        const double hz = 220.0 * std::pow (2.0, (double) (((int) note * 5) % 12) / 12.0) * (1.0 + 0.012 * std::sin (kTwoPi * 5.6 * t));
        phase += kTwoPi * hz / fs;
        const double level = inNote < 0.05 ? 0.0 : std::min (1.0, (inNote - 0.05) / 0.03) * std::min (1.0, std::max (0.0, 0.52 - inNote) / 0.05);
        double x = 0.0;
        for (int k = 1; k <= 14; ++k)
            x += std::sin (k * phase) / (k * (1.0 + 0.02 * k * k));
        const double consonant = inNote < 0.05 ? 0.05 * hiss[(size_t) i] : 0.0;
        s.l[(size_t) i] = (float) (0.22 * level * x + consonant);
    }
    s.r = s.l;
    return s;
}

/** Low, bright and short: a drum pattern. */
Sound drums (double seconds, bool wide, double fs = 48000.0)
{
    Sound s { fs, {}, {} };
    const int n = (int) (seconds * fs);
    s.l.resize ((size_t) n);
    s.r.resize ((size_t) n);
    const auto a = test::noise (n, 21, 1.0f), b = test::noise (n, 22, 1.0f);
    for (int i = 0; i < n; ++i)
    {
        const double t = i / fs, kick = std::fmod (t, 0.5), hat = std::fmod (t, 0.25), snare = std::fmod (t + 0.25, 0.5);
        const double low = 0.5 * std::sin (kTwoPi * (50.0 * kick + 2.0 * (1.0 - std::exp (-kick * 40.0)))) * std::exp (-kick * 18.0);
        const double body = 0.16 * std::exp (-snare * 22.0), top = 0.10 * std::exp (-hat * 45.0);
        const double centre = low + body * a[(size_t) i], side = (wide ? 0.4 : 0.0) * top * b[(size_t) i];
        s.l[(size_t) i] = (float) (centre + top * a[(size_t) i] + side);
        s.r[(size_t) i] = (float) (centre + top * a[(size_t) i] - side);
    }
    return s;
}

/** Centre (voice and bass), an instrument at one side, wide ambience. */
Sound mix (double seconds, double ambience = 0.05, double fs = 48000.0)
{
    Sound s = voice (seconds, fs);
    const int n = (int) s.l.size();
    const auto a = test::noise (n, 31, 1.0f), b = test::noise (n, 32, 1.0f);
    double la = 0.0, lb = 0.0;
    for (int i = 0; i < n; ++i)
    {
        const double t = i / fs, bass = 0.16 * std::sin (kTwoPi * 55.0 * t), guitar = 0.05 * std::sin (kTwoPi * 659.0 * t) * (0.6 + 0.4 * std::sin (kTwoPi * 1.3 * t));
        la += 0.25 * (a[(size_t) i] - la);
        lb += 0.25 * (b[(size_t) i] - lb);
        const double centre = s.l[(size_t) i] + bass;
        s.l[(size_t) i] = (float) (centre + guitar + ambience * la);
        s.r[(size_t) i] = (float) (centre + 0.3 * guitar + ambience * lb);
    }
    return s;
}

Executor threads (int count)
{
    return [count] (int n, const std::function<void (int)>& job) {
        std::atomic<int> next { 0 };
        std::vector<std::thread> pool;
        for (int t = 0; t < count; ++t)
            pool.emplace_back ([&] {
                for (int i = next++; i < n; i = next++)
                    job (i);
            });
        for (auto& t : pool)
            t.join();
    };
}

Planner::Request requestFor (const Sound& s, Goal goal, Source source)
{
    Planner::Request r;
    r.clip = s.clip();
    r.goal = goal;
    r.source = source;
    r.executor = threads (4);
    return r;
}

/** Everything a proposal promises, measured again from the audio it makes. */
Reading readAgain (const Sound& s, const Proposal& p, const Limits& limits)
{
    return Planner::elsewhere (s.clip(), p.settings, limits, threads (4));
}
} // namespace

//==================================================================================================
TEST_CASE ("The statistics of the assistant are those of the signal", "[assistant]")
{
    for (double fs : { 44100.0, 48000.0, 96000.0 })
    {
        const Sound s = mix (6.0, 0.05, fs);
        const Grid grid = Grid::of (fs, (int) s.l.size());
        INFO (fs << " Hz, window " << grid.size << ", " << grid.steps << " steps");
        REQUIRE_THAT (grid.stepSeconds(), WithinAbs (0.1, 0.015));
        Trial trial (s.clip(), grid, {}, oneAfterTheOther(), nullptr);
        FieldCells cells;
        REQUIRE (trial.run ({ StereoParameters() }, false, 0.0, cells));
        Field f;
        f.make (cells, Mixture::only (0));

        // Powers of mid and side, and their product, against the samples.
        double mm = 0.0, ss = 0.0, ms = 0.0;
        for (std::size_t i = 0; i < f.mm.size(); ++i)
        {
            mm += f.mm[i] / grid.steps;
            ss += f.ss[i] / grid.steps;
            ms += f.ms[i] / grid.steps;
        }
        double m2 = 0.0, s2 = 0.0, x2 = 0.0;
        const int n = grid.steps * grid.framesPerStep * grid.hop;
        for (int i = grid.hop / 2; i < grid.hop / 2 + n; ++i)
        {
            const double m = ((double) s.l[(size_t) i] + s.r[(size_t) i]) * kSqrtHalf, d = ((double) s.l[(size_t) i] - s.r[(size_t) i]) * kSqrtHalf;
            m2 += m * m / n;
            s2 += d * d / n;
            x2 += m * d / n;
        }
        REQUIRE_THAT (powerToDb (mm), WithinAbs (powerToDb (m2), 0.05));
        REQUIRE_THAT (powerToDb (ss), WithinAbs (powerToDb (s2), 0.05));
        REQUIRE_THAT (ms / std::sqrt (mm * ss), WithinAbs (x2 / std::sqrt (m2 * s2), 0.02));

        // Loudness of the stereo signal and of its fold-down, against the BS.1770 meter.
        LoudnessMeter meter, left, right;
        for (auto* m : { &meter, &left, &right })
            m->prepare (fs);
        for (std::size_t i = 0; i < s.l.size(); ++i)
        {
            meter.push (s.l[i], s.r[i]);
            left.push (s.l[i], 0.0);
            right.push (0.0, s.r[i]);
        }
        const Reader reader (f);
        const Reading r = reader.read (reader.input(), Limits());
        REQUIRE_THAT (r.loudness, WithinAbs ((double) meter.get().integrated, 0.15));
        REQUIRE_THAT (r.foldGapDb, WithinAbs ((double) (meter.get().monoIntegrated - meter.get().integrated), 0.1));
        // Against itself nothing is lost, nothing is coloured.
        REQUIRE_THAT (r.foldLossDb, WithinAbs (0.0, 1.0e-9));
        REQUIRE_THAT (r.colourDb, WithinAbs (0.0, 1.0e-9));
        REQUIRE_THAT (r.balanceDb, WithinAbs ((double) (left.get().integrated - right.get().integrated), 0.1));
        REQUIRE_THAT (r.centreDb, WithinAbs (0.0, 0.3)); // the instrument at one side does not move the centre
    }
}

TEST_CASE ("A mixture on paper is the mixture in the engine", "[assistant]")
{
    // Three amounts at once, all different from those the ingredients were measured with.
    const Sound s = voice (8.0);
    const Grid grid = Grid::of (s.fs, (int) s.l.size());
    const Facts facts = listenTo (s.clip(), StereoParameters());
    REQUIRE (facts.onsets.size() > 6);
    Trial trial (s.clip(), grid, facts.onsets, threads (4), nullptr);
    StereoParameters base, spectral, doubles, depth, together;
    spectral.widthMode = WidthMode::Spectral;
    spectral.width = 2.0;
    doubles.vocalOn = true;
    doubles.vocalMix = 1.0;
    depth.shaperOn = true;
    depth.depth = 1.0;
    together = spectral;
    together.width = 1.37;
    together.vocalOn = true;
    together.vocalMix = 0.42;
    together.shaperOn = true;
    together.depth = 0.61;
    FieldCells parts, whole;
    REQUIRE (trial.run ({ base, spectral, doubles, depth }, true, 1.5, parts));
    REQUIRE (trial.run ({ together }, false, 1.5, whole));
    Mixture m = Mixture::only (0);
    m.side[1].fill (0.37);
    m.side[2].fill (0.42);
    m.side[3].fill (0.61);
    m.mid[2] = 0.42;
    Field in, said, done;
    in.make (parts, Mixture::only (0));
    said.make (parts, m);
    done.make (whole, Mixture::only (0));
    const Reader reader (in);
    const Reading a = reader.read (said, Limits()), b = reader.read (done, Limits());
    REQUIRE_THAT (a.widthDeg, WithinAbs (b.widthDeg, 0.01));
    REQUIRE_THAT (a.loudness, WithinAbs (b.loudness, 0.01));
    REQUIRE_THAT (a.foldLossDb, WithinAbs (b.foldLossDb, 0.01));
    REQUIRE_THAT (a.colourDb, WithinAbs (b.colourDb, 0.01));
    REQUIRE_THAT (a.attackDb, WithinAbs (b.attackDb, 0.3)); // each onset weighs by its own power, which the doubles change
    REQUIRE_THAT (a.lowestCorrelation, WithinAbs (b.lowestCorrelation, 0.01));
    for (std::size_t g = 1; g < kAnalysisBands; ++g)
        REQUIRE_THAT (a.sideDb[g], WithinAbs (b.sideDb[g], 0.02));
}

TEST_CASE ("The same recording gives the same proposals, on one thread or on many", "[assistant]")
{
    Sound s = mix (30.0); // several stretches, which finish in any order
    const Sound beat = drums (30.0, true);
    for (std::size_t i = 0; i < s.l.size(); ++i)
    {
        s.l[i] = 0.6f * (s.l[i] + beat.l[i]);
        s.r[i] = 0.6f * (s.r[i] + beat.r[i]);
    }
    std::array<Proposal, 3> p;
    int k = 0;
    for (const Executor& e : { oneAfterTheOther(), threads (3), threads (7) })
    {
        auto r = requestFor (s, Goal::Wider, Source::Mix);
        r.executor = e;
        Planner planner;
        REQUIRE (planner.prepare (r));
        REQUIRE (planner.tryOut ({ 0.6, 0.7 }, p[(size_t) k++]));
    }
    REQUIRE (p[0].settings == p[1].settings);
    REQUIRE (p[0].settings == p[2].settings);
    for (const auto* q : { &p[1], &p[2] })
    {
        REQUIRE (p[0].reading.widthDeg == q->reading.widthDeg);
        REQUIRE (p[0].reading.loudness == q->reading.loudness);
        REQUIRE (p[0].reading.attackDb == q->reading.attackDb);
        REQUIRE (p[0].reading.truePeakDb == q->reading.truePeakDb);
        REQUIRE (p[0].reading.guardShare == q->reading.guardShare);
        REQUIRE (p[0].predictedWidthDeg == q->predictedWidthDeg);
    }
    // The statistics themselves, to the last bit, in ten races.
    const Facts facts = listenTo (s.clip(), StereoParameters());
    REQUIRE (facts.onsets.size() > 40);
    const Grid grid = Grid::of (s.fs, (int) s.l.size());
    FieldCells reference;
    REQUIRE (Trial (s.clip(), grid, facts.onsets, oneAfterTheOther(), nullptr).run ({ StereoParameters() }, false, 1.5, reference));
    for (int race = 0; race < 10; ++race)
    {
        // The stretches one after the other, but in a different order every time.
        const Executor shuffled = [race] (int n, const std::function<void (int)>& job) {
            for (int i = 0; i < n; ++i)
                job ((i * (race % 2 == 0 ? 1 : n - 1) + race) % n);
        };
        FieldCells cells;
        REQUIRE (Trial (s.clip(), grid, facts.onsets, shuffled, nullptr).run ({ StereoParameters() }, false, 1.5, cells));
        REQUIRE (cells.attack.mm == reference.attack.mm);
        REQUIRE (cells.attack.ss == reference.attack.ss);
        REQUIRE (cells.attack.ms == reference.attack.ms);
        REQUIRE (cells.attack.onsets == reference.attack.onsets);
    }
}

TEST_CASE ("Wider: every proposal keeps its limits and its loudness, and does what the paper said", "[assistant]")
{
    struct Case
    {
        const char* name;
        Sound sound;
        Source source;
    };
    const Case cases[] = { { "voice", voice (12.0), Source::Voice }, { "instrument", voice (12.0), Source::Instrument }, { "drums, mono", drums (12.0, false), Source::Drums },
                           { "drums, stereo", drums (12.0, true), Source::Drums }, { "mix", mix (12.0), Source::Mix }, { "stereo voice", mix (12.0, 0.02), Source::Voice } };
    for (const auto& c : cases)
    {
        Planner planner;
        REQUIRE (planner.prepare (requestFor (c.sound, Goal::Wider, c.source)));
        INFO (c.name);
        REQUIRE_FALSE (planner.nothingToDo());
        double last = planner.original().widthDeg;
        for (const Point point : { Point { 0.3, 0.0 }, Point { 0.7, 0.0 }, Point { 1.0, 0.0 }, Point { 0.6, 0.5 }, Point { 1.0, 1.0 } })
        {
            Proposal p;
            REQUIRE (planner.tryOut (point, p));
            INFO ("point " << point.amount << ", " << point.character << ": width " << p.reading.widthDeg << ", loss " << p.reading.foldLossDb);
            REQUIRE (p.within);
            REQUIRE_THAT (p.reading.widthDeg, WithinAbs (p.predictedWidthDeg, 0.4));
            REQUIRE_THAT (p.reading.loudness, WithinAbs (planner.before().loudness, 0.08));
            REQUIRE (p.reading.widthDeg > planner.original().widthDeg - 0.1);
            // Nothing that adds latency, and exactly what was measured: the settings are already on the steps of the controls.
            REQUIRE_FALSE ((p.settings.linearPhase || p.settings.centreOn || p.settings.limiterOn));
            REQUIRE (Planner::rounded (p.settings) == p.settings);
            if (point.character == 0.5)
            {
                const Reading again = readAgain (c.sound, p, planner.limits());
                REQUIRE_THAT (again.widthDeg, WithinAbs (p.reading.widthDeg, 1.0e-6));
                REQUIRE_THAT (again.foldLossDb, WithinAbs (p.reading.foldLossDb, 1.0e-6));
                REQUIRE_THAT (again.loudness, WithinAbs (p.reading.loudness, 0.02));
            }
            if (point.character == 0.0)
            {
                REQUIRE (p.reading.widthDeg > last - 0.05); // further on the map is wider
                last = p.reading.widthDeg;
            }
        }
    }
}

TEST_CASE ("The present settings are the reference for the loudness and are measured too", "[assistant]")
{
    const Sound s = voice (11.0);
    auto r = requestFor (s, Goal::Wider, Source::Voice);
    r.present.outputGainDb = -4.0;
    r.present.widthMode = WidthMode::Decorrelate;
    r.present.width = 1.5;
    r.present.inputGainDb = 2.0;
    r.present.quality = Quality::Eco;
    r.present.monitor = Monitor::Mono; // only listening: not part of what is measured
    Planner planner;
    REQUIRE (planner.prepare (r));
    REQUIRE_THAT (planner.before().loudness, WithinAbs (planner.original().loudness - 4.0, 0.7));
    REQUIRE (planner.before().widthDeg > 5.0);
    Proposal p;
    REQUIRE (planner.tryOut ({ 0.5, 0.0 }, p));
    REQUIRE_THAT (p.reading.loudness, WithinAbs (planner.before().loudness, 0.08));
    REQUIRE (p.settings.inputGainDb == 2.0);
    REQUIRE (p.settings.quality == Quality::Eco);
    REQUIRE (p.settings.monitor == Monitor::Mono);
}

TEST_CASE ("More solid: narrower at the widest moments, never collapsed; a mono sound has nothing to gain", "[assistant]")
{
    const Sound s = mix (12.0, 0.35);
    Planner planner;
    REQUIRE (planner.prepare (requestFor (s, Goal::Solid, Source::Mix)));
    REQUIRE_FALSE (planner.nothingToDo());
    for (const Point point : { Point { 0.5, 0.0 }, Point { 1.0, 0.0 }, Point { 1.0, 1.0 } })
    {
        Proposal p;
        REQUIRE (planner.tryOut (point, p));
        INFO ("point " << point.amount << ", " << point.character << ": widest " << p.reading.widestDb << " from " << planner.original().widestDb);
        REQUIRE (p.reading.foldLossDb < 0.05);
        REQUIRE (p.reading.widestDb < planner.original().widestDb + 0.05);
        REQUIRE (p.reading.widthDeg > 0.35 * planner.original().widthDeg);
        REQUIRE_THAT (p.reading.loudness, WithinAbs (planner.before().loudness, 0.08));
    }
    const Sound mono = voice (11.0);
    Planner other;
    REQUIRE (other.prepare (requestFor (mono, Goal::Solid, Source::Voice)));
    REQUIRE (other.nothingToDo());
}

TEST_CASE ("Repair finds what is wrong and nothing else", "[assistant]")
{
    const Sound healthy = mix (12.0);
    {
        Planner planner;
        REQUIRE (planner.prepare (requestFor (healthy, Goal::Repair, Source::Mix)));
        REQUIRE (planner.nothingToDo());
    }
    auto repaired = [] (const Sound& s, Planner& planner) {
        Proposal p;
        REQUIRE (planner.prepare (requestFor (s, Goal::Repair, Source::Mix)));
        REQUIRE_FALSE (planner.nothingToDo());
        REQUIRE (planner.tryOut ({ 0.8, 0.5 }, p));
        REQUIRE_THAT (p.reading.loudness, WithinAbs (planner.before().loudness, 0.08));
        return p;
    };
    {
        Sound s = healthy;
        for (auto& x : s.r)
            x = -x;
        Planner planner;
        const Proposal p = repaired (s, planner);
        REQUIRE (p.repaired[0].fault == Fault::Polarity);
        REQUIRE (p.settings.polarity == PolarityMode::InvertRight);
        REQUIRE (p.reading.foldGapDb > -1.0);
        REQUIRE (planner.original().foldGapDb < -6.0);
    }
    {
        Sound s = healthy;
        for (auto& x : s.r)
            x *= 0.6309573f; // 4 dB down
        Planner planner;
        const Proposal p = repaired (s, planner);
        REQUIRE (p.repaired[0].fault == Fault::Balance);
        REQUIRE_THAT (p.repaired[0].before, WithinAbs (4.0, 0.3));
        REQUIRE_THAT (p.reading.centreDb, WithinAbs (0.0, 0.3));
    }
    {
        Sound s = healthy;
        s.r.insert (s.r.begin(), 30, 0.0f); // 0.6 ms late
        s.r.resize (s.l.size());
        Planner planner;
        const Proposal p = repaired (s, planner);
        REQUIRE (p.repaired[0].fault == Fault::Phase);
        REQUIRE (p.settings.phaseAlign);
        REQUIRE (p.reading.foldGapDb > planner.original().foldGapDb + 0.7);
    }
    {
        // The bass upside down on one side: a plain cut would delete it.
        Sound s = healthy;
        for (std::size_t i = 0; i < s.r.size(); ++i)
            s.r[i] -= (float) (2.0 * 0.16 * std::sin (kTwoPi * 55.0 * (double) i / s.fs));
        Planner planner;
        const Proposal p = repaired (s, planner);
        REQUIRE (p.repaired[0].fault == Fault::BassSide);
        REQUIRE (p.settings.monoMode == BassMonoMode::Fold);
        REQUIRE (p.reading.sideDb[0] < -12.0);
    }
    {
        // Everything but the bass upside down: whatever it takes, the bass must not be lost on the way.
        Sound s = healthy;
        for (std::size_t i = 0; i < s.r.size(); ++i)
            s.r[i] = -s.r[i] + (float) (2.0 * 0.16 * std::sin (kTwoPi * 55.0 * (double) i / s.fs));
        Planner planner;
        const Proposal p = repaired (s, planner);
        REQUIRE (p.reading.sideDb[0] < -12.0);
        const double had = planner.original().loudness + planner.original().foldGapDb, has = p.reading.loudness + p.reading.foldGapDb;
        REQUIRE (has > had + 3.0); // of the mono fold-down
        REQUIRE (p.reading.foldGapDb > -1.5);
    }
}

TEST_CASE ("Repair says what each proposal does, not what it could do", "[assistant]")
{
    const Sound healthy = mix (12.0);
    {
        Sound s = healthy;
        for (auto& x : s.r)
            x *= 0.6309573f; // 4 dB down
        Planner planner;
        REQUIRE (planner.prepare (requestFor (s, Goal::Repair, Source::Mix)));
        REQUIRE_FALSE (planner.oneWay());
        Proposal part, all;
        REQUIRE (planner.tryOut ({ 0.3, 0.5 }, part));
        REQUIRE (planner.tryOut ({ 0.8, 0.5 }, all));
        REQUIRE (part.repaired[0].fault == Fault::Balance);
        REQUIRE_THAT (part.repaired[0].after, WithinAbs (part.reading.centreDb, 1.0e-9));
        REQUIRE_THAT (part.repaired[0].after, WithinAbs (1.6, 0.4));
        REQUIRE_THAT (all.repaired[0].after, WithinAbs (0.0, 0.3));
        REQUIRE (part.within);
        REQUIRE (all.within);
    }
    {
        // A channel upside down is turned or it is not: there is one proposal to make.
        Sound s = healthy;
        for (auto& x : s.r)
            x = -x;
        Planner planner;
        REQUIRE (planner.prepare (requestFor (s, Goal::Repair, Source::Mix)));
        REQUIRE (planner.oneWay());
        Proposal p;
        REQUIRE (planner.tryOut ({ 0.8, 0.5 }, p));
        REQUIRE_THAT (p.repaired[0].after, WithinAbs (p.reading.foldGapDb, 1.0e-9));
    }
    {
        // A band against itself for two fifths of the time: there the guard is the cure, however long it works.
        Sound s = healthy;
        const int n = (int) s.l.size();
        const auto noise = test::noise (n, 71, 1.0f);
        SvfCoefficients low, high;
        high.set (1700.0, kButterworthQ, s.fs);
        low.set (3500.0, kButterworthQ, s.fs);
        std::array<PairSvf, 4> filter;
        for (int i = 0; i < n; ++i)
        {
            Pair x (noise[(size_t) i], 0.0);
            x = filter[0].process (x, high).hp;
            x = filter[1].process (x, high).hp;
            x = filter[2].process (x, low).lp;
            x = filter[3].process (x, low).lp;
            const float side = std::fmod (i / s.fs, 2.5) < 1.0 ? 0.35f * (float) x.first() : 0.0f;
            s.l[(size_t) i] += side;
            s.r[(size_t) i] -= side;
        }
        Planner planner;
        REQUIRE (planner.prepare (requestFor (s, Goal::Repair, Source::Mix)));
        REQUIRE_FALSE (planner.nothingToDo());
        Proposal p;
        REQUIRE (planner.tryOut ({ 0.8, 0.5 }, p));
        INFO ("guard " << p.reading.guardShare << ", correlation " << planner.original().lowestCorrelation << " > " << p.reading.lowestCorrelation);
        REQUIRE (std::any_of (p.repaired.begin(), p.repaired.end(), [] (const Finding& f) { return f.fault == Fault::Unstable; }));
        REQUIRE (p.reading.guardShare > planner.limits().guardShare);
        REQUIRE (p.reading.lowestCorrelation > planner.original().lowestCorrelation + 0.1);
        REQUIRE (p.within);
    }
}

TEST_CASE ("Like another recording: the width of every band moves towards it, within the limits", "[assistant]")
{
    const Sound wide = mix (12.0, 0.30), narrow = mix (12.0, 0.04);
    const SideProfile target = Planner::profileOf (narrow.clip(), threads (4), nullptr);
    REQUIRE (target.valid);
    auto r = requestFor (wide, Goal::Reference, Source::Mix);
    r.reference = target;
    Planner planner;
    REQUIRE (planner.prepare (r));
    Proposal half, whole;
    REQUIRE (planner.tryOut ({ 0.5, 1.0 }, half));
    REQUIRE (planner.tryOut ({ 1.0, 1.0 }, whole));
    REQUIRE (half.reading.widthDeg < planner.original().widthDeg);
    REQUIRE (whole.reading.widthDeg < half.reading.widthDeg);
    Reading goal;
    (void) Planner::elsewhere (narrow.clip(), StereoParameters(), Limits(), threads (4), &goal);
    double far = 0.0, near = 0.0;
    for (std::size_t g = 1; g < kAnalysisBands; ++g)
    {
        far += std::abs (planner.original().sideDb[g] - goal.sideDb[g]);
        near += std::abs (whole.reading.sideDb[g] - goal.sideDb[g]);
    }
    INFO ("distance from the other recording, dB over five bands: " << far << " before, " << near << " after");
    REQUIRE (far > 10.0);
    REQUIRE (near < 0.3 * far);
    REQUIRE (half.within);
    REQUIRE (whole.within);
    // The other way round the limits come first.
    auto back = requestFor (narrow, Goal::Reference, Source::Mix);
    back.reference = Planner::profileOf (wide.clip(), threads (4), nullptr);
    Planner widening;
    REQUIRE (widening.prepare (back));
    Proposal p;
    REQUIRE (widening.tryOut ({ 1.0, 0.0 }, p));
    REQUIRE (p.within);
    REQUIRE (p.reading.widthDeg > widening.original().widthDeg);
}

TEST_CASE ("Like another recording: what a known setting has made is found again", "[assistant]")
{
    // A voice over a little noise, with side in the low middle, quiet four tenths of the time.
    Sound s = voice (15.0);
    const int n = (int) s.l.size();
    const auto a = test::noise (n, 61, 1.0f), b = test::noise (n, 62, 0.05f);
    SvfCoefficients split;
    split.set (900.0, kButterworthQ, s.fs);
    std::array<PairSvf, 2> filter;
    for (int i = 0; i < n; ++i)
    {
        Pair x (a[(size_t) i], 0.0);
        for (auto& f : filter)
            x = f.process (x, split).lp;
        const double side = 0.5 * x.first(), mid = b[(size_t) i], level = std::fmod (i / s.fs, 2.5) > 1.5 ? 0.05 : 1.0;
        s.l[(size_t) i] = (float) (level * (s.l[(size_t) i] + mid + side));
        s.r[(size_t) i] = (float) (level * (s.r[(size_t) i] + mid - side));
    }
    // The decorrelated copy at full amount: what Spectral at 200 % adds.
    Sound full = s;
    {
        StereoEngine engine;
        StereoParameters p;
        p.widthMode = WidthMode::Spectral;
        p.width = 2.0;
        p.decorrelationGuard = 0.5;
        engine.setParameters (p);
        engine.prepare (s.fs, 480);
        REQUIRE (engine.latencyFor (p) == 0);
        for (int i = 0; i + 480 <= n; i += 480)
            engine.process (full.l.data() + i, full.r.data() + i, 480);
    }
    /** The recording with its own side and the copy in these amounts. */
    auto made = [&] (float own, float copy) {
        Sound t = s;
        for (std::size_t i = 0; i < t.l.size(); ++i)
        {
            const float mid = 0.5f * (s.l[i] + s.r[i]), was = 0.5f * (s.l[i] - s.r[i]), side = own * was + copy * (0.5f * (full.l[i] - full.r[i]) - was);
            t.l[i] = mid + side;
            t.r[i] = mid - side;
        }
        return t;
    };
    auto towards = [&] (const Sound& other, Planner& planner) {
        auto r = requestFor (s, Goal::Reference, Source::Instrument);
        r.reference = Planner::profileOf (other.clip(), threads (4), nullptr);
        REQUIRE (planner.prepare (r));
        REQUIRE_FALSE (planner.facts().narrow);
    };
    {
        Planner planner;
        towards (made (1.0f, 0.45f), planner);
        Proposal p;
        REQUIRE (planner.tryOut ({ 1.0, 0.0 }, p));
        INFO ("width " << p.settings.width << ", side " << p.settings.sideGainDb << " dB");
        REQUIRE (p.within);
        REQUIRE (p.settings.widthMode == WidthMode::Spectral);
        REQUIRE_THAT (p.settings.width - 1.0, WithinAbs (0.45, 0.03));
        REQUIRE_THAT (p.settings.sideGainDb, WithinAbs (0.0, 0.4));
    }
    {
        // Width carries the copy and cannot go beyond the side that is left: what is asked for is what can be set.
        Planner planner;
        towards (made (0.3f, 0.7f), planner);
        for (double amount : { 0.6, 1.0 })
        {
            const auto said = planner.sketch ({ amount, 0.0 });
            Proposal p;
            REQUIRE (planner.tryOut ({ amount, 0.0 }, p));
            INFO ("amount " << amount << ", width " << p.settings.width << ", side " << p.settings.sideGainDb << " dB, " << planner.original().widthDeg << " > " << p.reading.widthDeg);
            REQUIRE (p.settings.sideGainDb < -0.5);
            REQUIRE_THAT (p.reading.widthDeg, WithinAbs (said.reading.widthDeg, 0.3));
            for (std::size_t g = 1; g < kAnalysisBands; ++g)
                REQUIRE_THAT (p.reading.sideDb[g], WithinAbs (said.reading.sideDb[g], 0.5));
        }
    }
}

TEST_CASE ("A source in one channel only is read without harm", "[assistant]")
{
    for (int silent : { 0, 1 })
    {
        Sound s = mix (11.0);
        auto& quiet = silent == 0 ? s.l : s.r;
        std::fill (quiet.begin(), quiet.end(), 0.0f);
        for (const Goal goal : { Goal::Wider, Goal::Solid, Goal::Repair })
        {
            INFO ("silent channel " << silent << ", goal " << (int) goal);
            Planner planner;
            REQUIRE (planner.prepare (requestFor (s, goal, Source::Auto)));
            const auto& o = planner.original();
            for (double x : { o.centreDb, o.centreShare, o.widthDeg, o.balanceDb, o.colourDb, o.lowestCorrelation })
                REQUIRE (std::isfinite (x));
            REQUIRE (std::abs (o.centreDb) <= 12.0);
            if (planner.nothingToDo())
                continue;
            Proposal p;
            REQUIRE (planner.tryOut ({ 0.6, 0.5 }, p));
            REQUIRE (std::isfinite (p.reading.widthDeg));
            REQUIRE (std::isfinite (p.reading.loudness));
        }
    }
}

TEST_CASE ("What cannot be heard does not hold a sound back", "[assistant]")
{
    // Noise with a side of -12 dB, cut at 7 kHz, and a trace of independent hiss in each channel, 60 dB under it: up there the side is
    // as loud as the mid.
    const int n = 12 * 48000;
    const auto a = test::noise (n, 51, 0.3f), b = test::noise (n, 52, 0.3f), c = test::noise (n, 53, 3.0e-4f), d = test::noise (n, 54, 3.0e-4f);
    Sound s;
    s.l.resize ((size_t) n);
    s.r.resize ((size_t) n);
    SvfCoefficients cut;
    cut.set (7000.0, kButterworthQ, s.fs);
    std::array<PairSvf, 12> low;
    for (int i = 0; i < n; ++i)
    {
        Pair x (a[(size_t) i] + 0.25 * b[(size_t) i], a[(size_t) i] - 0.25 * b[(size_t) i]);
        for (auto& f : low)
            x = f.process (x, cut).lp;
        s.l[(size_t) i] = (float) (x.first() + c[(size_t) i]);
        s.r[(size_t) i] = (float) (x.second() + d[(size_t) i]);
    }
    {
        Planner planner;
        REQUIRE (planner.prepare (requestFor (s, Goal::Wider, Source::Mix)));
        REQUIRE_FALSE (planner.facts().narrow);
        REQUIRE_FALSE (planner.nothingToDo());
        Proposal p;
        REQUIRE (planner.tryOut ({ 0.7, 0.0 }, p));
        REQUIRE (p.within);
        REQUIRE (p.reading.widthDeg > planner.original().widthDeg + 1.0);
        REQUIRE_THAT (p.reading.widthDeg, WithinAbs (p.predictedWidthDeg, 0.4));
    }
    // Two seconds of music, one of something quiet and out of phase, 35 dB lower: only the music decides.
    for (int i = 0; i < n; ++i)
        if (std::fmod (i / s.fs, 3.0) > 2.0)
        {
            s.l[(size_t) i] = 0.015f * a[(size_t) i];
            s.r[(size_t) i] = 0.015f * (0.5f * b[(size_t) i] - 0.8f * a[(size_t) i]);
        }
    Planner planner;
    REQUIRE (planner.prepare (requestFor (s, Goal::Wider, Source::Mix)));
    REQUIRE_FALSE (planner.nothingToDo());
    const int before = planner.settingsPlayed();
    Proposal p;
    REQUIRE (planner.tryOut ({ 0.7, 0.0 }, p));
    INFO ("guard " << p.reading.guardShare << ", tried " << planner.settingsPlayed() - before << ", width " << planner.original().widthDeg << " > " << p.reading.widthDeg);
    REQUIRE (p.within);
    REQUIRE (planner.settingsPlayed() - before <= 4);
    REQUIRE (p.reading.widthDeg > planner.original().widthDeg + 1.0);
}

TEST_CASE ("With the user's limiter and clip, and at any output level, a proposal is as loud as what was there", "[assistant]")
{
    const Sound s = mix (11.0);
    struct Case
    {
        double output;
        bool clip, limiter;
    };
    for (const Case c : { Case { 0.0, false, false }, Case { -20.0, false, false }, Case { 18.0, false, false }, Case { 8.0, true, false }, Case { 5.0, false, true }, Case { 3.0, true, true } })
    {
        INFO ("output " << c.output << " dB, clip " << c.clip << ", limiter " << c.limiter);
        auto r = requestFor (s, Goal::Wider, Source::Mix);
        r.present.outputGainDb = c.output;
        r.present.ceilingOn = c.clip;
        r.present.ceilingDb = -6.0;
        r.present.limiterOn = c.limiter;
        r.present.limiterCeilingDb = -6.0;
        Planner planner;
        REQUIRE (planner.prepare (r));
        REQUIRE_FALSE (planner.nothingToDo());
        REQUIRE_THAT (planner.original().loudness, WithinAbs (-14.0, 8.0)); // the input as it comes, whatever protects the output
        for (const Point point : { Point { 0.4, 0.0 }, Point { 0.8, 0.8 } })
        {
            Proposal p;
            REQUIRE (planner.tryOut (point, p));
            REQUIRE (p.settings.ceilingOn == c.clip);
            REQUIRE (p.settings.limiterOn == c.limiter);
            REQUIRE_THAT (p.reading.loudness, WithinAbs (planner.before().loudness, 0.1));
            // What is reported is what these settings do.
            const Reading again = readAgain (s, p, planner.limits());
            REQUIRE_THAT (again.loudness, WithinAbs (p.reading.loudness, 0.02));
            REQUIRE_THAT (again.widthDeg, WithinAbs (p.reading.widthDeg, 0.01));
            if (! c.clip && ! c.limiter)
                REQUIRE (p.within);
            if (p.within) // what a clip does to the colour is the user's business, what it does to the image is not
            {
                REQUIRE (again.foldLossDb <= planner.limits().foldLossDb + 0.06);
                REQUIRE (again.sideOverDb <= 0.11);
                REQUIRE (again.correlationShort <= 0.01);
            }
        }
    }
}

TEST_CASE ("Too short, silent or cancelled: no proposals, no harm", "[assistant]")
{
    Planner planner;
    const Sound s = voice (0.5);
    REQUIRE_FALSE (planner.prepare (requestFor (s, Goal::Wider, Source::Voice)));
    Sound silent;
    silent.l.assign (48000 * 11, 0.0f);
    silent.r = silent.l;
    REQUIRE_FALSE (planner.prepare (requestFor (silent, Goal::Wider, Source::Voice)));
    Sound broken = voice (11.0);
    for (std::size_t i = 1000; i < broken.l.size(); i += 5000)
        broken.l[i] = std::numeric_limits<float>::quiet_NaN();
    REQUIRE (planner.prepare (requestFor (broken, Goal::Wider, Source::Voice)));
    REQUIRE (std::isfinite (planner.original().widthDeg));

    const Sound longer = voice (25.0);
    std::atomic<bool> cancel { false };
    auto r = requestFor (longer, Goal::Wider, Source::Voice);
    r.cancel = &cancel;
    r.progress = [&cancel] (double x) {
        if (x > 0.2)
            cancel = true;
    };
    REQUIRE_FALSE (planner.prepare (r));
}

//==================================================================================================
TEST_CASE ("Taste: a few choices find what somebody likes", "[assistant][taste]")
{
    // People with a favourite place, who sometimes answer against it (the closer the two, the more often).
    std::uint32_t seed = 5;
    auto uniform = [&seed] {
        seed = seed * 1664525u + 1013904223u;
        return (double) (seed >> 8) / 16777216.0;
    };
    auto gaussian = [&uniform] { return std::sqrt (-2.0 * std::log (std::max (1.0e-9, uniform()))) * std::cos (kTwoPi * uniform()); };
    double first = 0.0, after = 0.0, guided = 0.0;
    constexpr int people = 300, rounds = 8;
    for (int k = 0; k < people; ++k)
    {
        const Point likes { 0.1 + 0.8 * uniform(), 0.1 + 0.8 * uniform() };
        auto distance = [&likes] (Point p) { return std::hypot (p.amount - likes.amount, p.character - likes.character); };
        Taste taste;
        Belief b = taste.about (Goal::Wider, Source::Voice, true);
        auto pair = Taste::pair (b);
        first += std::min (distance (pair[0]), distance (pair[1])) / people;
        Point champion {};
        for (int i = 0; i < rounds; ++i)
        {
            const double u = -distance (pair[0]) * distance (pair[0]) + distance (pair[1]) * distance (pair[1]);
            const bool firstWins = u + 0.17 * gaussian() > 0.0;
            champion = pair[firstWins ? 0 : 1];
            taste.add ({ Goal::Wider, Source::Voice, true, champion, pair[firstWins ? 1 : 0] });
            b = taste.about (Goal::Wider, Source::Voice, true);
            pair = { champion, Taste::challenger (b, champion) };
        }
        REQUIRE (b.answers == rounds);
        guided += distance ({ b.mean[0], b.mean[1] }) / people;
        // The next song: the pair already sits where this person likes it.
        const auto next = Taste::pair (b);
        after += std::min (distance (next[0]), distance (next[1])) / people;
    }
    INFO ("nearest of the first pair " << first << ", after " << rounds << " choices " << after << ", belief " << guided);
    REQUIRE (after < 0.7 * first);
    REQUIRE (guided < 0.2);
}

TEST_CASE ("Taste: what one source teaches the others, and how it is forgotten", "[assistant][taste]")
{
    Taste taste;
    const Belief fresh = taste.about (Goal::Wider, Source::Voice, true);
    const auto start = Taste::pair (fresh);
    REQUIRE (start[0].amount < start[1].amount);
    REQUIRE (std::hypot (start[0].amount - start[1].amount, start[0].character - start[1].character) > 0.3);
    for (int i = 0; i < 6; ++i)
        taste.add ({ Goal::Wider, Source::Voice, true, { 0.85, 0.9 }, { 0.45, 0.4 } });
    const Belief own = taste.about (Goal::Wider, Source::Voice, true), other = taste.about (Goal::Wider, Source::Mix, false), goal = taste.about (Goal::Solid, Source::Voice, true);
    REQUIRE (own.mean[0] > fresh.mean[0] + 0.1);
    REQUIRE (other.mean[0] > fresh.mean[0] + 0.03); // carries over in part
    REQUIRE (other.mean[0] < own.mean[0]);
    REQUIRE (std::abs (other.mean[1] - fresh.mean[1]) < 0.5 * std::abs (own.mean[1] - fresh.mean[1])); // the character hardly does
    REQUIRE (other.answers == 0);
    REQUIRE (goal.mean == fresh.mean); // another question altogether
    REQUIRE (own.doubt() < fresh.doubt());
    taste.clear();
    REQUIRE (taste.about (Goal::Wider, Source::Voice, true).mean == fresh.mean);
    for (int i = 0; i < Taste::kMaxChoices + 50; ++i)
        taste.add ({});
    REQUIRE ((int) taste.all().size() == Taste::kMaxChoices);
}

//==================================================================================================
TEST_CASE ("The recorder leaves out the pauses, whatever the block size, and never allocates", "[assistant][recorder]")
{
    const double fs = 48000.0;
    // One second of sound, two of silence, one of sound.
    auto x = test::sine ((int) fs * 4, 330.0, fs, 0.3f);
    std::fill (x.begin() + (int) fs, x.begin() + 3 * (int) fs, 0.0f);
    std::vector<float> reference;
    for (int block : { 1, 7, 64, 480, 4096 })
    {
        Take take (fs, (int) fs * 10);
        ClipRecorder recorder;
        recorder.push (x.data(), x.data(), 100); // not armed: nothing
        REQUIRE (take.written == 0);
        recorder.arm (take);
        {
            const test::ScopedAllocationCounter counter;
            for (int at = 0; at < (int) x.size(); at += block)
                recorder.push (x.data() + at, x.data() + at, std::min (block, (int) x.size() - at));
            REQUIRE (counter.allocations() == 0);
        }
        recorder.disarm();
        REQUIRE_THAT (take.seconds(), WithinAbs (2.4, 0.04));
        std::vector<float> kept (take.left.begin(), take.left.begin() + take.written);
        if (reference.empty())
            reference = kept;
        REQUIRE (kept == reference);
        const int before = take.written;
        recorder.push (x.data(), x.data(), 1000); // disarmed
        REQUIRE (take.written == before);
    }
    // Full: it stops at the end. Armed again: it goes on from where it was.
    Take small (fs, 30000);
    ClipRecorder recorder;
    recorder.arm (small);
    recorder.push (x.data(), x.data(), 20000);
    recorder.arm (small);
    recorder.push (x.data(), x.data(), 20000);
    REQUIRE (small.written == 30000);
}

TEST_CASE ("A constant offset is not sound", "[assistant][recorder]")
{
    const double fs = 48000.0;
    auto x = test::sine ((int) fs * 4, 330.0, fs, 0.3f);
    std::fill (x.begin() + (int) fs, x.begin() + 3 * (int) fs, 0.0f);
    for (int offset : { 0, 1 })
    {
        auto y = x;
        for (auto& v : y)
            v += offset * 0.02f;
        Take take (fs, (int) fs * 10);
        ClipRecorder recorder;
        recorder.arm (take);
        for (int at = 0; at < (int) y.size(); at += 512)
            recorder.push (y.data() + at, y.data() + at, std::min (512, (int) y.size() - at));
        recorder.disarm();
        REQUIRE_THAT (take.seconds(), WithinAbs (2.4, 0.05));
        // What is recorded is what came in, offset included.
        const auto first = std::find (y.begin(), y.begin() + 200, take.left[0]);
        REQUIRE (first != y.begin() + 200);
        REQUIRE (std::equal (first, first + 20000, take.left.begin()));
    }
}

TEST_CASE ("Disarming while the audio thread records is safe", "[assistant][recorder]")
{
    ClipRecorder recorder;
    std::atomic<bool> stop { false };
    auto x = test::noise (512, 3, 0.4f);
    x[0] = 0.0f; // a recording begins with the first sample that is sound: the second of a block
    REQUIRE (std::abs (x[1]) > 0.01f);
    std::thread audio ([&] {
        while (! stop)
            recorder.push (x.data(), x.data(), 512);
    });
    for (int i = 0; i < 400; ++i)
    {
        auto take = std::make_unique<Take> (48000.0, 48000);
        recorder.arm (*take);
        while (take->written < 512 * (i % 5))
            std::this_thread::yield();
        recorder.disarm();
        const int n = take->written;
        for (int k = 0; k < n; ++k)
            if (take->left[(size_t) k] != x[(size_t) ((k + 1) % 512)])
                FAIL ("sample " << k);
        take.reset(); // the memory goes: the audio thread must not touch it any more
    }
    stop = true;
    audio.join();
}

//==================================================================================================
TEST_CASE ("The watch speaks when a passage loses more in mono than promised, and only then", "[assistant][watch]")
{
    const double fs = 48000.0;
    const int n = (int) fs * 5;
    const auto a = test::noise (n * 3, 41, 0.25f), b = test::noise (n * 3, 42, 0.25f);
    auto played = [&] (int block) {
        StereoEngine engine;
        StereoParameters p;
        p.width = 1.6; // more side than there was
        engine.setParameters (p);
        engine.prepare (fs, 512);
        FoldWatch::Promise promise;
        promise.on = true;
        promise.limitDb = 1.0f;
        promise.heard = true;
        promise.widestDb = -10.0f;
        promise.narrowestDb = -14.0f;
        promise.loudness = -14.0f;
        engine.foldWatch().follow (promise);
        std::vector<FoldWatch::Report> reports;
        // Verse: a side of -12 dB. Chorus: -4 dB. Verse again, then almost silence.
        std::vector<float> l ((size_t) n * 4), r ((size_t) n * 4);
        for (int i = 0; i < n * 3; ++i)
        {
            const float side = i / n == 1 ? 0.63f : 0.25f;
            l[(size_t) i] = a[(size_t) i] + side * b[(size_t) i];
            r[(size_t) i] = a[(size_t) i] - side * b[(size_t) i];
        }
        for (int i = 0; i < n * 4;)
        {
            const int count = std::min (block, n - i % n);
            engine.foldWatch().setSongPosition (100.0 + i / fs);
            engine.setParameters (p);
            engine.process (l.data() + i, r.data() + i, count);
            i += count;
            if (i % n == 0)
                reports.push_back (engine.foldWatch().get());
        }
        return reports;
    };
    const auto x = played (512);
    REQUIRE (x[0].ready);
    REQUIRE (x[0].passages == 0);
    REQUIRE_THAT (x[0].lossDb, WithinAbs (10.0 * std::log10 ((1.0 + 0.0625 * 2.56) / 1.0625), 0.1));
    REQUIRE_THAT (x[0].sideDb, WithinAbs (-12.0, 0.4));
    REQUIRE (x[0].unheardDb == 0.0f);
    REQUIRE (x[1].beyond);
    REQUIRE (x[1].passages == 1);
    REQUIRE_THAT (x[1].worstDb, WithinAbs (10.0 * std::log10 ((1.0 + 0.397 * 2.56) / 1.397), 0.15));
    REQUIRE (x[1].unheardDb > 5.0f);
    REQUIRE (x[1].worstAt > 105.0); // the second passage is from 105 to 110 s
    REQUIRE (x[1].worstAt < 110.0);
    REQUIRE_FALSE (x[2].beyond);
    REQUIRE (x[2].passages == 1);
    REQUIRE_FALSE (x[3].ready); // silence is not judged
    for (int block : { 1, 37, 4000 })
    {
        const auto y = played (block);
        for (std::size_t i = 0; i < x.size(); ++i)
        {
            REQUIRE (y[i].lossDb == x[i].lossDb);
            REQUIRE (y[i].passages == x[i].passages);
        }
    }
}

TEST_CASE ("The watch calls nothing wider than what was heard if nothing was heard, or if it cannot be heard", "[assistant][watch]")
{
    const double fs = 48000.0;
    const int n = (int) fs * 4;
    const auto a = test::noise (n, 41, 0.25f), b = test::noise (n, 42, 0.25f);
    auto unheard = [&] (bool heard, float side) {
        FoldWatch watch;
        watch.prepare (fs);
        FoldWatch::Promise promise; // a mono recording, or none at all: the range is that of silence in the side
        promise.on = true;
        promise.heard = heard;
        promise.loudness = -14.0f;
        watch.follow (promise);
        for (int i = 0; i < n; ++i)
        {
            const Pair x (a[(size_t) i] + side * b[(size_t) i], a[(size_t) i] - side * b[(size_t) i]);
            watch.push (x, x);
        }
        REQUIRE (watch.get().ready);
        return watch.get().unheardDb;
    };
    REQUIRE (unheard (false, 0.5f) == 0.0f);
    REQUIRE (unheard (true, 0.0056f) == 0.0f); // -45 dB
    REQUIRE_THAT (unheard (true, 0.316f), WithinAbs (15.0, 0.5)); // -10 dB, against the -25 under which a side does not count
}

TEST_CASE ("The watch only looks: the sound is the same with it, and it allocates nothing", "[assistant][watch]")
{
    const double fs = 48000.0;
    const Sound s = mix (3.0);
    for (EngineVersion version : { EngineVersion::V02, EngineVersion::V03 })
        for (bool everything : { false, true })
        {
            StereoParameters p;
            p.engine = version;
            p.width = 1.4;
            p.widthMode = WidthMode::Decorrelate;
            if (everything)
            {
                p.monoBelowHz = 120.0;
                p.integrity = 0.7;
                p.vocalOn = true;
                p.mix = 0.8;
                p.autoGain = true;
                p.limiterOn = true;
            }
            auto play = [&] (bool watched) {
                StereoEngine engine;
                engine.setParameters (p);
                engine.prepare (fs, 256);
                FoldWatch::Promise promise;
                promise.on = watched;
                promise.number = 1;
                auto l = s.l, r = s.r;
                engine.foldWatch().follow (promise);
                const test::ScopedAllocationCounter counter;
                for (int i = 0; i + 256 <= (int) l.size(); i += 256)
                {
                    engine.setParameters (p);
                    engine.process (l.data() + i, r.data() + i, 256);
                }
                REQUIRE (counter.allocations() == 0);
                l.insert (l.end(), r.begin(), r.end());
                return l;
            };
            REQUIRE (play (false) == play (true));
        }
}

TEST_CASE ("The watch measures what the assistant had measured", "[assistant][watch]")
{
    // The same settings on the same recording: the largest loss of the watch is the loss of the proposal.
    const Sound s = mix (14.0, 0.12);
    Planner planner;
    REQUIRE (planner.prepare (requestFor (s, Goal::Wider, Source::Mix)));
    Proposal p;
    REQUIRE (planner.tryOut ({ 1.0, 0.0 }, p));
    StereoEngine engine;
    engine.setParameters (p.settings);
    engine.prepare (s.fs, 480);
    FoldWatch::Promise promise;
    promise.on = true;
    promise.loudness = (float) planner.original().loudness;
    promise.limitDb = (float) planner.limits().foldLossDb;
    promise.heard = true;
    promise.widestDb = (float) planner.original().widestDb;
    promise.narrowestDb = (float) planner.original().narrowestDb;
    engine.foldWatch().follow (promise);
    auto l = s.l, r = s.r;
    float largest = -10.0f, unheard = 0.0f;
    for (int i = 0; i + 480 <= (int) l.size(); i += 480)
    {
        engine.process (l.data() + i, r.data() + i, 480);
        if (engine.foldWatch().get().ready)
        {
            largest = std::max (largest, engine.foldWatch().get().lossDb);
            unheard = std::max (unheard, std::abs (engine.foldWatch().get().unheardDb));
        }
    }
    REQUIRE_THAT (largest, WithinAbs (p.reading.foldLossDb, 0.1));
    REQUIRE (engine.foldWatch().get().passages == 0);
    REQUIRE (unheard == 0.0f);
}

TEST_CASE ("Auto recognises plain cases", "[assistant]")
{
    auto guess = [] (const Sound& s) {
        Planner planner;
        REQUIRE (planner.prepare (requestFor (s, Goal::Solid, Source::Auto)));
        return planner.source();
    };
    REQUIRE (guess (voice (12.0)) == Source::Voice);
    REQUIRE (guess (drums (12.0, true)) == Source::Drums);
}
