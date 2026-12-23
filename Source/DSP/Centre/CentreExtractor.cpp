#include "DSP/Centre/CentreExtractor.h"

namespace zygote::stereo
{
void CentreExtractor::prepare (double sampleRate)
{
    fs = sampleRate;
    frame = 1024;
    while (frame < (int) (0.080 * fs))
        frame <<= 1;
    fft.prepare (frame);
    // Analysis: a sine rise over frame - m samples and a cosine fall over the last m; synthesis: over the last 2 m samples,
    // the function that makes the product a Hann window of 2 m samples (two frames m apart add up to one).
    for (int k = 0; k < 2; ++k)
    {
        const int m = latency (k == 1) / 2;
        auto& w = windows[(std::size_t) k];
        w.analysis.assign ((std::size_t) frame, 0.0);
        w.synthesis.assign ((std::size_t) frame, 0.0);
        for (int i = 0; i < frame; ++i)
        {
            const double a = i < frame - m ? std::sin (0.5 * kPi * (i + 0.5) / (frame - m)) : std::cos (0.5 * kPi * (i - (frame - m) + 0.5) / m);
            w.analysis[(std::size_t) i] = a;
            if (i >= frame - 2 * m)
            {
                const double s = std::sin (0.5 * kPi * (i - (frame - 2 * m) + 0.5) / m);
                w.synthesis[(std::size_t) i] = s * s / a;
            }
        }
    }
    const auto n = (std::size_t) frame, bins = (std::size_t) (frame / 2 + 1);
    for (auto* v : { &histL, &histR, &re, &im, &overlap, &ready })
        v->assign (n, 0.0);
    for (auto* v : { &powerL, &powerR, &crossRe, &crossIm, &gain, &smoothed })
        v->assign (bins, 0.0);
    centreGain.prepare (fs, 0.03);
    sideGain.prepare (fs, 0.03);
    centreGain.reset (1.0);
    sideGain.reset (1.0);
    configure (false);
}

void CentreExtractor::configure (bool shortened) noexcept
{
    late = latency (shortened);
    hop = late / 2;
    window = &windows[shortened ? 1 : 0];
    aStat = std::exp (-hop / (0.050 * fs));
    aShare = std::exp (-hop / (0.300 * fs));
    reset();
}

void CentreExtractor::reset() noexcept
{
    for (auto* v : { &histL, &histR, &overlap, &ready, &powerL, &powerR, &crossRe, &crossIm })
        std::fill (v->begin(), v->end(), 0.0);
    write = sinceHop = 0;
    share = 0.0;
    primed = false;
}

void CentreExtractor::setParameters (double centreDb, double sidesDb, double focus, bool atOnce) noexcept
{
    auto gainOf = [] (double db) { return db <= -59.9 ? 0.0 : dbToGain (std::min (db, 12.0)); };
    if (atOnce)
    {
        centreGain.reset (gainOf (centreDb));
        sideGain.reset (gainOf (sidesDb));
    }
    else
    {
        centreGain.setTarget (gainOf (centreDb));
        sideGain.setTarget (gainOf (sidesDb));
    }
    // Exponent 0.5, 1, 2, 4, 8 at 0, 25, 50, 75, 100 %, blended in between.
    const double position = 4.0 * clamp01 (focus);
    focusStep = std::min (3, (int) position);
    focusBlend = position - focusStep;
}

void CentreExtractor::process (double& l, double& r) noexcept
{
    histL[(std::size_t) write] = l;
    histR[(std::size_t) write] = r;
    const auto from = (std::size_t) ((write - late + frame) & (frame - 1));
    write = (write + 1) & (frame - 1);
    const double c = centreGain.next(), s = sideGain.next(), extra = c - s;
    const double centre = ready[(std::size_t) sinceHop];
    l = s * histL[from] + extra * centre;
    r = s * histR[from] + extra * centre;
    if (++sinceHop >= hop)
    {
        sinceHop = 0;
        runFrame();
    }
}

void CentreExtractor::runFrame() noexcept
{
    const auto n = (std::size_t) frame;
    const double* w = window->analysis.data();
    const std::size_t first = n - (std::size_t) write;
    for (std::size_t i = 0; i < first; ++i)
    {
        re[i] = histL[(std::size_t) write + i] * w[i];
        im[i] = histR[(std::size_t) write + i] * w[i];
    }
    for (std::size_t i = first; i < n; ++i)
    {
        re[i] = histL[i - first] * w[i];
        im[i] = histR[i - first] * w[i];
    }
    fft.forward (re.data(), im.data());

    // Two real spectra from one complex transform, and their smoothed statistics.
    const std::size_t half = n / 2;
    const double a = primed ? aStat : 0.0;
    primed = true;
    for (std::size_t k = 0; k <= half; ++k)
    {
        const std::size_t m = (n - k) & (n - 1);
        const double lr = 0.5 * (re[k] + re[m]), li = 0.5 * (im[k] - im[m]);
        const double rr = 0.5 * (im[k] + im[m]), ri = 0.5 * (re[m] - re[k]);
        powerL[k] = flushTiny ((1.0 - a) * (lr * lr + li * li) + a * powerL[k]);
        powerR[k] = flushTiny ((1.0 - a) * (rr * rr + ri * ri) + a * powerR[k]);
        crossRe[k] = flushTiny ((1.0 - a) * (lr * rr + li * ri) + a * crossRe[k]);
        crossIm[k] = flushTiny ((1.0 - a) * (li * rr - lr * ri) + a * crossIm[k]);
    }
    double centrePower = 0.0, wholePower = 0.0;
    constexpr double loading = 0.15; // diagonal: how far the statistics of so few frames are trusted
    for (std::size_t k = 0; k <= half; ++k)
    {
        const std::size_t below = k > 0 ? k - 1 : 0, above = k < half ? k + 1 : half;
        auto smooth = [k, below, above] (const std::vector<double>& v) { return 0.25 * v[below] + 0.5 * v[k] + 0.25 * v[above]; };
        const double pl = smooth (powerL), pr = smooth (powerR), cr = smooth (crossRe), ci = smooth (crossIm);
        const double eps = 0.5 * loading * (pl + pr) + 1.0e-18, x = pl + eps, y = pr + eps;
        const double capon = (x * y - cr * cr - ci * ci) / (x + y - 2.0 * cr);
        const double power = std::min (std::max (cr, 0.0), std::max (capon, 0.0));
        const double mid = 0.25 * (pl + pr + 2.0 * cr) + 1.0e-18;
        double g = std::min (1.0, power / mid);
        double low = focusStep == 0 ? std::sqrt (g) : g;
        for (int i = 1; i < focusStep; ++i)
            low *= low;
        const double high = focusStep == 0 ? g : low * low;
        g = low + focusBlend * (high - low);
        // the centre's spectrum: g (L + R) / 2, back into the bins k and n - k (a real signal)
        const std::size_t m = (n - k) & (n - 1);
        const double mr = 0.25 * (re[k] + re[m] + im[k] + im[m]), mi = 0.25 * (im[k] - im[m] + re[m] - re[k]);
        gain[k] = g * mr;
        smoothed[k] = g * mi;
        centrePower += g * g * mid;
        wholePower += 0.5 * (pl + pr);
    }
    for (std::size_t k = 0; k <= half; ++k)
    {
        const std::size_t m = (n - k) & (n - 1);
        re[k] = re[m] = gain[k];
        im[k] = smoothed[k];
        im[m] = k == 0 || k == half ? 0.0 : -smoothed[k];
    }
    im[0] = im[half] = 0.0;
    share = aShare * share + (1.0 - aShare) * (wholePower > 1.0e-12 ? std::min (1.0, centrePower / wholePower) : 0.0);

    fft.inverse (re.data(), im.data());
    // Overlap-add of the last `late` samples of the frame; the first hop of them is complete.
    const double* f = window->synthesis.data();
    const double scale = 1.0 / (double) n;
    const auto start = n - (std::size_t) late;
    for (int i = 0; i < late; ++i)
        overlap[(std::size_t) i] += re[start + (std::size_t) i] * f[start + (std::size_t) i] * scale;
    for (int i = 0; i < hop; ++i)
    {
        ready[(std::size_t) i] = overlap[(std::size_t) i];
        overlap[(std::size_t) i] = overlap[(std::size_t) (i + hop)];
        overlap[(std::size_t) (i + hop)] = 0.0;
    }
}

} // namespace zygote::stereo
