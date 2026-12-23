// Engine-level properties: exact identity, block-size independence, real-time safety, robustness.
#include "DSP/Engine/StereoEngine.h"
#include "Support/AllocationCounter.h"
#include "Support/Signals.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/generators/catch_generators_range.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <limits>

using namespace zygote::stereo;
using namespace zygote::test;

namespace
{
void render (StereoEngine& e, const StereoParameters& p, std::vector<float>& l, std::vector<float>& r, int block)
{
    const int n = (int) l.size();
    for (int off = 0; off < n; off += block)
    {
        e.setParameters (p);
        e.process (l.data() + off, r.data() + off, std::min (block, n - off));
    }
}

StereoParameters everything()
{
    StereoParameters p;
    p.width = 1.6;
    p.widthMode = WidthMode::Spectral;
    p.integrity = 0.7;
    p.monoBelowHz = 110.0;
    p.repairOn = true;
    p.balanceCorrection = 0.6;
    p.centerRecovery = 0.4;
    p.sideReduction = 0.5;
    p.polarity = PolarityMode::Auto;
    p.delayAlign = true;
    p.bands = 6;
    for (int b = 0; b < kMaxBands; ++b)
        p.bandWidth[(size_t) b] = 0.5 + 0.2 * b;
    p.transientCenter = 0.6;
    p.tailWidth = 0.4;
    p.shaperOn = true;
    p.centerFocus = 0.4;
    p.sideTiltDb = 4.0;
    p.depth = 0.5;
    p.position = 0.2;
    p.doublerOn = true;
    p.doublerVoices = 8;
    p.vocalOn = true;
    p.vocalVoices = 8;
    p.motionOn = true;
    p.motionMode = MotionMode::Rotation;
    p.autoGain = true;
    return p;
}

/** The engines a session can ask for: 0.1 doublers, 0.2, 0.3, 0.3 with everything that was added, 0.3 with the look-ahead
    stages too. */
constexpr int kVariants = 5;
StereoParameters everything (int variant)
{
    auto p = everything();
    p.engine = variant < 2 ? EngineVersion::V02 : EngineVersion::V03;
    p.doublingEngine = variant == 0 ? DoublingEngine::V01 : DoublingEngine::V02;
    if (variant >= 3)
    {
        p.guardPerBand = p.phaseAlign = p.matchedBypass = true;
        p.monoSlope = BassSlope::Db48;
        p.monoMode = BassMonoMode::Fold;
        p.doublerVanish = 0.7;
        p.vocalVanish = 1.0;
        p.doublerModCents = 20.0;
        p.motionMode = MotionMode::Tremolo;
        p.motionShape = 4;
        p.motionPhaseDeg = 90.0;
        p.asce = AsceMode::Auto;
        p.speaker = variant == 3 ? Speaker::Phone : Speaker::Club;
    }
    if (variant == 4)
    {
        p.linearPhase = p.centreOn = p.limiterOn = true;
        p.centreDb = 3.0;
        p.sidesDb = -2.0;
        p.limiterCeilingDb = -6.0;
    }
    return p;
}
} // namespace

TEST_CASE ("Default parameters are an exact identity", "[engine][identity]")
{
    const double fs = GENERATE (44100.0, 48000.0, 96000.0);
    StereoEngine e;
    StereoParameters p;
    p.engine = GENERATE (EngineVersion::V02, EngineVersion::V03);
    e.setParameters (p);
    e.prepare (fs, 512);
    auto l = noise ((int) fs, 1), r = noise ((int) fs, 2);
    const auto l0 = l, r0 = r;
    render (e, p, l, r, 512);
    for (size_t i = 0; i < l.size(); ++i)
    {
        REQUIRE (l[i] == l0[i]);
        REQUIRE (r[i] == r0[i]);
    }
}

TEST_CASE ("Output does not depend on the block size", "[engine][blocks]")
{
    const double fs = 48000.0;
    const int variant = GENERATE (range (0, kVariants));
    const auto p = everything (variant);
    const auto inL = noise ((int) fs, 3), inR = noise ((int) fs, 4);
    std::vector<float> refL = inL, refR = inR;
    {
        StereoEngine e;
        e.setParameters (p);
        e.prepare (fs, 2048);
        render (e, p, refL, refR, 2048);
    }
    for (int block : { 1, 37, 512 })
    {
        if (variant == 0 && block == 1)
            continue;
        StereoEngine e;
        e.setParameters (p);
        e.prepare (fs, 2048);
        auto l = inL, r = inR;
        render (e, p, l, r, block);
        for (size_t i = 0; i < l.size(); ++i)
        {
            INFO ("variant " << variant << " block " << block << " sample " << i);
            REQUIRE (l[i] == refL[i]);
            REQUIRE (r[i] == refR[i]);
        }
    }
}

TEST_CASE ("process() does not allocate, with every module on", "[engine][realtime]")
{
    const double fs = 48000.0;
    const auto p = everything (GENERATE (range (0, kVariants)));
    StereoEngine e;
    e.setParameters (p);
    e.prepare (fs, 512);
    auto l = noise (512, 5), r = noise (512, 6);
    e.setParameters (p);
    e.process (l.data(), r.data(), 512); // first block outside the counter (nothing to warm up, but cheap)
    ScopedAllocationCounter counter;
    for (int i = 0; i < 200; ++i)
    {
        e.setParameters (p);
        e.process (l.data(), r.data(), 512);
    }
    REQUIRE (counter.allocations() == 0);
}

TEST_CASE ("A level that grows without end does not stop the audio thread", "[engine][robustness]")
{
    // A runaway feedback loop: version 0.2.0 looped for ever when the signal passed 1e19, where the squares of its pitch
    // tracker no longer fitted.
    const double fs = 48000.0;
    const auto p = everything (GENERATE (range (0, kVariants)));
    StereoEngine e;
    e.setParameters (p);
    e.prepare (fs, 512);
    const int n = (int) (1.5 * fs);
    auto l = noise (n, 5, 1.0f), r = noise (n, 6, 1.0f);
    for (int i = 0; i < n; ++i)
    {
        const double level = i < (int) fs ? std::pow (10.0, 38.0 * i / fs) : 0.1; // then sane again
        l[(size_t) i] = (float) std::clamp (l[(size_t) i] * level, -3.0e38, 3.0e38);
        r[(size_t) i] = (float) std::clamp (r[(size_t) i] * level, -3.0e38, 3.0e38);
    }
    l[1000] = std::numeric_limits<float>::infinity();
    r[2000] = std::numeric_limits<float>::quiet_NaN();
    render (e, p, l, r, 512);
    for (size_t i = 0; i < l.size(); ++i)
    {
        REQUIRE (std::isfinite (l[i]));
        REQUIRE (std::isfinite (r[i]));
    }
}

TEST_CASE ("Extreme settings and signals stay finite", "[engine][robustness]")
{
    const double fs = 48000.0;
    auto p = everything (GENERATE (range (0, kVariants)));
    p.width = 2.0;
    p.widthMode = GENERATE (WidthMode::Haas, WidthMode::Decorrelate);
    p.midGainDb = 12.0;
    p.sideGainDb = 12.0;
    p.doublerModCents = 50.0;
    p.doublerDetuneScale = 2.0;
    p.motionDepth = 1.0;
    p.motionShape = 3;
    for (int signal = 0; signal < 4; ++signal)
    {
        StereoEngine e;
        e.setParameters (p);
        e.prepare (fs, 256);
        std::vector<float> l ((size_t) fs), r ((size_t) fs);
        if (signal == 0)
        {
            l = noise ((int) fs, 9, 1.0f);
            r = noise ((int) fs, 10, 1.0f);
        }
        else if (signal == 1)
        {
            std::fill (l.begin(), l.end(), 1.0f); // DC full scale
            std::fill (r.begin(), r.end(), -1.0f);
        }
        else if (signal == 2)
        {
            for (size_t i = 0; i < l.size(); ++i)
                l[i] = r[i] = (i % 4800 == 0) ? 1.0f : 0.0f; // impulses
        }
        // signal 3: digital silence
        render (e, p, l, r, 256);
        for (size_t i = 0; i < l.size(); ++i)
        {
            REQUIRE (std::isfinite (l[i]));
            REQUIRE (std::isfinite (r[i]));
            REQUIRE (std::abs (l[i]) < 64.0f);
        }
    }
}

TEST_CASE ("Bypass returns the input exactly once the fade is over", "[engine][bypass]")
{
    const double fs = 48000.0;
    auto p = everything (GENERATE (0, 2));
    p.bypass = true;
    StereoEngine e;
    e.setParameters (p);
    e.prepare (fs, 512);
    auto l = noise ((int) fs, 11), r = noise ((int) fs, 12);
    const auto l0 = l, r0 = r;
    render (e, p, l, r, 512);
    for (size_t i = 2048; i < l.size(); ++i)
    {
        REQUIRE (l[i] == l0[i]);
        REQUIRE (r[i] == r0[i]);
    }
}
