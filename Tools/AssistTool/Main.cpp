// zystereo_assist - the assistant of ZYGOTE STEREO on a file: what the ASSISTANT page does, without a host.
//
//   zystereo_assist --in in.wav [--from s] [--seconds s] [--source auto|voice|instrument|drums|mix]
//                   [--goal wider|solid|repair|reference] [--reference other.wav] [--point amount,character]...
//                   [--set key=value]... [--threads n] [--facts] [--rest] [--trace]
//
// Prints one JSON object: what was heard, the measures of the input and of the present settings (--set), and for every point the
// settings found (as key=value for zystereo_render), what the engine measured with them and what the algebra had predicted.
// Without --point: the pair a new user gets. --facts: stop after listening. --rest: what the settings do to the part of the file after
// the stretch that was heard, against the same limits. --trace: every attempt of the search, on the error output.

#include "DSP/Assistant/Planner.h"
#include "RenderTool/Settings.h"
#include "RenderTool/WavFile.h"

#include <chrono>
#include <cstdio>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

using namespace zygote;
using namespace zygote::stereo::assistant;

namespace
{
    Executor threads (int count)
    {
        return [count] (int n, const std::function<void (int)>& job) {
            std::atomic<int> next { 0 };
            std::vector<std::thread> pool;
            for (int t = 0; t < std::min (count, n); ++t)
                pool.emplace_back ([&] {
                    for (int i = next++; i < n; i = next++)
                        job (i);
                });
            for (auto& t : pool)
                t.join();
        };
    }

    /** What differs from the default settings, in the keys of zystereo_render. */
    std::string describe (const stereo::StereoParameters& p)
    {
        const stereo::StereoParameters d;
        std::ostringstream os;
        os.precision (7);
        bool first = true;
        auto put = [&] (const std::string& key, double v, double def) {
            if (std::abs (v - def) < 1.0e-6 * (1.0 + std::abs (def)))
                return;
            os << (first ? "" : ",") << "\"" << key << "\":" << v;
            first = false;
        };
        put ("inputGain", p.inputGainDb, d.inputGainDb);
        put ("outputGain", p.outputGainDb, d.outputGainDb);
        put ("width", p.width, d.width);
        put ("widthMode", (int) p.widthMode, (int) d.widthMode);
        put ("sideGain", p.sideGainDb, d.sideGainDb);
        put ("balance", p.balance, d.balance);
        put ("decorrelationLow", p.decorrelationLowHz, d.decorrelationLowHz);
        put ("decorrelationGuard", p.decorrelationGuard, d.decorrelationGuard);
        put ("transientCenter", p.transientCenter, d.transientCenter);
        put ("tailWidth", p.tailWidth, d.tailWidth);
        put ("bands", p.bands, d.bands);
        for (std::size_t i = 0; i < p.crossoverHz.size(); ++i)
            put ("crossover" + std::to_string (i + 1), p.crossoverHz[i], d.crossoverHz[i]);
        for (std::size_t i = 0; i < p.bandWidth.size(); ++i)
            put ("bandWidth" + std::to_string (i + 1), p.bandWidth[i], d.bandWidth[i]);
        put ("monoBelow", p.monoBelowHz, d.monoBelowHz);
        put ("monoAmount", p.monoBelowAmount, d.monoBelowAmount);
        put ("monoMode", (int) p.monoMode, (int) d.monoMode);
        put ("integrity", p.integrity, d.integrity);
        put ("correlationFloor", p.correlationFloor, d.correlationFloor);
        put ("guardPerBand", p.guardPerBand, d.guardPerBand);
        put ("shaperOn", p.shaperOn, d.shaperOn);
        put ("sideTilt", p.sideTiltDb, d.sideTiltDb);
        put ("depth", p.depth, d.depth);
        put ("repairOn", p.repairOn, d.repairOn);
        put ("polarity", (int) p.polarity, (int) d.polarity);
        put ("phaseAlign", p.phaseAlign, d.phaseAlign);
        put ("balanceFix", p.balanceCorrection, d.balanceCorrection);
        put ("doublerOn", p.doublerOn, d.doublerOn);
        put ("doublerMix", p.doublerMix, d.doublerMix);
        put ("doublerSpread", p.doublerSpread, d.doublerSpread);
        put ("doublerDrift", p.doublerDrift, d.doublerDrift);
        put ("doublerHpf", p.doublerHpfHz, d.doublerHpfHz);
        put ("doublerAttack", p.doublerAttack, d.doublerAttack);
        put ("doublerDelay", p.doublerDelayScale, d.doublerDelayScale);
        put ("vocalOn", p.vocalOn, d.vocalOn);
        put ("vocalStyle", (int) p.vocalStyle, (int) d.vocalStyle);
        put ("vocalMix", p.vocalMix, d.vocalMix);
        put ("vocalSpread", p.vocalSpread, d.vocalSpread);
        put ("vocalConsonants", p.vocalConsonants, d.vocalConsonants);
        put ("vocalBreaths", p.vocalBreaths, d.vocalBreaths);
        return "{" + os.str() + "}";
    }

    std::string describe (const Reading& r)
    {
        std::ostringstream os;
        os.precision (6);
        os << "{\"lufs\":" << r.loudness << ",\"width\":" << r.widthDeg << ",\"side\":[";
        for (std::size_t i = 0; i < r.sideDb.size(); ++i)
            os << (i ? "," : "") << r.sideDb[i];
        os << "],\"gap\":" << r.foldGapDb << ",\"loss\":" << r.foldLossDb << ",\"widest\":" << r.widestDb << ",\"narrowest\":" << r.narrowestDb << ",\"corr\":" << r.lowestCorrelation
           << ",\"corrBand\":" << r.lowestBand << ",\"attack\":" << r.attackDb << ",\"colour\":" << r.colourDb << ",\"foldColour\":" << r.foldColourDb << ",\"balance\":" << r.balanceDb << ",\"centre\":" << r.centreDb << ",\"centreShare\":" << r.centreShare
           << ",\"peak\":" << r.truePeakDb << ",\"sideOver\":" << r.sideOverDb << ",\"corrShort\":" << r.correlationShort << ",\"lowShare\":" << r.lowShare << ",\"takenShare\":" << r.takenShare << ",\"bassOver\":" << r.bassOverDb << "}";
        return os.str();
    }

    int oneOf (const std::string& text, std::initializer_list<const char*> names)
    {
        int i = 0;
        for (const char* n : names)
        {
            if (text == n)
                return i;
            ++i;
        }
        return -1;
    }
} // namespace

int main (int argc, char** argv)
{
    std::string in, reference;
    double from = 0.0, seconds = 30.0;
    int source = 0, goal = 0, workers = 3;
    bool factsOnly = false, rest = false, trace = false;
    std::vector<Point> points;
    stereo::StereoParameters present;
    for (int i = 1; i < argc; ++i)
    {
        const std::string a = argv[i];
        auto next = [&] { return (i + 1 < argc) ? std::string (argv[++i]) : std::string(); };
        if (a == "--in") in = next();
        else if (a == "--reference") reference = next();
        else if (a == "--from") from = std::atof (next().c_str());
        else if (a == "--seconds") seconds = std::atof (next().c_str());
        else if (a == "--threads") workers = std::max (1, std::atoi (next().c_str()));
        else if (a == "--source") source = oneOf (next(), { "auto", "voice", "instrument", "drums", "mix" });
        else if (a == "--goal") goal = oneOf (next(), { "wider", "solid", "repair", "reference" });
        else if (a == "--facts") factsOnly = true;
        else if (a == "--rest") rest = true;
        else if (a == "--trace") trace = true;
        else if (a == "--point")
        {
            const auto t = next();
            points.push_back ({ std::atof (t.c_str()), std::atof (t.substr (t.find (',') + 1).c_str()) });
        }
        else if (a == "--set")
        {
            const auto kv = next();
            const auto eq = kv.find ('=');
            if (eq == std::string::npos || ! tools::applySetting (present, kv.substr (0, eq), kv.substr (eq + 1)))
            {
                std::fprintf (stderr, "unknown setting: %s\n", kv.c_str());
                return 2;
            }
        }
        else
        {
            std::fprintf (stderr, "unknown argument: %s\n", a.c_str());
            return 2;
        }
    }
    if (in.empty() || source < 0 || goal < 0)
    {
        std::fprintf (stderr, "usage: zystereo_assist --in in.wav [--from s] [--seconds s] [--source ...] [--goal ...] [--point amount,character]...\n");
        return 2;
    }
    tools::AudioData audio;
    std::string error;
    if (! tools::readWav (in, audio, error))
    {
        std::fprintf (stderr, "error: %s\n", error.c_str());
        return 1;
    }
    auto clipOf = [] (const tools::AudioData& x, double start, double length) {
        const int first = std::clamp ((int) (start * x.sampleRate), 0, x.numSamples()), n = (int) std::min ((double) (x.numSamples() - first), length * x.sampleRate);
        return Clip { x.sampleRate, x.channels[0].data() + first, x.channels[x.numChannels() > 1 ? 1 : 0].data() + first, n };
    };

    const auto began = std::chrono::steady_clock::now();
    auto elapsed = [&began] { return std::chrono::duration<double> (std::chrono::steady_clock::now() - began).count(); };
    Planner::Request request;
    request.clip = clipOf (audio, from, seconds);
    request.present = present;
    request.goal = (Goal) goal;
    request.source = (Source) source;
    request.executor = threads (workers);
    if (trace)
        request.trace = [] (double strength, const Reading& r, double over) {
            std::fprintf (stderr, "      tried %.4f: width %.2f, over %.3f (guard %.3f, taken %.3f, low %.3f, loss %.2f, side %.2f)\n", strength, r.widthDeg, over, r.guardShare, r.takenShare, r.lowShare,
                          r.foldLossDb, r.sideOverDb);
        };
    tools::AudioData other;
    if (! reference.empty())
    {
        if (! tools::readWav (reference, other, error))
        {
            std::fprintf (stderr, "error: %s\n", error.c_str());
            return 1;
        }
        request.reference = Planner::profileOf (clipOf (other, 0.0, 1.0e6), request.executor, nullptr);
    }
    Planner planner;
    if (! planner.prepare (request))
    {
        std::printf ("{\"ok\":false}\n");
        return 0;
    }
    const auto& f = planner.facts();
    std::ostringstream os;
    os.precision (6);
    static const char* sources[] = { "auto", "voice", "instrument", "drums", "mix" };
    os << "{\"ok\":true,\"facts\":{\"seconds\":" << f.seconds << ",\"onsets\":" << f.onsets.size() << ",\"rate\":" << f.onsetsPerSecond << ",\"decay\":" << f.decayDb << ",\"voiced\":" << f.voicedShare
       << ",\"hz\":" << f.pitchHz << ",\"motion\":" << f.pitchMotion << ",\"sideDb\":" << f.sideDb << ",\"narrow\":" << (f.narrow ? 1 : 0) << ",\"guess\":\"" << sources[(int) f.guess] << "\",\"level\":[";
    for (std::size_t i = 0; i < f.levelDb.size(); ++i)
        os << (i ? "," : "") << f.levelDb[i];
    os << "]},\"source\":\"" << sources[(int) planner.source()] << "\",\"character\":" << (int) planner.character() << ",\"nothing\":" << (planner.nothingToDo() ? 1 : 0)
       << ",\"input\":" << describe (planner.original()) << ",\"before\":" << describe (planner.before()) << ",\"prepareSeconds\":" << elapsed() << ",\"proposals\":[";
    if (! factsOnly && ! planner.nothingToDo())
    {
        if (points.empty())
            for (const auto& p : Taste::pair (Belief()))
                points.push_back (p);
        bool first = true;
        for (const auto& p : points)
        {
            const double start = elapsed();
            Proposal x;
            if (! planner.tryOut (p, x))
                continue;
            os << (first ? "" : ",") << "{\"point\":[" << p.amount << "," << p.character << "],\"settings\":" << describe (x.settings) << ",\"reading\":" << describe (x.reading)
               << ",\"within\":" << (x.within ? 1 : 0) << ",\"heldBy\":" << (int) x.heldBy << ",\"saidWidth\":" << x.predictedWidthDeg << ",\"saidLoss\":" << x.predictedFoldLossDb
               << ",\"guardShare\":" << x.reading.guardShare << ",\"seconds\":" << elapsed() - start << ",\"faults\":[";
            for (std::size_t i = 0; i < x.repaired.size(); ++i)
                os << (i ? "," : "") << "{\"fault\":" << (int) x.repaired[i].fault << ",\"before\":" << x.repaired[i].before << ",\"after\":" << x.repaired[i].after << "}";
            os << "]";
            if (rest)
            {
                Reading input;
                Limits limits = planner.limits();
                const Reading there = Planner::elsewhere (clipOf (audio, from + seconds, 1.0e6), x.settings, limits, request.executor, &input);
                Bound by = Bound::None;
                const double over = Reader::worst (Reader::excess (there, limits), by);
                os << ",\"rest\":" << describe (there) << ",\"restInput\":" << describe (input) << ",\"restOver\":" << over << ",\"restBy\":" << (int) by;
            }
            os << "}";
            first = false;
        }
    }
    os << "],\"ends\":["; // on paper, the two ends of the character axis at full amount, and what holds them
    if (! factsOnly && goal != (int) Goal::Repair)
        for (int k = 0; k < 2; ++k)
        {
            const auto end = planner.sketch ({ 1.0, (double) k });
            os << (k ? "," : "") << "{\"width\":" << end.reading.widthDeg << ",\"heldBy\":" << (int) end.heldBy << ",\"guardShare\":" << end.reading.guardShare << ",\"strength\":" << end.strength
               << ",\"reading\":" << describe (end.reading) << "}";
        }
    os << "],\"weighed\":" << planner.settingsWeighed() << ",\"played\":" << planner.settingsPlayed() << ",\"seconds\":" << elapsed() << "}";
    std::printf ("%s\n", os.str().c_str());
    return 0;
}
