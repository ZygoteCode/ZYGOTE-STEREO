// Doubling engine 0.2: pitch tracker, splices in phase, secondary performances. Engine 0.1 kept as it was.
#include "DSP/Core/PitchTracker.h"
#include "DSP/Doubler/DoubleVoice.h"
#include "DSP/Doubler/SyncTap.h"
#include "DSP/Engine/StereoEngine.h"
#include "DSP/VoiceDoubler/VocalPerformer.h"
#include "Support/AllocationCounter.h"
#include "Support/Signals.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <algorithm>
#include <complex>
#include <functional>

using namespace zygote::stereo;
using namespace zygote::test;
using Catch::Matchers::WithinAbs;

namespace
{
constexpr double kFs = 48000.0;

/** Harmonic tone (8 partials, 1/k) whose pitch in cents above hz is given as a function of time. */
std::vector<float> sung (double seconds, double fs, double hz, const std::function<double (double)>& cents, float level = 0.2f)
{
    std::vector<float> x ((size_t) (seconds * fs));
    double phase = 0.0;
    for (size_t i = 0; i < x.size(); ++i)
    {
        phase += hz * std::exp2 (cents ((double) i / fs) / 1200.0) / fs;
        double y = 0.0;
        for (int k = 1; k <= 8; ++k)
            y += std::sin (kTwoPi * k * phase + 0.7 * k * k) / k;
        x[i] = level * (float) y;
    }
    return x;
}

double percentile (std::vector<double> v, double p)
{
    std::sort (v.begin(), v.end());
    return v.empty() ? 0.0 : v[(size_t) (p * (double) (v.size() - 1))];
}

/** Doubles alone (left channel): the engine's output minus its input. */
std::vector<float> doubles (const StereoParameters& p, const std::vector<float>& x, double fs = kFs)
{
    StereoEngine e;
    e.setParameters (p);
    e.prepare (fs, 256);
    auto l = x, r = x;
    const int n = (int) x.size();
    for (int off = 0; off < n; off += 256)
    {
        e.setParameters (p);
        e.process (l.data() + off, r.data() + off, std::min (256, n - off));
    }
    for (int i = 0; i < n; ++i)
        l[(size_t) i] -= x[(size_t) i];
    return l;
}

StereoParameters oneVoice (VoiceStyle style = VoiceStyle::NaturalDouble)
{
    StereoParameters p;
    p.vocalOn = true;
    p.vocalVoices = 1;
    p.vocalMix = 1.0;
    p.vocalSpread = 0.0;
    p.vocalStyle = style;
    return p;
}

/** Pitch track in cents (nan = no pitch), one value per 2.5 ms frame. */
std::vector<double> pitchOf (const std::vector<float>& x, double fs = kFs)
{
    PitchTracker t;
    t.prepare (fs);
    std::vector<double> c;
    for (float s : x)
        if (t.push (s))
            c.push_back (t.frame().voiced ? t.frame().cents : std::nan (""));
    return c;
}

/** Level in dB over windows of 20 ms, from `from` seconds on. */
std::vector<double> levels (const std::vector<double>& y, double from)
{
    std::vector<double> out;
    const int w = (int) (0.020 * kFs);
    for (int a = (int) (from * kFs); a + w <= (int) y.size(); a += w)
    {
        double e = 0.0;
        for (int i = a; i < a + w; ++i)
            e += y[(size_t) i] * y[(size_t) i];
        out.push_back (10.0 * std::log10 (e / w + 1.0e-30));
    }
    return out;
}
} // namespace

TEST_CASE ("Pitch tracker follows a sung note with vibrato, at every sample rate", "[doubling][pitch]")
{
    const double fs = GENERATE (44100.0, 48000.0, 96000.0, 192000.0);
    for (double hz : { 90.0, 220.0, 440.0, 880.0 })
    {
        auto cents = [] (double t) { return 50.0 * std::sin (kTwoPi * 5.5 * t); };
        const auto x = sung (1.2, fs, hz, cents);
        PitchTracker t;
        t.prepare (fs);
        std::vector<double> error;
        int voiced = 0, frames = 0;
        for (size_t i = 0; i < x.size(); ++i)
            if (t.push (x[i]) && (double) i > 0.2 * fs)
            {
                ++frames;
                if (! t.frame().voiced)
                    continue;
                ++voiced;
                const double truth = 1200.0 * std::log2 (hz / 55.0) + cents ((double) i / fs - t.latencySeconds());
                error.push_back (std::abs (t.frame().cents - truth));
            }
        INFO ("fs " << fs << " f0 " << hz << ": median " << percentile (error, 0.5) << ", 95 % " << percentile (error, 0.95) << " cents");
        REQUIRE (voiced >= 0.98 * frames);
        REQUIRE (percentile (error, 0.5) < 5.0);
        REQUIRE (percentile (error, 0.95) < 12.0);
    }
}

TEST_CASE ("Pitch tracker: noise and silence have no pitch", "[doubling][pitch]")
{
    for (float level : { 0.3f, 0.0f })
    {
        PitchTracker t;
        t.prepare (kFs);
        int voiced = 0, frames = 0;
        for (float s : noise ((int) (2.0 * kFs), 5, level))
            if (t.push (s))
            {
                ++frames;
                voiced += t.frame().voiced ? 1 : 0;
            }
        REQUIRE (frames > 700);
        REQUIRE (voiced <= frames / 100);
    }
}

TEST_CASE ("The splice search lands a whole number of periods away", "[doubling][splice]")
{
    const double fs = GENERATE (44100.0, 48000.0, 96000.0);
    for (double hz : { 100.0, 200.0, 370.0, 700.0 })
    {
        SpliceSource s;
        s.prepare (fs, 0.16);
        for (float x : sung (0.5, fs, hz, [] (double) { return 0.0; }))
            s.push (x);
        const double period = fs / hz, from = 0.031 * fs + 0.3, target = 0.019 * fs;
        const auto m = s.match (from, target, std::max (0.6 * period, 0.002 * fs), 0.001 * fs);
        const double periods = (m.delay - from) / period;
        INFO ("fs " << fs << " f0 " << hz << ": " << periods << " periods, correlation " << m.correlation);
        REQUIRE (m.correlation > 0.99);
        REQUIRE_THAT (periods * period, WithinAbs (std::round (periods) * period, 1.0)); // to the sample
        REQUIRE (std::abs (m.delay - target) <= 0.6 * period + 0.002 * fs + 2.0);
    }
    SpliceSource s;
    s.prepare (fs, 0.16);
    for (float x : noise ((int) (0.5 * fs), 6))
        s.push (x);
    REQUIRE (s.match (0.031 * fs, 0.019 * fs, 0.004 * fs, 0.001 * fs).correlation < 0.7);
}

TEST_CASE ("A detuned voice on a held note: engine 0.2 splices without dips, and in tune", "[doubling][splice]")
{
    const auto x = sung (6.0, kFs, 207.0, [] (double) { return 0.0; });
    for (double cents : { -14.0, 18.0 })
    {
        DelayLine line;
        line.prepare ((int) (0.16 * kFs) + 64);
        SpliceSource source;
        source.prepare (kFs, 0.16);
        DoubleVoice first;
        first.prepare (kFs);
        SyncVoice second;
        second.prepare (kFs);
        std::vector<double> a (x.size()), b (x.size());
        for (size_t i = 0; i < x.size(); ++i)
        {
            line.push (x[i]);
            source.push (x[i]);
            a[i] = first.process (line, 0.022 * kFs, 0.0, centsToRatio (cents), 0.040 * kFs, false, Interpolation::Lagrange5);
            if (i % 16 == 0)
                second.control (source, 0.022 * kFs, centsToRatio (cents), 0.040 * kFs, false, 16);
            b[i] = second.process (source, Interpolation::Lagrange5);
        }
        const auto la = levels (a, 1.0), lb = levels (b, 1.0);
        const double steady = percentile (lb, 0.5);
        const double dipFirst = percentile (la, 0.5) - *std::min_element (la.begin(), la.end());
        const double dipSecond = steady - *std::min_element (lb.begin(), lb.end());
        const double bumpSecond = *std::max_element (lb.begin(), lb.end()) - steady;
        INFO (cents << " cents: deepest dip " << dipFirst << " dB (0.1), " << dipSecond << " dB (0.2), " << second.spliceCount() << " splices");
        REQUIRE (second.spliceCount() >= 2);
        REQUIRE (dipSecond < 0.8);
        REQUIRE (bumpSecond < 0.8);
        REQUIRE (dipSecond < dipFirst);
        std::vector<float> f (b.begin(), b.end());
        const auto pitch = pitchOf (f);
        std::vector<double> late (pitch.begin() + 400, pitch.end());
        REQUIRE_THAT (percentile (late, 0.5) - 1200.0 * std::log2 (207.0 / 55.0), WithinAbs (cents, 0.7));
    }
}

TEST_CASE ("Every sung note gets a performance of its own; with the variation off, none", "[doubling][voice]")
{
    // Twelve notes of 0.5 s with 80 ms of silence between them.
    const double steps[] = { 0, 200, 400, 500, 700, 500, 400, 200, 0, -300, -500, 0 };
    std::vector<float> x;
    for (double c : steps)
    {
        auto note = sung (0.5, kFs, 220.0, [c] (double) { return c; });
        const int fade = (int) (0.02 * kFs);
        for (int i = 0; i < fade; ++i)
        {
            note[(size_t) i] *= (float) i / (float) fade;
            note[note.size() - 1 - (size_t) i] *= (float) i / (float) fade;
        }
        x.insert (x.end(), note.begin(), note.end());
        x.insert (x.end(), (size_t) (0.08 * kFs), 0.0f);
    }
    auto spread = [&] (double notes, double pitch) {
        auto p = oneVoice();
        p.vocalNotes = notes;
        p.vocalPitch = pitch;
        const auto track = pitchOf (doubles (p, x));
        std::vector<double> offsets;
        const double frame = 0.0025, length = 0.58;
        for (int n = 0; n < 12; ++n)
        {
            std::vector<double> held; // from 250 ms to 450 ms into the note
            for (int k = (int) ((n * length + 0.25) / frame); k < (int) ((n * length + 0.45) / frame); ++k)
                if (k < (int) track.size() && ! std::isnan (track[(size_t) k]))
                    held.push_back (track[(size_t) k] - 1200.0 * std::log2 (220.0 / 55.0) - steps[n]);
            REQUIRE (held.size() > 40);
            offsets.push_back (percentile (held, 0.5));
        }
        double mean = 0.0, var = 0.0;
        for (double o : offsets)
            mean += o / 12.0;
        for (double o : offsets)
            var += (o - mean) * (o - mean) / 11.0;
        return std::sqrt (var);
    };
    const double natural = spread (0.5, 0.5), none = spread (0.0, 0.0);
    INFO ("SD of the note offsets: " << natural << " cents, variation off " << none << " cents");
    REQUIRE (natural > 3.0);
    REQUIRE (natural < 16.0);
    REQUIRE (none < 1.0);

    VocalPerformer v;
    auto p = oneVoice();
    v.prepare (kFs);
    v.setParameters (p);
    double l = 0.0, r = 0.0;
    for (float s : x)
        v.process (s, s, l, r);
    REQUIRE (v.noteIndex() == 12);
}

TEST_CASE ("Vibrato: 0 % copies the lead's, 100 % gives each double its own", "[doubling][voice]")
{
    const double rate = 5.6;
    const auto x = sung (4.0, kFs, 330.0, [rate] (double t) { return 45.0 * std::sin (kTwoPi * rate * t); });
    // Complex amplitude of the vibrato from 1 s to 3.7 s: a whole number of cycles to within 1 %.
    auto vibrato = [rate] (const std::vector<double>& track) {
        std::complex<double> sum = 0.0;
        double mean = 0.0;
        const int a = 400, b = a + (int) (15.0 / rate / 0.0025);
        for (int k = a; k < b; ++k)
            mean += track[(size_t) k] / (b - a);
        for (int k = a; k < b; ++k)
            sum += (track[(size_t) k] - mean) * std::exp (std::complex<double> (0.0, -kTwoPi * rate * k * 0.0025)) * (2.0 / (b - a));
        return sum;
    };
    const auto lead = vibrato (pitchOf (x));
    REQUIRE_THAT (std::abs (lead), WithinAbs (45.0, 4.0));
    auto difference = [&] (double amount) {
        double sum = 0.0;
        for (std::uint32_t seed = 1; seed <= 6; ++seed)
        {
            auto p = oneVoice();
            p.vocalSeed = seed;
            p.vocalTiming = p.vocalPitch = p.vocalNotes = 0.0;
            p.vocalVibrato = amount;
            const auto d = vibrato (pitchOf (doubles (p, x)));
            const auto copy = lead * std::exp (std::complex<double> (0.0, -kTwoPi * rate * 0.019)); // the voice's delay, 19 ms
            sum += std::abs (d - copy) / std::abs (lead) / 6.0;
        }
        return sum;
    };
    const double copied = difference (0.0), own = difference (1.0);
    INFO ("mean distance from the lead's vibrato: " << copied << " at 0 %, " << own << " at 100 %");
    REQUIRE (copied < 0.08);
    REQUIRE (own > 0.3);
}

TEST_CASE ("Unvoiced sound is doubled without any pitch movement", "[doubling][voice]")
{
    const auto x = noise ((int) (2.0 * kFs), 12, 0.2f);
    auto p = oneVoice();
    p.vocalTiming = p.vocalConsonants = p.vocalBreaths = p.vocalTimbre = 0.0;
    p.vocalHpfHz = 20.0;
    p.vocalPitch = p.vocalNotes = 1.0;
    p.quality = Quality::Ultra;
    const auto y = doubles (p, x);
    double best = 0.0;
    for (int d = (int) (0.010 * kFs); d < (int) (0.030 * kFs); ++d)
    {
        double xy = 0.0, xx = 0.0, yy = 0.0;
        for (int i = (int) kFs; i < (int) y.size(); ++i)
        {
            xy += (double) y[(size_t) i] * x[(size_t) (i - d)];
            xx += (double) x[(size_t) (i - d)] * x[(size_t) (i - d)];
            yy += (double) y[(size_t) i] * y[(size_t) i];
        }
        best = std::max (best, xy / std::sqrt (xx * yy));
    }
    INFO ("correlation with the delayed input " << best);
    REQUIRE (best > 0.99);
}

TEST_CASE ("Changing the voices, the spread or the engine, or switching on and off, does not click", "[doubling][switch]")
{
    const auto x = sung (3.0, kFs, 220.0, [] (double) { return 0.0; });
    struct Result
    {
        double roughest = 0.0, level = 0.0; // largest third difference; level of the doubles over the last 0.2 s (dB)
    };
    auto run = [&x] (const std::function<void (StereoParameters&, int)>& change, bool voice) {
        StereoParameters p;
        p.vocalOn = voice;
        p.doublerOn = ! voice;
        p.vocalMix = p.doublerMix = 1.0;
        StereoEngine e;
        e.setParameters (p);
        e.prepare (kFs, 256);
        auto l = x, r = x;
        for (int off = 0, b = 0; off + 256 <= (int) x.size(); off += 256, ++b)
        {
            change (p, b);
            e.setParameters (p);
            e.process (l.data() + off, r.data() + off, 256);
        }
        Result out;
        const size_t end = x.size() - 256;
        // A step stands out in the third difference against a tone of eight partials.
        for (size_t i = (size_t) (0.5 * kFs); i < end; ++i)
            out.roughest = std::max (out.roughest, std::abs ((double) l[i] - 3.0 * l[i - 1] + 3.0 * l[i - 2] - l[i - 3]));
        double sum = 0.0;
        for (size_t i = end - (size_t) (0.2 * kFs); i < end; ++i)
            sum += ((double) l[i] - x[i]) * ((double) l[i] - x[i]);
        out.level = 10.0 * std::log10 (sum / (0.2 * kFs) + 1.0e-30);
        return out;
    };
    using Engine = DoublingEngine;
    auto use = [] (StereoParameters& p, Engine which) { // 0.3 is chosen by the engine version
        p.engine = which == Engine::V03 ? EngineVersion::V03 : EngineVersion::V02;
        p.doublingEngine = which == Engine::V03 ? Engine::V02 : which;
    };
    const Engine before = GENERATE (Engine::V01, Engine::V02), after = GENERATE (Engine::V02, Engine::V03);
    if (before == after)
        return;
    const int half = (int) (1.5 * kFs) / 256;
    for (bool voice : { true, false })
    {
        const auto first = run ([&] (StereoParameters& p, int) { use (p, before); }, voice);
        const auto second = run ([&] (StereoParameters& p, int) { use (p, after); }, voice);
        const double limit = 2.0 * std::max (first.roughest, second.roughest);
        const auto voices = run ([&] (StereoParameters& p, int b) { use (p, after); p.vocalVoices = p.doublerVoices = (b / 90) % 2 ? 6 : 2; }, voice);
        const auto spread = run ([&] (StereoParameters& p, int b) { use (p, after); p.vocalSpread = (b / 60) % 2 ? 1.0 : 0.0; }, voice);
        const auto toFirst = run ([&] (StereoParameters& p, int b) { use (p, b < half ? after : before); }, voice);
        const auto toSecond = run ([&] (StereoParameters& p, int b) { use (p, b < half ? before : after); }, voice);
        INFO ((voice ? "voice doubler" : "doubler") << ": limit " << limit << ", voices " << voices.roughest << ", spread " << spread.roughest
                                                    << ", engine 0." << 1 + (int) after << " > 0." << 1 + (int) before << ": " << toFirst.roughest << ", back " << toSecond.roughest);
        INFO ("levels: before " << first.level << " after the switch " << toFirst.level << ", other " << second.level << " after the switch " << toSecond.level);
        CHECK (voices.roughest < 2.0 * limit); // six voices add up
        CHECK (spread.roughest < limit);
        CHECK (toFirst.roughest < limit);
        CHECK (toSecond.roughest < limit);
        CHECK_THAT (toFirst.level, WithinAbs (first.level, 3.0)); // the doubles are back
        CHECK_THAT (toSecond.level, WithinAbs (second.level, 3.0));
        for (auto which : { before, after })
        {
            const auto onOff = run ([&, voice, which] (StereoParameters& p, int b) {
                use (p, which);
                (voice ? p.vocalOn : p.doublerOn) = (b / 45) % 2 == 0;
            }, voice);
            INFO ("off and on, engine 0." << 1 + (int) which << ": " << onOff.roughest);
            CHECK (onOff.roughest < limit);
        }
    }
}

namespace
{
/** Every module switched and every control thrown from one end to the other, in one engine version. */
void switchEverything (EngineVersion version)
{
    const auto x = sung (3.0, kFs, 220.0, [] (double) { return 0.0; });
    auto roughest = [&x, version] (const std::function<void (StereoParameters&, bool)>& set, bool toggled) {
        StereoParameters p;
        p.engine = version;
        StereoEngine e;
        e.setParameters (p);
        e.prepare (kFs, 256);
        auto l = x, r = x;
        for (size_t i = 0; i < r.size(); ++i)
            r[i] *= 0.6f;
        double worst = 0.0;
        for (int off = 0, b = 0; off + 256 <= (int) x.size(); off += 256, ++b)
        {
            set (p, ! toggled || (b / 45) % 2 == 1);
            e.setParameters (p);
            e.process (l.data() + off, r.data() + off, 256);
        }
        for (size_t i = (size_t) (0.3 * kFs); i + 256 < x.size(); ++i)
            worst = std::max (worst, std::abs ((double) l[i] - 3.0 * l[i - 1] + 3.0 * l[i - 2] - l[i - 3]));
        return worst;
    };
    struct Case
    {
        const char* name;
        std::function<void (StereoParameters&, bool)> set;
    };
    const Case cases[] = {
        { "imager, decorrelate", [] (StereoParameters& p, bool on) { p.widthMode = WidthMode::Decorrelate; p.width = on ? 1.8 : 1.0; } },
        { "imager, spectral", [] (StereoParameters& p, bool on) { p.widthMode = WidthMode::Spectral; p.width = on ? 1.8 : 1.0; } },
        { "imager, Haas", [] (StereoParameters& p, bool on) { p.widthMode = WidthMode::Haas; p.width = on ? 1.8 : 1.0; } },
        { "shaper, depth", [] (StereoParameters& p, bool on) { p.shaperOn = on; p.depth = 0.8; p.sideTiltDb = 4.0; } },
        { "repair, rebalance and centre", [] (StereoParameters& p, bool on) { p.repairOn = on; p.balanceCorrection = 0.8; p.centerRecovery = 0.5; } },
        { "repair, centre knob", [] (StereoParameters& p, bool on) { p.repairOn = true; p.balanceCorrection = 0.2; p.centerRecovery = on ? 1.0 : 0.0; } },
        { "repair, side ceiling", [] (StereoParameters& p, bool on) { p.repairOn = on; p.sideReduction = 0.8; p.sideCeilingDb = -24.0; } },
        { "repair, polarity", [] (StereoParameters& p, bool on) { p.repairOn = on; p.polarity = PolarityMode::InvertRight; } },
        { "repair, delay align", [] (StereoParameters& p, bool on) { p.repairOn = on; p.delayAlign = true; } },
        { "imager switch", [] (StereoParameters& p, bool on) { p.imagerOn = on; p.width = 1.7; p.rotationDeg = 20.0; p.sideGainDb = 5.0; } },
        { "imager, six bands", [] (StereoParameters& p, bool on) { p.imagerOn = on; p.bands = 6; p.bandWidth[2] = 1.8; p.bandWidth[4] = 0.3; } },
        { "integrity guard", [] (StereoParameters& p, bool on) { p.integrity = on ? 1.0 : 0.0; p.correlationFloor = 0.99; } },
        { "mono amount", [] (StereoParameters& p, bool on) { p.monoBelowHz = 300.0; p.monoBelowAmount = on ? 1.0 : 0.0; } },
        { "mono below", [] (StereoParameters& p, bool on) { p.monoBelowHz = on ? 300.0 : 100.0; } },
        { "width", [] (StereoParameters& p, bool on) { p.width = on ? 2.0 : 0.0; } },
        { "width mode", [] (StereoParameters& p, bool on) { p.width = 1.8; p.widthMode = on ? WidthMode::Decorrelate : WidthMode::Classic; } },
        { "mid gain", [] (StereoParameters& p, bool on) { p.midGainDb = on ? 6.0 : -6.0; } },
        { "balance", [] (StereoParameters& p, bool on) { p.balance = on ? 1.0 : -1.0; } },
        { "rotation", [] (StereoParameters& p, bool on) { p.rotationDeg = on ? 45.0 : -45.0; } },
        { "bands 1-8", [] (StereoParameters& p, bool on) { p.bands = on ? 8 : 1; p.width = 1.5; } },
        { "band width", [] (StereoParameters& p, bool on) { p.bands = 4; p.bandWidth[0] = on ? 2.0 : 0.0; } },
        { "band pan", [] (StereoParameters& p, bool on) { p.bands = 4; p.bandPan[0] = on ? 1.0 : -1.0; } },
        { "band solo", [] (StereoParameters& p, bool on) { p.bands = 4; p.bandSolo[1] = on; } },
        { "tail width", [] (StereoParameters& p, bool on) { p.tailWidth = on ? 1.0 : -1.0; } },
        { "transient center", [] (StereoParameters& p, bool on) { p.transientCenter = on ? 1.0 : 0.0; } },
        { "decor low", [] (StereoParameters& p, bool on) { p.widthMode = WidthMode::Decorrelate; p.width = 2.0; p.decorrelationLowHz = on ? 1000.0 : 60.0; } },
        { "haas max", [] (StereoParameters& p, bool on) { p.widthMode = WidthMode::Haas; p.width = 2.0; p.haasMaxMs = on ? 30.0 : 5.0; } },
        { "focus", [] (StereoParameters& p, bool on) { p.shaperOn = true; p.centerFocus = on ? 1.0 : -1.0; } },
        { "side tilt", [] (StereoParameters& p, bool on) { p.shaperOn = true; p.sideTiltDb = on ? 12.0 : -12.0; } },
        { "depth", [] (StereoParameters& p, bool on) { p.shaperOn = true; p.depth = on ? 1.0 : 0.0; } },
        { "position", [] (StereoParameters& p, bool on) { p.shaperOn = true; p.position = on ? 1.0 : -1.0; } },
        { "motion depth", [] (StereoParameters& p, bool on) { p.motionOn = true; p.motionDepth = on ? 1.0 : 0.0; } },
        { "motion mode", [] (StereoParameters& p, bool on) { p.motionOn = true; p.motionDepth = 1.0; p.motionMode = on ? MotionMode::Rotation : MotionMode::AutoPan; } },
        { "doubler spread", [] (StereoParameters& p, bool on) { p.doublerOn = true; p.doublerSpread = on ? 1.0 : 0.0; } },
        { "doubler tone", [] (StereoParameters& p, bool on) { p.doublerOn = true; p.doublerTone = on ? 1.0 : -1.0; } },
        { "doubler hpf", [] (StereoParameters& p, bool on) { p.doublerOn = true; p.doublerHpfHz = on ? 600.0 : 20.0; } },
        { "doubler delay", [] (StereoParameters& p, bool on) { p.doublerOn = true; p.doublerDelayScale = on ? 2.0 : 0.5; } },
        { "doubler detune", [] (StereoParameters& p, bool on) { p.doublerOn = true; p.doublerDetuneScale = on ? 2.0 : 0.0; } },
        { "doubler drift", [] (StereoParameters& p, bool on) { p.doublerOn = true; p.doublerDrift = on ? 1.0 : 0.0; } },
        { "doubler mod", [] (StereoParameters& p, bool on) { p.doublerOn = true; p.doublerModCents = on ? 30.0 : 0.0; } },
        { "doubler seed", [] (StereoParameters& p, bool on) { p.doublerOn = true; p.doublerSeed = on ? 2 : 1; } },
        { "voice tone", [] (StereoParameters& p, bool on) { p.vocalOn = true; p.vocalTone = on ? 1.0 : -1.0; } },
        { "voice hpf", [] (StereoParameters& p, bool on) { p.vocalOn = true; p.vocalHpfHz = on ? 600.0 : 20.0; } },
        { "voice timing", [] (StereoParameters& p, bool on) { p.vocalOn = true; p.vocalTiming = on ? 1.0 : 0.0; } },
        { "voice pitch", [] (StereoParameters& p, bool on) { p.vocalOn = true; p.vocalPitch = p.vocalNotes = on ? 1.0 : 0.0; } },
        { "voice timbre", [] (StereoParameters& p, bool on) { p.vocalOn = true; p.vocalTimbre = on ? 1.0 : 0.0; } },
        { "voice style", [] (StereoParameters& p, bool on) { p.vocalOn = true; p.vocalStyle = on ? VoiceStyle::ChoirLike : VoiceStyle::TightDouble; } },
        { "voice seed", [] (StereoParameters& p, bool on) { p.vocalOn = true; p.vocalSeed = on ? 2 : 1; } },
        { "routing", [] (StereoParameters& p, bool on) { p.vocalOn = true; p.width = 1.8; p.widthMode = WidthMode::Decorrelate; p.routing = on ? Routing::DoubleFirst : Routing::ParallelDoubles; } },
        { "quality", [] (StereoParameters& p, bool on) { p.vocalOn = true; p.width = 1.8; p.widthMode = WidthMode::Decorrelate; p.quality = on ? Quality::Ultra : Quality::Eco; } },
        { "bass mono, cut to fold", [] (StereoParameters& p, bool on) { p.monoBelowHz = 400.0; p.monoMode = on ? BassMonoMode::Fold : BassMonoMode::Cut; } },
        { "bass mono, fold", [] (StereoParameters& p, bool on) { p.monoBelowHz = on ? 150.0 : 0.0; p.monoMode = BassMonoMode::Fold; } },
        { "shaper, focus and position", [] (StereoParameters& p, bool on) { p.shaperOn = on; p.centerFocus = 0.8; p.position = 0.5; } },
        { "motion, width LFO", [] (StereoParameters& p, bool on) { p.motionOn = on; p.motionMode = MotionMode::WidthLfo; p.motionDepth = 0.8; } },
        { "motion, rotation", [] (StereoParameters& p, bool on) { p.motionOn = on; p.motionMode = MotionMode::Rotation; p.motionDepth = 0.8; } },
        { "mix and gains", [] (StereoParameters& p, bool on) { p.width = 1.8; p.mix = on ? 1.0 : 0.2; p.outputGainDb = on ? 3.0 : -3.0; } },
        { "safety clip", [] (StereoParameters& p, bool on) { p.ceilingOn = on; p.ceilingDb = -12.0; } },
        { "motion, auto-pan", [] (StereoParameters& p, bool on) { p.motionOn = on; p.motionDepth = 0.8; } },
        { "bass mono", [] (StereoParameters& p, bool on) { p.monoBelowHz = on ? 150.0 : 0.0; } },
        { "bypass", [] (StereoParameters& p, bool on) { p.width = 1.8; p.widthMode = WidthMode::Decorrelate; p.bypass = on; } },
        { "engine version", [] (StereoParameters& p, bool on) { p.engine = on ? EngineVersion::V03 : EngineVersion::V02; p.width = 1.8; p.widthMode = WidthMode::Decorrelate; p.monoBelowHz = 150.0; p.bands = 4; p.bandWidth[1] = 0.4; } },
        { "linear phase, bands", [] (StereoParameters& p, bool on) { p.linearPhase = on; p.bands = 4; p.bandWidth[1] = 0.4; } },
        { "linear phase, band width", [] (StereoParameters& p, bool on) { p.linearPhase = true; p.bands = 4; p.bandWidth[1] = on ? 2.0 : 0.0; } },
        { "linear phase, crossover", [] (StereoParameters& p, bool on) { p.linearPhase = true; p.bands = 3; p.bandWidth[0] = 0.0; p.crossoverHz[0] = on ? 100.0 : 380.0; } },
        { "linear phase, number of bands", [] (StereoParameters& p, bool on) { p.linearPhase = true; p.bandWidth[0] = 0.3; p.bandWidth[1] = 1.8; p.bands = on ? 6 : 2; } },
        { "linear phase, bass mono", [] (StereoParameters& p, bool on) { p.linearPhase = true; p.monoBelowHz = on ? 250.0 : 0.0; } },
        { "centre extraction", [] (StereoParameters& p, bool on) { p.centreOn = on; p.sidesDb = -12.0; } },
        { "centre level", [] (StereoParameters& p, bool on) { p.centreOn = true; p.centreDb = on ? 6.0 : -60.0; } },
        { "centre extraction, with doubles", [] (StereoParameters& p, bool on) { p.vocalOn = p.doublerOn = true; p.centreOn = on; } },
        { "linear phase, with doubles", [] (StereoParameters& p, bool on) { p.vocalOn = true; p.linearPhase = on; p.bands = 4; p.bandWidth[1] = 0.4; p.monoBelowHz = 150.0; } },
        { "limiter, with doubles", [] (StereoParameters& p, bool on) { p.vocalOn = true; p.limiterOn = on; } },
        { "routing, with Haas", [] (StereoParameters& p, bool on) { p.doublerOn = true; p.width = 1.8; p.widthMode = WidthMode::Haas; p.routing = on ? Routing::DoubleThenImage : Routing::Standard; } },
        { "limiter", [] (StereoParameters& p, bool on) { p.limiterOn = on; p.limiterCeilingDb = -9.0; } },
        { "limiter ceiling", [] (StereoParameters& p, bool on) { p.limiterOn = true; p.limiterCeilingDb = on ? -1.0 : -6.0; } },
        { "bass slope", [] (StereoParameters& p, bool on) { p.monoBelowHz = 300.0; p.monoSlope = on ? BassSlope::Db48 : BassSlope::Db12; } },
        { "guard per band", [] (StereoParameters& p, bool on) { p.integrity = 1.0; p.correlationFloor = 0.9; p.guardPerBand = on; } },
        { "phase align", [] (StereoParameters& p, bool on) { p.repairOn = true; p.phaseAlign = on; } },
        { "doubler vanish", [] (StereoParameters& p, bool on) { p.doublerOn = true; p.doublerVanish = on ? 1.0 : 0.0; } },
        { "voice vanish", [] (StereoParameters& p, bool on) { p.vocalOn = true; p.vocalVanish = on ? 1.0 : 0.0; } },
        { "speaker", [] (StereoParameters& p, bool on) { p.speaker = on ? Speaker::Phone : Speaker::Club; } },
        { "auto gain", [] (StereoParameters& p, bool on) { p.width = 1.8; p.midGainDb = 4.0; p.autoGain = on; } },
        { "matched bypass", [] (StereoParameters& p, bool on) { p.midGainDb = 6.0; p.matchedBypass = true; p.bypass = on; } },
        { "mix with crossovers", [] (StereoParameters& p, bool on) { p.bands = 4; p.bandWidth[1] = 0.4; p.monoBelowHz = 120.0; p.mix = on ? 0.5 : 0.0; } },
    };
    for (const auto& c : cases)
    {
        const double steady = roughest (c.set, false), toggled = roughest (c.set, true);
        INFO (c.name << ": steady " << steady << ", toggled " << toggled);
        CHECK (toggled < std::max (4.0 * steady, 0.02));
    }
}
} // namespace

TEST_CASE ("Switching a module or throwing a control from one end to the other does not click", "[switch][v02]") { switchEverything (EngineVersion::V02); }
TEST_CASE ("Switching or throwing a control does not click with engine 0.3 either", "[switch][v03]") { switchEverything (EngineVersion::V03); }

TEST_CASE ("The doubling engines at every sample rate: finite, no allocation, deterministic", "[doubling][realtime]")
{
    const double fs = GENERATE (44100.0, 88200.0, 192000.0);
    StereoParameters p;
    p.engine = GENERATE (EngineVersion::V02, EngineVersion::V03);
    p.vocalOn = p.doublerOn = true;
    p.vocalVoices = p.doublerVoices = 8;
    p.vocalStyle = VoiceStyle::ChoirLike;
    auto once = [&] {
        StereoEngine e;
        e.setParameters (p);
        e.prepare (fs, 256);
        auto l = sung (1.0, fs, 196.0, [] (double t) { return t < 0.5 ? 0.0 : 300.0; });
        auto r = noise ((int) l.size(), 3, 0.05f);
        for (size_t i = 0; i < l.size(); ++i)
            r[i] += l[i];
        const ScopedAllocationCounter counter;
        for (int off = 0; off + 256 <= (int) l.size(); off += 256)
        {
            e.setParameters (p);
            e.process (l.data() + off, r.data() + off, 256);
        }
        REQUIRE (counter.allocations() == 0);
        return l;
    };
    const auto a = once(), b = once();
    REQUIRE (a == b);
    for (float s : a)
        REQUIRE (std::isfinite (s));
}
