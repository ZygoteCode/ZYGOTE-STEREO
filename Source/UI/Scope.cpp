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
    title (g, b, "WIDTH BY FREQUENCY");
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
SpectrumView::SpectrumView()
{
    window.resize ((std::size_t) kSize);
    for (int i = 0; i < kSize; ++i)
        window[(std::size_t) i] = 0.5f - 0.5f * std::cos (2.0f * juce::MathConstants<float>::pi * (float) i / (float) kSize);
    work.assign ((std::size_t) (2 * kSize), 0.0f);
    for (auto& r : ring)
        r.assign ((std::size_t) kSize, 0.0f);
    for (auto* v : { &pL, &pR, &pM, &pS, &cRe, &cIm, &qL, &qR, &qM, &qS, &qRe, &qIm })
        v->assign ((std::size_t) kBins, 0.0f);
}

void SpectrumView::setMode (Mode m)
{
    mode = m;
    repaint();
}

void SpectrumView::push (const float* l, const float* r, const float* il, const float* ir, int n)
{
    const float* src[4] = { l, r, il, ir };
    for (int i = 0; i < n; ++i)
    {
        for (int c = 0; c < 4; ++c)
            ring[(std::size_t) c][(std::size_t) ringPos] = src[c][i];
        ringPos = (ringPos + 1) % kSize;
    }
    newSamples += n;
    if (newSamples >= kSize / 4 && isVisible())
    {
        newSamples = 0;
        analyse();
        repaint();
    }
}

void SpectrumView::analyse()
{
    std::array<std::vector<float>, 4> spec;
    for (int c = 0; c < 4; ++c)
    {
        const auto& src = ring[(std::size_t) c];
        for (int i = 0; i < kSize; ++i)
            work[(std::size_t) i] = src[(std::size_t) ((ringPos + i) % kSize)] * window[(std::size_t) i];
        std::fill (work.begin() + kSize, work.end(), 0.0f);
        fft.performRealOnlyForwardTransform (work.data(), true);
        spec[(std::size_t) c].assign (work.begin(), work.begin() + 2 * kBins);
    }
    constexpr float keep = 0.55f, take = 1.0f - keep;
    auto accumulate = [] (std::vector<float>& acc, std::size_t k, float v) { acc[k] = keep * acc[k] + take * v; };
    for (int k = 0; k < kBins; ++k)
    {
        const auto i = (std::size_t) k;
        for (int side = 0; side < 2; ++side)
        {
            const auto& a = spec[(std::size_t) (2 * side)];
            const auto& b = spec[(std::size_t) (2 * side + 1)];
            const float lr = a[2 * i], li = a[2 * i + 1], rr = b[2 * i], ri = b[2 * i + 1];
            const float l2 = lr * lr + li * li, r2 = rr * rr + ri * ri;
            const float m2 = 0.5f * ((lr + rr) * (lr + rr) + (li + ri) * (li + ri));
            const float s2 = 0.5f * ((lr - rr) * (lr - rr) + (li - ri) * (li - ri));
            const float xr = lr * rr + li * ri, xi = li * rr - lr * ri; // L conj(R)
            if (side == 0)
            {
                accumulate (pL, i, l2);
                accumulate (pR, i, r2);
                accumulate (pM, i, m2);
                accumulate (pS, i, s2);
                accumulate (cRe, i, xr);
                accumulate (cIm, i, xi);
            }
            else
            {
                accumulate (qL, i, l2);
                accumulate (qR, i, r2);
                accumulate (qM, i, m2);
                accumulate (qS, i, s2);
                accumulate (qRe, i, xr);
                accumulate (qIm, i, xi);
            }
        }
    }
    hasData = true;
}

void SpectrumView::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    drawPanel (g, b);
    const char* titles[] = { "SPECTRUM  MID / SIDE", "SPECTRUM  LEFT / RIGHT", "PAN MAP  (red = lost in mono)" };
    title (g, b, titles[(int) mode]);
    auto area = b.reduced (10.0f, 6.0f).withTrimmedTop (16.0f);
    if (! hasData)
    {
        g.setColour (colours::textMuted);
        g.setFont (font (11.0f));
        g.drawText ("waiting for signal", area, juce::Justification::centred);
        return;
    }
    const double nyquist = 0.5 * fs, binHz = fs / kSize;
    const float offsetDb = -20.0f * std::log10 ((float) kSize / 4.0f); // a full-scale sine reads 0 dB
    auto sumBins = [&] (const std::vector<float>& v, double f0, double f1) {
        int k0 = juce::jlimit (1, kBins - 1, (int) std::floor (f0 / binHz));
        int k1 = juce::jlimit (k0, kBins - 1, (int) std::ceil (f1 / binHz));
        float sum = 0.0f;
        for (int k = k0; k <= k1; ++k)
            sum += v[(std::size_t) k];
        return sum / (float) (k1 - k0 + 1);
    };
    const double fLo = 20.0, fHi = std::min (20000.0, nyquist);
    auto xOf = [&] (double f) { return area.getX() + area.getWidth() * (float) (std::log (f / fLo) / std::log (fHi / fLo)); };

    if (mode != Mode::PanMap)
    {
        auto plotArea = area.withTrimmedBottom (14.0f);
        auto yOf = [&] (float db) { return plotArea.getBottom() - plotArea.getHeight() * juce::jlimit (0.0f, 1.0f, (db + 100.0f) / 100.0f); };
        g.setColour (colours::panelEdge);
        for (float db : { -80.0f, -60.0f, -40.0f, -20.0f })
            g.drawHorizontalLine ((int) yOf (db), plotArea.getX(), plotArea.getRight());
        g.setFont (font (9.5f));
        for (double f : { 100.0, 1000.0, 10000.0 })
        {
            g.setColour (colours::panelEdge);
            g.drawVerticalLine ((int) xOf (f), plotArea.getY(), plotArea.getBottom());
            g.setColour (colours::textMuted);
            g.drawText (f >= 1000.0 ? juce::String ((int) (f / 1000.0)) + "k" : juce::String ((int) f),
                        juce::Rectangle<float> (xOf (f) - 20.0f, plotArea.getBottom() + 1.0f, 40.0f, 12.0f), juce::Justification::centred);
        }
        for (float db : { -80.0f, -60.0f, -40.0f, -20.0f })
            g.drawText (juce::String ((int) db), juce::Rectangle<float> (plotArea.getX(), yOf (db) - 6.0f, 26.0f, 12.0f), juce::Justification::centredLeft);
        auto curve = [&] (const std::vector<float>& v, juce::Colour c, float thickness) {
            juce::Path p;
            constexpr int points = 240;
            for (int i = 0; i < points; ++i)
            {
                const double f = fLo * std::pow (fHi / fLo, (double) i / (points - 1));
                const float db = 10.0f * std::log10 (sumBins (v, f * 0.9439, f * 1.0595) + 1.0e-20f) + offsetDb;
                const float x = xOf (f), y = yOf (db);
                if (i == 0)
                    p.startNewSubPath (x, y);
                else
                    p.lineTo (x, y);
            }
            g.setColour (c);
            g.strokePath (p, juce::PathStrokeType (thickness));
        };
        const bool ms = mode == Mode::MidSide;
        curve (ms ? qM : qL, colours::textMuted.withAlpha (0.7f), 1.0f);
        curve (ms ? qS : qR, colours::metalDark, 1.0f);
        curve (ms ? pM : pL, ms ? colours::accent : colours::meterLow, 1.6f);
        curve (ms ? pS : pR, ms ? colours::shaper : colours::integrity, 1.6f);
        return;
    }

    // Pan map.
    auto plotArea = area.withTrimmedBottom (14.0f).withTrimmedLeft (28.0f);
    auto xPan = [&] (float pan) { return plotArea.getCentreX() + 0.5f * plotArea.getWidth() * juce::jlimit (-1.0f, 1.0f, pan); };
    auto yRow = [&] (int row) { return plotArea.getBottom() - plotArea.getHeight() * ((float) row + 0.5f) / (float) kRows; };
    g.setColour (colours::panelEdge);
    g.drawVerticalLine ((int) plotArea.getCentreX(), plotArea.getY(), plotArea.getBottom());
    for (float pan : { -0.5f, 0.5f })
        g.drawVerticalLine ((int) xPan (pan), plotArea.getY(), plotArea.getBottom());
    g.setFont (font (9.5f));
    g.setColour (colours::textMuted);
    const double fMin = 30.0;
    auto rowFreq = [&] (int row) { return fMin * std::pow (fHi / fMin, (double) row / kRows); };
    for (double f : { 100.0, 1000.0, 10000.0 })
    {
        const float rowPos = (float) (std::log (f / fMin) / std::log (fHi / fMin)) * (float) kRows;
        const float y = plotArea.getBottom() - plotArea.getHeight() * rowPos / (float) kRows;
        g.drawText (f >= 1000.0 ? juce::String ((int) (f / 1000.0)) + "k" : juce::String ((int) f),
                    juce::Rectangle<float> (area.getX(), y - 6.0f, 26.0f, 12.0f), juce::Justification::centredLeft);
    }
    g.drawText ("L", juce::Rectangle<float> (plotArea.getX(), plotArea.getBottom() + 1.0f, 20.0f, 12.0f), juce::Justification::centredLeft);
    g.drawText ("C", juce::Rectangle<float> (plotArea.getCentreX() - 10.0f, plotArea.getBottom() + 1.0f, 20.0f, 12.0f), juce::Justification::centred);
    g.drawText ("R", juce::Rectangle<float> (plotArea.getRight() - 20.0f, plotArea.getBottom() + 1.0f, 20.0f, 12.0f), juce::Justification::centredRight);

    struct Row
    {
        float level = -200.0f, pan = 0.0f, coherence = 1.0f, mono = 1.0f;
    };
    auto rowStats = [&] (int row, const std::vector<float>& l, const std::vector<float>& r, const std::vector<float>& m,
                         const std::vector<float>& xr, const std::vector<float>& xi) {
        Row out;
        const double f0 = rowFreq (row), f1 = rowFreq (row + 1);
        const float el = sumBins (l, f0, f1), er = sumBins (r, f0, f1), em = sumBins (m, f0, f1);
        const float re = sumBins (xr, f0, f1), im = sumBins (xi, f0, f1);
        out.level = 10.0f * std::log10 (0.5f * (el + er) + 1.0e-20f) + offsetDb;
        const float sl = std::sqrt (el), sr = std::sqrt (er);
        out.pan = (sl + sr) > 1.0e-12f ? (sr - sl) / (sr + sl) : 0.0f;
        out.coherence = (el * er) > 1.0e-30f ? juce::jlimit (0.0f, 1.0f, (re * re + im * im) / (el * er)) : 1.0f;
        out.mono = (el + er) > 1.0e-20f ? juce::jlimit (0.0f, 1.0f, em / (el + er)) : 1.0f;
        return out;
    };
    std::array<Row, kRows> outRows, inRows;
    float top = -200.0f;
    for (int row = 0; row < kRows; ++row)
    {
        outRows[(std::size_t) row] = rowStats (row, pL, pR, pM, cRe, cIm);
        inRows[(std::size_t) row] = rowStats (row, qL, qR, qM, qRe, qIm);
        top = std::max ({ top, outRows[(std::size_t) row].level, inRows[(std::size_t) row].level });
    }
    const float rowH = plotArea.getHeight() / (float) kRows;
    for (int row = 0; row < kRows; ++row)
    {
        const auto& in = inRows[(std::size_t) row];
        const auto& o = outRows[(std::size_t) row];
        const float y = yRow (row);
        if (in.level > top - 60.0f)
        {
            g.setColour (colours::textMuted.withAlpha (0.6f));
            g.drawEllipse (xPan (in.pan) - 3.0f, y - 3.0f, 6.0f, 6.0f, 1.0f);
        }
        if (o.level <= top - 60.0f)
            continue;
        const float alpha = juce::jlimit (0.2f, 1.0f, (o.level - (top - 60.0f)) / 45.0f);
        const float risk = juce::jlimit (0.0f, 1.0f, (0.5f - o.mono) / 0.25f);
        const auto colour = colours::accent.interpolatedWith (colours::warning, risk).withAlpha (alpha);
        const float half = std::max (3.0f, (1.0f - o.coherence) * plotArea.getWidth() * 0.25f);
        g.setColour (colour);
        g.fillRoundedRectangle (juce::Rectangle<float> (xPan (o.pan) - half, y - rowH * 0.4f, 2.0f * half, rowH * 0.8f), rowH * 0.4f);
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
void IntegrityReport::set (const stereo::EngineTelemetry& t, double engineSampleRate)
{
    tele = t;
    sampleRate = engineSampleRate;
    truePeakHold = std::max (t.truePeakOutDb, truePeakHold - 0.25f); // slow fall: ~7.5 dB/s at 30 Hz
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
    auto lufs = [] (float v) { return v <= -119.0f ? juce::String ("-") : juce::String (v, 1); };
    const auto& li = tele.loudnessIn;
    const auto& lo = tele.loudnessOut;
    line ("Loudness S-T  stereo / mono", live ? lufs (lo.shortTerm) + " / " + lufs (lo.monoShortTerm) + " LUFS" : "-");
    const float gapIn = li.monoShortTerm - li.shortTerm, gapOut = lo.monoShortTerm - lo.shortTerm;
    line ("Mono gap  in > out", live ? db (gapIn) + "  >  " + db (gapOut) : "-", gapOut < gapIn - 1.5f ? colours::warning : colours::textPrimary);
    line ("Integrated  stereo / mono", lo.integrated > -119.0f ? lufs (lo.integrated) + " / " + lufs (lo.monoIntegrated) + " LUFS" : "-");
    line ("True peak out", live ? juce::String (truePeakHold, 1) + " dBTP" : "-", truePeakHold > -0.1f ? colours::warning : colours::textPrimary);
    if (tele.latencySamples > 0)
        line ("Latency of the look-ahead", juce::String (1000.0 * tele.latencySamples / juce::jmax (1.0, sampleRate), 1) + " ms", colours::textSecondary);
    if (std::abs (tele.autoGainDb) > 0.05f)
        line ("Auto gain", db (tele.autoGainDb), colours::textSecondary);
    if (tele.limiterReductionDb > 0.05f)
        line ("True-peak limiter", db (-tele.limiterReductionDb), colours::integrity);
    if (tele.ceilingReductionDb > 0.05f)
        line ("Safety clip", db (-tele.ceilingReductionDb), colours::integrity);
    if (tele.centreShare > 0.0f && live)
        line ("Center: share of the energy", juce::String (juce::roundToInt (100.0f * tele.centreShare)) + " %", colours::imager);
    if (tele.asceAuto)
    {
        static const char* fixes[] = { "rebalance", "bass mono (fold)", "integrity guard", "polarity", "side ceiling",
                                       "integrity guard", "", "integrity guard" };
        bool any = false;
        for (int i = 0; i < stereo::kNumDefects; ++i)
            if (const float a = tele.autoAmount[(std::size_t) i]; a > 0.02f && fixes[i][0] != 0)
            {
                line (juce::String ("ASCE auto: ") + fixes[i], juce::String (juce::roundToInt (a * 100.0f)) + " %", colours::repair);
                any = true;
            }
        if (! any)
            line ("ASCE auto", "watching", colours::textMuted);
    }
    if (tele.guardSideGainDb < -0.1f)
    {
        if (! tele.guardPerBand)
            line ("Integrity guard: side", db (tele.guardSideGainDb), colours::integrity);
        else
            for (std::size_t b = 0; b < tele.guardBandGainDb.size(); ++b)
                if (tele.guardBandGainDb[b] < -0.1f)
                    line (juce::String ("Integrity guard: ") + kBandNames[b], db (tele.guardBandGainDb[b]), colours::integrity);
    }
    if (tele.bassMonoActive)
        line ("Bass mono", tele.bassFoldFromSide ? juce::String ("fold (from side)")
                                                 : (tele.bassFoldMakeupDb > 0.05f ? "fold, " + db (tele.bassFoldMakeupDb) : juce::String ("active")),
              colours::integrity);
    if (tele.repairPolarityFlipped)
        line ("Repair: polarity", "right channel inverted", colours::repair);
    if (std::abs (tele.repairAlignmentMs) > 0.01f)
        line ("Repair: delay alignment", juce::String (tele.repairAlignmentMs, 2) + " ms", colours::repair);
    if (tele.phaseAlignOn)
    {
        const auto& a = tele.phaseAlignment;
        juce::String what;
        if (a.engaged)
        {
            if (std::abs (a.lagMs) > 0.005)
                what << (a.lagMs > 0.0 ? "R " : "L ") << juce::String (std::abs (a.lagMs), 2) << " ms late";
            if (a.inverted)
                what << (what.isEmpty() ? "" : ", ") << "inverted";
            if (a.sections > 0)
                what << (what.isEmpty() ? "" : ", ") << a.sections << (a.sections == 1 ? " rotation" : " rotations");
        }
        line ("Repair: phase", a.engaged ? (what.isEmpty() ? juce::String ("aligned") : what) : juce::String ("nothing to align"), a.engaged ? colours::repair : colours::textMuted);
    }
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
