#pragma once

#include "DSP/Engine/StereoEngine.h"
#include "UI/Theme.h"

#include <array>
#include <deque>
#include <vector>

namespace zygote::ui
{
/** Vectorscope / goniometer (ZYGOTE SCOPE): sample pairs drawn rotated by 45 degrees, mid up, side
    across, so a mono signal is a vertical line, a hard-left one the -45 degree diagonal and
    anti-phase content lies on the horizontal axis. Persistence (dots fade over the last N frames),
    automatic or fixed scale, freeze, and an optional ghost of the input for comparison. */
class Vectorscope final : public juce::Component, public juce::SettableTooltipClient
{
public:
    Vectorscope();
    void pushPoints (const float* l, const float* r, const float* il, const float* ir, int n);
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;

    bool showInput = true, frozen = false, autoScale = true;
    int persistenceFrames = 6;

private:
    struct Frame
    {
        std::vector<juce::Point<float>> out, in;
    };
    std::deque<Frame> frames;
    Frame current;
    float scale = 1.0f, peak = 0.0f;
};

/** Correlation meter (-1..+1, the 0.3 s value with a 3 s marker) and balance meter (dB), one bar each. */
class CorrelationMeter final : public juce::Component
{
public:
    void set (float correlation, float slowCorrelation, float balanceDb, float monoRatioDb);
    void paint (juce::Graphics&) override;

private:
    float corr = 1.0f, slow = 1.0f, bal = 0.0f, mono = 0.0f;
};

/** Scrolling history (last ~12 s) of correlation and width (S/M, dB), input in grey, output in the
    accent colour: stereo movement over time. */
class HistoryView final : public juce::Component
{
public:
    void push (const stereo::FieldStats& in, const stereo::FieldStats& out);
    void paint (juce::Graphics&) override;

private:
    static constexpr int kPoints = 360;
    std::array<float, kPoints> corrIn {}, corrOut {}, widthIn {}, widthOut {};
    int write = 0, count = 0;
};

/** Frequency-dependent field: for each analysis band the width (S/M, dB) of input and output, the
    correlation, and the change of mono compatibility (mono ratio out - in). */
class BandFieldView final : public juce::Component
{
public:
    void set (const stereo::FieldStats& in, const stereo::FieldStats& out);
    void paint (juce::Graphics&) override;

private:
    stereo::FieldStats input {}, output {};
};

/** Level meters: L, R, M, S (fast power, dB) with peak markers of the block peaks. */
class FieldLevels final : public juce::Component
{
public:
    void set (const stereo::EngineTelemetry& t);
    void paint (juce::Graphics&) override;

private:
    std::array<float, 4> level { -120, -120, -120, -120 }, hold { -120, -120, -120, -120 };
};

/** Spatial Integrity Report (SIR): measured values in / out, active detections with confidence and
    what the integrity stages are doing. Every line is a measured quantity; there is no synthetic
    "quality score". */
class IntegrityReport final : public juce::Component
{
public:
    void set (const stereo::EngineTelemetry& t);
    void paint (juce::Graphics&) override;

private:
    stereo::EngineTelemetry tele {};
};

/** Human-readable name of a detection. */
const char* defectName (stereo::DefectType type) noexcept;

} // namespace zygote::ui
