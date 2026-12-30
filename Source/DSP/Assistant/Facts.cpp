#include "DSP/Assistant/Facts.h"

#include "DSP/Core/Pair.h"
#include "DSP/Core/PitchTracker.h"

#include <algorithm>

namespace zygote::stereo::assistant
{
namespace
{
    double median (std::vector<double> v)
    {
        if (v.empty())
            return 0.0;
        const auto mid = v.begin() + (std::ptrdiff_t) (v.size() / 2);
        std::nth_element (v.begin(), mid, v.end());
        return *mid;
    }
} // namespace

Facts listenTo (const Clip& clip, const StereoParameters& wiring)
{
    Facts f;
    f.seconds = clip.seconds();
    const double fs = clip.sampleRate, gain = dbToGain (wiring.inputGainDb);
    const int hop = std::max (1, (int) std::lround (0.005 * fs));

    // Energy above 150 Hz every 5 ms, and the pitch of the mid.
    SvfCoefficients above;
    above.set (150.0, kButterworthQ, fs);
    PairSvf highPass;
    PitchTracker tracker;
    tracker.prepare (fs);
    struct PitchFrame
    {
        double cents, power;
        bool voiced;
    };
    std::vector<PitchFrame> pitch;
    std::vector<double> energy;
    double sum = 0.0, power = 0.0;
    int n = 0, framed = 0;
    for (int i = 0; i < clip.samples; ++i)
    {
        double l = sanitise ((double) clip.left[i]) * gain, r = sanitise ((double) clip.right[i]) * gain;
        if (wiring.inputMode == ChannelMode::MidSide)
        {
            const double a = (l + r) * kSqrtHalf, b = (l - r) * kSqrtHalf;
            l = a;
            r = b;
        }
        if (wiring.swapChannels)
            std::swap (l, r);
        const double m = (l + r) * kSqrtHalf, s = (l - r) * kSqrtHalf;
        const Pair hp = highPass.process (Pair (m, s), above).hp;
        sum += hp.first() * hp.first() + hp.second() * hp.second();
        power += m * m;
        ++framed;
        if (tracker.push (m))
        {
            pitch.push_back ({ tracker.frame().cents, power / framed, tracker.frame().voiced });
            power = 0.0;
            framed = 0;
        }
        if (++n >= hop)
        {
            energy.push_back (sum / n);
            sum = 0.0;
            n = 0;
            highPass.flush();
        }
    }
    const int frames = (int) energy.size();
    if (frames < 40)
        return f;

    // Onsets: 10 ms at least 7 dB above the 50 ms before them, no more than 40 dB under the loudest, 80 ms apart.
    double loudest = 0.0;
    for (double e : energy)
        loudest = std::max (loudest, e);
    auto mean = [&energy, frames] (int from, int to) {
        from = std::clamp (from, 0, frames - 1);
        to = std::clamp (to, from + 1, frames);
        double x = 0.0;
        for (int i = from; i < to; ++i)
            x += energy[(std::size_t) i];
        return x / (to - from);
    };
    std::vector<double> falls;
    int last = -1000;
    for (int i = 12; i + 40 < frames; ++i)
    {
        const double now = mean (i, i + 2), before = mean (i - 11, i - 1);
        if (now < 5.0 * before + 1.0e-12 || now < 1.0e-4 * loudest || i - last < 16 || mean (i + 1, i + 3) < now * 0.5)
            continue;
        // The steepest point of the rise, within the next 15 ms.
        int at = i;
        double steepest = 0.0;
        for (int k = i; k < i + 3; ++k)
            if (const double rise = energy[(std::size_t) k] - energy[(std::size_t) (k - 1)]; rise > steepest)
            {
                steepest = rise;
                at = k;
            }
        last = at;
        f.onsets.push_back (at * hop);
        double top = 0.0;
        for (int k = at; k < at + 6; ++k)
            top = std::max (top, mean (k, k + 2));
        falls.push_back (std::clamp (powerToDb (top) - powerToDb (mean (at + 20, at + 36) + 1.0e-6 * loudest), 0.0, 60.0));
    }
    int sounding = 0;
    const double floor = 1.0e-4 * loudest;
    for (double e : energy)
        sounding += e > floor ? 1 : 0;
    const double soundingSeconds = std::max (0.1, sounding * hop / fs);
    f.onsetsPerSecond = (double) f.onsets.size() / soundingSeconds;
    f.decayDb = median (falls);

    double loudestFrame = 0.0;
    for (const auto& p : pitch)
        loudestFrame = std::max (loudestFrame, p.power);
    int active = 0, voiced = 0;
    std::vector<double> cents, motion;
    const int span = std::max (1, (int) std::lround (0.050 * fs / tracker.hopSamples()));
    for (std::size_t i = 0; i < pitch.size(); ++i)
    {
        if (pitch[i].power < 1.0e-3 * loudestFrame)
            continue;
        ++active;
        if (! pitch[i].voiced)
            continue;
        ++voiced;
        cents.push_back (pitch[i].cents);
        if (i + (std::size_t) span < pitch.size() && pitch[i + (std::size_t) span].voiced)
            if (const double d = std::abs (pitch[i + (std::size_t) span].cents - pitch[i].cents); d < 80.0) // the same note
                motion.push_back (d);
    }
    f.voicedShare = active > 0 ? (double) voiced / active : 0.0;
    f.pitchHz = cents.empty() ? 0.0 : 55.0 * std::exp2 (median (cents) / 1200.0);
    f.pitchMotion = median (motion);
    return f;
}

void judge (Facts& f, const Reader& input, const Reading& reading)
{
    const auto mean = input.average (input.input());
    std::array<double, kAnalysisBands> group {};
    double whole = 1.0e-20;
    for (int b = 0; b < Grid::kBands; ++b)
    {
        const double p = mean.mm[(std::size_t) b] + mean.ss[(std::size_t) b];
        group[(std::size_t) Grid::kGroup[(std::size_t) b]] += p;
        whole += p;
    }
    for (int g = 0; g < kAnalysisBands; ++g)
        f.levelDb[(std::size_t) g] = std::max (-90.0, powerToDb (group[(std::size_t) g] / whole + 1.0e-12));
    const double gap = reading.foldGapDb; // -10 log10 (1 + side / mid)
    f.sideDb = std::clamp (10.0 * std::log10 (std::max (1.0e-6, std::pow (10.0, -0.1 * gap) - 1.0)), -60.0, 30.0);
    f.narrow = f.sideDb < -20.0;

    // Rules on what was measured, tuned on some 550 recordings (docs/dsp/assistant.md, "What kind of sound"). When in doubt between an
    // instrument and a whole mix, the mix: its limits are the stricter ones.
    const auto& level = f.levelDb;
    const double bass = level[0], middle = level[2], brilliance = level[4], air = level[5];
    const double strikes = 0.25 * f.decayDb + 0.2 * (brilliance - middle) + 0.5 * f.onsetsPerSecond - 3.0 * f.voicedShare;
    if (f.voicedShare >= 0.45 && f.pitchMotion >= 8.0 && bass <= -9.0 && f.decayDb < 6.0)
        f.guess = Source::Voice;      // one pitch most of the time, and it never stands still
    else if (strikes > 2.0)
        f.guess = Source::Drums;      // strikes that die away, bright against the middle, without a pitch
    else if (f.narrow ? bass >= -6.0 && brilliance >= -24.0 && air >= -34.0 : bass >= -13.0 && brilliance >= -40.0)
        f.guess = Source::Mix;        // from the bass to the top
    else
        f.guess = Source::Instrument;
}

} // namespace zygote::stereo::assistant
