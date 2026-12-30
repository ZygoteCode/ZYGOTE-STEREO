#pragma once

#include "DSP/Assistant/Facts.h"

#include <vector>

namespace zygote::stereo::assistant
{
/** What the user wants from the assistant. */
enum class Goal
{
    Wider = 0,
    Solid,     // holds in mono, firm centre
    Repair,    // only what is measured as wrong
    Reference  // the width of another recording
};
inline constexpr int kNumGoals = 4;

/** A place on the map of the proposals: how far from the sound as it was (0) to the limits (1), and with which character
    (what the two ends mean depends on the source: docs/dsp/assistant.md). */
struct Point
{
    double amount = 0.5, character = 0.5;
};

/** One answer: of two proposals heard at the same loudness, the one that was preferred. */
struct Choice
{
    Goal goal = Goal::Wider;
    Source source = Source::Instrument;
    bool narrow = true; // a mono source and a stereo one are asked different questions
    Point preferred, other;
};

/** What is believed about the place a user likes best: a normal distribution over the map. */
struct Belief
{
    std::array<double, 2> mean { 0.5, 0.42 };
    double vAmount = 0.09, vCharacter = 0.09, cov = 0.036;
    int answers = 0; // that spoke about this kind of sound

    /** Expected distance from the best place along each axis. */
    [[nodiscard]] double doubt() const noexcept { return std::sqrt (std::max (0.0, vAmount + vCharacter)); }
};

/** Learns the taste from a few choices (docs/dsp/assistant.md, "Taste").

    The user is taken to have a favourite place t on the map and to like a proposal p less the further it is: u = -|p - t|^2. The
    difference between two proposals is then linear in t: u(a) - u(b) = 2 (a - b) . (t - (a + b) / 2), and the probability of
    choosing a is Phi (that, over the unreliability of an ear). A normal belief about t stays normal to a good approximation after
    every answer (moment matching), in closed form: five numbers and a counter are all there is to learn.

    Answers given on another source count too, for how far to go and hardly for the character, whose ends mean something else there:
    the favourite place there is taken to be this one plus an unknown difference. */
class Taste
{
public:
    static constexpr int kMaxChoices = 400; // the oldest are forgotten first

    void add (const Choice& c)
    {
        choices.push_back (c);
        if ((int) choices.size() > kMaxChoices)
            choices.erase (choices.begin());
    }
    void clear() noexcept { choices.clear(); }
    [[nodiscard]] const std::vector<Choice>& all() const noexcept { return choices; }

    [[nodiscard]] Belief about (Goal goal, Source source, bool narrow) const noexcept;

    /** One answer into a belief. */
    static void learn (Belief& b, Point preferred, Point other) noexcept;

    /** The two proposals whose better one is expected to please most (expected utility of the best option): both likely, and as
        different as the doubt that is left. The first is the one with the smaller amount. */
    [[nodiscard]] static std::array<Point, 2> pair (const Belief& b) noexcept;
    /** The best challenger of a proposal that has won. */
    [[nodiscard]] static Point challenger (const Belief& b, Point champion) noexcept;

private:
    [[nodiscard]] static double worth (const Belief& b, Point a, Point c) noexcept;
    std::vector<Choice> choices;
};

} // namespace zygote::stereo::assistant
