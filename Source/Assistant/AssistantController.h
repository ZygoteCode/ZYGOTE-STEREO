#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>

#include "DSP/Assistant/Planner.h"
#include "DSP/Assistant/Watch.h"
#include "Parameters/ParameterLayout.h"
#include "Utilities/EditHistory.h"
#include "Utilities/ProcessorLoad.h"
#include "Utilities/TelemetryExchange.h"

namespace zygote
{
/** The assistant inside the plug-in (docs/dsp/assistant.md): listens to what comes in, has settings searched in the background with the
    real engine, lets the user hear the two it proposes against what was there before, learns from the choice, and goes on watching the
    mono fold-down while the song plays, also with the editor closed.

    It turns the plug-in's own parameters and nothing else, and only when the user asks to hear or to keep something: to the host
    and to undo a proposal is a preset. Everything heard of one search, however often the user goes from one to the other, is one step
    of undo.

    Threads. The audio thread writes into the recorder and into the watch, and never waits. One ordinary thread searches, with up to three
    helpers if the computer has cores to spare; when it is busy the one thread goes on alone. Everything else is the message thread; tick() is called there by the
    processor's timer, whether or not an editor is open. */
class AssistantController final : private juce::Thread
{
public:
    using Goal = stereo::assistant::Goal;
    using Source = stereo::assistant::Source;
    using Point = stereo::assistant::Point;

    AssistantController (juce::AudioProcessorValueTreeState& state, const params::ParameterReader& reader, EditHistory& history);
    ~AssistantController() override;

    static constexpr double kLeastSeconds = 10.0, kMostSeconds = 30.0; // of one listening
    static constexpr double kTotalSeconds = 90.0;                      // with the passages added later
    static constexpr int kMostRounds = 10;

    enum class Stage
    {
        Idle = 0,
        Listening,
        Searching,
        Ready
    };

    /** A setting to listen to, with its numbers. */
    struct Card
    {
        bool valid = false;
        bool measured = false;     // false: moved on the map, worked out on paper, not played yet
        bool within = true;        // no limit exceeded (the user's clip or limiter can make it happen)
        Point point;
        stereo::StereoParameters settings;
        stereo::assistant::Reading reading;
        stereo::assistant::Bound heldBy = stereo::assistant::Bound::None;
        std::vector<stereo::assistant::Finding> repaired;
        double heard = 0.0;        // seconds with sound since it was offered
        std::vector<float> values; // of every parameter of the plug-in, normalised
    };

    /** What the last search found out. */
    struct Findings
    {
        bool nothingToDo = false;
        bool alike = false;        // the two proposals can no longer be told apart
        stereo::assistant::Facts facts;
        Source source = Source::Auto; // the one the search used
        Goal goal = Goal::Wider;
        stereo::assistant::Character character = stereo::assistant::Character::CleanToDoubled;
        stereo::assistant::Limits limits;
        stereo::assistant::Reading original;
        long long weighed = 0;     // settings, on paper
        int played = 0;            // settings, by the engine
        double seconds = 0.0;      // the search took
    };

    //============================================================================== message thread
    void tick();

    void setSource (Source s);
    void setGoal (Goal g);
    [[nodiscard]] Source getSource() const noexcept { return source; }
    [[nodiscard]] Goal getGoal() const noexcept { return goal; }

    /** Starts to listen; add: goes on from what was heard already. */
    void listen (bool add = false);
    /** Enough has been heard: search. Does nothing before kLeastSeconds. */
    void propose();
    [[nodiscard]] bool canPropose() const noexcept;
    void cancel();

    /** 0: the settings before the assistant, 1 and 2: the proposals. */
    void play (int which);
    /** What the plug-in is set to now: one of the three, or -1 if somebody has turned something. */
    [[nodiscard]] int getPlaying() const noexcept { return playing; }
    /** The proposal now playing stays: it teaches the taste (if both have been heard) and the watch begins. */
    void keep();
    /** The proposal now playing is the better one: it stays, and a new challenger takes the place of the other. */
    void refine();
    [[nodiscard]] bool canRefine() const noexcept;
    [[nodiscard]] bool isKept() const noexcept { return kept; }
    [[nodiscard]] int getRound() const noexcept { return round; }
    /** Moves a proposal to another place of the map, on paper while the mouse moves, with the engine when it is let go. */
    void moveTo (int which, Point p, bool letGo);

    void loadReference (const juce::File& file);
    [[nodiscard]] juce::String getReferenceName() const { return referenceName; }
    [[nodiscard]] bool hasReference() const noexcept { return reference.valid; }

    [[nodiscard]] stereo::assistant::Belief getBelief() const;
    [[nodiscard]] int getNumChoices() const { return (int) taste.all().size(); }
    void forgetTaste();

    void setWatching (bool on);
    /** What the watch has found is known: count again. */
    void acknowledgeWatch();
    [[nodiscard]] const stereo::assistant::FoldWatch::Report& getWatch() const noexcept { return watchReport; }
    [[nodiscard]] const stereo::assistant::FoldWatch::Promise& getPromise() const noexcept { return promise; }

    [[nodiscard]] Stage getStage() const noexcept { return stage; }
    [[nodiscard]] double getHeardSeconds() const noexcept;
    /** There is something to add a passage to. */
    [[nodiscard]] bool hasRecording() const noexcept { return take != nullptr && take->written.load() > 0; }
    [[nodiscard]] bool isHearing() const noexcept { return recorder.isHearing(); }
    [[nodiscard]] float getProgress() const noexcept { return progress.load (std::memory_order_relaxed); }
    /** The worker is trying a point out (the cards stay as they are meanwhile). */
    [[nodiscard]] bool isTrying() const noexcept { return trying; }
    [[nodiscard]] const Card& getCard (int which) const noexcept { return cards[(size_t) juce::jlimit (0, 2, which)]; }
    [[nodiscard]] const Findings& getFindings() const noexcept { return findings; }
    /** Something to tell the user (empty: nothing). */
    [[nodiscard]] juce::String getProblem() const { return problem; }

    /** The page is on the screen: what the user has chosen so far is wanted. */
    void pageOpened();
    /** The editor has closed: of a finished comparison only the recording stays, for as long as the watch may want to add to it. */
    void editorClosed();

    //============================================================================== any thread but the audio thread
    void setSampleRate (double rate) noexcept { sampleRate.store (rate); }
    /** Goal, source, reference and watch, for the session. */
    [[nodiscard]] juce::ValueTree saveState() const;
    void restoreState (const juce::ValueTree& tree);
    static const juce::Identifier kStateType;

    //============================================================================== audio thread
    /** Before the block: orders to the watch, and the sound that comes in. */
    void beforeBlock (stereo::assistant::FoldWatch& watch, const float* l, const float* r, int n, double songSeconds) noexcept;
    void afterBlock (const stereo::assistant::FoldWatch& watch) noexcept;

    /** Tests only: waits until the worker has nothing to do, then ticks. */
    bool waitForWorker (int milliseconds);

private:
    /** Everything one search leaves behind: the recording and the planner that knows it. */
    struct Knowledge
    {
        std::shared_ptr<stereo::assistant::Take> take;
        stereo::assistant::Planner planner;
    };
    struct Job
    {
        enum class Kind
        {
            None = 0,
            Search,
            Try,
            Reference
        };
        Kind kind = Kind::None;
        std::shared_ptr<Knowledge> knowledge;
        Goal goal = Goal::Wider;
        Source source = Source::Auto;
        Card before;               // the settings to come back to
        juce::String nameBefore;
        stereo::StereoParameters present; // the same, with the wiring of now
        stereo::assistant::SideProfile reference;
        stereo::assistant::Taste taste;
        int which = 1;
        Point point;
        juce::File file;
    };
    struct Answer
    {
        Job::Kind kind = Job::Kind::None;
        bool ok = false, cancelled = false;
        std::shared_ptr<Knowledge> knowledge;
        Findings findings;
        std::array<Card, 3> cards;
        juce::String nameBefore;
        int which = 1;
        stereo::assistant::SideProfile reference;
        juce::String name, problem;
    };

    void run() override;
    [[nodiscard]] Answer search (const Job& job);
    [[nodiscard]] Answer tryPoint (const Job& job);
    [[nodiscard]] Answer readReference (const Job& job);
    [[nodiscard]] static Card cardOf (const stereo::assistant::Proposal& p);
    void runJobs (int count, const std::function<void (int)>& job);
    void submit (Job job);
    void receive (Answer& answer);

    void startSearch();
    void searchAgain();
    void backToWhatWas();
    void forgetProposals();
    void applyState (const juce::ValueTree& tree);
    [[nodiscard]] std::vector<float> valuesOf (const stereo::StereoParameters& settings) const;
    void notePlaying();
    void learnFromChoice();
    void startWatching();
    void sendPromise();
    void readTaste();
    void writeTaste();
    [[nodiscard]] static juce::File tasteFile();
    [[nodiscard]] bool bothHeard() const noexcept { return cards[1].heard >= 1.0 && cards[2].heard >= 1.0; }

    juce::AudioProcessorValueTreeState& state;
    const params::ParameterReader& reader;
    EditHistory& history;

    // message thread
    Stage stage = Stage::Idle;
    Source source = Source::Auto;
    Goal goal = Goal::Wider;
    std::shared_ptr<stereo::assistant::Take> take;
    double heardBefore = 0.0; // of the take, when this listening began
    std::shared_ptr<Knowledge> knowledge;
    Findings findings;
    std::array<Card, 3> cards;
    juce::String nameBefore;
    int playing = -1, round = 0, mergeKey = 0;
    bool kept = false, open = false, trying = false, readingReference = false;
    juce::String problem;
    stereo::assistant::SideProfile reference;
    juce::String referenceName;
    stereo::assistant::Taste taste;
    bool tasteRead = false, tasteUnreadable = false; // unreadable: the file is there, but it is not one of ours, or damaged
    juce::uint32 lastTick = 0;
    stereo::assistant::FoldWatch::Promise promise;
    stereo::assistant::FoldWatch::Report watchReport;

    // to and from the worker
    juce::CriticalSection jobLock;
    Job next;
    std::unique_ptr<Answer> answered;
    std::atomic<bool> stopWork { false }, busy { false };
    ProcessorLoad processorLoad; // the worker only
    std::atomic<float> progress { 0.0f };
    std::atomic<double> sampleRate { 0.0 };

    // to and from the audio thread
    stereo::assistant::ClipRecorder recorder;
    std::atomic<bool> comparing { false };
    std::atomic<juce::uint32> lastSound { 0 };
    juce::CriticalSection sharedLock; // what the session saves (goal, source, reference, promise); never the audio thread
    juce::ValueTree stateToApply;
    TripleBuffer<stereo::assistant::FoldWatch::Promise> promises;
    TripleBuffer<stereo::assistant::FoldWatch::Report> reports;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AssistantController)
};

} // namespace zygote
