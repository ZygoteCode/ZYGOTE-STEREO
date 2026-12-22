// zystereo_perf - CPU cost of the ZYGOTE STEREO engine (one core, stereo).
//
//   zystereo_perf [seconds]
//
// Configurations: neutral (identity), typical (decorrelated widening, guard, bass mono), full (every
// module on: repair, 8-band imager, shaper, 8-voice doubler, 8-voice voice doubler, motion) in each
// quality mode. Prints a markdown table: real-time load = processing time / audio duration.

#include "DSP/Engine/StereoEngine.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

using namespace zygote::stereo;

namespace
{
    StereoParameters configure (int which, Quality q)
    {
        StereoParameters p;
        p.quality = q;
        if (which >= 1)
        {
            p.width = 1.4;
            p.widthMode = WidthMode::Decorrelate;
            p.integrity = 0.5;
            p.monoBelowHz = 120.0;
        }
        if (which >= 2)
        {
            p.repairOn = true;
            p.balanceCorrection = 0.5;
            p.centerRecovery = 0.3;
            p.sideReduction = 0.5;
            p.polarity = PolarityMode::Auto;
            p.delayAlign = true;
            p.bands = 8;
            for (int b = 0; b < kMaxBands; ++b)
                p.bandWidth[(std::size_t) b] = 0.6 + 0.1 * b;
            p.transientCenter = 0.5;
            p.tailWidth = 0.3;
            p.shaperOn = true;
            p.centerFocus = 0.3;
            p.sideTiltDb = 3.0;
            p.depth = 0.4;
            p.doublerOn = true;
            p.doublerVoices = 8;
            p.vocalOn = true;
            p.vocalVoices = 8;
            p.motionOn = true;
            p.motionMode = MotionMode::WidthLfo;
        }
        return p;
    }
} // namespace

int main (int argc, char** argv)
{
    const double seconds = argc > 1 ? std::atof (argv[1]) : 4.0;
    const char* names[] = { "neutral", "typical", "full" };
    const char* qualities[] = { "Eco", "Low Latency", "Balanced", "High", "Ultra" };
    std::printf ("| configuration | quality | fs (Hz) | block | real-time load (%%) |\n|---|---|---|---|---|\n");
    for (double fs : { 48000.0, 96000.0 })
        for (int which = 0; which < 3; ++which)
            for (int q = 0; q < 5; ++q)
            {
                if (which == 0 && q != 2)
                    continue;
                const int block = 256;
                const int total = (int) (seconds * fs);
                std::vector<float> l ((size_t) total), r ((size_t) total);
                unsigned s = 1;
                for (int i = 0; i < total; ++i)
                {
                    s = s * 1664525u + 1013904223u;
                    const float noise = ((float) (s >> 8) / 8388608.0f - 1.0f) * 0.2f;
                    const float tone = 0.2f * (float) std::sin (6.2831853 * 220.0 * i / fs) * (float) (0.5 + 0.5 * std::sin (6.2831853 * 2.0 * i / fs));
                    l[(size_t) i] = tone + noise;
                    r[(size_t) i] = tone - 0.5f * noise;
                }
                StereoEngine engine;
                auto p = configure (which, (Quality) q);
                engine.setParameters (p);
                engine.prepare (fs, block);
                const auto t0 = std::chrono::steady_clock::now();
                for (int off = 0; off < total; off += block)
                {
                    engine.setParameters (p);
                    engine.process (l.data() + off, r.data() + off, std::min (block, total - off));
                }
                const double el = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
                std::printf ("| %s | %s | %.0f | %d | %.2f |\n", names[which], qualities[q], fs, block, 100.0 * el / seconds);
            }
    return 0;
}
