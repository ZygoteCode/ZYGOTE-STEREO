#include "Assistant/AssistantController.h"

#include "Presets/PresetManager.h"

namespace zygote
{
using namespace stereo::assistant;

const juce::Identifier AssistantController::kStateType { "Assistant" };

namespace
{
    constexpr float kSoundThreshold = 0.0018f; // -55 dBFS: the recorder's
    constexpr const char* kSetAside = "Assistant taste (not readable).json";
    int newMergeKey() { return juce::Random::getSystemRandom().nextInt (0x3fffffff) + 1; }

    /** What presets leave alone comes from one side, everything else from the other. */
    stereo::StereoParameters withWiringOf (const stereo::StereoParameters& wiring, stereo::StereoParameters p)
    {
        p.bypass = wiring.bypass;
        p.monitor = wiring.monitor;
        p.speaker = wiring.speaker;
        p.matchedBypass = wiring.matchedBypass;
        p.inputMode = wiring.inputMode;
        p.outputMode = wiring.outputMode;
        p.swapChannels = wiring.swapChannels;
        p.quality = wiring.quality;
        p.linearPhase = wiring.linearPhase;
        p.limiterOn = wiring.limiterOn;
        p.limiterCeilingDb = wiring.limiterCeilingDb;
        p.limiterReleaseMs = wiring.limiterReleaseMs;
        p.ceilingOn = wiring.ceilingOn;
        p.ceilingDb = wiring.ceilingDb;
        return p;
    }

    template <typename E>
    E enumFrom (const juce::var& v, int count)
    {
        return (E) juce::jlimit (0, count - 1, (int) v);
    }
    /** A number from a file: whatever is written there, between lo and hi. */
    double numberFrom (const juce::var& v, double lo, double hi, double otherwise)
    {
        const double x = (double) v;
        return std::isfinite (x) ? juce::jlimit (lo, hi, x) : otherwise;
    }
} // namespace

AssistantController::AssistantController (juce::AudioProcessorValueTreeState& s, const params::ParameterReader& r, EditHistory& h)
    : Thread ("ZYGOTE STEREO assistant"), state (s), reader (r), history (h)
{
}

AssistantController::~AssistantController()
{
    recorder.disarm();
    {
        const juce::ScopedLock lock (jobLock); // a job about to begin does not begin, one that has begun stops
        next = {};
        stopWork.store (true);
    }
    signalThreadShouldExit();
    notify();
    stopThread (20000); // the engines look at stopWork every few milliseconds
}

//==================================================================================================
void AssistantController::tick()
{
    const auto now = juce::Time::getMillisecondCounter();
    const double elapsed = lastTick == 0 ? 0.0 : juce::jmin (0.25, (now - lastTick) * 0.001);
    lastTick = now;

    {
        juce::ValueTree waiting;
        {
            const juce::ScopedLock lock (sharedLock);
            std::swap (waiting, stateToApply);
        }
        if (waiting.isValid())
            applyState (waiting);
    }
    std::unique_ptr<Answer> answer;
    {
        const juce::ScopedLock lock (jobLock);
        answer = std::move (answered);
    }
    notePlaying(); // before an answer is received: undo, presets and the host may have turned something since
    if (answer != nullptr)
        receive (*answer);

    if (stage == Stage::Listening)
    {
        if (take == nullptr || std::abs (take->sampleRate - sampleRate.load()) > 0.5)
        {
            cancel();
            problem = "The sample rate changed: listen again.";
        }
        else if (take->seconds() - heardBefore >= kMostSeconds - 0.005 || take->written.load() >= take->capacity())
        {
            propose();
        }
    }
    notePlaying();
    comparing.store (stage == Stage::Ready && open && ! kept);
    const bool bypassed = state.getRawParameterValue (params::id::bypass)->load() > 0.5f; // then none of the three is heard
    if (comparing.load() && playing >= 0 && ! bypassed && now - lastSound.load (std::memory_order_relaxed) < 300)
        cards[(size_t) playing].heard += elapsed;

    FoldWatch::Report latest;
    if (reports.read (latest))
        watchReport = latest;
}

double AssistantController::getHeardSeconds() const noexcept
{
    return take != nullptr ? take->seconds() : 0.0;
}

//==================================================================================================
void AssistantController::setSource (Source s)
{
    if (s == source)
        return;
    {
        const juce::ScopedLock lock (sharedLock);
        source = s;
    }
    searchAgain();
}

void AssistantController::setGoal (Goal g)
{
    if (g == goal)
        return;
    {
        const juce::ScopedLock lock (sharedLock);
        goal = g;
    }
    problem = {};
    searchAgain();
}

/** Another question about the same recording. */
void AssistantController::searchAgain()
{
    if (take != nullptr && ! readingReference && stage != Stage::Listening && take->seconds() >= kLeastSeconds - 0.005)
        startSearch();
}

void AssistantController::listen (bool add)
{
    problem = {};
    const double fs = sampleRate.load();
    if (fs < 4000.0)
    {
        problem = "No audio yet: start the playback.";
        return;
    }
    if (stage == Stage::Searching)
        cancel();
    recorder.disarm();
    const bool goOn = add && take != nullptr && std::abs (take->sampleRate - fs) < 0.5 && take->written.load() > 0;
    const int had = goOn ? take->written.load() : 0, room = (int) (kMostSeconds * fs);
    // A new take, also to go on: the planner may still be reading the old one.
    const int carried = juce::jmin (had, (int) ((kTotalSeconds - kMostSeconds) * fs)); // the oldest seconds make room
    auto fresh = std::make_shared<Take> (fs, carried + room);
    if (goOn)
    {
        std::copy_n (take->left.begin() + (had - carried), carried, fresh->left.begin());
        std::copy_n (take->right.begin() + (had - carried), carried, fresh->right.begin());
        fresh->written.store (carried);
    }
    take = fresh;
    heardBefore = take->seconds();
    stage = Stage::Listening;
    recorder.arm (*take);
}

bool AssistantController::canPropose() const noexcept
{
    // Ten seconds in all; of a passage added to what was heard, three.
    return stage == Stage::Listening && take != nullptr && take->seconds() >= kLeastSeconds - 0.005 && take->seconds() - heardBefore >= 3.0;
}

void AssistantController::propose()
{
    if (! canPropose())
        return;
    recorder.disarm();
    startSearch();
}

void AssistantController::cancel()
{
    if (stage == Stage::Listening)
    {
        recorder.disarm();
        take = knowledge != nullptr ? knowledge->take : nullptr;
        stage = knowledge != nullptr ? Stage::Ready : Stage::Idle;
    }
    else if (stage == Stage::Searching)
    {
        const juce::ScopedLock lock (jobLock);
        if (next.kind != Job::Kind::None)
        {
            // It had not begun.
            const bool searching = next.kind == Job::Kind::Search;
            next = {};
            if (searching)
                backToWhatWas();
            else
                stage = knowledge != nullptr ? Stage::Ready : Stage::Idle;
            readingReference = false;
        }
        else
        {
            stopWork.store (true); // receive() goes back to where it was
        }
    }
}

/** A search or a file given up: the proposals that were there, and what they were made from, are still there. */
void AssistantController::backToWhatWas()
{
    stage = knowledge != nullptr ? Stage::Ready : Stage::Idle;
    take = knowledge != nullptr ? knowledge->take : nullptr;
}

void AssistantController::startSearch()
{
    if (take == nullptr)
        return;
    problem = {};
    if (goal == Goal::Reference && ! reference.valid)
    {
        problem = "Choose the recording to follow.";
        stage = knowledge != nullptr ? Stage::Ready : Stage::Idle;
        return;
    }
    // The settings to come back to: what was there before the first proposal was heard, or what is there now.
    notePlaying();
    Job job;
    if (open && ! kept && playing >= 0 && cards[0].valid)
    {
        job.before = cards[0];
        job.nameBefore = nameBefore;
    }
    else
    {
        job.before.valid = true;
        job.before.settings = reader.read();
        for (auto* p : state.processor.getParameters())
            job.before.values.push_back (p->getValue());
        job.nameBefore = history.getContext != nullptr ? history.getContext() : juce::String();
    }
    trying = readingReference = false;
    readTaste();

    job.kind = Job::Kind::Search;
    job.knowledge = std::make_shared<Knowledge>();
    job.knowledge->take = take;
    job.goal = goal;
    job.source = source;
    job.present = withWiringOf (reader.read(), job.before.settings);
    job.reference = reference;
    job.taste = taste;
    submit (std::move (job));
    stage = Stage::Searching;
}

//==================================================================================================
std::vector<float> AssistantController::valuesOf (const stereo::StereoParameters& settings) const
{
    std::map<juce::String, float> byId;
    for (const auto& [pid, value] : params::parameterValues (settings))
        byId[pid] = value;
    std::vector<float> values;
    for (auto* p : state.processor.getParameters())
    {
        auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (p);
        const auto it = ranged != nullptr ? byId.find (ranged->getParameterID()) : byId.end();
        values.push_back (it != byId.end() ? ranged->convertTo0to1 (it->second) : p->getValue());
    }
    return values;
}

namespace
{
    /** Calls f (parameter, value) for the parameters a proposal may turn: those that presets hold. */
    template <typename F>
    void forEachSound (juce::AudioProcessor& processor, const std::vector<float>& values, F&& f)
    {
        const auto& all = processor.getParameters();
        for (int i = 0; i < juce::jmin (all.size(), (int) values.size()); ++i)
            if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (all[i]); p != nullptr && ! params::isExcludedFromPresets (p->getParameterID()))
                f (*p, values[(size_t) i]);
    }
    constexpr float kSame = 1.0e-5f; // of a control's travel
} // namespace

void AssistantController::play (int which)
{
    if (which < 0 || which > 2 || ! open || ! cards[(size_t) which].valid)
        return;
    const EditHistory::ScopedAction edit (&history, mergeKey);
    forEachSound (state.processor, cards[(size_t) which].values, [] (juce::RangedAudioParameter& p, float value) {
        if (std::abs (p.getValue() - value) <= kSame)
            return;
        p.beginChangeGesture();
        p.setValueNotifyingHost (value);
        p.endChangeGesture();
    });
    if (history.setContext != nullptr)
        history.setContext (which == 0 ? nameBefore : "Assistant " + juce::String (which));
    notePlaying();
}

/** Which of the three the plug-in is set to, read from the parameters themselves: undo, presets, A/B, automation and the user's
    hands all count. */
void AssistantController::notePlaying()
{
    playing = -1;
    if (! open)
        return;
    for (int i = 0; i < 3 && playing < 0; ++i)
    {
        const auto& c = cards[(size_t) i];
        if (! c.valid || c.values.empty())
            continue;
        bool same = true;
        forEachSound (state.processor, c.values, [&same] (juce::RangedAudioParameter& p, float value) { same = same && std::abs (p.getValue() - value) <= kSame; });
        if (same)
            playing = i;
    }
}

bool AssistantController::canRefine() const noexcept
{
    return stage == Stage::Ready && ! kept && ! trying && playing >= 1 && cards[1].measured && cards[2].measured && bothHeard() && round < kMostRounds && ! findings.alike
           && findings.goal != Goal::Repair;
}

void AssistantController::learnFromChoice()
{
    if (playing < 1 || ! cards[1].valid || ! cards[2].valid || ! bothHeard() || findings.goal == Goal::Repair)
        return;
    readTaste(); // another instance may have written since
    taste.add ({ findings.goal, findings.source, findings.facts.narrow, cards[(size_t) playing].point, cards[(size_t) (3 - playing)].point });
    writeTaste();
}

void AssistantController::keep()
{
    if (stage != Stage::Ready || playing < 1 || trying) // what is being measured may still move a little
        return;
    if (! kept && ! findings.alike)
        learnFromChoice();
    kept = true;
    mergeKey = 0; // what follows is another thing to undo
    startWatching();
}

void AssistantController::refine()
{
    if (! canRefine())
        return;
    learnFromChoice();
    ++round;
    const int other = 3 - playing;
    const Point champion = cards[(size_t) playing].point;
    const Point challenger = Taste::challenger (getBelief(), champion);
    Job job;
    job.kind = Job::Kind::Try;
    job.knowledge = knowledge;
    job.which = other;
    job.point = challenger;
    trying = true;
    submit (std::move (job));
}

void AssistantController::moveTo (int which, Point p, bool letGo)
{
    if (stage != Stage::Ready || which < 1 || which > 2 || knowledge == nullptr || findings.nothingToDo || findings.goal == Goal::Repair || trying)
        return;
    notePlaying();
    const bool wasPlaying = playing == which;
    if (kept)
    {
        kept = false; // a new comparison starts from what was kept
        mergeKey = newMergeKey();
    }
    findings.alike = false;
    p = { juce::jlimit (0.0, 1.0, p.amount), juce::jlimit (0.0, 1.0, p.character) };
    const auto s = knowledge->planner.sketch (p);
    auto& c = cards[(size_t) which];
    c.valid = true;
    c.measured = false;
    c.point = p;
    c.settings = s.settings;
    c.reading = s.reading;
    c.heldBy = s.heldBy;
    c.values = valuesOf (s.settings);
    c.heard = 0.0;
    if (wasPlaying)
        play (which);
    if (! letGo)
        return;
    Job job;
    job.kind = Job::Kind::Try;
    job.knowledge = knowledge;
    job.which = which;
    job.point = p;
    trying = true;
    submit (std::move (job));
}

//==================================================================================================
void AssistantController::loadReference (const juce::File& file)
{
    if (stage == Stage::Listening)
        cancel();
    problem = {};
    Job job;
    job.kind = Job::Kind::Reference;
    job.file = file;
    submit (std::move (job));
    readingReference = true;
    trying = false;
    stage = Stage::Searching;
}

Belief AssistantController::getBelief() const
{
    return taste.about (findings.goal, findings.source, findings.facts.narrow);
}

void AssistantController::forgetTaste()
{
    taste.clear();
    tasteRead = true;
    tasteUnreadable = false; // whatever is written there goes, and what had been set aside too
    tasteFile().getSiblingFile (kSetAside).deleteFile();
    writeTaste();
}

juce::File AssistantController::tasteFile()
{
    return presets::PresetManager::getRootDirectory().getChildFile ("Assistant taste.json");
}

void AssistantController::pageOpened()
{
    if (! tasteRead)
        readTaste();
}

void AssistantController::readTaste()
{
    tasteRead = true;
    tasteUnreadable = false;
    const auto file = tasteFile();
    if (! file.existsAsFile())
    {
        taste.clear();
        return;
    }
    juce::var root;
    if (juce::JSON::parse (file.loadFileAsString(), root).failed() || root.getProperty ("schema", {}).toString() != "zygote-stereo-taste")
    {
        tasteUnreadable = true; // what is known stays, and the file is not written over
        return;
    }
    taste.clear();
    if (const auto* list = root.getProperty ("choices", {}).getArray())
        for (const auto& v : *list)
        {
            auto place = [&v] (const char* key) {
                const auto a = v.getProperty (key, {});
                return a.isArray() && a.size() == 2 ? Point { numberFrom (a[0], 0.0, 1.0, -1.0), numberFrom (a[1], 0.0, 1.0, -1.0) } : Point { -1.0, -1.0 };
            };
            const Point better = place ("preferred"), other = place ("other");
            if (juce::jmin (better.amount, better.character, other.amount, other.character) < 0.0)
                continue;
            taste.add ({ enumFrom<Goal> (v.getProperty ("goal", 0), kNumGoals), enumFrom<Source> (v.getProperty ("source", 0), 5), (bool) v.getProperty ("mono", true), better, other });
        }
}

void AssistantController::writeTaste()
{
    juce::Array<juce::var> list;
    for (const auto& c : taste.all())
    {
        auto* o = new juce::DynamicObject();
        auto place = [] (Point p) { return juce::Array<juce::var> { juce::roundToInt (p.amount * 1000.0) / 1000.0, juce::roundToInt (p.character * 1000.0) / 1000.0 }; };
        o->setProperty ("goal", (int) c.goal);
        o->setProperty ("source", (int) c.source);
        o->setProperty ("mono", c.narrow);
        o->setProperty ("preferred", place (c.preferred));
        o->setProperty ("other", place (c.other));
        list.add (juce::var (o));
    }
    auto* root = new juce::DynamicObject();
    root->setProperty ("schema", "zygote-stereo-taste");
    root->setProperty ("schemaVersion", 1);
    root->setProperty ("choices", list);
    const juce::var text (root);
    const auto file = tasteFile();
    file.getParentDirectory().createDirectory();
    if (tasteUnreadable) // set aside, not lost
        file.moveFileTo (file.getSiblingFile (kSetAside));
    tasteUnreadable = false;
    file.replaceWithText (juce::JSON::toString (text));
}

//==================================================================================================
void AssistantController::startWatching()
{
    const auto& r = cards[(size_t) juce::jmax (1, playing)].reading;
    {
        const juce::ScopedLock lock (sharedLock);
        promise.on = promise.heard = true;
        promise.limitDb = (float) juce::jmax (findings.limits.foldLossDb, r.foldLossDb);
        promise.narrowestDb = (float) findings.original.narrowestDb;
        promise.widestDb = (float) findings.original.widestDb;
        promise.loudness = (float) findings.original.loudness;
        ++promise.number;
    }
    watchReport = {};
    sendPromise();
}

void AssistantController::setWatching (bool on)
{
    {
        const juce::ScopedLock lock (sharedLock);
        if (promise.on == on)
            return;
        promise.on = on;
        ++promise.number;
    }
    if (! on && knowledge == nullptr && stage == Stage::Idle)
        take.reset(); // it was there for the watch
    watchReport = {};
    sendPromise();
}

void AssistantController::acknowledgeWatch()
{
    {
        const juce::ScopedLock lock (sharedLock);
        ++promise.number;
    }
    watchReport = {};
    sendPromise();
}

void AssistantController::sendPromise()
{
    const juce::ScopedLock lock (sharedLock);
    promises.back() = promise;
    promises.publish();
}

void AssistantController::editorClosed()
{
    if (stage == Stage::Listening)
        cancel();
    if (kept && stage == Stage::Ready)
    {
        // Done: what was learned from the recording goes. The recording itself stays while the watch is on: it may find a passage to add.
        knowledge.reset();
        if (! promise.on)
            take.reset();
        stage = Stage::Idle;
        open = false;
    }
}

/** The settings changed under the proposals, all at once (a session, a program of the host): they speak of something that is gone. */
void AssistantController::forgetProposals()
{
    recorder.disarm();
    {
        const juce::ScopedLock lock (jobLock);
        next = {};
        answered.reset();
        stopWork.store (busy.load());
    }
    knowledge.reset();
    take.reset();
    cards = {};
    findings = {};
    open = kept = trying = readingReference = false;
    playing = -1;
    round = 0;
    stage = Stage::Idle;
    problem = {};
}

//==================================================================================================
juce::ValueTree AssistantController::saveState() const
{
    const juce::ScopedLock lock (sharedLock);
    if (stateToApply.isValid())
        return stateToApply.createCopy(); // restored a moment ago, by another thread
    juce::ValueTree tree (kStateType);
    tree.setProperty ("goal", (int) goal, nullptr);
    tree.setProperty ("source", (int) source, nullptr);
    {
        tree.setProperty ("watch", promise.on, nullptr);
        tree.setProperty ("heard", promise.heard, nullptr);
        tree.setProperty ("limit", promise.limitDb, nullptr);
        tree.setProperty ("narrowest", promise.narrowestDb, nullptr);
        tree.setProperty ("widest", promise.widestDb, nullptr);
        tree.setProperty ("loudness", promise.loudness, nullptr);
    }
    if (reference.valid)
    {
        juce::StringArray ratios;
        for (double r : reference.ratio)
            ratios.add (juce::String (r, 6));
        tree.setProperty ("reference", ratios.joinIntoString (" "), nullptr);
        tree.setProperty ("referenceName", referenceName, nullptr);
        tree.setProperty ("referenceWidth", reference.widthDeg, nullptr);
    }
    return tree;
}

void AssistantController::restoreState (const juce::ValueTree& tree)
{
    const auto wanted = tree.isValid() ? tree.createCopy() : juce::ValueTree (kStateType); // a session without one: as new
    if (juce::MessageManager::existsAndIsCurrentThread())
    {
        applyState (wanted);
        return;
    }
    const juce::ScopedLock lock (sharedLock); // a host that restores from another thread: at the next tick
    stateToApply = wanted;
}

void AssistantController::applyState (const juce::ValueTree& tree)
{
    notePlaying();
    if ((open && playing < 0) || stage == Stage::Searching)
        forgetProposals();
    const juce::ScopedLock lock (sharedLock);
    goal = Goal::Wider;
    source = Source::Auto;
    reference = {};
    referenceName = {};
    {
        const int number = promise.number + 1;
        promise = {};
        promise.number = number;
        if (tree.isValid())
        {
            promise.on = (bool) tree.getProperty ("watch", false);
            promise.heard = (bool) tree.getProperty ("heard", false);
            auto stored = [&tree] (const char* key, float lo, float hi, float otherwise) { return (float) numberFrom (tree.getProperty (key, otherwise), lo, hi, otherwise); };
            promise.limitDb = stored ("limit", 0.1f, 20.0f, promise.limitDb);
            promise.narrowestDb = stored ("narrowest", -60.0f, 30.0f, promise.narrowestDb);
            promise.widestDb = stored ("widest", -60.0f, 30.0f, promise.widestDb);
            promise.loudness = stored ("loudness", -70.0f, 10.0f, promise.loudness);
        }
    }
    if (tree.isValid())
    {
        goal = enumFrom<Goal> (tree.getProperty ("goal", 0), kNumGoals);
        source = enumFrom<Source> (tree.getProperty ("source", 0), 5);
        const auto ratios = juce::StringArray::fromTokens (tree.getProperty ("reference").toString(), " ", {});
        if (ratios.size() == (int) reference.ratio.size())
        {
            for (int i = 0; i < ratios.size(); ++i)
                reference.ratio[(size_t) i] = numberFrom (ratios[i].getDoubleValue(), 0.0, 1.0e3, 0.0);
            reference.widthDeg = numberFrom (tree.getProperty ("referenceWidth", 0.0), 0.0, 90.0, 0.0);
            referenceName = tree.getProperty ("referenceName").toString();
            reference.valid = true;
        }
    }
    sendPromise();
}

//==================================================================================================
void AssistantController::beforeBlock (FoldWatch& watch, const float* l, const float* r, int n, double songSeconds) noexcept
{
    FoldWatch::Promise order;
    if (promises.read (order))
        watch.follow (order);
    watch.setSongPosition (songSeconds);
    recorder.push (l, r, n);
    if (comparing.load (std::memory_order_relaxed))
    {
        // From the lowest to the highest sample of the block: a constant offset is not a sound.
        const auto left = juce::FloatVectorOperations::findMinAndMax (l, n), right = juce::FloatVectorOperations::findMinAndMax (r, n);
        if (juce::jmax (left.getLength(), right.getLength()) > 2.0f * kSoundThreshold || (n < 32 && juce::jmax (std::abs (l[0]), std::abs (r[0])) > kSoundThreshold))
            lastSound.store (juce::Time::getMillisecondCounter(), std::memory_order_relaxed);
    }
}

void AssistantController::afterBlock (const FoldWatch& watch) noexcept
{
    if (! watch.isOn())
        return;
    reports.back() = watch.get();
    reports.publish();
}

//==================================================================================================
void AssistantController::submit (Job job)
{
    {
        const juce::ScopedLock lock (jobLock);
        stopWork.store (busy.load()); // whatever is running is for nothing now
        next = std::move (job);
        answered.reset();
        progress.store (0.0f);
    }
    if (! isThreadRunning())
        startThread (Priority::normal); // at a lower one a busy computer leaves it standing for minutes; audio threads come first anyway
    notify();
}

void AssistantController::run()
{
    while (! threadShouldExit())
    {
        Job job;
        {
            const juce::ScopedLock lock (jobLock);
            job = std::move (next);
            next = {};
            if (job.kind != Job::Kind::None)
            {
                busy.store (true);
                stopWork.store (false);
            }
        }
        if (job.kind == Job::Kind::None)
        {
            wait (-1);
            continue;
        }
        Answer answer;
        processorLoad.measure(); // from here on: how busy it was before says nothing
        try
        {
            answer = job.kind == Job::Kind::Search ? search (job) : (job.kind == Job::Kind::Try ? tryPoint (job) : readReference (job));
        }
        catch (const std::bad_alloc&)
        {
            answer = {};
            answer.problem = "Not enough memory for this recording.";
        }
        answer.kind = job.kind;
        answer.which = job.which;
        const juce::ScopedLock lock (jobLock);
        busy.store (false);
        if (next.kind == Job::Kind::None) // otherwise nobody waits for this answer any more
            answered = std::make_unique<Answer> (std::move (answer));
    }
}

bool AssistantController::waitForWorker (int milliseconds)
{
    const auto start = juce::Time::getMillisecondCounter();
    for (;;)
    {
        {
            const juce::ScopedLock lock (jobLock);
            if (! busy.load() && next.kind == Job::Kind::None)
                break;
        }
        if ((int) (juce::Time::getMillisecondCounter() - start) > milliseconds)
            return false;
        juce::Thread::sleep (2);
    }
    tick();
    return true;
}

/** Jobs of a trial on this thread and up to three helpers: as many as there are idle cores (not logical processors: two of them share
    one, and an audio thread should not have to), and none when the computer is busy. If it gets busy meanwhile, they finish what they
    are doing and take nothing else. */
void AssistantController::runJobs (int count, const std::function<void (int)>& job)
{
    struct Shared // outlives this call: a helper touches it last
    {
        std::atomic<int> nextJob { 0 }, helpers { 0 };
        std::atomic<bool> failed { false }, crowded { false };
        juce::WaitableEvent finished;
    };
    const auto shared = std::make_shared<Shared>();
    auto work = [this, &job, count] (Shared& s, bool helper) {
        try
        {
            while (! s.failed.load() && ! (helper && s.crowded.load()))
            {
                const int i = s.nextJob.fetch_add (1);
                if (i >= count)
                    break;
                job (i);
                if (! helper)
                    s.crowded.store (processorLoad.measure() > 0.80);
            }
        }
        catch (...)
        {
            s.failed.store (true); // no memory: nothing may leave a thread of the host's process
        }
    };
    const int spare = (int) ((1.0 - processorLoad.measure()) * 0.5 * juce::SystemStats::getNumCpus());
    const int wanted = juce::jlimit (0, 3, juce::jmin (count - 1, spare - 1));
    for (int i = 0; i < wanted; ++i)
    {
        shared->helpers.fetch_add (1);
        const bool started = juce::Thread::launch (Priority::normal, [shared, &work] {
            work (*shared, true);
            shared->helpers.fetch_sub (1);
            shared->finished.signal();
        });
        if (! started)
            shared->helpers.fetch_sub (1);
    }
    work (*shared, false);
    while (shared->helpers.load() > 0)
        shared->finished.wait (20);
    if (shared->failed.load())
        throw std::bad_alloc();
}

AssistantController::Card AssistantController::cardOf (const Proposal& p)
{
    Card c;
    c.valid = c.measured = true;
    c.within = p.within;
    c.point = p.point;
    c.settings = p.settings;
    c.reading = p.reading;
    c.heldBy = p.heldBy;
    c.repaired = p.repaired;
    return c;
}

AssistantController::Answer AssistantController::search (const Job& job)
{
    Answer a;
    a.knowledge = job.knowledge;
    const auto began = juce::Time::getMillisecondCounterHiRes();
    auto cancelled = [this] { return stopWork.load(); };
    auto& planner = job.knowledge->planner;
    Planner::Request request;
    request.clip = job.knowledge->take->clip();
    request.present = job.present;
    request.goal = job.goal;
    request.source = job.source;
    request.reference = job.reference;
    request.legal = [this] (const stereo::StereoParameters& p) { return reader.asHeld (p); };
    request.executor = [this] (int n, const std::function<void (int)>& f) { runJobs (n, f); };
    request.cancel = &stopWork;
    request.progress = [this] (double x) { progress.store ((float) x); };
    const bool ready = planner.prepare (std::move (request));
    a.cancelled = cancelled();
    if (a.cancelled)
        return a;
    if (! ready)
    {
        a.problem = "Too little sound to work on: play a louder or longer part.";
        return a;
    }

    auto& f = a.findings;
    f.facts = planner.facts();
    f.facts.onsets.clear();
    f.source = planner.source();
    f.goal = job.goal;
    f.character = planner.character();
    f.limits = planner.limits();
    f.original = planner.original();
    f.nothingToDo = planner.nothingToDo();
    a.nameBefore = job.nameBefore;
    a.cards[0] = job.before; // as the parameters were, wiring and all
    a.cards[0].measured = true;
    a.cards[0].heard = 0.0;
    a.cards[0].reading = planner.before();
    if (! f.nothingToDo)
    {
        const bool repair = job.goal == Goal::Repair, one = planner.oneWay();
        const auto pair = repair ? std::array<Point, 2> { Point { one ? 0.8 : 0.3, 0.5 }, Point { 0.8, 0.5 } } : Taste::pair (job.taste.about (job.goal, f.source, f.facts.narrow));
        for (int i = 0; i < (one ? 1 : 2); ++i)
        {
            Proposal p;
            if (! planner.tryOut (pair[(size_t) i], p) || cancelled())
            {
                a.cancelled = true;
                return a;
            }
            a.cards[(size_t) i + 1] = cardOf (p);
            progress.store (0.85f + 0.15f * (float) i);
        }
        // On paper there was a little room; the engine has shown that there is none worth hearing.
        f.nothingToDo = job.goal == Goal::Wider && juce::jmax (a.cards[1].reading.widthDeg, a.cards[2].reading.widthDeg) < f.original.widthDeg + 0.8;
        f.alike = ! repair && std::abs (a.cards[1].reading.widthDeg - a.cards[2].reading.widthDeg) < 0.6
                  && std::abs (a.cards[1].reading.colourDb - a.cards[2].reading.colourDb) < 0.1;
    }
    f.weighed = planner.settingsWeighed();
    f.played = planner.settingsPlayed();
    f.seconds = 0.001 * (juce::Time::getMillisecondCounterHiRes() - began);
    a.ok = true;
    return a;
}

AssistantController::Answer AssistantController::tryPoint (const Job& job)
{
    Answer a;
    a.knowledge = job.knowledge;
    Proposal p;
    a.ok = job.knowledge != nullptr && job.knowledge->planner.tryOut (job.point, p);
    a.cancelled = stopWork.load();
    if (a.ok)
    {
        a.cards[(size_t) job.which] = cardOf (p);
        a.findings.weighed = job.knowledge->planner.settingsWeighed();
        a.findings.played = job.knowledge->planner.settingsPlayed();
    }
    return a;
}

AssistantController::Answer AssistantController::readReference (const Job& job)
{
    Answer a;
    a.name = job.file.getFileNameWithoutExtension();
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    const std::unique_ptr<juce::AudioFormatReader> file (formats.createReaderFor (job.file));
    if (file == nullptr || file->lengthInSamples <= 0 || file->sampleRate < 4000.0)
    {
        a.problem = "This file cannot be read as audio.";
        return a;
    }
    // Up to two minutes: the whole of a short file, four stretches of 30 s spread over a long one.
    const double fs = file->sampleRate;
    const auto length = file->lengthInSamples, most = (juce::int64) (120.0 * fs);
    const int stretches = length > most ? 4 : 1;
    const int each = (int) juce::jmin (length, most / stretches);
    juce::AudioBuffer<float> audio (2, each * stretches);
    for (int i = 0; i < stretches; ++i)
    {
        const auto from = stretches == 1 ? 0 : (length - each) * i / (stretches - 1);
        if (stopWork.load())
        {
            a.cancelled = true;
            return a;
        }
        file->read (&audio, i * each, each, from, true, true);
        progress.store (0.5f * (float) (i + 1) / (float) stretches);
    }
    if (file->numChannels < 2)
        audio.copyFrom (1, 0, audio, 0, 0, audio.getNumSamples());
    const Clip clip { fs, audio.getReadPointer (0), audio.getReadPointer (1), audio.getNumSamples() };
    a.reference = Planner::profileOf (clip, [this] (int n, const std::function<void (int)>& f) { runJobs (n, f); }, &stopWork);
    a.cancelled = stopWork.load();
    a.ok = a.reference.valid;
    if (! a.ok && ! a.cancelled)
        a.problem = "Too little sound in this file.";
    return a;
}

void AssistantController::receive (Answer& a)
{
    if (a.kind == Job::Kind::Try)
    {
        trying = false;
        if (! a.ok || a.knowledge != knowledge)
            return;
        const auto which = (size_t) a.which;
        const bool wasPlaying = playing == a.which;
        cards[which] = a.cards[which];
        cards[which].values = valuesOf (cards[which].settings);
        findings.weighed = a.findings.weighed;
        findings.played = a.findings.played;
        const auto &x = cards[1].reading, &y = cards[2].reading;
        findings.alike = std::abs (x.widthDeg - y.widthDeg) < 0.6 && std::abs (x.colourDb - y.colourDb) < 0.1;
        if (wasPlaying)
            play (a.which);
        return;
    }
    if (stage != Stage::Searching)
        return; // the user has gone on to something else
    problem = a.problem;
    if (a.kind == Job::Kind::Reference)
    {
        stage = knowledge != nullptr ? Stage::Ready : Stage::Idle; // what was heard stays: it may have been waiting for this file
        readingReference = false;
        if (a.cancelled || ! a.ok)
            return;
        {
            const juce::ScopedLock lock (sharedLock);
            reference = a.reference;
            referenceName = a.name;
        }
        if (goal == Goal::Reference && take != nullptr && take->seconds() >= kLeastSeconds - 0.01)
            startSearch();
        return;
    }
    if (a.cancelled || ! a.ok)
    {
        backToWhatWas();
        return;
    }
    knowledge = a.knowledge;
    take = knowledge->take;
    findings = a.findings;
    cards = a.cards;
    nameBefore = a.nameBefore;
    open = true;
    kept = false;
    readingReference = false;
    round = 0;
    mergeKey = newMergeKey();
    for (int i = 1; i < 3; ++i)
        if (cards[(size_t) i].valid)
            cards[(size_t) i].values = valuesOf (cards[(size_t) i].settings);
    stage = Stage::Ready;
    notePlaying();
}

} // namespace zygote
