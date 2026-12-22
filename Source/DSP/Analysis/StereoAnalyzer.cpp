#include "DSP/Analysis/StereoAnalyzer.h"

namespace zygote::stereo
{
namespace
{
    BandStats statsOf (const Moments& m) noexcept
    {
        BandStats b;
        b.levelDb = (float) powerToDb (m.total());
        b.widthDb = (float) std::clamp (m.widthDb(), -60.0, 30.0);
        b.correlation = (float) m.correlation();
        b.balanceDb = (float) std::clamp (m.balanceDb(), -40.0, 40.0);
        b.monoRatioDb = (float) std::max (-60.0, powerToDb (m.monoRatio()));
        return b;
    }

    void smooth (Moments& state, const Moments& block, double a) noexcept
    {
        state.ll = block.ll + a * (state.ll - block.ll);
        state.rr = block.rr + a * (state.rr - block.rr);
        state.lr = block.lr + a * (state.lr - block.lr);
    }
} // namespace

void StereoAnalyzer::prepare (double sampleRate) noexcept
{
    fs = sampleRate;
    bassL.setFrequency (kAnalysisEdgesHz[0], fs);
    bassR.setFrequency (kAnalysisEdgesHz[0], fs);
    for (int j = 0; j < kAnalysisBands - 2; ++j)
    {
        upperL[(std::size_t) j].setParameters (kAnalysisEdgesHz[(std::size_t) (j + 1)], kButterworthQ, fs);
        upperR[(std::size_t) j].setParameters (kAnalysisEdgesHz[(std::size_t) (j + 1)], kButterworthQ, fs);
    }
    const double tickRate = fs / kControlInterval;
    aFast = onePoleCoefficient (0.3, tickRate);
    aSlow = onePoleCoefficient (3.0, tickRate);
    aEnvFast = onePoleCoefficient (0.002, fs);
    aEnvSlow = onePoleCoefficient (0.060, fs);
    reset();
}

void StereoAnalyzer::reset() noexcept
{
    bassL.reset();
    bassR.reset();
    for (auto& s : upperL)
        s.reset();
    for (auto& s : upperR)
        s.reset();
    acc = {};
    fast = {};
    slow = {};
    accAll = fastAll = slowAll = {};
    envFast = envSlow = 0.0;
    count = 0;
    field = {};
}

void StereoAnalyzer::push (double l, double r) noexcept
{
    // Bands: band j is the low output of split j applied to what the previous splits left.
    double restL, restR;
    {
        double lowL, lowR;
        bassL.split (l, lowL, restL);
        bassR.split (r, lowR, restR);
        auto& a = acc[0];
        a.ll += lowL * lowL;
        a.rr += lowR * lowR;
        a.lr += lowL * lowR;
    }
    for (int j = 0; j < kAnalysisBands - 2; ++j)
    {
        const auto ol = upperL[(std::size_t) j].process (restL);
        const auto orr = upperR[(std::size_t) j].process (restR);
        auto& a = acc[(std::size_t) (j + 1)];
        a.ll += ol.lp * ol.lp;
        a.rr += orr.lp * orr.lp;
        a.lr += ol.lp * orr.lp;
        restL = ol.hp;
        restR = orr.hp;
    }
    auto& top = acc[(std::size_t) (kAnalysisBands - 1)];
    top.ll += restL * restL;
    top.rr += restR * restR;
    top.lr += restL * restR;

    accAll.ll += l * l;
    accAll.rr += r * r;
    accAll.lr += l * r;

    // Transient detector on the mid power: 2 ms against 60 ms envelopes.
    const double m2 = 0.5 * (l + r) * (l + r);
    envFast = flushTiny (m2 + aEnvFast * (envFast - m2));
    envSlow = flushTiny (m2 + aEnvSlow * (envSlow - m2));

    if (++count >= kControlInterval)
        tick();
}

void StereoAnalyzer::tick() noexcept
{
    const double inv = 1.0 / count;
    auto scale = [inv] (Moments m) {
        m.ll *= inv;
        m.rr *= inv;
        m.lr *= inv;
        return m;
    };
    for (int b = 0; b < kAnalysisBands; ++b)
    {
        const Moments block = scale (acc[(std::size_t) b]);
        smooth (fast[(std::size_t) b], block, aFast);
        smooth (slow[(std::size_t) b], block, aSlow);
        acc[(std::size_t) b] = {};
    }
    const Moments all = scale (accAll);
    smooth (fastAll, all, aFast);
    smooth (slowAll, all, aSlow);
    accAll = {};
    count = 0;
}

void StereoAnalyzer::refreshField() noexcept
{
    for (int b = 0; b < kAnalysisBands; ++b)
    {
        field.bands[(std::size_t) b] = statsOf (fast[(std::size_t) b]);
        field.slowBands[(std::size_t) b] = statsOf (slow[(std::size_t) b]);
    }

    field.levelL = (float) powerToDb (fastAll.ll);
    field.levelR = (float) powerToDb (fastAll.rr);
    field.levelM = (float) powerToDb (fastAll.midPower());
    field.levelS = (float) powerToDb (fastAll.sidePower());
    field.correlation = (float) fastAll.correlation();
    field.balanceDb = (float) std::clamp (fastAll.balanceDb(), -40.0, 40.0);
    field.widthDb = (float) std::clamp (fastAll.widthDb(), -60.0, 30.0);
    field.monoRatioDb = (float) std::max (-60.0, powerToDb (fastAll.monoRatio()));
    field.angleDeg = (float) fastAll.angleDeg();
    field.spread = (float) fastAll.spread();
    field.transient = (float) smoothstep (powerToDb (envFast) - powerToDb (envSlow), 3.0, 10.0);

    field.slowCorrelation = (float) slowAll.correlation();
    field.slowBalanceDb = (float) std::clamp (slowAll.balanceDb(), -40.0, 40.0);
    field.slowWidthDb = (float) std::clamp (slowAll.widthDb(), -60.0, 30.0);
    field.slowAngleDeg = (float) slowAll.angleDeg();
    field.slowLevelDb = (float) powerToDb (slowAll.total());
}

} // namespace zygote::stereo
