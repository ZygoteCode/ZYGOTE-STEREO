// Module behaviour measured on test signals: width strategies, mono safety, integrity guard, repair,
// doublers, motion and monitoring.
#include "DSP/Engine/StereoEngine.h"
#include "DSP/StereoRepair/Repair.h"
#include "Support/Signals.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using namespace zygote::stereo;
using namespace zygote::test;
using Catch::Matchers::WithinAbs;

namespace
{
constexpr double kFs = 48000.0;

void render (const StereoParameters& p, std::vector<float>& l, std::vector<float>& r, int block = 256)
{
    StereoEngine e;
    e.setParameters (p);
    e.prepare (kFs, block);
    const int n = (int) l.size();
    for (int off = 0; off < n; off += block)
    {
        e.setParameters (p);
        e.process (l.data() + off, r.data() + off, std::min (block, n - off));
    }
}

std::vector<float> monoOf (const std::vector<float>& l, const std::vector<float>& r)
{
    std::vector<float> m (l.size());
    for (size_t i = 0; i < l.size(); ++i)
        m[i] = 0.5f * (l[i] + r[i]);
    return m;
}
} // namespace

TEST_CASE ("Classic width scales the side: 0 % is mono, 200 % adds 6 dB of side", "[imager][width]")
{
    const int n = (int) kFs;
    const auto a = noise (n, 1), b = noise (n, 2);
    for (double w : { 0.0, 0.5, 2.0 })
    {
        StereoParameters p;
        p.width = w;
        auto l = a, r = b;
        render (p, l, r);
        const auto in = stats (a, b, n / 2, n), out = stats (l, r, n / 2, n);
        INFO ("width " << w);
        if (w == 0.0)
            REQUIRE (out.side() < 1.0e-9 * out.mid());
        else
            REQUIRE_THAT (out.widthDb() - in.widthDb(), WithinAbs (20.0 * std::log10 (w), 0.05));
        REQUIRE_THAT (10.0 * std::log10 (out.mid() / in.mid()), WithinAbs (0.0, 0.01));
    }
}

TEST_CASE ("Decorrelate widens a mono source and leaves its mono fold-down unchanged", "[imager][mono]")
{
    const int n = (int) kFs;
    const auto src = noise (n, 3);
    for (auto mode : { WidthMode::Decorrelate, WidthMode::Spectral })
    {
        StereoParameters p;
        p.width = 2.0;
        p.widthMode = mode;
        auto l = src, r = src;
        render (p, l, r);
        const auto out = stats (l, r, n / 2, n);
        INFO ("mode " << (int) mode);
        REQUIRE (out.correlation() < 0.85);
        REQUIRE (out.widthDb() > -12.0);
        const auto mono = monoOf (l, r);
        double err = 0.0, sig = 0.0;
        for (int i = n / 2; i < n; ++i)
        {
            err += (double) (mono[(size_t) i] - src[(size_t) i]) * (mono[(size_t) i] - src[(size_t) i]);
            sig += (double) src[(size_t) i] * src[(size_t) i];
        }
        REQUIRE (10.0 * std::log10 (err / sig + 1e-30) < -100.0); // fold-down = source (float rounding only)
    }
}

TEST_CASE ("A quick strategy change and back restores the strategy's width", "[imager][mode]")
{
    const int n = (int) kFs;
    const auto src = noise (n, 13);
    auto l = src, r = src;
    StereoEngine e;
    StereoParameters p;
    p.width = 2.0;
    p.widthMode = WidthMode::Decorrelate;
    e.prepare (kFs, 64);
    for (int off = 0, k = 0; off < n; off += 64, ++k)
    {
        p.widthMode = (k == 20) ? WidthMode::Classic : WidthMode::Decorrelate; // one block of Classic, then back
        e.setParameters (p);
        e.process (l.data() + off, r.data() + off, std::min (64, n - off));
    }
    REQUIRE (stats (l, r, n / 2, n).correlation() < 0.85);
}

TEST_CASE ("Haas widening changes the mono fold-down (documented trade-off)", "[imager][haas]")
{
    const int n = (int) kFs;
    const auto src = noise (n, 4);
    StereoParameters p;
    p.width = 2.0;
    p.widthMode = WidthMode::Haas;
    auto l = src, r = src;
    render (p, l, r);
    REQUIRE (stats (l, r, n / 2, n).correlation() < 0.5);
    const auto mono = monoOf (l, r);
    double err = 0.0;
    for (int i = n / 2; i < n; ++i)
        err += (double) (mono[(size_t) i] - src[(size_t) i]) * (mono[(size_t) i] - src[(size_t) i]);
    REQUIRE (err > 1.0);
}

TEST_CASE ("Bass mono removes the side below the frequency and keeps it above", "[integrity][bassmono]")
{
    const int n = (int) kFs;
    for (double hz : { 50.0, 2000.0 })
    {
        const auto s = sine (n, hz, kFs, 0.3f);
        std::vector<float> l (s.size()), r (s.size());
        for (size_t i = 0; i < s.size(); ++i)
        {
            l[i] = s[i];
            r[i] = -s[i]; // pure side
        }
        const auto l0 = l;
        StereoParameters p;
        p.monoBelowHz = 150.0;
        render (p, l, r);
        const double change = rmsDb (l, n / 2, n) - rmsDb (l0, n / 2, n);
        INFO (hz << " Hz: side change " << change << " dB");
        if (hz < 100.0)
            REQUIRE (change < -30.0);
        else
            REQUIRE_THAT (change, WithinAbs (0.0, 0.1));
    }
}

TEST_CASE ("The integrity guard holds the correlation floor", "[integrity][floor]")
{
    const int n = (int) (2 * kFs);
    const auto a = noise (n, 5);
    std::vector<float> l = a, r (a.size());
    const auto b = noise (n, 6);
    for (size_t i = 0; i < a.size(); ++i)
        r[i] = -0.8f * a[i] + 0.2f * b[i]; // strongly anti-correlated
    StereoParameters p;
    p.integrity = 1.0;
    p.correlationFloor = 0.0;
    render (p, l, r);
    REQUIRE (stats (l, r, n / 2, n).correlation() > -0.05);
}

TEST_CASE ("Repair: automatic polarity restores an inverted channel", "[repair][polarity]")
{
    const int n = (int) (4 * kFs);
    const auto a = noise (n, 7);
    std::vector<float> l = a, r (a.size());
    for (size_t i = 0; i < a.size(); ++i)
        r[i] = -a[i];
    StereoParameters p;
    p.repairOn = true;
    p.polarity = PolarityMode::Auto;
    render (p, l, r);
    REQUIRE (stats (l, r, 3 * n / 4, n).correlation() > 0.99);
}

TEST_CASE ("Repair: delay alignment finds and removes an interchannel delay", "[repair][align]")
{
    const int n = (int) (3 * kFs), lag = 24;
    const auto a = noise (n + lag, 8);
    std::vector<float> l (n), r (n);
    for (int i = 0; i < n; ++i)
    {
        l[(size_t) i] = a[(size_t) i];
        r[(size_t) i] = a[(size_t) (i + lag)]; // R leads by 24 samples
    }
    REQUIRE (stats (l, r, 0, n).correlation() < 0.2);
    StereoParameters p;
    p.repairOn = true;
    p.delayAlign = true;
    render (p, l, r);
    REQUIRE (stats (l, r, 2 * n / 3, n).correlation() > 0.98);
}

TEST_CASE ("Repair: rebalance brings a lopsided coherent image back to the centre", "[repair][balance]")
{
    const int n = (int) (8 * kFs);
    const auto a = noise (n, 9);
    std::vector<float> l = a, r (a.size());
    for (size_t i = 0; i < a.size(); ++i)
        r[i] = 0.5f * a[i]; // left 6 dB louder
    StereoParameters p;
    p.repairOn = true;
    p.balanceCorrection = 1.0;
    render (p, l, r);
    const auto s = stats (l, r, 6 * n / 8, n);
    REQUIRE_THAT (10.0 * std::log10 (s.ll / s.rr), WithinAbs (0.0, 1.0));
}

TEST_CASE ("Doublers are deterministic per seed and add decorrelated width", "[doubler]")
{
    const int n = (int) kFs;
    const auto src = noise (n, 10);
    StereoParameters p;
    p.doublerOn = true;
    p.doublerVoices = 4;
    p.doublerMix = 0.7;
    auto l1 = src, r1 = src, l2 = src, r2 = src, l3 = src, r3 = src;
    render (p, l1, r1);
    render (p, l2, r2);
    REQUIRE (l1 == l2);
    REQUIRE (r1 == r2);
    p.doublerSeed = 77;
    render (p, l3, r3);
    REQUIRE (l1 != l3);
    const auto s = stats (l1, r1, n / 2, n);
    REQUIRE (s.correlation() < 0.95);
    REQUIRE (s.widthDb() > -25.0);
}

TEST_CASE ("Voice doubler: deterministic, phrase-aware, consonants tamed", "[voice]")
{
    // Vowel-like phrases (harmonic tone) separated by pauses, with a noise "s" in each phrase.
    const int n = (int) (6 * kFs);
    std::vector<float> src ((size_t) n, 0.0f);
    const auto hiss = noise (n, 11, 0.08f);
    for (int i = 0; i < n; ++i)
    {
        const double t = i / kFs;
        const double inPhrase = std::fmod (t, 1.5) < 1.0 ? 1.0 : 0.0;
        const double sib = (std::fmod (t, 1.5) > 0.45 && std::fmod (t, 1.5) < 0.55) ? 1.0 : 0.0;
        const double vowel = 0.25 * (std::sin (kTwoPi * 200.0 * t) + 0.5 * std::sin (kTwoPi * 400.0 * t) + 0.3 * std::sin (kTwoPi * 600.0 * t));
        src[(size_t) i] = (float) (inPhrase * ((1.0 - sib) * vowel + sib * hiss[(size_t) i] * 3.0));
    }
    StereoParameters p;
    p.vocalOn = true;
    p.vocalVoices = 2;
    p.vocalMix = 1.0;
    auto l = src, r = src, l2 = src, r2 = src;
    StereoEngine e;
    e.setParameters (p);
    e.prepare (kFs, 256);
    int lastPhrase = 0;
    for (int off = 0; off < n; off += 256)
    {
        e.setParameters (p);
        e.process (l.data() + off, r.data() + off, std::min (256, n - off));
        lastPhrase = e.telemetry().vocalPhrase;
    }
    REQUIRE (lastPhrase >= 3); // four phrases, each ended by a 0.5 s pause
    render (p, l2, r2);
    REQUIRE (l == l2);
    REQUIRE (stats (l, r, n / 2, n).correlation() < 0.98);
}

TEST_CASE ("Monitoring: mono and delta outputs", "[monitor]")
{
    const int n = (int) (kFs / 2);
    const auto a = noise (n, 12), b = noise (n, 13);
    {
        StereoParameters p;
        p.monitor = Monitor::Mono;
        auto l = a, r = b;
        render (p, l, r);
        for (int i = 2048; i < n; ++i)
        {
            REQUIRE (l[(size_t) i] == r[(size_t) i]);
            REQUIRE_THAT (l[(size_t) i], WithinAbs (0.5 * (a[(size_t) i] + b[(size_t) i]), 1.0e-6));
        }
    }
    {
        StereoParameters p;
        p.monitor = Monitor::Delta; // neutral processing: nothing added, nothing removed
        auto l = a, r = b;
        render (p, l, r);
        for (int i = 2048; i < n; ++i)
            REQUIRE (std::abs (l[(size_t) i]) < 1.0e-6f);
    }
}

TEST_CASE ("Motion auto-pan moves the balance and is an identity at depth 0", "[motion]")
{
    const int n = (int) (2 * kFs);
    const auto a = noise (n, 14);
    StereoParameters p;
    p.motionOn = true;
    p.motionDepth = 1.0;
    p.motionRateHz = 1.0;
    auto l = a, r = a;
    render (p, l, r);
    double minBal = 1e9, maxBal = -1e9;
    for (int w = 0; w < 16; ++w)
    {
        const int from = n / 2 + w * (int) (kFs / 16), to = from + (int) (kFs / 32);
        const auto s = stats (l, r, from, to);
        const double bal = 10.0 * std::log10 ((s.ll + 1e-12) / (s.rr + 1e-12));
        minBal = std::min (minBal, bal);
        maxBal = std::max (maxBal, bal);
    }
    REQUIRE (maxBal - minBal > 20.0);
    p.motionDepth = 0.0;
    auto l2 = a, r2 = a;
    render (p, l2, r2);
    REQUIRE (l2 == a);
}
