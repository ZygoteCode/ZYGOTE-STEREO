#include "DSP/Assistant/FieldCells.h"

#include "DSP/Analysis/Loudness.h"

#include <complex>

namespace zygote::stereo::assistant
{
void FieldCells::prepare (const Grid& g, int numSignals)
{
    shape = g;
    count = std::clamp (numSignals, 1, kMaxSignals);
    square = count * count;
    data.assign ((std::size_t) g.steps * (std::size_t) (kBands * kParts * square), 0.0);
    attack = {};
    auto warped = [&g] (double hz) { return std::tan (kPi * std::min (hz, 0.49 * g.fs) / g.fs); };
    for (std::size_t b = 0; b < kBands; ++b)
    {
        const double lo = std::max (30.0, Grid::kEdgesHz[b]), hi = std::min ({ Grid::kEdgesHz[b + 1], 20000.0, 0.49 * g.fs });
        for (auto& w : guardWeights)
            w[b] = 0.0;
        constexpr int places = 5;
        for (int i = 0; i < places; ++i)
        {
            const double f = warped (lo * std::pow (std::max (1.0, hi / lo), (i + 0.5) / places));
            double rest = 1.0;
            for (std::size_t j = 0; j < kAnalysisBands; ++j)
            {
                const double w = j + 1 < kAnalysisBands ? f / warped (kAnalysisEdgesHz[j]) : 0.0, high = w * w * w * w / (1.0 + w * w * w * w); // Butterworth, second order
                guardWeights[j][b] += rest * (1.0 - high) / places;
                rest *= high;
            }
        }
    }
}

FieldCells FieldCells::only (const std::vector<int>& others) const
{
    std::vector<int> kept { 0 };
    kept.insert (kept.end(), others.begin(), others.end());
    FieldCells few;
    few.prepare (shape, (int) kept.size());
    const int n = few.count;
    for (int t = 0; t < shape.steps; ++t)
        for (int b = 0; b < kBands; ++b)
            for (int part = 0; part < kParts; ++part)
                for (int i = 0; i < n; ++i)
                    for (int j = 0; j < n; ++j)
                        few.data[few.at (t, b, i, j) + (std::size_t) (part * few.square)] = value ((Part) part, t, b, kept[(std::size_t) i], kept[(std::size_t) j]);
    few.attack.onsets = attack.onsets;
    for (std::size_t i = 0; i < (std::size_t) n; ++i)
        for (std::size_t j = 0; j < (std::size_t) n; ++j)
        {
            const auto p = (std::size_t) kept[i], q = (std::size_t) kept[j];
            few.attack.mm[i][j] = attack.mm[p][q];
            few.attack.ss[i][j] = attack.ss[p][q];
            few.attack.ms[i][j] = attack.ms[p][q];
        }
    return few;
}

void FieldCells::Analyser::prepare (const Grid& g, int numSignals)
{
    count = std::clamp (numSignals, 1, kMaxSignals);
    fft.prepare (g.size);
    const int bins = g.size / 2 + 1;
    window.resize ((std::size_t) g.size);
    for (int i = 0; i < g.size; ++i)
        window[(std::size_t) i] = std::sin (kPi * (i + 0.5) / g.size);
    re.resize ((std::size_t) g.size);
    im.resize ((std::size_t) g.size);
    for (auto* set : { &mr, &mi, &sr, &si })
        for (auto& v : *set)
            v.assign ((std::size_t) bins, 0.0);

    // |H|^2 of the K-weighting at every bin; the bins in the middle count for the two halves of the spectrum.
    DirectBiquad shelf, highPass;
    designKWeighting (g.fs, shelf, highPass);
    kWeight.resize ((std::size_t) bins);
    for (int k = 0; k < bins; ++k)
    {
        const auto z = std::polar (1.0, -kTwoPi * k / g.size);
        auto power = [z] (const DirectBiquad& f) { return std::norm ((f.b0 + f.b1 * z + f.b2 * z * z) / (1.0 + f.a1 * z + f.a2 * z * z)); };
        kWeight[(std::size_t) k] = power (shelf) * power (highPass);
    }
    scale = 2.0 / ((double) g.size * g.framesPerStep * g.hop); // one-sided spectrum to mean power over a step

    // Bin k stands for the frequencies from k - 1/2 to k + 1/2; at an edge it is shared.
    const double binHz = g.fs / g.size;
    for (int b = 0; b < kBands; ++b)
    {
        const double lo = std::max (0.5, Grid::kEdgesHz[(std::size_t) b] / binHz), hi = std::min (0.5 * g.size - 0.5, Grid::kEdgesHz[(std::size_t) b + 1] / binHz);
        auto& band = bands[(std::size_t) b];
        band = {};
        if (hi <= lo)
            continue;
        band.first = (int) std::floor (lo + 0.5);
        band.last = std::min (bins - 1, (int) std::ceil (hi - 0.5));
        auto share = [lo, hi] (int k) { return std::max (0.0, std::min (hi, k + 0.5) - std::max (lo, k - 0.5)); };
        band.firstShare = share (band.first);
        band.lastShare = share (band.last);
    }
}

void FieldCells::Analyser::add (FieldCells& cells, int frame, const double* const* mid, const double* const* side) noexcept
{
    const auto& g = cells.shape;
    const int step = frame / g.framesPerStep, bins = g.size / 2 + 1;
    if (step < 0 || step >= g.steps)
        return;
    for (int i = 0; i < count; ++i)
    {
        for (int n = 0; n < g.size; ++n)
        {
            re[(std::size_t) n] = window[(std::size_t) n] * mid[i][n];
            im[(std::size_t) n] = window[(std::size_t) n] * side[i][n];
        }
        fft.forward (re.data(), im.data());
        // Mid and side travelled as one complex signal: apart again by symmetry.
        auto &a = mr[(std::size_t) i], &b = mi[(std::size_t) i], &c = sr[(std::size_t) i], &d = si[(std::size_t) i];
        for (int k = 0; k < bins; ++k)
        {
            const auto p = (std::size_t) k, q = (std::size_t) ((g.size - k) & (g.size - 1));
            a[p] = 0.5 * (re[p] + re[q]);
            b[p] = 0.5 * (im[p] - im[q]);
            c[p] = 0.5 * (im[p] + im[q]);
            d[p] = 0.5 * (re[q] - re[p]);
        }
    }

    const int stride = kParts * cells.square;
    // Sums of the products of two spectra by band; heardPart: the same with the K-weighting, that many values further on.
    auto sums = [&] (const std::vector<double>& ar, const std::vector<double>& ai, const std::vector<double>& br, const std::vector<double>& bi, double* cell,
                     int heardPart) {
        for (int b = 0; b < kBands; ++b)
        {
            const auto& band = bands[(std::size_t) b];
            if (band.last < band.first)
                continue;
            double sum = 0.0, heard = 0.0;
            for (int k = band.first; k <= band.last; ++k)
            {
                const auto p = (std::size_t) k;
                double x = ar[p] * br[p] + ai[p] * bi[p];
                if (k == band.first)
                    x *= band.firstShare;
                else if (k == band.last)
                    x *= band.lastShare;
                sum += x;
                heard += kWeight[p] * x;
            }
            cell[b * stride] += scale * sum;
            if (heardPart > 0)
                cell[b * stride + heardPart] += scale * heard;
        }
    };
    const int part = cells.square; // values of one part
    for (int i = 0; i < count; ++i)
        for (int j = 0; j < count; ++j)
        {
            const auto p = (std::size_t) i, q = (std::size_t) j;
            double* cell = cells.data.data() + cells.at (step, 0, i, j);
            if (j >= i)
            {
                sums (mr[p], mi[p], mr[q], mi[q], cell + MidMid * part, (HeardMid - MidMid) * part);
                sums (sr[p], si[p], sr[q], si[q], cell + SideSide * part, (HeardSide - SideSide) * part);
            }
            sums (mr[p], mi[p], sr[q], si[q], cell + MidSide * part, 0);
        }
    if (frame % g.framesPerStep == g.framesPerStep - 1) // the step is complete: the other halves of the symmetric parts
        for (int b = 0; b < kBands; ++b)
            for (int i = 1; i < count; ++i)
                for (int j = 0; j < i; ++j)
                    for (int which : { (int) MidMid, (int) SideSide, (int) HeardMid, (int) HeardSide })
                        cells.data[cells.at (step, b, i, j) + (std::size_t) (which * part)] = cells.data[cells.at (step, b, j, i) + (std::size_t) (which * part)];
}

} // namespace zygote::stereo::assistant
