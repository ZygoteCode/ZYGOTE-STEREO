#include "DSP/Assistant/Trial.h"

#include <memory>

namespace zygote::stereo::assistant
{
namespace
{
    constexpr double kAttackSeconds = 0.030;

    /** The recording through one engine, on time: what the engine delays comes back in its place. */
    class Stream
    {
    public:
        Stream (const Clip& c, const StereoParameters& p, int block) : clip (c), settings (p), bufferL ((std::size_t) block), bufferR ((std::size_t) block)
        {
            engine.setAnalysisWanted (false);
            engine.setParameters (settings);
            engine.prepare (clip.sampleRate, block);
        }

        void seek (int sample)
        {
            position = sample;
            for (int late = engine.latencyFor (settings); late > 0;)
            {
                const int n = std::min (late, (int) bufferL.size());
                read (bufferL.data(), bufferR.data(), n);
                late -= n;
            }
        }

        void read (float* l, float* r, int n)
        {
            for (int i = 0; i < n; ++i, ++position)
            {
                const bool inside = position >= 0 && position < clip.samples;
                l[i] = inside ? clip.left[position] : 0.0f;
                r[i] = inside ? clip.right[position] : 0.0f;
            }
            engine.setParameters (settings);
            engine.process (l, r, n);
        }

        [[nodiscard]] const EngineTelemetry& telemetry() const noexcept { return engine.telemetry(); }

    private:
        Clip clip;
        StereoParameters settings;
        StereoEngine engine;
        std::vector<float> bufferL, bufferR;
        int position = 0;
    };
} // namespace

Trial::Trial (const Clip& c, const Grid& g, std::vector<int> onsetPositions, Executor e, const std::atomic<bool>* cancelled)
    : clip (c), shape (g), onsets (std::move (onsetPositions)), executor (std::move (e)), cancel (cancelled)
{
}

bool Trial::run (const std::vector<StereoParameters>& settings, bool differences, double runUp, FieldCells& cells, Extras* extras, bool slow) const
{
    const int count = std::clamp ((int) settings.size(), 1, FieldCells::kMaxSignals);
    cells.prepare (shape, count);
    if (shape.steps <= 0)
        return true;
    const int stretches = std::clamp ((int) std::lround (shape.steps * shape.stepSeconds() / 8.0), 1, 16);
    const int hop = shape.hop, runUpHops = (int) std::ceil ((slow ? 8.0 : std::max (0.0, runUp)) * shape.fs / hop);
    struct Result
    {
        FieldCells::Attack attack;
        double peak = 0.0, deepest = 0.0;
        PhaseAligner::Report alignment;
    };
    std::vector<Result> results ((std::size_t) stretches); // added up in order at the end, whichever is ready first
    std::vector<unsigned char> guarded ((std::size_t) shape.steps, 0);
    auto cancelled = [this] { return cancel != nullptr && cancel->load (std::memory_order_relaxed); };

    executor (stretches, [&] (int stretch) {
        const int firstFrame = (int) ((long long) shape.steps * stretch / stretches) * shape.framesPerStep;
        const int lastFrame = (int) ((long long) shape.steps * (stretch + 1) / stretches) * shape.framesPerStep; // exclusive
        std::vector<std::unique_ptr<Stream>> streams;
        for (int k = 0; k < count; ++k)
            streams.push_back (std::make_unique<Stream> (clip, asHeard (settings[(std::size_t) k]), hop));
        const int startHop = std::max (0, firstFrame - runUpHops);
        if (slow && startHop == 0)
        {
            // Nothing before the beginning: the beginning is played twice.
            std::vector<float> l ((std::size_t) hop), r ((std::size_t) hop);
            const int hops = std::min (runUpHops - firstFrame, clip.samples / hop);
            for (auto& s : streams)
            {
                s->seek (0);
                for (int h = 0; h < hops && ! cancelled(); ++h)
                    s->read (l.data(), r.data(), hop);
            }
        }
        for (auto& s : streams)
            s->seek (startHop * hop);

        FieldCells::Analyser analyser;
        analyser.prepare (shape, count);
        std::vector<std::vector<double>> mid ((std::size_t) count), side ((std::size_t) count);
        for (int k = 0; k < count; ++k)
        {
            mid[(std::size_t) k].assign ((std::size_t) shape.size, 0.0);
            side[(std::size_t) k].assign ((std::size_t) shape.size, 0.0);
        }
        std::vector<float> l ((std::size_t) hop), r ((std::size_t) hop);
        TruePeakMeter truePeak;
        truePeak.prepare();
        double deepest = 0.0;
        std::array<int, kAnalysisBands> guardedHops {};

        // Attacks: products of the signals above 150 Hz in the 30 ms after each onset of this stretch.
        SvfCoefficients above;
        above.set (150.0, kButterworthQ, shape.fs);
        std::array<PairSvf, FieldCells::kMaxSignals> highPass;
        std::array<Pair, FieldCells::kMaxSignals> now;
        FieldCells::Attack total, one;
        const int attackLength = (int) (kAttackSeconds * shape.fs);
        std::size_t next = 0;
        while (next < onsets.size() && onsets[next] < firstFrame * hop)
            ++next;
        int inside = 0; // samples left of the present attack

        for (int h = startHop; h <= lastFrame && ! cancelled(); ++h) // frame f is complete with hop f + 1
        {
            for (int k = 0; k < count; ++k)
            {
                auto &m = mid[(std::size_t) k], &s = side[(std::size_t) k];
                std::copy (m.begin() + hop, m.end(), m.begin());
                std::copy (s.begin() + hop, s.end(), s.begin());
                streams[(std::size_t) k]->read (l.data(), r.data(), hop);
                double* newM = m.data() + hop;
                double* newS = s.data() + hop;
                for (int n = 0; n < hop; ++n)
                {
                    newM[n] = ((double) l[(std::size_t) n] + r[(std::size_t) n]) * kSqrtHalf;
                    newS[n] = ((double) l[(std::size_t) n] - r[(std::size_t) n]) * kSqrtHalf;
                }
                if (differences && k > 0)
                    for (int n = 0; n < hop; ++n)
                    {
                        newM[n] -= mid[0][(std::size_t) (hop + n)];
                        newS[n] -= side[0][(std::size_t) (hop + n)];
                    }
                if (k == 0 && extras != nullptr && h >= firstFrame)
                {
                    for (int n = 0; n < hop; ++n)
                        truePeak.push (l[(std::size_t) n], r[(std::size_t) n]);
                    if (h < lastFrame && h >= 3 * shape.framesPerStep) // not the start from silence
                    {
                        const auto& guard = streams[0]->telemetry();
                        deepest = std::min (deepest, (double) guard.guardSideGainDb);
                        const bool last = h % shape.framesPerStep == shape.framesPerStep - 1;
                        for (std::size_t g = 0; g < kAnalysisBands; ++g)
                        {
                            guardedHops[g] += guard.guardBandGainDb[g] < -1.0f ? 1 : 0;
                            if (! last)
                                continue;
                            if (2 * guardedHops[g] > shape.framesPerStep)
                                guarded[(std::size_t) (h / shape.framesPerStep)] |= (unsigned char) (1u << g);
                            guardedHops[g] = 0;
                        }
                    }
                }
            }
            for (int n = 0; n < hop; ++n)
            {
                for (int k = 0; k < count; ++k)
                    now[(std::size_t) k] = highPass[(std::size_t) k].process (Pair (mid[(std::size_t) k][(std::size_t) (hop + n)], side[(std::size_t) k][(std::size_t) (hop + n)]), above).hp;
                const int sample = h * hop + n;
                if (inside == 0 && next < onsets.size() && onsets[next] <= sample && onsets[next] < lastFrame * hop)
                {
                    inside = onsets[next] == sample ? attackLength : 0;
                    ++next;
                    one = {};
                }
                if (inside > 0)
                {
                    for (int i = 0; i < count; ++i)
                        for (int j = 0; j < count; ++j)
                        {
                            const auto p = (std::size_t) i, q = (std::size_t) j;
                            one.mm[p][q] += now[p].first() * now[q].first();
                            one.ss[p][q] += now[p].second() * now[q].second();
                            one.ms[p][q] += now[p].first() * now[q].second();
                        }
                    if (--inside == 0)
                    {
                        const double power = one.mm[0][0] + one.ss[0][0];
                        if (power > 1.0e-9 * attackLength)
                        {
                            for (std::size_t p = 0; p < FieldCells::kMaxSignals; ++p)
                                for (std::size_t q = 0; q < FieldCells::kMaxSignals; ++q)
                                {
                                    total.mm[p][q] += one.mm[p][q] / power;
                                    total.ss[p][q] += one.ss[p][q] / power;
                                    total.ms[p][q] += one.ms[p][q] / power;
                                }
                            ++total.onsets;
                        }
                    }
                }
            }
            for (int k = 0; k < count; ++k)
                highPass[(std::size_t) k].flush();

            const int frame = h - 1;
            if (frame >= firstFrame && frame < lastFrame)
            {
                std::array<const double*, FieldCells::kMaxSignals> ms {}, ss {};
                for (int k = 0; k < count; ++k)
                {
                    ms[(std::size_t) k] = mid[(std::size_t) k].data();
                    ss[(std::size_t) k] = side[(std::size_t) k].data();
                }
                analyser.add (cells, frame, ms.data(), ss.data());
            }
        }

        results[(std::size_t) stretch] = { total, truePeak.takePeak(), deepest, streams[0]->telemetry().phaseAlignment };
    });
    played.fetch_add (count);

    double peak = 0.0, deepest = 0.0;
    for (const auto& one : results)
    {
        for (std::size_t p = 0; p < FieldCells::kMaxSignals; ++p)
            for (std::size_t q = 0; q < FieldCells::kMaxSignals; ++q)
            {
                cells.attack.mm[p][q] += one.attack.mm[p][q];
                cells.attack.ss[p][q] += one.attack.ss[p][q];
                cells.attack.ms[p][q] += one.attack.ms[p][q];
            }
        cells.attack.onsets += one.attack.onsets;
        peak = std::max (peak, one.peak);
        deepest = std::min (deepest, one.deepest);
    }
    if (extras != nullptr)
    {
        extras->truePeakDb = gainToDb (peak);
        extras->guardDb = deepest;
        extras->guarded = std::move (guarded);
        extras->alignment = results.back().alignment;
    }
    return ! cancelled();
}

} // namespace zygote::stereo::assistant
