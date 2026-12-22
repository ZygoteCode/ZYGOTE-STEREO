// Loudness (BS.1770-4) and true-peak meters, and the v0.1 additions to the engine: M/S input / output,
// channel swap, safety clip, bass-mono Fold, per-band pan, decorrelation transient guard, ASCE Auto.
#include "DSP/Analysis/Loudness.h"
#include "DSP/Engine/StereoEngine.h"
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

double power (const std::vector<float>& x, int from, int to)
{
    double s = 0.0;
    for (int i = from; i < to; ++i)
        s += (double) x[(size_t) i] * x[(size_t) i];
    return s / std::max (1, to - from);
}
} // namespace

TEST_CASE ("K-weighting at 48 kHz equals the BS.1770-4 coefficient tables", "[loudness]")
{
    DirectBiquad shelf, hp;
    designKWeighting (48000.0, shelf, hp);
    REQUIRE_THAT (shelf.b0, WithinAbs (1.53512485958697, 1.0e-6));
    REQUIRE_THAT (shelf.b1, WithinAbs (-2.69169618940638, 1.0e-6));
    REQUIRE_THAT (shelf.b2, WithinAbs (1.19839281085285, 1.0e-6));
    REQUIRE_THAT (shelf.a1, WithinAbs (-1.69065929318241, 1.0e-6));
    REQUIRE_THAT (shelf.a2, WithinAbs (0.73248077421585, 1.0e-6));
    REQUIRE_THAT (hp.a1, WithinAbs (-1.99004745483398, 1.0e-6));
    REQUIRE_THAT (hp.a2, WithinAbs (0.99007225036621, 1.0e-6));
}

TEST_CASE ("Loudness: a 0 dBFS 997 Hz sine on both channels reads 0 LUFS in stereo and in mono", "[loudness]")
{
    for (double fs : { 44100.0, 48000.0, 96000.0 })
    {
        LoudnessMeter m;
        m.prepare (fs);
        const int n = (int) (5.0 * fs);
        for (int i = 0; i < n; ++i)
        {
            const double x = std::sin (2.0 * kPi * 997.0 * i / fs);
            m.push (x, x);
        }
        INFO ("fs " << fs);
        REQUIRE_THAT (m.get().shortTerm, WithinAbs (0.0, 0.1));
        REQUIRE_THAT (m.get().momentary, WithinAbs (0.0, 0.1));
        REQUIRE_THAT (m.get().integrated, WithinAbs (0.0, 0.1));
        REQUIRE_THAT (m.get().monoShortTerm, WithinAbs (0.0, 0.1)); // identical channels: no mono gap
    }
}

TEST_CASE ("Loudness: one channel reads -3.01 LUFS; out-of-phase content vanishes in the mono reading", "[loudness]")
{
    LoudnessMeter one, anti, uncorrelated;
    for (auto* m : { &one, &anti, &uncorrelated })
        m->prepare (kFs);
    const auto a = noise ((int) (5 * kFs), 21, 0.25f), b = noise ((int) (5 * kFs), 22, 0.25f);
    for (int i = 0; i < (int) (5 * kFs); ++i)
    {
        const double x = std::sin (2.0 * kPi * 997.0 * i / kFs);
        one.push (x, 0.0);
        anti.push (x, -x);
        uncorrelated.push (a[(size_t) i], b[(size_t) i]);
    }
    REQUIRE_THAT (one.get().shortTerm, WithinAbs (-3.01, 0.1));
    REQUIRE (anti.get().monoShortTerm < -100.0f);
    REQUIRE_THAT (uncorrelated.get().monoShortTerm - uncorrelated.get().shortTerm, WithinAbs (-3.0, 0.3));
}

TEST_CASE ("True peak: an inter-sample peak is found where the sample peak misses it", "[truepeak]")
{
    TruePeakMeter tp;
    tp.prepare();
    double samplePeak = 0.0;
    for (int i = 0; i < 4800; ++i)
    {
        const double x = std::sin (2.0 * kPi * 0.25 * i + kPi / 4.0); // fs/4, samples at +-0.707
        samplePeak = std::max (samplePeak, std::abs (x));
        tp.push (x, x);
    }
    REQUIRE_THAT (20.0 * std::log10 (samplePeak), WithinAbs (-3.01, 0.05));
    REQUIRE_THAT (20.0 * std::log10 (tp.takePeak()), WithinAbs (0.0, 0.25));
}

TEST_CASE ("M/S input decoded and M/S output encoded give back the input; swap exchanges the channels", "[io]")
{
    const int n = (int) kFs;
    const auto a = noise (n, 23), b = noise (n, 24);
    {
        StereoParameters p;
        p.inputMode = ChannelMode::MidSide;
        p.outputMode = ChannelMode::MidSide;
        auto l = a, r = b;
        render (p, l, r);
        double err = 0.0;
        for (int i = 0; i < n; ++i)
            err = std::max ({ err, (double) std::abs (l[(size_t) i] - a[(size_t) i]), (double) std::abs (r[(size_t) i] - b[(size_t) i]) });
        REQUIRE (err < 1.0e-6);
    }
    {
        StereoParameters p;
        p.inputMode = ChannelMode::MidSide; // L carries M, R carries S: decoded
        std::vector<float> l = a, r (a.size(), 0.0f);
        render (p, l, r);
        for (int i = n / 2; i < n; i += 997)
        {
            REQUIRE_THAT (l[(size_t) i], WithinAbs (a[(size_t) i] * kSqrtHalf, 1.0e-6));
            REQUIRE_THAT (r[(size_t) i], WithinAbs (a[(size_t) i] * kSqrtHalf, 1.0e-6));
        }
    }
    {
        StereoParameters p;
        p.swapChannels = true;
        auto l = a, r = b;
        render (p, l, r);
        for (int i = n / 2; i < n; i += 991)
        {
            REQUIRE (l[(size_t) i] == b[(size_t) i]);
            REQUIRE (r[(size_t) i] == a[(size_t) i]);
        }
    }
}

TEST_CASE ("Safety clip keeps the output under the ceiling and leaves quiet signals alone", "[ceiling]")
{
    const int n = (int) kFs;
    auto loud = sine (n, 440.0, kFs, 2.0f), quiet = sine (n, 440.0, kFs, 0.1f);
    StereoParameters p;
    p.ceilingOn = true;
    p.ceilingDb = -1.0;
    auto l = loud, r = loud;
    render (p, l, r);
    float peak = 0.0f;
    for (int i = n / 4; i < n; ++i)
        peak = std::max (peak, std::abs (l[(size_t) i]));
    REQUIRE (20.0 * std::log10 (peak) <= -1.0 + 1.0e-3);
    auto ql = quiet, qr = quiet;
    render (p, ql, qr);
    for (int i = n / 4; i < n; i += 101)
        REQUIRE (ql[(size_t) i] == quiet[(size_t) i]);
}

TEST_CASE ("Bass mono Fold keeps an out-of-phase bass that Cut deletes", "[integrity][fold]")
{
    const int n = (int) (3 * kFs);
    const auto s = sine (n, 50.0, kFs, 0.3f);
    std::vector<float> l0 (s.size()), r0 (s.size());
    for (size_t i = 0; i < s.size(); ++i)
    {
        l0[i] = s[i];
        r0[i] = -s[i];
    }
    for (auto mode : { BassMonoMode::Cut, BassMonoMode::Fold })
    {
        StereoParameters p;
        p.monoBelowHz = 150.0;
        p.monoMode = mode;
        auto l = l0, r = r0;
        render (p, l, r);
        const double changeDb = 10.0 * std::log10 ((power (l, 2 * n / 3, n) + 1e-30) / power (l0, 2 * n / 3, n));
        double corr = 0.0, el = 0.0, er = 0.0;
        for (int i = 2 * n / 3; i < n; ++i)
        {
            corr += (double) l[(size_t) i] * r[(size_t) i];
            el += (double) l[(size_t) i] * l[(size_t) i];
            er += (double) r[(size_t) i] * r[(size_t) i];
        }
        INFO ((mode == BassMonoMode::Cut ? "cut" : "fold") << ": level change " << changeDb << " dB");
        if (mode == BassMonoMode::Cut)
            REQUIRE (changeDb < -30.0);
        else
        {
            REQUIRE_THAT (changeDb, WithinAbs (0.0, 1.0));
            REQUIRE (corr / std::sqrt (el * er) > 0.99); // now mono, in phase
        }
    }
}

TEST_CASE ("Per-band pan moves only its band", "[imager][bandpan]")
{
    const int n = (int) kFs;
    const auto lo = sine (n, 200.0, kFs, 0.3f), hi = sine (n, 6000.0, kFs, 0.3f);
    std::vector<float> l (lo.size()), r (lo.size());
    for (size_t i = 0; i < lo.size(); ++i)
        l[i] = r[i] = lo[i] + hi[i];
    StereoParameters p;
    p.bands = 2;
    p.crossoverHz[0] = 1500.0;
    p.bandPan[1] = 1.0; // the high band hard right
    render (p, l, r);
    // Left channel: the 6 kHz tone gone, the 200 Hz tone kept; right channel: both.
    auto toneDb = [&] (const std::vector<float>& x, double hz) {
        double re = 0.0, im = 0.0;
        for (int i = n / 2; i < n; ++i)
        {
            re += x[(size_t) i] * std::cos (2.0 * kPi * hz * i / kFs);
            im += x[(size_t) i] * std::sin (2.0 * kPi * hz * i / kFs);
        }
        return 20.0 * std::log10 (2.0 * std::sqrt (re * re + im * im) / (n / 2) + 1e-12);
    };
    REQUIRE (toneDb (l, 6000.0) < -40.0);
    REQUIRE_THAT (toneDb (l, 200.0), WithinAbs (20.0 * std::log10 (0.3), 0.3));
    REQUIRE_THAT (toneDb (r, 6000.0), WithinAbs (20.0 * std::log10 (0.3) + 3.01, 0.3)); // constant power: +3 dB on one side
}

TEST_CASE ("Transient guard: less decorrelated side on attacks, the same on sustained sound", "[imager][guard]")
{
    const int n = (int) (2 * kFs);
    // Clicks every 250 ms on a quiet sustained tone.
    std::vector<float> x (n);
    const auto tone = sine (n, 330.0, kFs, 0.05f);
    for (int i = 0; i < n; ++i)
        x[(size_t) i] = tone[(size_t) i] + ((i % 12000) < 48 ? 0.8f * std::exp (-(float) (i % 12000) / 12.0f) : 0.0f);
    auto sideOnAttacks = [&] (double guard) {
        StereoParameters p;
        p.width = 2.0;
        p.widthMode = WidthMode::Decorrelate;
        p.decorrelationGuard = guard;
        auto l = x, r = x;
        render (p, l, r);
        double att = 0.0, sus = 0.0;
        for (int i = n / 2; i < n; ++i)
        {
            const double s = 0.5 * (l[(size_t) i] - r[(size_t) i]);
            const int phase = i % 12000;
            if (phase < 600)
                att += s * s; // the 12.5 ms after each click
            else if (phase >= 7200)
                sus += s * s; // from 150 ms after the click: past the guard's release
        }
        return std::make_pair (att, sus);
    };
    const auto off = sideOnAttacks (0.0), on = sideOnAttacks (1.0);
    REQUIRE (10.0 * std::log10 (on.first / off.first) < -3.0);         // attacks: at least 3 dB less side
    REQUIRE_THAT (10.0 * std::log10 (on.second / off.second), WithinAbs (0.0, 1.5)); // sustain: about the same
}

TEST_CASE ("ASCE Auto engages bass mono on side energy in the bass; Assist leaves it alone", "[asce]")
{
    const int n = (int) (8 * kFs);
    const auto a = sine (n, 60.0, kFs, 0.3f);
    const auto mid = noise (n, 25, 0.05f);
    std::vector<float> l0 (n), r0 (n);
    for (int i = 0; i < n; ++i)
    {
        l0[(size_t) i] = mid[(size_t) i] + a[(size_t) i];
        r0[(size_t) i] = mid[(size_t) i] - a[(size_t) i]; // out-of-phase bass: side energy in the bass
    }
    auto sideBass = [&] (AsceMode mode) {
        StereoParameters p;
        p.asce = mode;
        auto l = l0, r = r0;
        render (p, l, r);
        std::vector<float> s (n);
        for (int i = 0; i < n; ++i)
            s[(size_t) i] = 0.5f * (l[(size_t) i] - r[(size_t) i]);
        return 10.0 * std::log10 (power (s, 6 * n / 8, n) + 1e-30);
    };
    const double assist = sideBass (AsceMode::Assist), automatic = sideBass (AsceMode::Auto);
    INFO ("side power assist " << assist << " dB, auto " << automatic << " dB");
    REQUIRE (automatic < assist - 10.0);
}

TEST_CASE ("An out-of-phase bass alone: Polarity Auto does not flip the channel, Rebalance leaves the bass alone", "[repair][robust]")
{
    const int n = (int) (6 * kFs);
    auto voice = noise (n, 31, 0.2f);
    {
        // a band-limited "voice" (one-pole high-pass then low-pass), centred
        double h = 0.0, lp = 0.0, prev = 0.0;
        for (auto& v : voice)
        {
            h = 0.95 * (h + v - prev);
            prev = v;
            lp += 0.3 * (h - lp);
            v = (float) lp;
        }
    }
    const auto bass = sine (n, 60.0, kFs, 0.4f);
    std::vector<float> l0 (n), r0 (n);
    for (int i = 0; i < n; ++i)
    {
        l0[(size_t) i] = voice[(size_t) i] + bass[(size_t) i];
        r0[(size_t) i] = voice[(size_t) i] - bass[(size_t) i];
    }
    StereoParameters p;
    p.repairOn = true;
    p.polarity = PolarityMode::Auto;
    p.balanceCorrection = 1.0;
    auto l = l0, r = r0;
    render (p, l, r);
    // No channel flip: above the bass the correlation is what it was at the input (a flip would make it
    // negative). Second-order high-pass at 1 kHz on both, so the out-of-phase bass barely leaks in.
    auto upperCorrelation = [n] (const std::vector<float>& a, const std::vector<float>& b) {
        const double c = std::exp (-2.0 * kPi * 1000.0 / kFs);
        double a1 = 0, a2 = 0, b1 = 0, b2 = 0, pa = 0, pb = 0, qa = 0, qb = 0, xy = 0, xx = 0, yy = 0;
        for (int i = 0; i < n; ++i)
        {
            a1 = c * (a1 + a[(size_t) i] - pa);
            pa = a[(size_t) i];
            a2 = c * (a2 + a1 - qa);
            qa = a1;
            b1 = c * (b1 + b[(size_t) i] - pb);
            pb = b[(size_t) i];
            b2 = c * (b2 + b1 - qb);
            qb = b1;
            if (i >= n / 2)
            {
                xy += a2 * b2;
                xx += a2 * a2;
                yy += b2 * b2;
            }
        }
        return xy / std::sqrt (xx * yy + 1e-30);
    };
    const double before = upperCorrelation (l0, r0), after = upperCorrelation (l, r);
    INFO ("upper-band correlation " << before << " > " << after);
    REQUIRE (before > 0.5);
    REQUIRE (after > before - 0.05);
    // No rebalance of the incoherent (out-of-phase) bass: its level in each channel is unchanged.
    auto toneDb = [&] (const std::vector<float>& x, double hz) {
        double re = 0.0, im = 0.0;
        for (int i = n / 2; i < n; ++i)
        {
            re += x[(size_t) i] * std::cos (2.0 * kPi * hz * i / kFs);
            im += x[(size_t) i] * std::sin (2.0 * kPi * hz * i / kFs);
        }
        return 20.0 * std::log10 (2.0 * std::sqrt (re * re + im * im) / (n / 2) + 1e-12);
    };
    REQUIRE_THAT (toneDb (l, 60.0), WithinAbs (20.0 * std::log10 (0.4), 0.5));
    REQUIRE_THAT (toneDb (r, 60.0), WithinAbs (20.0 * std::log10 (0.4), 0.5));
}
