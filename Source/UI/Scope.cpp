#include "UI/Scope.h"

namespace zygote::ui
{
using stereo::kAnalysisBands;

const char* defectName (stereo::DefectType type) noexcept
{
    switch (type)
    {
        case stereo::DefectType::Imbalance: return "Image off centre";
        case stereo::DefectType::LowFrequencySide: return "Side energy in the bass";
        case stereo::DefectType::PhaseProblem: return "Negative correlation";
        case stereo::DefectType::PolarityInverted: return "Channel polarity inverted?";
        case stereo::DefectType::ExcessiveSide: return "Side louder than mid";
        case stereo::DefectType::MonoCancellation: return "Mono fold-down loss";
        case stereo::DefectType::UnstableImage: return "Image moving";
        case stereo::DefectType::OverDecorrelated: return "Artificial width (rho ~ 0)";
        case stereo::DefectType::Count: break;
    }
    return "";
}

namespace
{
    const char* kBandNames[kAnalysisBands] = { "BASS", "LOW-MID", "MID", "PRESENCE", "BRILL.", "AIR" };

    void title (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& t)
    {
        g.setColour (colours::textMuted);
        g.setFont (font (11.0f, true));
        g.drawText (t, r.removeFromTop (16.0f).reduced (8.0f, 0.0f), juce::Justification::centredLeft);
    }
} // namespace

//==================================================================================================
Vectorscope::Vectorscope()
{
    setTooltip ("Vectorscope: mid up, side across. Mono is a vertical line, anti-phase lies on the horizontal axis. "
                "Click: freeze. Right-click: input ghost on/off.");
}

void Vectorscope::pushPoints (const float* l, const float* r, const float* il, const float* ir, int n)
{
    if (frozen)
        return;
    for (int i = 0; i < n; ++i)
    {
        // Rotated 45 degrees: x = side, y = mid.
        current.out.push_back ({ (l[i] - r[i]) * 0.70710678f, (l[i] + r[i]) * 0.70710678f });
        current.in.push_back ({ (il[i] - ir[i]) * 0.70710678f, (il[i] + ir[i]) * 0.70710678f });
        peak = std::max ({ peak, std::abs (l[i]), std::abs (r[i]) });
    }
    if ((int) current.out.size() > 400)
    {
        frames.push_back (std::move (current));
        current = {};
        while ((int) frames.size() > persistenceFrames)
            frames.pop_front();
        const float target = autoScale ? juce::jlimit (0.05f, 2.0f, peak * 1.15f) : 1.0f;
        scale = scale + 0.2f * (target - scale);
        peak *= 0.9f;
    }
}

void Vectorscope::mouseUp (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
        showInput = ! showInput;
    else
        frozen = ! frozen;
    repaint();
}

void Vectorscope::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    drawPanel (g, bounds);
    title (g, bounds, frozen ? "VECTORSCOPE (FROZEN)" : "VECTORSCOPE");
    auto area = bounds.reduced (10.0f).withTrimmedTop (14.0f);
    const float side = std::min (area.getWidth(), area.getHeight());
    auto sq = area.withSizeKeepingCentre (side, side);
    const auto c = sq.getCentre();
    const float rad = side * 0.48f;

    g.setColour (colours::panelEdge);
    g.drawEllipse (sq.reduced (side * 0.02f), 1.0f);
    g.drawLine (c.x, c.y - rad, c.x, c.y + rad, 1.0f);
    g.drawLine (c.x - rad, c.y, c.x + rad, c.y, 1.0f);
    g.setColour (colours::panelEdge.brighter (0.2f));
    const float d = rad * 0.70710678f;
    g.drawLine (c.x - d, c.y - d, c.x + d, c.y + d, 1.0f);
    g.drawLine (c.x - d, c.y + d, c.x + d, c.y - d, 1.0f);
    g.setColour (colours::textMuted);
    g.setFont (font (10.0f));
    g.drawText ("M", juce::Rectangle<float> (c.x - 8.0f, sq.getY(), 16.0f, 12.0f), juce::Justification::centred);
    g.drawText ("L", juce::Rectangle<float> (c.x - d - 14.0f, c.y - d - 14.0f, 12.0f, 12.0f), juce::Justification::centred);
    g.drawText ("R", juce::Rectangle<float> (c.x + d + 2.0f, c.y - d - 14.0f, 12.0f, 12.0f), juce::Justification::centred);
    g.drawText ("S", juce::Rectangle<float> (sq.getRight() - 12.0f, c.y - 6.0f, 12.0f, 12.0f), juce::Justification::centred);

    const float k = rad / std::max (0.05f, scale);
    auto draw = [&] (const std::vector<juce::Point<float>>& pts, juce::Colour col, float alpha) {
        g.setColour (col.withAlpha (alpha));
        for (size_t i = 0; i < pts.size(); i += 1)
        {
            const float x = juce::jlimit (-rad, rad, -pts[i].x * k), y = juce::jlimit (-rad, rad, pts[i].y * k);
            g.fillRect (c.x + x - 0.75f, c.y - y - 0.75f, 1.5f, 1.5f);
        }
    };
    int age = (int) frames.size();
    for (const auto& f : frames)
    {
        const float a = 0.15f + 0.7f * (1.0f - (float) age / (float) (persistenceFrames + 1));
        if (showInput)
            draw (f.in, colours::metalDark.brighter (0.4f), a * 0.5f);
        draw (f.out, colours::accent, a);
        --age;
    }
}

//==================================================================================================
void CorrelationMeter::set (float correlation, float slowCorrelation, float balanceDb, float monoRatioDb)
{
    corr = correlation;
    slow = slowCorrelation;
    bal = balanceDb;
    mono = monoRatioDb;
    repaint();
}

void CorrelationMeter::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    drawPanel (g, b);
    auto r = b.reduced (10.0f, 6.0f);
    auto row = [&] (const juce::String& label, float value, float lo, float hi, float marker, juce::Colour col, const juce::String& text) {
        auto line = r.removeFromTop (r.getHeight() * 0.5f);
        g.setColour (colours::textSecondary);
        g.setFont (font (11.0f, true));
        g.drawText (label, line.removeFromLeft (52.0f), juce::Justification::centredLeft);
        g.drawText (text, line.removeFromRight (64.0f), juce::Justification::centredRight);
        auto bar = line.reduced (4.0f, line.getHeight() * 0.3f);
        g.setColour (colours::panelRaised);
        g.fillRoundedRectangle (bar, 3.0f);
        const float zero = bar.getX() + bar.getWidth() * (0.0f - lo) / (hi - lo);
        const float pos = bar.getX() + bar.getWidth() * juce::jlimit (0.0f, 1.0f, (value - lo) / (hi - lo));
        g.setColour (col);
        g.fillRect (juce::Rectangle<float>::leftTopRightBottom (std::min (zero, pos), bar.getY(), std::max (zero, pos), bar.getBottom()));
        g.setColour (colours::textPrimary);
        const float mk = bar.getX() + bar.getWidth() * juce::jlimit (0.0f, 1.0f, (marker - lo) / (hi - lo));
        g.fillRect (mk - 1.0f, bar.getY() - 2.0f, 2.0f, bar.getHeight() + 4.0f);
        g.setColour (colours::panelEdge);
        g.fillRect (zero - 0.5f, bar.getY(), 1.0f, bar.getHeight());
    };
    const auto cc = corr < 0.0f ? colours::warning : (corr < 0.3f ? colours::meterMid : colours::meterLow);
    row ("CORR", corr, -1.0f, 1.0f, slow, cc, juce::String (corr, 2));
    row ("BAL", juce::jlimit (-12.0f, 12.0f, bal), -12.0f, 12.0f, 0.0f, colours::accent,
         std::abs (bal) < 0.05f ? juce::String ("C") : juce::String (std::abs (bal), 1) + (bal > 0 ? " dB L" : " dB R"));
    juce::ignoreUnused (mono);
}

//==================================================================================================
void HistoryView::push (const stereo::FieldStats& in, const stereo::FieldStats& out)
{
    corrIn[(std::size_t) write] = in.correlation;
    corrOut[(std::size_t) write] = out.correlation;
    widthIn[(std::size_t) write] = in.widthDb;
    widthOut[(std::size_t) write] = out.widthDb;
    write = (write + 1) % kPoints;
    count = std::min (count + 1, kPoints);
    repaint();
}

void HistoryView::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    drawPanel (g, b);
    title (g, b, "CORRELATION / WIDTH HISTORY");
    auto area = b.reduced (10.0f, 8.0f).withTrimmedTop (14.0f);
    auto top = area.removeFromTop (area.getHeight() * 0.5f).reduced (0.0f, 2.0f), bottom = area.reduced (0.0f, 2.0f);
    for (auto* r : { &top, &bottom })
    {
        g.setColour (colours::panelRaised);
        g.fillRoundedRectangle (*r, 3.0f);
    }
    auto plot = [&] (juce::Rectangle<float> r, const std::array<float, kPoints>& v, float lo, float hi, juce::Colour col) {
        juce::Path p;
        for (int i = 0; i < count; ++i)
        {
            const int idx = (write - count + i + kPoints) % kPoints;
            const float x = r.getX() + r.getWidth() * (float) i / (float) (kPoints - 1);
            const float y = r.getBottom() - r.getHeight() * juce::jlimit (0.0f, 1.0f, (v[(std::size_t) idx] - lo) / (hi - lo));
            if (i == 0)
                p.startNewSubPath (x, y);
            else
                p.lineTo (x, y);
        }
        g.setColour (col);
        g.strokePath (p, juce::PathStrokeType (1.4f));
    };
    g.setColour (colours::panelEdge);
    g.drawHorizontalLine ((int) (top.getY() + top.getHeight() * 0.5f), top.getX(), top.getRight());
    plot (top, corrIn, -1.0f, 1.0f, colours::textMuted);
    plot (top, corrOut, -1.0f, 1.0f, colours::accent);
    plot (bottom, widthIn, -40.0f, 6.0f, colours::textMuted);
    plot (bottom, widthOut, -40.0f, 6.0f, colours::shaper);
    g.setColour (colours::textMuted);
    g.setFont (font (10.0f));
    g.drawText ("corr -1..+1", top.reduced (4.0f), juce::Justification::topRight);
    g.drawText ("S/M -40..+6 dB", bottom.reduced (4.0f), juce::Justification::topRight);
}

//==================================================================================================
void BandFieldView::set (const stereo::FieldStats& in, const stereo::FieldStats& out)
{
    input = in;
    output = out;
    repaint();
}

void BandFieldView::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    drawPanel (g, b);
    title (g, b, "WIDTH BY FREQUENCY  (bar: S/M dB, grey = input; dot: correlation; mono change below)");
    auto area = b.reduced (10.0f, 6.0f).withTrimmedTop (16.0f);
    auto labels = area.removeFromBottom (30.0f);
    const float w = area.getWidth() / kAnalysisBands;
    auto yOf = [&] (float db) { return area.getBottom() - area.getHeight() * juce::jlimit (0.0f, 1.0f, (db + 40.0f) / 46.0f); };
    g.setColour (colours::panelEdge);
    for (float db : { -30.0f, -20.0f, -10.0f, 0.0f })
        g.drawHorizontalLine ((int) yOf (db), area.getX(), area.getRight());
    g.setColour (colours::textMuted);
    g.setFont (font (9.5f));
    for (float db : { -30.0f, -20.0f, -10.0f, 0.0f })
        g.drawText (juce::String ((int) db), juce::Rectangle<float> (area.getX(), yOf (db) - 6.0f, 24.0f, 12.0f), juce::Justification::centredLeft);
    for (int i = 0; i < kAnalysisBands; ++i)
    {
        const auto& bi = input.bands[(std::size_t) i];
        const auto& bo = output.bands[(std::size_t) i];
        auto col = juce::Rectangle<float> (area.getX() + w * i, area.getY(), w, area.getHeight()).reduced (w * 0.2f, 0.0f);
        const bool live = bo.levelDb > -90.0f;
        auto bar = [&] (juce::Rectangle<float> r, float db, juce::Colour c) {
            const float y = yOf (db);
            g.setColour (c);
            g.fillRoundedRectangle (juce::Rectangle<float>::leftTopRightBottom (r.getX(), y, r.getRight(), area.getBottom()), 2.0f);
        };
        auto left = col.removeFromLeft (col.getWidth() * 0.45f);
        col.removeFromLeft (col.getWidth() * 0.1f);
        if (live)
        {
            bar (left, bi.widthDb, colours::metalDark);
            bar (col, bo.widthDb, colours::accent.withAlpha (0.85f));
            // correlation dot on a -1..+1 vertical scale across the full height
            const float cy = area.getBottom() - area.getHeight() * 0.5f * (bo.correlation + 1.0f);
            g.setColour (bo.correlation < 0.0f ? colours::warning : colours::textPrimary);
            g.fillEllipse (col.getCentreX() - 3.5f, cy - 3.5f, 7.0f, 7.0f);
        }
        auto lab = labels.withX (area.getX() + w * i).withWidth (w);
        g.setColour (colours::textSecondary);
        g.setFont (font (10.0f, true));
        g.drawText (kBandNames[i], lab.removeFromTop (14.0f), juce::Justification::centred);
        const float change = bo.monoRatioDb - bi.monoRatioDb;
        g.setColour (change < -2.0f ? colours::warning : colours::textMuted);
        g.setFont (font (10.0f));
        g.drawText (live ? ("mono " + juce::String (change, 1) + " dB") : juce::String ("-"), lab, juce::Justification::centred);
    }
}

//==================================================================================================
void FieldLevels::set (const stereo::EngineTelemetry& t)
{
    const float v[4] = { t.output.levelL, t.output.levelR, t.output.levelM, t.output.levelS };
    for (int i = 0; i < 4; ++i)
    {
        level[(std::size_t) i] = v[i];
        hold[(std::size_t) i] = std::max (v[i], hold[(std::size_t) i] - 0.6f);
    }
    repaint();
}

void FieldLevels::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    drawPanel (g, b);
    auto area = b.reduced (8.0f, 8.0f);
    auto labels = area.removeFromBottom (14.0f);
    const char* names[4] = { "L", "R", "M", "S" };
    const float w = area.getWidth() / 4.0f;
    for (int i = 0; i < 4; ++i)
    {
        auto col = juce::Rectangle<float> (area.getX() + w * i, area.getY(), w, area.getHeight()).reduced (w * 0.22f, 0.0f);
        g.setColour (colours::panelRaised);
        g.fillRoundedRectangle (col, 2.0f);
        const float norm = juce::jlimit (0.0f, 1.0f, (level[(std::size_t) i] + 60.0f) / 60.0f);
        const auto fill = col.withTop (col.getBottom() - col.getHeight() * norm);
        g.setColour (i < 2 ? colours::meterLow : (i == 2 ? colours::accent : colours::shaper));
        g.fillRoundedRectangle (fill, 2.0f);
        const float hn = juce::jlimit (0.0f, 1.0f, (hold[(std::size_t) i] + 60.0f) / 60.0f);
        g.setColour (colours::textPrimary);
        g.fillRect (col.getX(), col.getBottom() - col.getHeight() * hn - 1.0f, col.getWidth(), 2.0f);
        g.setColour (colours::textSecondary);
        g.setFont (font (10.0f, true));
        g.drawText (names[i], labels.withX (area.getX() + w * i).withWidth (w), juce::Justification::centred);
    }
}

//==================================================================================================
void IntegrityReport::set (const stereo::EngineTelemetry& t)
{
    tele = t;
    repaint();
}

void IntegrityReport::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    drawPanel (g, b);
    title (g, b, "SPATIAL INTEGRITY REPORT");
    auto area = b.reduced (12.0f, 6.0f).withTrimmedTop (16.0f);
    const float lineH = 15.0f;
    auto line = [&] (const juce::String& label, const juce::String& value, juce::Colour c = colours::textPrimary) {
        if (area.getHeight() < lineH)
            return;
        auto r = area.removeFromTop (lineH);
        g.setFont (font (11.5f));
        g.setColour (colours::textSecondary);
        g.drawText (label, r.removeFromLeft (r.getWidth() * 0.52f), juce::Justification::centredLeft);
        g.setColour (c);
        g.drawText (value, r, juce::Justification::centredRight);
    };
    const auto& in = tele.input;
    const auto& out = tele.output;
    const bool live = in.slowLevelDb > -90.0f;
    auto db = [] (float v) { return (v >= 0 ? "+" : "") + juce::String (v, 1) + " dB"; };
    line ("Width S/M  in > out", live ? db (in.slowWidthDb) + "  >  " + db (out.slowWidthDb) : "-");
    line ("Correlation  in > out", live ? juce::String (in.slowCorrelation, 2) + "  >  " + juce::String (out.slowCorrelation, 2) : "-",
          out.slowCorrelation < 0.0f ? colours::warning : colours::textPrimary);
    line ("Mono ratio  in > out", live ? db (in.monoRatioDb) + "  >  " + db (out.monoRatioDb) : "-",
          out.monoRatioDb < in.monoRatioDb - 2.0f ? colours::warning : colours::textPrimary);
    line ("Balance  in > out", live ? db (in.slowBalanceDb) + "  >  " + db (out.slowBalanceDb) : "-");
    line ("Level change", live ? db (out.slowLevelDb - in.slowLevelDb) : "-");
    if (tele.guardSideGainDb < -0.1f)
        line ("Integrity guard: side", db (tele.guardSideGainDb), colours::integrity);
    if (tele.bassMonoActive)
        line ("Bass mono", "active", colours::integrity);
    if (tele.repairPolarityFlipped)
        line ("Repair: polarity", "right channel inverted", colours::repair);
    if (std::abs (tele.repairAlignmentMs) > 0.01f)
        line ("Repair: delay alignment", juce::String (tele.repairAlignmentMs, 2) + " ms", colours::repair);
    if (tele.repairSideReductionDb > 0.1f)
        line ("Repair: side ceiling", db (-tele.repairSideReductionDb), colours::repair);
    area.removeFromTop (4.0f);
    int shown = 0;
    for (int i = 0; i < stereo::kNumDefects; ++i)
    {
        const auto& d = tele.defects[(std::size_t) i];
        if (! d.active)
            continue;
        ++shown;
        line (juce::String ("! ") + defectName ((stereo::DefectType) i),
              juce::String (juce::roundToInt (d.confidence * 100.0f)) + " % conf."
                  + (d.band >= 0 ? juce::String (", ") + kBandNames[d.band] : juce::String()),
              colours::meterMid);
    }
    if (shown == 0 && live)
        line ("Detections", "none", colours::textMuted);
}

} // namespace zygote::ui
