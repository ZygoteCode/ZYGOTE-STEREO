// Primitives: crossover flatness, all-pass magnitude, fractional-delay accuracy, splicing voice pitch,
// deterministic random streams.
#include "DSP/Core/DelayLine.h"
#include "DSP/Core/Filters.h"
#include "DSP/Core/Modulation.h"
#include "DSP/Doubler/DoubleVoice.h"
#include "DSP/StereoImager/Decorrelator.h"
#include "Support/Signals.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using namespace zygote::stereo;
using Catch::Matchers::WithinAbs;

namespace
{
double toneGainDb (auto&& process, double hz, double fs)
{
    const int n = (int) (0.5 * fs);
    double ein = 0.0, eout = 0.0;
    for (int i = 0; i < n; ++i)
    {
        const double x = std::sin (kTwoPi * hz * i / fs);
        const double y = process (x);
        if (i > n / 2)
        {
            ein += x * x;
            eout += y * y;
        }
    }
    return 10.0 * std::log10 (eout / ein);
}
} // namespace

TEST_CASE ("Linkwitz-Riley crossover bands sum flat (every band count)", "[primitives][crossover]")
{
    const double fs = 48000.0;
    const int bands = GENERATE (2, 3, 4, 6, 8);
    const double f[] = { 100.0, 300.0, 800.0, 2000.0, 5000.0, 9000.0, 14000.0 };
    for (double hz : { 40.0, 150.0, 500.0, 1000.0, 3000.0, 7000.0, 12000.0, 18000.0 })
    {
        Crossover x;
        x.prepare (fs);
        x.setBands (bands, f);
        double out[Crossover::kMaxBands];
        const double g = toneGainDb ([&] (double v) {
            x.process (v, out);
            double s = 0.0;
            for (int b = 0; b < bands; ++b)
                s += out[b];
            return s;
        }, hz, fs);
        INFO (bands << " bands at " << hz << " Hz");
        REQUIRE_THAT (g, WithinAbs (0.0, 0.02));
    }
}

TEST_CASE ("All-pass sections and the decorrelator keep the magnitude", "[primitives][allpass]")
{
    const double fs = 48000.0;
    for (double hz : { 60.0, 400.0, 2500.0, 9000.0 })
    {
        Decorrelator d;
        d.prepare (fs, 16, 200.0, 14000.0, 0.0);
        REQUIRE_THAT (toneGainDb ([&] (double v) { return d.process (v); }, hz, fs), WithinAbs (0.0, 0.01));
    }
}

TEST_CASE ("Fractional delay reads are accurate (error below -35/-55/-75/-85 dB at 1 kHz)", "[primitives][delay]")
{
    const double fs = 48000.0, hz = 1000.0, delay = 10.37;
    struct Case
    {
        Interpolation mode;
        double maxErrorDb;
    };
    for (const auto c : { Case { Interpolation::Linear, -35.0 }, Case { Interpolation::Hermite, -55.0 }, Case { Interpolation::Lagrange5, -75.0 },
                          Case { Interpolation::Lagrange7, -85.0 } })
    {
        DelayLine line;
        line.prepare (64);
        double err = 0.0, sig = 0.0;
        for (int i = 0; i < 4000; ++i)
        {
            line.push (std::sin (kTwoPi * hz * i / fs));
            if (i > 100)
            {
                const double y = line.read (delay, c.mode);
                const double exact = std::sin (kTwoPi * hz * (i - delay) / fs);
                err += (y - exact) * (y - exact);
                sig += exact * exact;
            }
        }
        INFO ("interpolation " << (int) c.mode);
        REQUIRE (10.0 * std::log10 (err / sig) < c.maxErrorDb);
    }
}

TEST_CASE ("A splicing voice shifts the pitch by the requested cents", "[primitives][voice]")
{
    const double fs = 48000.0, hz = 500.0;
    for (double cents : { -20.0, 10.0, 25.0 })
    {
        DelayLine line;
        line.prepare ((int) (0.1 * fs));
        DoubleVoice v;
        v.prepare (fs);
        const int n = (int) (3.0 * fs);
        std::vector<double> y ((size_t) n);
        for (int i = 0; i < n; ++i)
        {
            line.push (std::sin (kTwoPi * hz * i / fs));
            y[(size_t) i] = v.process (line, 0.03 * fs, 0.0, centsToRatio (cents), 0.04 * fs, false, Interpolation::Lagrange5);
        }
        // Frequency from upward zero crossings over 2 s (a splice adds at most one crossing).
        int crossings = 0;
        for (int i = (int) fs; i < n; ++i)
            if (y[(size_t) i - 1] < 0.0 && y[(size_t) i] >= 0.0)
                ++crossings;
        const double measured = crossings / 2.0;
        const double expected = hz * centsToRatio (cents);
        INFO (cents << " cents: measured " << measured << " Hz, expected " << expected);
        REQUIRE_THAT (measured, WithinAbs (expected, 1.0));
    }
}

TEST_CASE ("Random streams are deterministic per seed", "[primitives][random]")
{
    SmoothRandom a, b, c;
    a.prepare (48000.0, 42);
    b.prepare (48000.0, 42);
    c.prepare (48000.0, 43);
    for (auto* s : { &a, &b, &c })
        s->setRate (2.0);
    bool differs = false;
    for (int i = 0; i < 48000; ++i)
    {
        const double x = a.next(), y = b.next(), z = c.next();
        REQUIRE (x == y);
        REQUIRE (std::abs (x) <= 1.0);
        differs = differs || x != z;
    }
    REQUIRE (differs);
}
