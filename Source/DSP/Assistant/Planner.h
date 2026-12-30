#pragma once

#include "DSP/Assistant/Taste.h"
#include "DSP/Assistant/Trial.h"

#include <memory>
#include <string>

namespace zygote::stereo::assistant
{
/** The width of another recording, by band (Goal::Reference): side against mid as a power ratio, in its loud moments. */
struct SideProfile
{
    bool valid = false;
    std::array<double, Grid::kBands> ratio {};
    double widthDeg = 0.0;
};

/** What the two ends of the character axis are for a recording. */
enum class Character
{
    CleanToDoubled = 0, // decorrelation, or side gain, against secondary performances
    EvenToAiry,         // the same width at every frequency, or more towards the top
    TightToRoomy,       // mono drums: decorrelation, or an early pattern as well
    AiryToFull,         // mono mixes: decorrelated from 300 Hz with half the amount, or in full
    WhereNeededToEverywhere,
    WholeToByBand,
    EssentialToThorough
};

/** Something Goal::Repair found. */
enum class Fault
{
    Polarity = 0, // one channel upside down
    Phase,        // delay or phase between the channels
    Balance,
    BassSide,     // side in the bass, or bass out of phase
    Unstable      // a band whose side is louder than its mid
};
struct Finding
{
    Fault fault = Fault::Polarity;
    double before = 0.0, after = 0.0; // the measure that shows it (docs/dsp/assistant.md)
    int band = -1;
};

/** A setting tried with the real engine on the user's recording. */
struct Proposal
{
    Point point;
    StereoParameters settings;     // complete: every module not needed is neutral, the wiring is the user's
    Reading reading;               // measured, not predicted
    double predictedWidthDeg = 0.0, predictedFoldLossDb = 0.0; // what the algebra had said, for the tests
    Bound heldBy = Bound::None;    // the limit that decides how far this sound can go with this character
    bool within = false;           // no limit exceeded
    std::vector<Finding> repaired; // Goal::Repair
};

/** Finds settings (docs/dsp/assistant.md).

    prepare() listens: it measures the recording as it comes in and as it comes out with the present settings, takes note of
    what kind of sound it is, and lets the real engine play each possible ingredient alone, at full amount. The engine being linear in
    those amounts, the second-order statistics of every combination follow in closed form (FieldCells, Mixture).
    sketch() then solves a place on the map on paper: the strength at which the first limit is met, the share of it that the
    place asks for, the settings that do it. It takes milliseconds.
    tryOut() plays those settings through the real engine, corrects them until what is measured meets the target and no limit is
    exceeded, and matches the loudness to that of the present settings. */
class Planner
{
public:
    struct Request
    {
        Clip clip;
        StereoParameters present; // what the plug-in is set to: its wiring stays, the rest is the "before"
        Goal goal = Goal::Wider;
        Source source = Source::Auto;
        SideProfile reference;
        /** The settings as the host will hold them (parameter steps, single precision): what is tried is what will play. */
        std::function<StereoParameters (const StereoParameters&)> legal;
        Executor executor = oneAfterTheOther();
        const std::atomic<bool>* cancel = nullptr;
        std::function<void (double)> progress; // 0..1, from the calling thread
        /** Every attempt of tryOut(): its strength, what was measured, how far beyond the limits. For the command-line tool. */
        std::function<void (double, const Reading&, double)> trace;
    };

    struct Sketch
    {
        Point point;
        StereoParameters settings;
        Reading reading;           // on paper
        double strength = 0.0, targetDeg = 0.0;
        Bound heldBy = Bound::None;
    };

    Planner();
    ~Planner();
    Planner (Planner&&) noexcept;
    Planner& operator= (Planner&&) noexcept;

    /** False if cancelled, or if the recording is too short or silent. */
    bool prepare (Request request);
    /** On paper; any thread but one at a time. */
    [[nodiscard]] Sketch sketch (Point p) const;
    /** With the real engine. False if cancelled. */
    bool tryOut (Point p, Proposal& result) const;

    [[nodiscard]] const Facts& facts() const noexcept;
    [[nodiscard]] Source source() const noexcept;       // the user's choice, or the guess
    [[nodiscard]] Character character() const noexcept;
    [[nodiscard]] const Limits& limits() const noexcept;
    [[nodiscard]] const Reading& original() const noexcept; // the input
    [[nodiscard]] const Reading& before() const noexcept;   // the present settings
    /** There is nothing to do for this goal: a mono sound is as solid as can be, nothing is wrong, the limits are already met. */
    [[nodiscard]] bool nothingToDo() const noexcept;
    /** Goal::Repair: what was found is corrected or it is not, there is nothing in between: every point is the same proposal. */
    [[nodiscard]] bool oneWay() const noexcept;
    [[nodiscard]] long long settingsWeighed() const noexcept; // on paper
    [[nodiscard]] int settingsPlayed() const noexcept;        // by the real engine

    /** The side profile of a recording, for Goal::Reference. */
    [[nodiscard]] static SideProfile profileOf (const Clip& clip, const Executor& executor, const std::atomic<bool>* cancel);
    /** Another recording through these settings, read against itself: what they would do to a passage that was not heard. */
    [[nodiscard]] static Reading elsewhere (const Clip& clip, const StereoParameters& settings, const Limits& limits, const Executor& executor, Reading* input = nullptr);
    /** Neutral settings with the wiring of these: input stage, quality, look-ahead protection. */
    [[nodiscard]] static StereoParameters neutralFor (const StereoParameters& present) noexcept;
    /** Rounds to the steps of the plug-in's parameters. */
    [[nodiscard]] static StereoParameters rounded (const StereoParameters& p) noexcept;

private:
    struct Work;
    std::unique_ptr<Work> work;
};

} // namespace zygote::stereo::assistant
