// zystereo_perf - CPU cost of the ZYGOTE STEREO engine (one core, stereo).
//
//   zystereo_perf [seconds]
//
// Configurations: neutral (identity), typical (decorrelated widening, guard, bass mono), full (every
// module on: repair, 8-band imager, shaper, 8-voice doubler, 8-voice voice doubler, motion) in each
// quality mode. Prints a markdown table: real-time load = CPU time of the processing thread / audio duration
// (best of three runs). `zystereo_perf modules` measures one module at a time.

#include "DSP/Engine/StereoEngine.h"

#if defined(_WIN32)
 #define NOMINMAX
 #include <windows.h>
#else
 #include <ctime>
#endif

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using namespace zygote::stereo;

namespace
{
    /** CPU time of the calling thread (s): unlike wall-clock time it does not grow when other processes
        compete for the cores, so the numbers stay comparable on a busy machine. */
    double threadSeconds()
    {
#if defined(_WIN32)
        FILETIME created, exited, kernel, user;
        GetThreadTimes (GetCurrentThread(), &created, &exited, &kernel, &user);
        auto toSeconds = [] (const FILETIME& t) { return (double) (((unsigned long long) t.dwHighDateTime << 32) | t.dwLowDateTime) * 1.0e-7; };
        return toSeconds (kernel) + toSeconds (user);
#else
        return (double) std::clock() / CLOCKS_PER_SEC;
#endif
    }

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

    double measure (const StereoParameters& p, double fs, double seconds, bool analysis = true)
    {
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
        double best = 1.0e9;
        for (int run = 0; run < 3; ++run) // best of three: other work on the machine only adds time
        {
            StereoEngine engine;
            engine.setAnalysisWanted (analysis);
            engine.setParameters (p);
            engine.prepare (fs, block);
            auto a = l, b = r;
            const double t0 = threadSeconds();
            for (int off = 0; off < total; off += block)
            {
                engine.setParameters (p);
                engine.process (a.data() + off, b.data() + off, std::min (block, total - off));
            }
            best = std::min (best, threadSeconds() - t0);
        }
        return 100.0 * best / seconds;
    }

    /** One module at a time (Balanced, 48 kHz): what each costs on top of the analysis. */
    int modules (double seconds)
    {
        struct Case
        {
            const char* name;
            void (*set) (StereoParameters&);
        };
        const Case cases[] = {
            { "neutral (analysis only)", [] (StereoParameters&) {} },
            { "imager, Classic 150 %", [] (StereoParameters& p) { p.width = 1.5; } },
            { "imager, Decorrelate 150 %", [] (StereoParameters& p) { p.width = 1.5; p.widthMode = WidthMode::Decorrelate; } },
            { "imager, Spectral 150 %", [] (StereoParameters& p) { p.width = 1.5; p.widthMode = WidthMode::Spectral; } },
            { "imager, 8 bands", [] (StereoParameters& p) { p.bands = 8; for (int b = 0; b < kMaxBands; ++b) p.bandWidth[(std::size_t) b] = 0.6 + 0.1 * b; } },
            { "integrity: guard + bass mono", [] (StereoParameters& p) { p.integrity = 0.5; p.monoBelowHz = 120.0; } },
            { "repair: rebalance, centre, side", [] (StereoParameters& p) { p.repairOn = true; p.balanceCorrection = 0.5; p.centerRecovery = 0.3; p.sideReduction = 0.5; } },
            { "repair: delay align + polarity", [] (StereoParameters& p) { p.repairOn = true; p.delayAlign = true; p.polarity = PolarityMode::Auto; } },
            { "shaper", [] (StereoParameters& p) { p.shaperOn = true; p.centerFocus = 0.3; p.sideTiltDb = 3.0; p.depth = 0.4; } },
            { "doubler, 2 voices", [] (StereoParameters& p) { p.doublerOn = true; p.doublerVoices = 2; } },
            { "doubler, 8 voices", [] (StereoParameters& p) { p.doublerOn = true; p.doublerVoices = 8; } },
            { "doubler, 2 voices, engine 0.1", [] (StereoParameters& p) { p.doublerOn = true; p.doublerVoices = 2; p.doublingEngine = DoublingEngine::V01; } },
            { "doubler, 8 voices, engine 0.1", [] (StereoParameters& p) { p.doublerOn = true; p.doublerVoices = 8; p.doublingEngine = DoublingEngine::V01; } },
            { "voice doubler, 2 voices", [] (StereoParameters& p) { p.vocalOn = true; p.vocalVoices = 2; } },
            { "voice doubler, 8 voices", [] (StereoParameters& p) { p.vocalOn = true; p.vocalVoices = 8; } },
            { "voice doubler, 2 voices, engine 0.1", [] (StereoParameters& p) { p.vocalOn = true; p.vocalVoices = 2; p.doublingEngine = DoublingEngine::V01; } },
            { "voice doubler, 8 voices, engine 0.1", [] (StereoParameters& p) { p.vocalOn = true; p.vocalVoices = 8; p.doublingEngine = DoublingEngine::V01; } },
            { "motion, width LFO", [] (StereoParameters& p) { p.motionOn = true; p.motionMode = MotionMode::WidthLfo; } },
        };
        std::printf ("| module (Balanced, 48 kHz, block 256) | real-time load (%%) |\n|---|---|\n");
        std::printf ("| neutral, editor closed (no analysis) | %.2f |\n", measure (StereoParameters {}, 48000.0, seconds, false));
        for (const auto& c : cases)
        {
            StereoParameters p;
            c.set (p);
            std::printf ("| %s | %.2f |\n", c.name, measure (p, 48000.0, seconds));
        }
        return 0;
    }
} // namespace

int main (int argc, char** argv)
{
    if (argc > 1 && std::string (argv[1]) == "modules")
        return modules (argc > 2 ? std::atof (argv[2]) : 4.0);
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
                (void) l;
                (void) r;
                std::printf ("| %s | %s | %.0f | %d | %.2f |\n", names[which], qualities[q], fs, block,
                             measure (configure (which, (Quality) q), fs, seconds));
            }
    return 0;
}
