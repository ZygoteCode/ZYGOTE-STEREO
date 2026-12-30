#pragma once

#include "DSP/Assistant/Clip.h"
#include "DSP/Assistant/Reading.h"
#include "DSP/Engine/Parameters.h"

namespace zygote::stereo::assistant
{
enum class Source
{
    Auto = 0,
    Voice,
    Instrument,
    Drums,
    Mix
};

/** What can be measured about a recording before touching it. */
struct Facts
{
    double seconds = 0.0;
    std::vector<int> onsets;                 // samples
    double onsetsPerSecond = 0.0;
    double decayDb = 0.0;                    // how far the level has fallen 0.1 to 0.18 s after an onset (median)
    double voicedShare = 0.0;                // of the sounding time: one clear pitch
    double pitchHz = 0.0, pitchMotion = 0.0; // median pitch; how much it moves within a note (cents, 50 ms, median)
    std::array<double, kAnalysisBands> levelDb {}; // of the six bands, against the whole
    double sideDb = -60.0;                   // side against mid, loudness of the whole
    bool narrow = true;                      // mono, or so close to it that there is no side to work with
    Source guess = Source::Instrument;       // what Auto takes it for
};

/** The recording as the engine receives it after its input stage (gain, M/S decoding, exchange of the channels), measured
    without any engine. The stereo figures are filled in later, from the statistics of the input. */
[[nodiscard]] Facts listenTo (const Clip& clip, const StereoParameters& wiring);

/** Completes the facts with the field of the input, and takes a guess at the source. */
void judge (Facts& facts, const Reader& input, const Reading& reading);

} // namespace zygote::stereo::assistant
