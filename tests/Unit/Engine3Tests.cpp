// Version 0.3: linear-phase and sliding crossovers, look-ahead stages and their latency, centre extraction, true-peak limiter,
// phase alignment, guard per band, slopes, phase-matched Shaper, Motion on a time line, loudness matching, speakers.
#include "DSP/Core/BandTree.h"
#include "DSP/Core/Fft.h"
#include "DSP/Core/LinearCrossover.h"
#include "DSP/Engine/StereoEngine.h"
#include "Support/Signals.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <algorithm>
#include <complex>
#include <functional>
#include <memory>

using namespace zygote::stereo;
using namespace zygote::test;
using Catch::Matchers::WithinAbs;

namespace
{
constexpr double kFs = 48000.0;
using Signal = std::vector<float>;

struct Stereo
{
    Signal l, r;
};

/** Renders with fixed settings; change (block index) may move them. */
Stereo render (StereoParameters p, Stereo x, double fs = kFs, int block = 256, const std::function<void (StereoParameters&, int)>& change = {}, StereoEngine* engine = nullptr)
{
    const auto own = engine == nullptr ? std::make_unique<StereoEngine>() : nullptr; // 360 KB: not on the stack
    StereoEngine& e = engine != nullptr ? *engine : *own;
    if (change)
        change (p, 0);
    e.setParameters (p);
    e.prepare (fs, block);
    const int n = (int) x.l.size();
    for (int off = 0, b = 0; off < n; off += block, ++b)
    {
        if (change)
            change (p, b);
        e.setParameters (p);
        e.process (x.l.data() + off, x.r.data() + off, std::min (block, n - off));
    }
    return x;
}

/** Pink-ish noise: white noise through three leaky integrators. */
Signal pink (int n, std::uint32_t seed, float level = 0.1f)
{
    auto w = noise (n, seed, 1.0f);
    double a = 0.0, b = 0.0, c = 0.0;
    for (auto& v : w)
    {
        a = 0.99765 * a + 0.099046 * v;
        b = 0.963 * b + 0.2965164 * v;
        c = 0.57 * c + 1.0526913 * v;
        v = level * (float) (0.3 * (a + b + c + 0.1848 * v));
    }
    return w;
}

double power (const Signal& x, int from, int to)
{
    double s = 0.0;
    for (int i = from; i < to; ++i)
        s += (double) x[(size_t) i] * x[(size_t) i];
    return s / std::max (1, to - from);
}

Signal combine (const Signal& a, const Signal& b, float ka, float kb)
{
    Signal y (a.size());
    for (size_t i = 0; i < y.size(); ++i)
        y[i] = ka * a[i] + kb * b[i];
    return y;
}

/** One band by a fourth-order Butterworth-like cascade (measuring filter). */
Signal bandOf (const Signal& x, double lo, double hi, double fs = kFs)
{
    Svf h1, h2, l1, l2;
    h1.setParameters (std::max (lo, 5.0), 0.7071, fs);
    h2.setParameters (std::max (lo, 5.0), 0.7071, fs);
    l1.setParameters (std::min (hi, 0.45 * fs), 0.7071, fs);
    l2.setParameters (std::min (hi, 0.45 * fs), 0.7071, fs);
    Signal y (x.size());
    for (size_t i = 0; i < x.size(); ++i)
        y[i] = (float) l2.process (l1.process (h2.process (h1.process (x[i]).hp).hp).lp).lp;
    return y;
}

std::vector<std::complex<double>> spectrum (const std::vector<double>& x)
{
    Fft f;
    f.prepare ((int) x.size());
    std::vector<std::complex<double>> X (x.begin(), x.end());
    f.transform (X.data(), false);
    return X;
}

/** Impulse responses of the engine from the mid (or the side) of the input to the mid and side of the output. */
std::array<std::vector<double>, 2> responses (const StereoParameters& p, bool fromSide, int size = 16384, int lead = 4096)
{
    Stereo x { Signal ((size_t) (lead + size)), Signal ((size_t) (lead + size)) };
    x.l[(size_t) lead] = 0.5f;
    x.r[(size_t) lead] = fromSide ? -0.5f : 0.5f;
    x = render (p, x);
    std::array<std::vector<double>, 2> h { std::vector<double> ((size_t) size), std::vector<double> ((size_t) size) };
    for (int i = 0; i < size; ++i)
    {
        h[0][(size_t) i] = (double) x.l[(size_t) (lead + i)] + x.r[(size_t) (lead + i)];
        h[1][(size_t) i] = (double) x.l[(size_t) (lead + i)] - x.r[(size_t) (lead + i)];
    }
    return h;
}

double db (double power) { return 10.0 * std::log10 (power + 1.0e-30); }

/** BS.1770 loudness of a stretch, ungated. */
double loudness (const Stereo& x, int from)
{
    std::array<DirectBiquad, 2> shelf, high;
    for (int c = 0; c < 2; ++c)
        designKWeighting (kFs, shelf[(size_t) c], high[(size_t) c]);
    double sum = 0.0;
    for (int i = 0; i < (int) x.l.size(); ++i)
    {
        const double a = high[0].process (shelf[0].process (x.l[(size_t) i])), b = high[1].process (shelf[1].process (x.r[(size_t) i]));
        if (i >= from)
            sum += a * a + b * b;
    }
    return -0.691 + 10.0 * std::log10 (sum / ((int) x.l.size() - from));
}
} // namespace

//==================================================================================================
TEST_CASE ("Linear-phase crossover: the bands have the magnitudes of the tree, no phase, and add up to a delay", "[v03][linear]")
{
    LinearCrossover x;
    x.prepare (kFs, 2048.0 / kFs, 7);
    LinearCrossover::Spec spec;
    spec.splits = 3;
    spec.power = GENERATE (1, 2, 4);
    spec.hz = { 100.0, 1000.0, 6000.0 };
    x.setSpec (spec, true);
    const int n = 16384;
    std::array<std::vector<double>, 4> band;
    band.fill (std::vector<double> ((size_t) n));
    double error = 0.0;
    for (int i = 0; i < n; ++i)
    {
        std::array<double, 8> a {}, b {};
        x.process (i == 100 ? 1.0 : 0.0, 0.0, a.data(), b.data());
        double sum = 0.0;
        for (int k = 0; k < 4; ++k)
        {
            band[(size_t) k][(size_t) ((i - 100 - x.latency() + 2 * n) % n)] = a[(size_t) k];
            sum += a[(size_t) k];
        }
        error = std::max (error, std::abs (sum - (i == 100 + x.latency() ? 1.0 : 0.0)));
    }
    REQUIRE (error < 1.0e-12);
    for (int k = 0; k < 4; ++k)
    {
        const auto H = spectrum (band[(size_t) k]);
        for (int b = 14; b < n / 2; ++b) // from 41 Hz
        {
            const double t = std::tan (kPi * b / n);
            double wanted = 1.0;
            for (int j = 0; j <= std::min (k, 2); ++j)
            {
                const double w = std::pow (t / std::tan (kPi * spec.hz[(size_t) j] / kFs), 2.0 * spec.power);
                wanted *= j == k ? 1.0 / (1.0 + w) : w / (1.0 + w);
            }
            INFO ("band " << k << " at " << b * kFs / n << " Hz, slope " << spec.power);
            REQUIRE_THAT (H[(size_t) b].real(), WithinAbs (wanted, spec.power == 4 ? 4.0e-3 : 1.0e-3));
            REQUIRE_THAT (H[(size_t) b].imag(), WithinAbs (0.0, 1.0e-9));
        }
    }
}

TEST_CASE ("A crossover tree enters, moves and leaves without a notch", "[v03][bands]")
{
    const double hz[] = { 120.0, 400.0, 1200.0, 3000.0, 6000.0, 10000.0, 14000.0 }, moved[] = { 200.0, 700.0, 2500.0, 5000.0 };
    for (double tone : { 60.0, 120.0, 400.0, 1200.0, 3000.0, 9000.0 })
    {
        BandTree tree;
        tree.prepare (kFs);
        double lowest = 1.0e9, highest = 0.0;
        for (int i = 0; i < (int) (1.6 * kFs); ++i)
        {
            if (i == 9600)
                tree.setSplits (7, hz, true);
            else if (i == 28800)
                tree.setSplits (4, moved, true);
            else if (i == 52800)
                tree.setSplits (0, nullptr, true);
            const double w = kTwoPi * tone * i / kFs;
            const Pair y = tree.process (Pair (std::sin (w), std::cos (w)), [] (int, Pair b) { return b; });
            const double level = y.first() * y.first() + y.second() * y.second(); // quadrature pair: the instantaneous power
            if (i > 2000)
            {
                lowest = std::min (lowest, level);
                highest = std::max (highest, level);
            }
        }
        INFO (tone << " Hz: " << db (lowest) << " .. " << db (highest) << " dB");
        CHECK (db (lowest) > -1.0);
        CHECK (db (highest) < 1.0);
        CHECK (tree.isIdle());
    }
}

TEST_CASE ("Mix at 50 % does not cancel at the crossovers", "[v03][mix]")
{
    const int n = 4 * (int) kFs;
    const auto src = pink (n, 5);
    auto deviation = [&] (EngineVersion version, const std::function<void (StereoParameters&)>& set) {
        StereoParameters p;
        p.engine = version;
        p.mix = 0.5;
        set (p);
        const auto y = render (p, { src, src });
        double worst = 0.0;
        for (double f = 60.0; f < 12000.0; f *= std::exp2 (1.0 / 3.0))
            worst = std::max (worst, std::abs (db (power (bandOf (y.l, f / 1.1, f * 1.1), n / 4, n)) - db (power (bandOf (src, f / 1.1, f * 1.1), n / 4, n))));
        return worst;
    };
    const std::function<void (StereoParameters&)> cases[] = {
        [] (StereoParameters& p) { p.bands = 5; p.bandWidth[2] = 0.5; },
        [] (StereoParameters& p) { p.monoBelowHz = 120.0; },
        [] (StereoParameters& p) { p.monoBelowHz = 200.0; p.monoSlope = BassSlope::Db48; },
        [] (StereoParameters& p) { p.repairOn = true; p.balanceCorrection = 0.01; },
        [] (StereoParameters& p) { p.shaperOn = true; p.sideTiltDb = 6.0; p.centerFocus = 0.02; },
    };
    for (const auto& c : cases)
        CHECK (deviation (EngineVersion::V03, c) < 0.4);
    CHECK (deviation (EngineVersion::V02, cases[0]) > 6.0); // what it corrects
}

//==================================================================================================
TEST_CASE ("Every look-ahead stage is as late as it says; at rest, bypassed or at Mix 0 % the output is the input, delayed", "[v03][latency]")
{
    const double fs = GENERATE (44100.0, 48000.0, 96000.0);
    struct Case
    {
        const char* name;
        std::function<void (StereoParameters&)> set;
        bool exact;
    };
    const Case cases[] = {
        { "bands", [] (StereoParameters& p) { p.linearPhase = true; p.bands = 4; }, true },
        { "bass mono at 0 %", [] (StereoParameters& p) { p.linearPhase = true; p.monoBelowHz = 120.0; p.monoBelowAmount = 0.0; }, false },
        { "centre", [] (StereoParameters& p) { p.centreOn = true; }, true },
        { "centre, low latency", [] (StereoParameters& p) { p.centreOn = true; p.quality = Quality::LowLatency; }, true },
        { "limiter", [] (StereoParameters& p) { p.limiterOn = true; p.limiterCeilingDb = 0.0; }, true },
        { "all, bypassed", [] (StereoParameters& p) { p.linearPhase = p.centreOn = p.limiterOn = p.bypass = true; p.bands = 4; p.monoBelowHz = 100.0; p.width = 2.0; }, true },
        { "all, Mix 0 %", [] (StereoParameters& p) { p.linearPhase = p.centreOn = p.limiterOn = true; p.limiterCeilingDb = 0.0; p.bands = 4; p.monoBelowHz = 100.0; p.width = 2.0; p.mix = 0.0; }, true },
    };
    const Stereo x { noise ((int) (0.7 * fs), 21, 0.3f), noise ((int) (0.7 * fs), 22, 0.3f) };
    for (const auto& c : cases)
    {
        StereoParameters p;
        c.set (p);
        const auto engine = std::make_unique<StereoEngine>();
        auto& e = *engine;
        const auto y = render (p, x, fs, 256, {}, &e);
        const int late = e.latencyFor (p);
        REQUIRE (late > 0);
        REQUIRE (e.telemetry().latencySamples == late);
        double worst = 0.0;
        for (size_t i = (size_t) (0.05 * fs); i + (size_t) late < x.l.size(); ++i)
            worst = std::max ({ worst, (double) std::abs (y.l[i + (size_t) late] - x.l[i]), (double) std::abs (y.r[i + (size_t) late] - x.r[i]) });
        INFO (c.name << " at " << fs << " Hz: " << late << " samples, largest error " << worst);
        CHECK (worst <= (c.exact ? 1.0e-7 : 1.0e-6));
    }
    const auto engine = std::make_unique<StereoEngine>();
    auto& e = *engine;
    e.prepare (fs, 256);
    StereoParameters p;
    p.bands = 8;
    p.width = 2.0;
    p.vocalOn = p.repairOn = p.phaseAlign = p.guardPerBand = p.autoGain = p.matchedBypass = true;
    REQUIRE (e.latencyFor (p) == 0); // nothing else has any
}

TEST_CASE ("Changing the latency while playing: silence for as long as it takes, then aligned", "[v03][latency]")
{
    const int n = 3 * (int) kFs;
    const Stereo x { noise (n, 31, 0.3f), noise (n, 32, 0.3f) };
    StereoParameters p;
    const auto engine = std::make_unique<StereoEngine>();
    auto& e = *engine;
    const auto y = render (p, x, kFs, 256, [] (StereoParameters& q, int b) { q.limiterCeilingDb = 0.0; q.centreOn = b >= 180; q.limiterOn = b >= 380; }, &e);
    p.centreOn = p.limiterOn = true;
    const int late = e.latencyFor (p);
    REQUIRE (e.telemetry().latencySamples == late);
    for (int i = 440 * 256; i + late < n; ++i)
        REQUIRE (std::abs (y.l[(size_t) (i + late)] - x.l[(size_t) i]) < 1.0e-6f);
}

TEST_CASE ("Switches thrown at random, faster than they can be carried out, leave nothing behind", "[v03][switch]")
{
    // What is left when everything is neutral again must be the input, sample for sample.
    const int n = 4 * (int) kFs;
    const Stereo x { pink (n, 33), pink (n, 34) };
    for (std::uint64_t seed = 1; seed < 5; ++seed)
    {
        Rng rng (seed);
        const auto y = render ({}, x, kFs, 128, [&rng] (StereoParameters& p, int b) {
            if (b * 128 > 2 * (int) kFs)
            {
                p = {};
                return;
            }
            auto flip = [&rng] (bool& on) { on = rng.uniform() < 0.05 ? ! on : on; };
            for (bool* on : { &p.linearPhase, &p.centreOn, &p.limiterOn, &p.repairOn, &p.vocalOn, &p.doublerOn, &p.phaseAlign, &p.guardPerBand, &p.bypass })
                flip (*on);
            auto pick = [&rng] (int count) { return std::min (count - 1, (int) (rng.uniform() * count)); };
            if (rng.uniform() < 0.05)
                p.engine = (EngineVersion) pick (2);
            if (rng.uniform() < 0.05)
                p.routing = (Routing) pick (4);
            if (rng.uniform() < 0.05)
                p.quality = (Quality) pick (5);
            if (rng.uniform() < 0.05)
                p.monoSlope = (BassSlope) pick (3);
            if (rng.uniform() < 0.05)
                p.monoBelowHz = 100.0 * pick (4);
            if (rng.uniform() < 0.05)
            {
                p.bands = 1 + pick (8);
                p.bandWidth[0] = 0.5;
                p.width = 1.0 + 0.5 * pick (3);
                p.widthMode = (WidthMode) pick (4);
            }
        });
        double worst = 0.0;
        for (int i = (int) (3.5 * kFs); i < n; ++i)
            worst = std::max ({ worst, (double) std::abs (y.l[(size_t) i] - x.l[(size_t) i]), (double) std::abs (y.r[(size_t) i] - x.r[(size_t) i]) });
        INFO ("seed " << seed << ": largest difference from the input " << worst);
        CHECK (worst == 0.0);
        double loudest = 0.0;
        for (float v : y.l)
        {
            REQUIRE (std::isfinite (v));
            loudest = std::max (loudest, (double) std::abs (v));
        }
        CHECK (loudest < 4.0);
    }
}

//==================================================================================================
TEST_CASE ("Decorrelated widening 0.3: exact mono fold-down, less colour, attacks kept out of the side", "[v03][imager]")
{
    const int n = 6 * (int) kFs;
    const auto src = pink (n, 7);
    auto widened = [&] (EngineVersion version, const Signal& s, double width, WidthMode mode = WidthMode::Decorrelate) {
        StereoParameters p;
        p.engine = version;
        p.width = width;
        p.widthMode = mode;
        return render (p, { s, s });
    };
    // the same width as version 0.2 at the same setting
    for (auto mode : { WidthMode::Decorrelate, WidthMode::Spectral })
        for (double w : { 1.4, 2.0 })
        {
            const auto a = widened (EngineVersion::V02, src, w, mode), b = widened (EngineVersion::V03, src, w, mode);
            INFO ("mode " << (int) mode << " width " << w);
            CHECK_THAT (stats (b.l, b.r, n / 4, n).widthDb(), WithinAbs (stats (a.l, a.r, n / 4, n).widthDb(), 1.0));
            for (size_t i = 0; i < src.size(); i += 7)
                REQUIRE (std::abs (0.5f * (b.l[i] + b.r[i]) - src[i]) < 1.0e-6f);
        }
    // Difference between the channels through filters as wide as the ear's (what one gains the other loses), RMS over
    // frequency: everywhere, and above 1 kHz.
    auto colour = [&] (EngineVersion version, Quality quality) {
        StereoParameters p;
        p.engine = version;
        p.width = 1.95;
        p.widthMode = WidthMode::Decorrelate;
        p.quality = quality;
        const auto y = render (p, { src, src });
        double sum = 0.0, above = 0.0;
        int count = 0, countAbove = 0;
        for (double f = 200.0; f < 10000.0; f *= std::exp2 (0.25), ++count)
        {
            std::array<Svf, 4> band;
            for (auto& b : band)
                b.setParameters (f, 0.64 * f / (24.7 * (4.37e-3 * f + 1.0)), kFs);
            double left = 0.0, right = 0.0;
            for (int k = 0; k < n; ++k)
            {
                const double l = band[1].process (band[0].process (y.l[(size_t) k]).bp).bp, r = band[3].process (band[2].process (y.r[(size_t) k]).bp).bp;
                left += k > n / 4 ? l * l : 0.0;
                right += k > n / 4 ? r * r : 0.0;
            }
            const double d = db (left / right);
            sum += d * d;
            above += f > 1000.0 ? d * d : 0.0;
            countAbove += f > 1000.0;
        }
        return std::pair (std::sqrt (sum / count), std::sqrt (above / countAbove));
    };
    for (auto quality : { Quality::Balanced, Quality::Ultra })
    {
        const auto before = colour (EngineVersion::V02, quality), now = colour (EngineVersion::V03, quality);
        INFO ("quality " << (int) quality << ": " << before.first << " dB, now " << now.first << "; above 1 kHz " << before.second << ", now " << now.second);
        CHECK (now.first < before.first);
        CHECK (now.second < 0.6 * before.second);
    }

    Signal clicks ((size_t) n);
    for (int i = 0; i < n; ++i)
        clicks[(size_t) i] = (i % 12000 == 0 ? 0.5f : 0.0f) + 0.01f * src[(size_t) i];
    auto smear = [&] (EngineVersion version) {
        const auto y = widened (version, clicks, 1.95);
        double s = 0.0, m = 0.0;
        for (int k = 48000; k + 12000 < n; k += 12000)
            for (int i = k; i < k + 1440; ++i)
            {
                s += std::pow ((double) y.l[(size_t) i] - y.r[(size_t) i], 2.0);
                m += std::pow ((double) y.l[(size_t) i] + y.r[(size_t) i], 2.0);
            }
        return db (s / m);
    };
    const double old = smear (EngineVersion::V02), fresh = smear (EngineVersion::V03);
    INFO ("side against mid in the 30 ms after a click: " << old << " dB, now " << fresh);
    CHECK (fresh < -28.0);
    CHECK (fresh < old - 15.0);
}

//==================================================================================================
TEST_CASE ("Doubles that vanish in mono: the fold-down is the lead alone, the stereo keeps their level", "[v03][doubling]")
{
    const int n = 4 * (int) kFs;
    const auto src = pink (n, 9);
    for (bool voice : { true, false })
        for (int voices : { 1, 2, 5 })
        {
            StereoParameters p;
            p.vocalOn = voice;
            p.doublerOn = ! voice;
            p.vocalVoices = p.doublerVoices = voices;
            p.vocalMix = p.doublerMix = 1.0;
            const auto kept = render (p, { src, src });
            p.vocalVanish = p.doublerVanish = 1.0;
            const auto gone = render (p, { src, src });
            double worst = 0.0;
            for (size_t i = 0; i < src.size(); ++i)
                worst = std::max (worst, (double) std::abs (0.5f * (gone.l[i] + gone.r[i]) - src[i]));
            auto doubles = [&] (const Stereo& y) { return power (combine (y.l, src, 1.0f, -1.0f), n / 4, n) + power (combine (y.r, src, 1.0f, -1.0f), n / 4, n); };
            INFO ((voice ? "voice doubler, " : "doubler, ") << voices << " voices: fold-down error " << worst << ", level " << db (doubles (gone) / doubles (kept)) << " dB");
            CHECK (worst < 1.0e-6);
            CHECK_THAT (db (doubles (gone) / doubles (kept)), WithinAbs (0.0, 1.5));
        }
}

TEST_CASE ("Doubler: a slow, deep modulation reaches its depth", "[v03][doubling]")
{
    // 30 cents at 0.02 Hz: the delay would have to move by 140 ms either way.
    const int n = 50 * (int) kFs;
    const auto src = sine (n, 500.0, kFs, 0.2f);
    auto reach = [&] (EngineVersion version) {
        StereoParameters p;
        p.engine = version;
        p.doublerOn = true;
        p.doublerVoices = 1;
        p.doublerMix = 1.0;
        p.doublerDetuneScale = p.doublerDrift = p.doublerAttack = p.doublerSpread = 0.0;
        p.doublerHpfHz = 20.0;
        p.doublerModRateHz = 0.02;
        p.doublerModCents = 30.0;
        const auto y = render (p, { src, src });
        // pitch of the double over stretches of half a second, from the phase against 500 Hz
        double lowest = 1.0e9, highest = -1.0e9;
        for (int s = 2; s < 96; ++s)
        {
            std::array<std::complex<double>, 2> z;
            for (int h = 0; h < 2; ++h)
                for (int i = 0; i < 2400; ++i)
                {
                    const int k = (int) (s * 0.5 * kFs) + h * 2400 + i;
                    z[(size_t) h] += (double) (y.l[(size_t) k] - src[(size_t) k]) * std::polar (0.5 - 0.5 * std::cos (kTwoPi * i / 2400.0), -kTwoPi * 500.0 * k / kFs);
                }
            const double cents = 1200.0 * std::log2 (1.0 + std::arg (z[1] * std::conj (z[0])) / (kTwoPi * 0.05) / 500.0);
            lowest = std::min (lowest, cents);
            highest = std::max (highest, cents);
        }
        return std::pair (lowest, highest);
    };
    const auto now = reach (EngineVersion::V03);
    INFO ("from " << now.first << " to " << now.second << " cents");
    CHECK_THAT (now.first, WithinAbs (-30.0, 3.0));
    CHECK_THAT (now.second, WithinAbs (30.0, 3.0));
}

//==================================================================================================
TEST_CASE ("Phase align: delay, polarity and all-pass differences are undone without touching the magnitude", "[v03][repair]")
{
    const int n = 9 * (int) kFs;
    const auto src = pink (n, 11);
    auto delayed = [] (const Signal& x, int d) {
        Signal y (x.size());
        for (size_t i = (size_t) d; i < x.size(); ++i)
            y[i] = x[i - (size_t) d];
        return y;
    };
    auto turned = [] (const Signal& x, double hz, double q) {
        AllPass2 a;
        a.setParameters (hz, q, kFs);
        Signal y (x.size());
        for (size_t i = 0; i < x.size(); ++i)
            y[i] = (float) a.process (x[i]);
        return y;
    };
    struct Case
    {
        const char* name;
        Stereo x;
        bool related;
    };
    const Case cases[] = {
        { "right 0.8 ms late", { src, delayed (src, 38) }, true },
        { "left 2.3 ms late, inverted", { combine (delayed (src, 110), src, -1.0f, 0.0f), src }, true },
        { "all-pass at 300 Hz on the right", { src, turned (src, 300.0, 0.7) }, true },
        { "all-pass at 500 Hz on the left, right 1 ms late", { turned (src, 500.0, 1.0), delayed (src, 48) }, true },
        { "all-passes at 150 and 2000 Hz", { src, turned (turned (src, 150.0, 0.7), 2000.0, 0.7) }, true },
        { "unrelated channels", { src, pink (n, 77) }, false },
    };
    for (const auto& c : cases)
    {
        StereoParameters p;
        p.repairOn = p.phaseAlign = true;
        const auto y = render (p, c.x);
        const int from = 6 * (int) kFs;
        const double before = stats (c.x.l, c.x.r, from, n).correlation(), after = stats (y.l, y.r, from, n).correlation();
        const double mono = db (4.0 * power (combine (y.l, y.r, 0.5f, 0.5f), from, n) / (2.0 * (power (y.l, from, n) + power (y.r, from, n))));
        INFO (c.name << ": correlation " << before << " > " << after << ", fold-down " << mono << " dB");
        if (c.related)
        {
            CHECK (after > 0.985);
            CHECK (mono > -0.1);
            for (double f : { 100.0, 250.0, 500.0, 1000.0, 2000.0, 4000.0 }) // no notch in either channel
                for (int side = 0; side < 2; ++side)
                    CHECK_THAT (db (power (bandOf (side == 0 ? y.l : y.r, f / 1.1, f * 1.1), from, n) / power (bandOf (src, f / 1.1, f * 1.1), from, n)), WithinAbs (0.0, 0.5));
        }
        else
        {
            REQUIRE (y.l == c.x.l); // nothing in common: nothing is done
            REQUIRE (y.r == c.x.r);
        }
    }
}

//==================================================================================================
TEST_CASE ("Guard per band: a narrow problem is held to the floor, the rest is left alone, mono does not change", "[v03][integrity]")
{
    const int n = 5 * (int) kFs;
    const auto centre = pink (n, 13), air = bandOf (noise (n, 14, 0.12f), 4500.0, 16000.0), ambience = bandOf (noise (n, 15, 0.05f), 300.0, 1200.0);
    Stereo x { centre, centre };
    for (size_t i = 0; i < x.l.size(); ++i)
    {
        x.l[i] += air[i] + ambience[i]; // the air is in opposite phase, the ambience harmless
        x.r[i] += -air[i] - ambience[i];
    }
    StereoParameters p;
    p.integrity = 1.0;
    p.correlationFloor = 0.2;
    // The floor holds in the bands of the analysis, the ones the report shows (12 dB per octave).
    auto measure = [&p, &x] {
        const auto engine = std::make_unique<StereoEngine>();
        auto y = render (p, x, kFs, 256, {}, engine.get());
        std::array<double, kAnalysisBands> c {};
        for (size_t b = 0; b < c.size(); ++b)
            c[b] = engine->telemetry().output.slowBands[b].correlation;
        return std::pair (std::move (y), c);
    };
    const auto [whole, one] = measure();
    p.guardPerBand = true;
    const auto [bands, six] = measure();
    p.integrity = 0.0;
    const auto [untouched, before] = measure();
    INFO ("4 - 10 kHz: " << before[4] << " without a guard, " << one[4] << " with one, " << six[4] << " per band; above: " << before[5] << ", " << one[5] << ", " << six[5]
                         << "; 500 - 1500 Hz: " << before[2] << ", " << one[2] << ", " << six[2]);
    CHECK (before[4] < -0.3);
    CHECK (one[4] < -0.2);
    CHECK_THAT (six[4], WithinAbs (0.2, 0.05));
    CHECK_THAT (six[5], WithinAbs (0.2, 0.05));
    CHECK_THAT (six[2], WithinAbs (before[2], 0.02));
    for (size_t i = 0; i < centre.size(); ++i)
        REQUIRE (std::abs (0.5f * (bands.l[i] + bands.r[i]) - centre[i]) < 1.0e-6f);
}

TEST_CASE ("Bass mono slopes: 12, 24 and 48 dB per octave, the mid stays flat, in minimum and in linear phase", "[v03][integrity]")
{
    const bool linear = GENERATE (false, true);
    const int which = GENERATE (0, 1, 2);
    StereoParameters p;
    p.monoBelowHz = 200.0;
    p.monoSlope = (BassSlope) which;
    p.linearPhase = linear;
    const auto S = spectrum (responses (p, true)[1]), M = spectrum (responses (p, false)[0]);
    auto level = [] (const std::vector<std::complex<double>>& H, double hz) { return 20.0 * std::log10 (std::abs (H[(size_t) std::lround (hz * 16384.0 / kFs)])); };
    const double slope = level (S, 100.0) - level (S, 50.0);
    INFO ((linear ? "linear" : "minimum") << " phase, choice " << which << ": side " << level (S, 50.0) << " dB at 50 Hz, " << level (S, 100.0) << " at 100, " << level (S, 200.0) << " at 200, " << level (S, 800.0) << " at 800");
    CHECK_THAT (slope, WithinAbs (12.0 * (1 << which), which == 0 ? 1.6 : 1.0));
    CHECK_THAT (level (S, 200.0), WithinAbs (-6.0, 0.2));
    CHECK_THAT (level (S, 1600.0), WithinAbs (0.0, 0.2));
    for (double hz = 30.0; hz < 18000.0; hz *= 1.2)
        CHECK_THAT (level (M, hz), WithinAbs (0.0, 0.02));
}

TEST_CASE ("Shaper 0.3: the curves of 0.2, and no phase between mid and side", "[v03][shaper]")
{
    const double focus = GENERATE (1.0, -0.6, 0.0), tilt = GENERATE (12.0, -5.0);
    StereoParameters p;
    p.shaperOn = true;
    p.centerFocus = focus;
    p.sideTiltDb = tilt;
    auto ratios = [&p] (EngineVersion version) {
        p.engine = version;
        const auto M = spectrum (responses (p, false)[0]), S = spectrum (responses (p, true)[1]);
        std::vector<std::complex<double>> r (M.size() / 2);
        for (size_t i = 0; i < r.size(); ++i)
            r[i] = S[i] / M[i];
        return r;
    };
    const auto before = ratios (EngineVersion::V02), now = ratios (EngineVersion::V03);
    double worstLevel = 0.0, worstPhase = 0.0, oldPhase = 0.0;
    for (size_t i = 12; i < (size_t) (18000.0 / kFs * 16384.0); ++i)
    {
        worstLevel = std::max (worstLevel, std::abs (20.0 * std::log10 (std::abs (now[i]) / std::abs (before[i]))));
        worstPhase = std::max (worstPhase, std::abs (std::arg (now[i])) * 180.0 / kPi);
        oldPhase = std::max (oldPhase, std::abs (std::arg (before[i])) * 180.0 / kPi);
    }
    INFO ("focus " << focus << ", tilt " << tilt << ": level against 0.2 " << worstLevel << " dB, phase between side and mid " << worstPhase << " degrees (0.2: " << oldPhase << ")");
    CHECK (worstLevel < 0.05);
    CHECK (worstPhase < 0.1);
    CHECK (oldPhase > 10.0);
}

//==================================================================================================
TEST_CASE ("Motion 0.3: random shapes with an offset and jumps of the host move the gain without steps", "[v03][motion]")
{
    const int n = 6 * (int) kFs;
    const Stereo x { Signal ((size_t) n, 0.25f), Signal ((size_t) n, 0.25f) }; // the gain itself, on a constant
    auto roughest = [&] (EngineVersion version, int shape, bool looping, double offset) {
        StereoParameters p;
        p.engine = version;
        p.motionOn = true;
        p.motionMode = MotionMode::Tremolo;
        p.motionDepth = 1.0;
        p.motionShape = shape;
        p.motionRateHz = 2.0;
        p.motionPhaseDeg = offset;
        p.motionSync = looping;
        p.motionBeats = 4.0;
        const auto engine = std::make_unique<StereoEngine>();
        auto& e = *engine;
        e.setParameters (p);
        e.prepare (kFs, 256);
        auto y = x;
        for (int off = 0; off < n; off += 256)
        {
            const double seconds = std::fmod (off / kFs, 1.37); // a loop that does not fit the cycle
            e.setTransport (120.0, (looping ? seconds : off / kFs) * 2.0, true);
            e.setParameters (p);
            e.process (y.l.data() + off, y.r.data() + off, std::min (256, n - off));
        }
        double step = 0.0;
        for (size_t i = (size_t) (0.2 * kFs); i < y.l.size(); ++i)
            step = std::max ({ step, (double) std::abs (y.l[i] - y.l[i - 1]), (double) std::abs (y.r[i] - y.r[i - 1]) });
        return step / 0.25;
    };
    // largest change of gain from one sample to the next
    CHECK (roughest (EngineVersion::V03, 4, false, 120.0) < 0.002);
    CHECK (roughest (EngineVersion::V02, 4, false, 120.0) > 0.05); // what it corrects
    CHECK (roughest (EngineVersion::V03, 5, false, 120.0) < 0.02);
    for (int shape = 0; shape < 6; ++shape)
        CHECK (roughest (EngineVersion::V03, shape, true, 90.0) < 0.02);
    CHECK (roughest (EngineVersion::V02, 0, true, 0.0) > 0.05);
}

TEST_CASE ("ASCE Auto does not depend on the host's block size", "[v03][asce]")
{
    const int n = 8 * (int) kFs;
    // an out-of-phase bass and an image off centre: two corrections engage
    const auto voice = pink (n, 17, 0.12f), bass = sine (n, 60.0, kFs, 0.15f);
    Stereo x { Signal ((size_t) n), Signal ((size_t) n) };
    for (size_t i = 0; i < x.l.size(); ++i)
    {
        x.l[i] = voice[i] + bass[i];
        x.r[i] = 0.5f * voice[i] - bass[i];
    }
    StereoParameters p;
    p.asce = AsceMode::Auto;
    const auto engine = std::make_unique<StereoEngine>();
    auto& e = *engine;
    const auto reference = render (p, x, kFs, 2048, {}, &e);
    REQUIRE (e.telemetry().autoAmount[(size_t) DefectType::LowFrequencySide] > 0.5f);
    REQUIRE (reference.l != x.l);
    for (int block : { 64, 441 })
    {
        const auto y = render (p, x, kFs, block);
        REQUIRE (y.l == reference.l);
        REQUIRE (y.r == reference.r);
    }
}

//==================================================================================================
TEST_CASE ("Auto gain and matched bypass: the same loudness, whatever the processing adds", "[v03][loudness]")
{
    const int n = 9 * (int) kFs, from = 5 * (int) kFs;
    const auto a = pink (n, 19), b = pink (n, 20, 0.05f);
    const Stereo x { combine (a, b, 1.0f, 1.0f), combine (a, b, 1.0f, -1.0f) };
    const std::function<void (StereoParameters&)> cases[] = {
        [] (StereoParameters& p) { p.width = 2.0; p.sideGainDb = 6.0; },
        [] (StereoParameters& p) { p.midGainDb = -9.0; p.sideGainDb = 9.0; },
        [] (StereoParameters& p) { p.doublerOn = true; p.doublerMix = 1.0; p.doublerVoices = 4; },
    };
    for (const auto& set : cases)
    {
        StereoParameters p;
        set (p);
        const double plain = loudness (render (p, x), from);
        p.autoGain = true;
        CHECK_THAT (loudness (render (p, x), from), WithinAbs (loudness (x, from), 0.3));
        p.autoGain = false;
        p.matchedBypass = p.bypass = true;
        CHECK_THAT (loudness (render (p, x), from), WithinAbs (plain, 0.3));
    }
}

TEST_CASE ("Speakers: the phone is mono and has no bass, the club hears one bass and two tops", "[v03][monitor]")
{
    const int n = 2 * (int) kFs;
    const Stereo x { pink (n, 23), pink (n, 24) };
    StereoParameters p;
    p.speaker = Speaker::Phone;
    const auto phone = render (p, x);
    for (size_t i = 1000; i < phone.l.size(); ++i) // after the 20 ms of the switch
        REQUIRE (phone.l[i] == phone.r[i]);
    const auto mono = combine (x.l, x.r, 0.5f, 0.5f);
    CHECK (db (power (bandOf (phone.l, 60.0, 120.0), n / 4, n) / power (bandOf (mono, 60.0, 120.0), n / 4, n)) < -35.0);
    CHECK_THAT (db (power (bandOf (phone.l, 1000.0, 1300.0), n / 4, n) / power (bandOf (mono, 1000.0, 1300.0), n / 4, n)), WithinAbs (0.8, 1.5));
    p.speaker = Speaker::Club;
    const auto club = render (p, x);
    CHECK (stats (bandOf (club.l, 20.0, 60.0), bandOf (club.r, 20.0, 60.0), n / 4, n).correlation() > 0.98);
    CHECK_THAT (stats (bandOf (club.l, 1000.0, 4000.0), bandOf (club.r, 1000.0, 4000.0), n / 4, n).correlation(), WithinAbs (0.0, 0.1));
    p.bypass = true; // the bypassed signal goes round the loudspeaker, as it does round the monitor
    const auto bypassed = render (p, x);
    REQUIRE (bypassed.l == x.l);
}

//==================================================================================================
TEST_CASE ("Centre extraction: takes the centre out of the sides, exact at equal levels", "[v03][centre]")
{
    const int n = 5 * (int) kFs;
    // a "voice" of gliding partials in the centre, two different instruments left and right
    Signal voice ((size_t) n), left ((size_t) n), right ((size_t) n);
    double p1 = 0.0, p2 = 0.0, p3 = 0.0;
    for (int i = 0; i < n; ++i)
    {
        const double t = i / kFs;
        p1 += 220.0 * std::exp2 (0.04 * std::sin (kTwoPi * 5.0 * t)) / kFs;
        p2 += (std::fmod (t, 1.0) < 0.5 ? 147.0 : 165.0) / kFs;
        p3 += (std::fmod (t, 0.8) < 0.4 ? 311.0 : 277.0) / kFs;
        double a = 0.0, b = 0.0, c = 0.0;
        for (int k = 1; k < 14; ++k)
        {
            a += std::sin (kTwoPi * k * p1 + k) / k;
            b += std::sin (kTwoPi * k * p2 + 2.0 * k) / k;
            c += std::sin (kTwoPi * k * p3 + 3.0 * k) / k;
        }
        voice[(size_t) i] = 0.1f * (float) a;
        left[(size_t) i] = 0.08f * (float) b;
        right[(size_t) i] = 0.08f * (float) c;
    }
    const Stereo x { combine (voice, left, 1.0f, 1.0f), combine (voice, right, 1.0f, 1.0f) };
    StereoParameters p;
    p.centreOn = true;
    p.sidesDb = -60.0;
    p.quality = GENERATE (Quality::Balanced, Quality::LowLatency);
    const auto engine = std::make_unique<StereoEngine>();
    auto& e = *engine;
    const auto y = render (p, x, kFs, 256, {}, &e);
    const int late = e.latencyFor (p);
    REQUIRE (late == (p.quality == Quality::Balanced ? 1024 : 512));
    REQUIRE (y.l == y.r); // the centre alone is mono
    double error = 0.0, before = 0.0, signal = 0.0;
    for (int i = (int) kFs; i + late < n; ++i)
    {
        const double v = voice[(size_t) i];
        signal += v * v;
        error += std::pow (y.l[(size_t) (i + late)] - v, 2.0);
        before += std::pow (0.5 * (x.l[(size_t) i] + x.r[(size_t) i]) - v, 2.0);
    }
    INFO ("signal to error: mid " << db (signal / before) << " dB, extracted " << db (signal / error) << " dB");
    CHECK (db (signal / error) > db (signal / before) + 6.0);

    p.sidesDb = 0.0;
    p.centreDb = -60.0; // the voice removed
    const auto without = render (p, x);
    double left1 = 0.0, wanted = 0.0;
    for (int i = (int) kFs; i + late < n; ++i)
    {
        left1 += std::pow (without.l[(size_t) (i + late)] - left[(size_t) i], 2.0);
        wanted += std::pow (left[(size_t) i], 2.0);
    }
    INFO ("left without the centre: " << db (wanted / left1) << " dB");
    CHECK (db (wanted / left1) > 6.0);
}

TEST_CASE ("True-peak limiter: holds the ceiling between the samples, and does nothing below it", "[v03][limiter]")
{
    TruePeakLimiter limiter;
    const double fs = GENERATE (44100.0, 48000.0, 96000.0);
    limiter.prepare (fs);
    limiter.setParameters (-1.0, 120.0);
    const int n = (int) (0.8 * fs);
    // true peak at 16 x with a long kernel
    auto truePeak = [n] (const std::vector<double>& x) {
        constexpr int half = 48, phases = 16;
        std::array<std::array<double, 2 * half>, phases> h {};
        for (int p = 0; p < phases; ++p)
        {
            double sum = 0.0;
            for (int i = 0; i < 2 * half; ++i)
            {
                const double t = i - (half - 1) - p / (double) phases, u = t / half;
                h[(size_t) p][(size_t) i] = (std::abs (t) < 1.0e-12 ? 1.0 : std::sin (kPi * t) / (kPi * t)) * std::pow (std::cos (0.5 * kPi * std::clamp (u, -1.0, 1.0)), 2.0);
                sum += h[(size_t) p][(size_t) i];
            }
            for (auto& v : h[(size_t) p])
                v /= sum;
        }
        double best = 0.0;
        for (int i = 2000; i < n - 2000; ++i)
        {
            if (std::max (std::abs (x[(size_t) i]), std::abs (x[(size_t) (i + 1)])) < 0.4 * best)
                continue;
            for (const auto& c : h)
            {
                double y = 0.0;
                for (int k = 0; k < 2 * half; ++k)
                    y += c[(size_t) k] * x[(size_t) (i + k - (half - 1))];
                best = std::max (best, std::abs (y));
            }
        }
        return best;
    };
    struct Case
    {
        const char* name;
        std::function<double (int)> x;
    };
    auto rough = noise (n, 41, 1.0f);
    {
        Svf a, b;
        a.setParameters (18000.0, 0.54, fs);
        b.setParameters (18000.0, 1.31, fs);
        for (auto& v : rough)
            v = (float) (1.5 * b.process (a.process (v).lp).lp);
    }
    const Case cases[] = {
        { "noise below 18 kHz", [&rough] (int i) { return (double) rough[(size_t) i]; } },
        { "sine at fs / 4 between the samples", [] (int i) { return 1.4 * std::sin (0.5 * kPi * i + 0.25 * kPi); } },
        { "bursts", [fs] (int i) { return 1.6 * std::sin (kTwoPi * 3000.0 * i / fs) * (i % 6000 < 900 ? 1.0 : 0.1); } },
    };
    for (const auto& c : cases)
    {
        limiter.reset();
        std::vector<double> in ((size_t) n), out ((size_t) n);
        for (int i = 0; i < n; ++i)
        {
            double l = c.x (i), r = 0.5 * l;
            in[(size_t) i] = l;
            limiter.process (l, r);
            out[(size_t) i] = l;
            REQUIRE_THAT (r, WithinAbs (0.5 * l, 1.0e-12)); // one gain for both channels
        }
        INFO (c.name << " at " << fs << ": " << 20.0 * std::log10 (truePeak (in)) << " dBTP in, " << 20.0 * std::log10 (truePeak (out)) << " dBTP out");
        CHECK (truePeak (in) > 1.1);
        CHECK (20.0 * std::log10 (truePeak (out)) < -0.93);
        CHECK (20.0 * std::log10 (truePeak (out)) > -1.35);
    }
    // below the ceiling: the input, bit for bit, delayed; and back to it after a peak
    limiter.reset();
    std::vector<double> y ((size_t) (3 * n));
    for (int i = 0; i < 3 * n; ++i)
    {
        double l = (i > 1000 && i < 1100 ? 4.0 : 0.5) * std::sin (0.13 * i), r = l;
        limiter.process (l, r);
        y[(size_t) i] = l;
    }
    for (int i = 0; i < 700; ++i)
        REQUIRE (y[(size_t) (i + limiter.latency())] == 0.5 * std::sin (0.13 * i));
    for (int i = 3 * n - 1000; i < 3 * n; ++i)
        REQUIRE (y[(size_t) i] == 0.5 * std::sin (0.13 * (i - limiter.latency())));
}
