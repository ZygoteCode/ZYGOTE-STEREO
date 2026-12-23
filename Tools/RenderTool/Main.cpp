// zystereo_render - offline renderer of the ZYGOTE STEREO engine for the Python validation harness.
//
//   zystereo_render --in in.wav --out out.wav [--set key=value]... [--block N] [--json report.json]
//
// A mono file is processed as a stereo pair (the source on both channels). Keys: see Settings.h.
// The JSON report holds, every 100 ms, the input and output correlation, width (S/M dB), mono
// ratio and balance, and at the end the per-band slow statistics and the detections.

#include "DSP/Engine/StereoEngine.h"
#include "RenderTool/Settings.h"
#include "RenderTool/WavFile.h"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace zygote;

namespace
{
    void appendField (std::ostringstream& os, const stereo::FieldStats& f)
    {
        os << "{\"corr\":" << f.correlation << ",\"width\":" << f.widthDb << ",\"mono\":" << f.monoRatioDb << ",\"bal\":" << f.balanceDb
           << ",\"slowCorr\":" << f.slowCorrelation << ",\"slowWidth\":" << f.slowWidthDb << ",\"slowLevel\":" << f.slowLevelDb << ",\"bands\":[";
        for (int b = 0; b < stereo::kAnalysisBands; ++b)
        {
            const auto& s = f.slowBands[(std::size_t) b];
            os << (b ? "," : "") << "{\"level\":" << s.levelDb << ",\"width\":" << s.widthDb << ",\"corr\":" << s.correlation
               << ",\"mono\":" << s.monoRatioDb << ",\"bal\":" << s.balanceDb << "}";
        }
        os << "]}";
    }
} // namespace

int main (int argc, char** argv)
{
    std::string in, out, json;
    int block = 512;
    stereo::StereoParameters p;
    for (int i = 1; i < argc; ++i)
    {
        const std::string a = argv[i];
        auto next = [&] { return (i + 1 < argc) ? std::string (argv[++i]) : std::string(); };
        if (a == "--in") in = next();
        else if (a == "--out") out = next();
        else if (a == "--json") json = next();
        else if (a == "--block") block = std::max (1, std::atoi (next().c_str()));
        else if (a == "--set")
        {
            const auto kv = next();
            const auto eq = kv.find ('=');
            if (eq == std::string::npos || ! tools::applySetting (p, kv.substr (0, eq), kv.substr (eq + 1)))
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
    if (in.empty() || out.empty())
    {
        std::fprintf (stderr, "usage: zystereo_render --in in.wav --out out.wav [--set key=value]... [--block N] [--json report.json]\n");
        return 2;
    }

    tools::AudioData audio;
    std::string error;
    if (! tools::readWav (in, audio, error))
    {
        std::fprintf (stderr, "error: %s\n", error.c_str());
        return 1;
    }
    const int n = audio.numSamples();
    std::vector<float> l = audio.channels[0];
    std::vector<float> r = audio.numChannels() > 1 ? audio.channels[1] : audio.channels[0];

    stereo::StereoEngine engine;
    engine.setParameters (p);
    engine.prepare (audio.sampleRate, block);
    engine.setParameters (p);

    std::ostringstream timeline;
    timeline << "[";
    const int every = (int) (0.1 * audio.sampleRate);
    int sinceReport = 0;
    bool first = true;
    for (int offset = 0; offset < n; offset += block)
    {
        const int len = std::min (block, n - offset);
        engine.setParameters (p);
        engine.process (l.data() + offset, r.data() + offset, len);
        sinceReport += len;
        if (sinceReport >= every)
        {
            sinceReport = 0;
            const auto& t = engine.telemetry();
            timeline << (first ? "" : ",") << "{\"t\":" << (double) (offset + len) / audio.sampleRate << ",\"in\":{\"corr\":" << t.input.correlation
                     << ",\"width\":" << t.input.widthDb << ",\"mono\":" << t.input.monoRatioDb << ",\"bal\":" << t.input.balanceDb
                     << "},\"out\":{\"corr\":" << t.output.correlation << ",\"width\":" << t.output.widthDb << ",\"mono\":" << t.output.monoRatioDb
                     << ",\"bal\":" << t.output.balanceDb << "},\"guard\":" << t.guardSideGainDb << ",\"align\":" << t.repairAlignmentMs
                     << ",\"flip\":" << (t.repairPolarityFlipped ? 1 : 0) << ",\"voiced\":" << t.vocalVoiced << ",\"consonant\":" << t.vocalConsonant
                     << ",\"phrase\":" << t.vocalPhrase << "}";
            first = false;
        }
    }
    timeline << "]";

    tools::AudioData result;
    result.sampleRate = audio.sampleRate;
    result.channels = { l, r };
    if (! tools::writeWavFloat32 (out, result, error))
    {
        std::fprintf (stderr, "error: %s\n", error.c_str());
        return 1;
    }
    if (! json.empty())
    {
        const auto& t = engine.telemetry();
        std::ostringstream os;
        os << "{\"sampleRate\":" << audio.sampleRate << ",\"samples\":" << n << ",\"input\":";
        appendField (os, t.input);
        os << ",\"output\":";
        appendField (os, t.output);
        os << ",\"defects\":[";
        for (int d = 0; d < stereo::kNumDefects; ++d)
        {
            const auto& x = t.defects[(std::size_t) d];
            os << (d ? "," : "") << "{\"active\":" << (x.active ? 1 : 0) << ",\"confidence\":" << x.confidence << ",\"intensity\":" << x.intensity
               << ",\"band\":" << x.band << "}";
        }
        os << "],\"latency\":" << t.latencySamples << ",\"limiter\":" << t.limiterReductionDb << ",\"autoGain\":" << t.autoGainDb
           << ",\"centreShare\":" << t.centreShare << ",\"guardBands\":[";
        for (std::size_t b = 0; b < t.guardBandGainDb.size(); ++b)
            os << (b ? "," : "") << t.guardBandGainDb[b];
        const auto& a = t.phaseAlignment;
        os << "],\"phaseAlign\":{\"on\":" << (a.engaged ? 1 : 0) << ",\"ms\":" << a.lagMs << ",\"inverted\":" << (a.inverted ? 1 : 0) << ",\"sections\":" << a.sections
           << ",\"before\":" << a.fitBefore << ",\"after\":" << a.fitAfter << "}";
        os << ",\"timeline\":" << timeline.str() << "}";
        std::ofstream (json) << os.str();
    }
    return 0;
}
