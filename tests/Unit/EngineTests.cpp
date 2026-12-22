// Engine-level properties: exact identity, block-size independence, real-time safety, robustness.
#include "DSP/Engine/StereoEngine.h"
#include "Support/AllocationCounter.h"
#include "Support/Signals.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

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
} // namespace

TEST_CASE ("Default parameters are an exact identity", "[engine][identity]")
{
    const double fs = GENERATE (44100.0, 48000.0, 96000.0);
    StereoEngine e;
    StereoParameters p;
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
    auto p = everything();
    p.doublingEngine = GENERATE (DoublingEngine::V01, DoublingEngine::V02);
    const auto inL = noise ((int) fs, 3), inR = noise ((int) fs, 4);
    std::vector<float> refL = inL, refR = inR;
    {
        StereoEngine e;
        e.setParameters (p);
        e.prepare (fs, 2048);
        render (e, p, refL, refR, 2048);
    }
    for (int block : { 1, 16, 37, 512 })
    {
        StereoEngine e;
        e.setParameters (p);
        e.prepare (fs, 2048);
        auto l = inL, r = inR;
        render (e, p, l, r, block);
        for (size_t i = 0; i < l.size(); ++i)
        {
            INFO ("block " << block << " sample " << i);
            REQUIRE (l[i] == refL[i]);
            REQUIRE (r[i] == refR[i]);
        }
    }
}

TEST_CASE ("process() does not allocate, with every module on", "[engine][realtime]")
{
    const double fs = 48000.0;
    auto p = everything();
    p.doublingEngine = GENERATE (DoublingEngine::V01, DoublingEngine::V02);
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

TEST_CASE ("Extreme settings and signals stay finite", "[engine][robustness]")
{
    const double fs = 48000.0;
    auto p = everything();
    p.width = 2.0;
    p.widthMode = WidthMode::Haas;
    p.midGainDb = 12.0;
    p.sideGainDb = 12.0;
    p.doublerModCents = 50.0;
    p.doublerDetuneScale = 2.0;
    p.motionDepth = 1.0;
    p.motionShape = 3;
    p.doublingEngine = GENERATE (DoublingEngine::V01, DoublingEngine::V02);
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
    auto p = everything();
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
