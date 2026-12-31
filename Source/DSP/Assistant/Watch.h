#pragma once

#include "DSP/Analysis/Loudness.h"
#include "DSP/Core/Pair.h"

#include <array>

namespace zygote::stereo::assistant
{
/** Goes on checking while a setting plays (docs/dsp/assistant.md, "While it plays"): what the assistant heard was a few seconds, the song is
    longer. Every 100 ms it compares, over the last three seconds and as loudness (BS.1770 weighting), how much of the stereo is left
    in the mono fold-down at the input and at the output: the same figure, over the same time, as Limits::foldLossDb. It also
    notices when the sound that comes in is wider or narrower than anything heard before.

    One object in the engine, before monitoring and bypass. It costs two pairs of filters per sample while it is on and nothing
    while it is off; no allocation, no lock. */
class FoldWatch
{
public:
    /** What was measured on the recording, and what was promised. */
    struct Promise
    {
        bool on = false;
        float limitDb = 1.0f;                              // of the loss over three seconds
        bool heard = false;                                // the range below comes from a recording; without one nothing is wider or narrower than it
        float narrowestDb = -60.0f, widestDb = -60.0f;     // side against mid of the input, as loudness, over three seconds
        float loudness = -20.0f;                           // LUFS; passages 12 LU quieter are not judged
        int number = 0;                                    // a new number starts the count again
        bool operator== (const Promise&) const = default;
    };

    struct Report
    {
        bool on = false, ready = false; // ready: three seconds with sound
        bool beyond = false;            // the limit is exceeded now
        float lossDb = 0.0f;            // now
        float sideDb = -60.0f;          // of the input, now
        float unheardDb = 0.0f;         // how far it is outside the range that was heard: + wider, - narrower
        int passages = 0;               // how often the limit has been exceeded
        float worstDb = 0.0f;           // the largest loss of those passages
        double worstAt = -1.0;          // seconds of the song, below 0 unknown
        double watched = 0.0;           // seconds with sound
    };

    static constexpr float kTolerance = 0.3f; // dB over the limit before it is worth a word

    void prepare (double sampleRate) noexcept
    {
        fs = sampleRate;
        designKWeighting (fs, shelf, highPass);
        stepLength = std::max (1, (int) std::lround (0.1 * fs));
        reset();
    }

    /** The sound stops or jumps: the last seconds do not count any more, what has been found stays. */
    void reset() noexcept
    {
        state = {};
        sums = {};
        ring = {};
        count = position = filled = above = below = 0;
        report.ready = report.beyond = false;
        report.lossDb = report.unheardDb = 0.0f;
    }

    /** Audio thread. */
    void follow (const Promise& p) noexcept
    {
        if (p.number != promise.number || p.on != promise.on)
        {
            promise = p;
            restart();
            return;
        }
        promise = p;
    }
    void setSongPosition (double seconds) noexcept { songSeconds = seconds; }

    [[nodiscard]] bool isOn() const noexcept { return promise.on; }
    [[nodiscard]] const Report& get() const noexcept { return report; }

    /** One stereo sample as it came in and as it goes out. */
    void push (Pair in, Pair out) noexcept
    {
        const Pair a = weigh (in, state[0]), b = weigh (out, state[1]);
        // K-weighting is linear: the weighted fold-down is the sum of the weighted channels.
        const Pair aa = a * a, bb = b * b;
        const double ma = a.first() + a.second(), mb = b.first() + b.second();
        sums[0] += aa.first() + aa.second();
        sums[1] += 0.5 * ma * ma;
        sums[2] += bb.first() + bb.second();
        sums[3] += 0.5 * mb * mb;
        if (++count >= stepLength)
            closeStep();
    }

private:
    static constexpr int kRing = 30; // three seconds
    static constexpr float kMono = -25.0f;

    void restart() noexcept
    {
        report = {};
        report.on = promise.on;
        reset();
    }

    Pair weigh (Pair x, std::array<Pair, 4>& z) noexcept
    {
        const Pair a = shelf.b0 * x + z[0];
        z[0] = shelf.b1 * x - shelf.a1 * a + z[1];
        z[1] = shelf.b2 * x - shelf.a2 * a;
        const Pair b = a + z[2];
        z[2] = highPass.b1 * a - highPass.a1 * b + z[3];
        z[3] = highPass.b2 * a - highPass.a2 * b;
        return b;
    }

    static double gapDb (double stereo, double mono) noexcept { return std::max (-60.0, 10.0 * std::log10 ((mono + 1.0e-15) / (stereo + 1.0e-15))); }

    void closeStep() noexcept
    {
        for (auto& s : sums)
            s /= count;
        const bool sounds = LoudnessMeter::lufs (sums[0]) > std::max (-60.0f, promise.loudness - 30.0f);
        ring[(std::size_t) position] = sums;
        position = (position + 1) % kRing;
        filled = std::min (filled + 1, kRing);
        sums = {};
        count = 0;
        for (auto& f : state)
            for (auto& z : f)
                flushTiny (z);
        if (sounds)
            report.watched += 0.1;

        std::array<double, 4> mean {};
        for (const auto& r : ring)
            for (std::size_t i = 0; i < 4; ++i)
                mean[i] += r[i] / kRing;
        report.ready = filled >= kRing && LoudnessMeter::lufs (mean[0]) > promise.loudness - 12.0f;
        if (! report.ready)
        {
            above = 0;
            report.beyond = false;
            report.lossDb = report.unheardDb = 0.0f;
            return;
        }
        const double gapIn = gapDb (mean[0], mean[1]), gapOut = gapDb (mean[2], mean[3]);
        report.lossDb = (float) (gapIn - gapOut);
        report.sideDb = (float) std::clamp (10.0 * std::log10 (std::max (1.0e-6, mean[0] / (mean[1] + 1.0e-15) - 1.0)), -60.0, 30.0);
        // Under -25 dB a side is not heard: all mono, however little there is.
        const float side = std::max (kMono, report.sideDb), widest = std::max (kMono, promise.widestDb), narrowest = std::max (kMono, promise.narrowestDb);
        report.unheardDb = ! promise.heard ? 0.0f : (side > widest + 1.0f ? side - widest : (side < narrowest - 1.0f ? side - narrowest : 0.0f));

        // Half a second beyond the limit makes a passage, two seconds within it end the passage.
        const bool over = report.lossDb > promise.limitDb + kTolerance;
        above = over ? above + 1 : 0;
        below = over ? 0 : below + 1;
        if (above >= 5)
        {
            if (! report.beyond)
                ++report.passages;
            report.beyond = true;
            if (report.lossDb > report.worstDb)
            {
                report.worstDb = report.lossDb;
                report.worstAt = songSeconds >= 0.0 ? std::max (0.0, songSeconds - 1.5) : -1.0; // the middle of the three seconds
            }
        }
        else if (report.beyond && below >= 20)
        {
            report.beyond = false;
        }
    }

    double fs = 48000.0, songSeconds = -1.0;
    DirectBiquad shelf, highPass;
    std::array<std::array<Pair, 4>, 2> state {};
    std::array<double, 4> sums {};
    std::array<std::array<double, 4>, kRing> ring {}; // stereo and mono in, stereo and mono out
    int stepLength = 4800, count = 0, position = 0, filled = 0, above = 0, below = 0;
    Promise promise;
    Report report;
};

} // namespace zygote::stereo::assistant
