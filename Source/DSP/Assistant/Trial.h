#pragma once

#include "DSP/Assistant/Clip.h"
#include "DSP/Assistant/FieldCells.h"
#include "DSP/Engine/StereoEngine.h"

#include <functional>

namespace zygote::stereo::assistant
{
/** Runs the jobs 0 .. n - 1, on as many threads as it likes, and returns when all are done. */
using Executor = std::function<void (int, const std::function<void (int)>&)>;

[[nodiscard]] inline Executor oneAfterTheOther()
{
    return [] (int n, const std::function<void (int)>& job) {
        for (int i = 0; i < n; ++i)
            job (i);
    };
}

/** Plays a recording through the real engine, the same class that runs in the audio thread, and measures what comes out.

    The recording is cut into stretches of about 8 s, each played by engines of its own after a run-up, so that several
    can work at once; the cut depends on the length of the recording only, never on the number of threads: the same
    recording always gives the same numbers. Nothing is kept but the statistics. */
class Trial
{
public:
    Trial (const Clip& c, const Grid& g, std::vector<int> onsetPositions, Executor e, const std::atomic<bool>* cancelled);

    struct Extras
    {
        double truePeakDb = -120.0; // of the first signal
        double guardDb = 0.0;       // deepest reduction of the integrity guard
        std::vector<unsigned char> guarded; // [step] one bit for each analysis band whose side it lowers by more than 1 dB for most of the step
        PhaseAligner::Report alignment {};
    };

    /** Signal k of cells is the recording through settings[k]; with differences, signals from 1 up are what settings[k]
        adds to settings[0]. runUp: seconds played before each stretch is measured; slow: 8 s instead, also before the
        beginning (the beginning itself), for the stages that need time to find their place. False if cancelled. */
    bool run (const std::vector<StereoParameters>& settings, bool differences, double runUp, FieldCells& cells, Extras* extras = nullptr, bool slow = false) const;

    [[nodiscard]] const Grid& grid() const noexcept { return shape; }
    /** Engine runs so far, for the user to read. */
    [[nodiscard]] int runs() const noexcept { return played.load(); }

    /** The settings without what only concerns listening: monitor, speaker, bypass, output format. */
    [[nodiscard]] static StereoParameters asHeard (StereoParameters p) noexcept
    {
        p.bypass = p.matchedBypass = false;
        p.monitor = Monitor::Stereo;
        p.speaker = Speaker::Full;
        p.outputMode = ChannelMode::LeftRight;
        return p;
    }

private:
    Clip clip;
    Grid shape;
    std::vector<int> onsets;
    Executor executor;
    const std::atomic<bool>* cancel;
    mutable std::atomic<int> played { 0 };
};

} // namespace zygote::stereo::assistant
