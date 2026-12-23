#include "DSP/StereoRepair/PhaseAligner.h"

namespace zygote::stereo
{
namespace
{
    constexpr double kMaxLagSeconds = 0.005;
    constexpr double kLagSpan = 0.0015;        // around the main lag: what the sections add or take
    constexpr double kGlideSeconds = 0.25;
    constexpr double kOctavesPerSecond = 60.0;
    constexpr double kShapeQ[] = { 0.0, 0.45, 0.7, 1.1, 2.0 }; // 0: first order
    constexpr double kLowestHz = 50.0, kHighestHz = 9000.0;

    /** Phase of an all-pass section at hz (analog, the warping matters only near the top of the spectrum). */
    double phaseOf (int order, double corner, double q, double hz) noexcept
    {
        const double w = hz / corner;
        return order == 1 ? -2.0 * std::atan (w) : -2.0 * std::atan2 (w / q, 1.0 - w * w);
    }
} // namespace

void PhaseAligner::prepare (double sampleRate)
{
    fs = sampleRate;
    parked = std::log2 (0.49 * fs);
    frame = 1024;
    while (frame < (int) (0.080 * fs))
        frame <<= 1;
    hop = frame / 2;
    maxLag = (int) std::lround (kMaxLagSeconds * fs);
    aStat = std::exp (-hop / (1.2 * fs));
    fft.prepare (frame);
    const auto n = (std::size_t) frame, bins = n / 2 + 1;
    window.resize (n);
    for (std::size_t i = 0; i < n; ++i)
        window[i] = 0.5 - 0.5 * std::cos (kTwoPi * (double) i / (double) n);
    for (auto* v : { &histL, &histR, &re, &im })
        v->assign (n, 0.0);
    for (auto* v : { &powerL, &powerR, &crossRe, &crossIm })
        v->assign (bins, 0.0);
    // Points a sixth of an octave wide from 40 Hz, at least one bin each.
    const double binHz = fs / (double) n, top = std::min (16000.0, 0.45 * fs);
    int last = std::max (1, (int) std::lround (40.0 / binHz));
    edges[0] = last;
    for (int i = 0; i < kPoints; ++i)
    {
        const int next = std::max (last + 1, (int) std::lround (40.0 * std::pow (top / 40.0, (i + 1.0) / kPoints) / binHz));
        edges[(std::size_t) (i + 1)] = std::min (next, (int) bins - 1);
        hz[(std::size_t) i] = 0.5 * (last + next - 1) * binHz;
        last = next;
    }
    for (int c = 0; c < kCandidates; ++c)
    {
        const Section s = candidate (c);
        for (std::size_t i = 0; i < kPoints; ++i)
        {
            const double p = phaseOf (s.order, s.hz, s.q, hz[i]);
            dictionary[(std::size_t) c].re[i] = std::cos (p);
            dictionary[(std::size_t) c].im[i] = std::sin (p);
        }
    }
    lagTable (kLagSpan, kLags, lags.data());
    lagTable (kLagSpan / (kLags / 2), kLags, fineLags.data());
    for (auto& c : channels)
    {
        c.line.prepare ((int) std::ceil (0.010 * fs) + 16);
        c.delay.prepare (fs, kGlideSeconds);
    }
    polarity.prepare (fs, 0.03);
    enabled = false;
    reset();
}

PhaseAligner::Section PhaseAligner::candidate (int c) const noexcept
{
    Section s;
    const int shape = c / kFrequencies;
    s.order = shape == 0 ? 1 : 2;
    s.q = shape == 0 ? 0.7 : kShapeQ[shape];
    s.hz = kLowestHz * std::pow (kHighestHz / kLowestHz, (c % kFrequencies) / (double) (kFrequencies - 1));
    return s;
}

void PhaseAligner::lagTable (double span, int count, Phasors* table) const noexcept
{
    for (int k = 0; k < count; ++k)
    {
        const double t = span * (2.0 * k / (count - 1) - 1.0);
        for (std::size_t i = 0; i < kPoints; ++i)
        {
            table[k].re[i] = std::cos (kTwoPi * hz[i] * t);
            table[k].im[i] = std::sin (kTwoPi * hz[i] * t);
        }
    }
}

void PhaseAligner::reset() noexcept
{
    for (auto& c : channels)
    {
        c.line.reset();
        c.delay.reset (0.0);
        c.slots = {};
        c.any = false;
    }
    polarity.reset (1.0);
    for (auto* v : { &histL, &histR, &powerL, &powerR, &crossRe, &crossIm })
        std::fill (v->begin(), v->end(), 0.0);
    write = sinceHop = filled = hops = tick = 0;
    stage = Stage::Idle;
    now = working = {};
    shown = {};
    busy = false;
}

void PhaseAligner::setEnabled (bool shouldAlign, bool glide) noexcept
{
    if (shouldAlign == enabled)
        return;
    if (shouldAlign)
    {
        if (! busy)
            reset();
        hops = filled = sinceHop = 0;
        for (auto* v : { &powerL, &powerR, &crossRe, &crossIm })
            std::fill (v->begin(), v->end(), 0.0);
        now = {};
        shown = {};
    }
    else
    {
        stage = Stage::Idle;
        shown = {};
        if (glide)
            adopt ({});
        else
            reset();
    }
    enabled = shouldAlign;
}

//==================================================================================================
void PhaseAligner::process (double& l, double& r) noexcept
{
    if (enabled)
    {
        histL[(std::size_t) write] = l;
        histR[(std::size_t) write] = r;
        write = (write + 1) & (frame - 1);
        filled = std::min (filled + 1, frame);
        if (++sinceHop >= hop && filled == frame)
        {
            sinceHop = 0;
            analyse();
        }
        else if (stage != Stage::Idle && sinceHop % 32 == 0)
        {
            work();
        }
    }
    channels[0].line.push (l);
    channels[1].line.push (r);
    if (! busy)
        return;
    if (++tick >= kTick)
    {
        tick = 0;
        moveSlots();
    }
    double* x[2] = { &l, &r };
    for (std::size_t c = 0; c < 2; ++c)
    {
        auto& ch = channels[c];
        if (const double d = ch.delay.next(); d > 0.0)
            *x[c] = ch.line.read (d, d >= 3.0 ? Interpolation::Lagrange7 : Interpolation::Hermite);
        if (ch.any)
            for (auto& s : ch.slots)
                if (s.live)
                {
                    const double y = s.process (*x[c]);
                    *x[c] = s.weight < 1.0 ? *x[c] + s.weight * (y - *x[c]) : y;
                }
    }
    r *= polarity.next();
}

void PhaseAligner::tune (Slot& s) const noexcept
{
    const double corner = std::min (std::exp2 (s.position), 0.49 * fs), k = std::tan (kPi * corner / fs);
    if (s.order == 1)
    {
        s.b0 = (k - 1.0) / (k + 1.0);
        return;
    }
    const double norm = 1.0 / (1.0 + k / s.q + k * k);
    s.b0 = (1.0 - k / s.q + k * k) * norm;
    s.b1 = 2.0 * (k * k - 1.0) * norm;
}

void PhaseAligner::moveSlots() noexcept
{
    const double slide = kOctavesPerSecond * kTick / fs, join = kTick / (0.003 * fs);
    bool anything = polarity.isSmoothing() || polarity.value() != 1.0;
    for (auto& ch : channels)
    {
        ch.any = false;
        for (auto& s : ch.slots)
        {
            if (! s.live)
                continue;
            s.z1 = flushTiny (s.z1);
            s.z2 = flushTiny (s.z2);
            const double target = s.wanted ? s.target : parked;
            if (s.wanted && s.weight < 1.0)
                s.weight = std::min (1.0, s.weight + join);
            else if (s.position != target || (s.wanted && s.q != s.targetQ))
            {
                s.position = std::abs (target - s.position) <= slide ? target : s.position + (target > s.position ? slide : -slide);
                const double turn = s.targetQ / s.q;
                s.q = std::abs (turn - 1.0) < 0.01 ? s.targetQ : s.q * std::clamp (turn, 0.99, 1.01);
                tune (s);
            }
            else if (! s.wanted)
            {
                s.weight -= join;
                if (s.weight <= 0.0)
                    s.live = false;
            }
            ch.any = ch.any || s.live;
        }
        anything = anything || ch.any || ch.delay.isSmoothing() || ch.delay.value() != 0.0;
    }
    busy = anything;
}

/** Hands the sections of a solution to the slots: those in use slide to the nearest new ones. */
void PhaseAligner::adopt (const Solution& s) noexcept
{
    now = s;
    busy = true;
    const double samples = s.lag * fs;
    channels[0].delay.setTarget (std::max (0.0, samples)); // the right channel is late: the left one waits for it
    channels[1].delay.setTarget (std::max (0.0, -samples));
    polarity.setTarget (s.sign);
    for (std::size_t c = 0; c < 2; ++c)
    {
        auto& slots = channels[c].slots;
        for (auto& slot : slots)
            slot.wanted = false;
        for (int i = 0; i < s.count; ++i)
        {
            const Section& section = s.sections[(std::size_t) i];
            if (section.onLeft != (c == 0))
                continue;
            const double position = std::log2 (section.hz);
            Slot* chosen = nullptr;
            for (auto& slot : slots)
                if (slot.live && ! slot.wanted && slot.order == section.order && (chosen == nullptr || std::abs (slot.position - position) < std::abs (chosen->position - position)))
                    chosen = &slot;
            if (chosen == nullptr)
            {
                for (auto& slot : slots)
                    if (! slot.live)
                    {
                        chosen = &slot;
                        break;
                    }
                if (chosen == nullptr)
                    continue;
                *chosen = {};
                chosen->live = true;
                chosen->order = section.order;
                chosen->position = parked;
                chosen->q = section.q;
                tune (*chosen);
            }
            chosen->wanted = true;
            chosen->target = position;
            chosen->targetQ = section.q;
            channels[c].any = true;
        }
    }
}

//==================================================================================================
void PhaseAligner::analyse() noexcept
{
    const auto n = (std::size_t) frame;
    for (std::size_t i = 0; i < n; ++i)
    {
        const std::size_t from = ((std::size_t) write + i) & (n - 1);
        re[i] = histL[from] * window[i];
        im[i] = histR[from] * window[i];
    }
    fft.forward (re.data(), im.data());
    ++hops;
    const double a = std::min (aStat, 1.0 - 1.0 / hops); // a plain average until the time constant is reached
    for (std::size_t k = 0; k <= n / 2; ++k)
    {
        const std::size_t m = (n - k) & (n - 1);
        const double lr = 0.5 * (re[k] + re[m]), li = 0.5 * (im[k] - im[m]), rr = 0.5 * (im[k] + im[m]), ri = 0.5 * (re[m] - re[k]);
        powerL[k] = flushTiny ((1.0 - a) * (lr * lr + li * li) + a * powerL[k]);
        powerR[k] = flushTiny ((1.0 - a) * (rr * rr + ri * ri) + a * powerR[k]);
        crossRe[k] = flushTiny ((1.0 - a) * (rr * lr + ri * li) + a * crossRe[k]); // R conj (L)
        crossIm[k] = flushTiny ((1.0 - a) * (ri * lr - rr * li) + a * crossIm[k]);
    }
    if (stage == Stage::Idle && hops >= 12)
        takePoints();
}

/** The main lag, and the relative phase at every point without it: the start of a fit. */
void PhaseAligner::takePoints() noexcept
{
    const auto n = (std::size_t) frame;
    double strongest = 0.0;
    for (std::size_t k = 1; k < n / 2; ++k)
        strongest = std::max (strongest, powerL[k] + powerR[k]);
    if (strongest < 1.0e-9 * (double) n)
        return; // silence
    std::fill (re.begin(), re.end(), 0.0);
    std::fill (im.begin(), im.end(), 0.0);
    for (std::size_t k = (std::size_t) edges[0]; k < (std::size_t) edges[kPoints]; ++k)
    {
        const double cross2 = crossRe[k] * crossRe[k] + crossIm[k] * crossIm[k];
        if (powerL[k] + powerR[k] < 1.0e-7 * strongest || cross2 <= 0.0)
            continue;
        // e^(j phase) weighted by the coherence. All bins count alike, so the upper octaves decide: that is where the distance
        // shows, while filters turn the phase mostly below.
        const double w = std::min (1.0, cross2 / (powerL[k] * powerR[k])) / std::sqrt (cross2);
        re[k] = w * crossRe[k];
        im[k] = w * crossIm[k];
    }
    fft.inverse (re.data(), im.data()); // peaks where the right channel is late by that much
    auto at = [this, n] (int lag) { return re[((std::size_t) (lag + (int) n)) & (n - 1)]; };
    int best = 0;
    for (int lag = -maxLag; lag <= maxLag; ++lag)
        if (std::abs (at (lag)) > std::abs (at (best)))
            best = lag;
    // A steady tone has a peak every half period: of those as high, the one with the shortest delay.
    for (int distance = 0; distance < std::abs (best); ++distance)
    {
        const int lag = best > 0 ? distance : -distance;
        const double v = std::abs (at (lag));
        if (v >= 0.97 * std::abs (at (best)) && v >= std::abs (at (lag - 1)) && v >= std::abs (at (lag + 1)))
        {
            best = lag;
            break;
        }
    }
    mainLag = best / fs;

    weightSum = 0.0;
    double coherent = 0.0;
    for (std::size_t i = 0; i < kPoints; ++i)
    {
        double sr = 0.0, si = 0.0, pl = 0.0, pr = 0.0;
        for (std::size_t k = (std::size_t) edges[i]; k < (std::size_t) edges[i + 1]; ++k)
        {
            const double turn = kTwoPi * (double) k / (double) n * best, c = std::cos (turn), s = std::sin (turn);
            sr += crossRe[k] * c - crossIm[k] * s;
            si += crossRe[k] * s + crossIm[k] * c;
            pl += powerL[k];
            pr += powerR[k];
        }
        const double size = std::hypot (sr, si), whole = std::sqrt (pl * pr);
        const bool heard = pl + pr > 1.0e-6 * strongest;
        const double coherence = heard && whole > 0.0 ? std::min (1.0, size / whole) : 0.0;
        weight[i] = coherence * coherence;
        relative.re[i] = size > 0.0 ? sr / size : 1.0;
        relative.im[i] = size > 0.0 ? si / size : 0.0;
        weightSum += weight[i];
        coherent += coherence > 0.5 ? 1.0 : 0.0;
    }
    coherentShare = coherent / kPoints;
    if (weightSum < 1.0e-6)
        return;
    base = relative;
    working = {};
    bestLag (base, working.lag, working.sign, working.fit);
    stage = Stage::Greedy;
    candidateIndex = 0;
    leaders = {};
}

/** The delay (added to the main lag) and polarity that suit z best. */
void PhaseAligner::bestLag (const Phasors& z, double& lag, double& sign, double& fit) const noexcept
{
    auto sum = [this] (const Phasors& a, const Phasors& b) {
        double s = 0.0;
        for (std::size_t i = 0; i < kPoints; ++i)
            s += weight[i] * (a.re[i] * b.re[i] - a.im[i] * b.im[i]);
        return s;
    };
    int coarse = 0;
    double top = -1.0;
    for (int k = 0; k < kLags; ++k)
        if (const double v = std::abs (sum (z, lags[(std::size_t) k])); v > top + 1.0e-9 || (v > top - 1.0e-9 && std::abs (k - kLags / 2) < std::abs (coarse - kLags / 2)))
        {
            top = v;
            coarse = k;
        }
    Phasors turned;
    const auto& c = lags[(std::size_t) coarse];
    for (std::size_t i = 0; i < kPoints; ++i)
    {
        turned.re[i] = z.re[i] * c.re[i] - z.im[i] * c.im[i];
        turned.im[i] = z.re[i] * c.im[i] + z.im[i] * c.re[i];
    }
    int fine = kLags / 2;
    double signedTop = 0.0;
    top = -1.0;
    for (int k = 0; k < kLags; ++k)
        if (const double v = sum (turned, fineLags[(std::size_t) k]); std::abs (v) > top)
        {
            top = std::abs (v);
            signedTop = v;
            fine = k;
        }
    const double step = 2.0 * kLagSpan / (kLags - 1);
    lag = step * (coarse - kLags / 2) + step / (kLags / 2) * (fine - kLags / 2);
    sign = signedTop < 0.0 ? -1.0 : 1.0;
    fit = top / weightSum;
}

void PhaseAligner::applyTo (Phasors& z, const Section& s, bool undo) const noexcept
{
    // On the right channel a section adds its phase to the relative phase, on the left one it takes it away.
    const double way = s.onLeft != undo ? -1.0 : 1.0;
    for (std::size_t i = 0; i < kPoints; ++i)
    {
        const double p = way * phaseOf (s.order, s.hz, s.q, hz[i]), c = std::cos (p), d = std::sin (p), a = z.re[i];
        z.re[i] = a * c - z.im[i] * d;
        z.im[i] = a * d + z.im[i] * c;
    }
}

/** Best fit of the base with candidate c on either channel, over the coarse lags. */
void PhaseAligner::searchCandidate (int c) noexcept
{
    const auto& d = dictionary[(std::size_t) c];
    for (int side = 0; side < 2; ++side)
    {
        std::array<double, kPoints> x, y;
        const double way = side == 0 ? 1.0 : -1.0;
        for (std::size_t i = 0; i < kPoints; ++i)
        {
            x[i] = weight[i] * (base.re[i] * d.re[i] - way * base.im[i] * d.im[i]);
            y[i] = weight[i] * (way * base.re[i] * d.im[i] + base.im[i] * d.re[i]);
        }
        double top = 0.0;
        for (const auto& t : lags)
        {
            double s = 0.0;
            for (std::size_t i = 0; i < kPoints; ++i)
                s += x[i] * t.re[i] - y[i] * t.im[i];
            top = std::max (top, std::abs (s));
        }
        // The lags of this search are too far apart for the highest points: the leaders are compared again in detail.
        for (std::size_t i = 0; i < leaders.size(); ++i)
            if (top > leaders[i].fit)
            {
                for (std::size_t j = leaders.size() - 1; j > i; --j)
                    leaders[j] = leaders[j - 1];
                leaders[i] = { top, c, side == 1 };
                break;
            }
    }
}

/** A slice of the fit (every 32 samples). */
void PhaseAligner::work() noexcept
{
    if (stage == Stage::Refine)
    {
        refineStep();
        return;
    }
    searchCandidate (candidateIndex);
    if (++candidateIndex < kCandidates)
        return;
    candidateIndex = 0;
    Section s;
    Phasors with = base;
    double lag = working.lag, sign = working.sign, fit = -1.0;
    for (const auto& leader : leaders)
    {
        if (leader.candidate < 0)
            continue;
        Section trial = candidate (leader.candidate);
        trial.onLeft = leader.onLeft;
        Phasors z = base;
        applyTo (z, trial, false);
        double trialLag, trialSign, trialFit;
        bestLag (z, trialLag, trialSign, trialFit);
        if (trialFit > fit)
        {
            s = trial;
            with = z;
            lag = trialLag;
            sign = trialSign;
            fit = trialFit;
        }
    }
    leaders = {};
    if (stage == Stage::Greedy)
    {
        const bool better = fit > working.fit + 0.004;
        if (better)
        {
            base = with;
            working.sections[(std::size_t) working.count++] = s;
            working.lag = lag;
            working.sign = sign;
            working.fit = fit;
        }
        if (better && working.count < kMaxSections && working.fit < 0.9995)
            return;
        if (working.count == 0)
        {
            finish();
            return;
        }
        replacing = 0;
        stage = working.count > 1 ? Stage::Again : Stage::Refine;
        refineIndex = 0;
        if (stage == Stage::Again)
            applyTo (base, working.sections[0], true); // base without section 0
        return;
    }
    // Again: does something else do better than section `replacing`, the others in place?
    if (fit > working.fit + 1.0e-4)
    {
        working.sections[(std::size_t) replacing] = s;
        working.lag = lag;
        working.sign = sign;
        working.fit = fit;
    }
    applyTo (base, working.sections[(std::size_t) replacing], false);
    if (++replacing < working.count)
    {
        applyTo (base, working.sections[(std::size_t) replacing], true);
        return;
    }
    stage = Stage::Refine;
    refineIndex = 0;
}

/** One trial of the refinement: a section a little higher, lower, sharper or wider. */
void PhaseAligner::refineStep() noexcept
{
    constexpr double steps[] = { 1.12, 1.05, 1.02, 1.008 };
    const int perSection = 4, rounds = 2, total = (int) std::size (steps) * rounds * working.count * perSection;
    if (refineIndex >= total)
    {
        finish();
        return;
    }
    const int way = refineIndex % perSection, which = (refineIndex / perSection) % working.count;
    const double step = steps[refineIndex / (perSection * working.count * rounds)];
    ++refineIndex;
    Solution trial = working;
    auto& s = trial.sections[(std::size_t) which];
    if (way < 2)
        s.hz = std::clamp (way == 0 ? s.hz * step : s.hz / step, 30.0, 12000.0);
    else if (s.order == 2)
        s.q = std::clamp (way == 2 ? s.q * step * step : s.q / (step * step), 0.35, 4.0);
    else
        return;
    Phasors z = relative;
    for (int i = 0; i < trial.count; ++i)
        applyTo (z, trial.sections[(std::size_t) i], false);
    bestLag (z, trial.lag, trial.sign, trial.fit);
    if (trial.fit > working.fit)
        working = trial;
}

/** Fit of a solution (absolute lag) on the points of this moment. */
double PhaseAligner::evaluate (const Solution& s) const noexcept
{
    Phasors z = relative;
    for (int i = 0; i < s.count; ++i)
        applyTo (z, s.sections[(std::size_t) i], false);
    double sum = 0.0;
    for (std::size_t i = 0; i < kPoints; ++i)
    {
        const double turn = kTwoPi * hz[i] * (s.lag - mainLag);
        sum += weight[i] * (z.re[i] * std::cos (turn) - z.im[i] * std::sin (turn));
    }
    return s.sign * sum / weightSum;
}

void PhaseAligner::finish() noexcept
{
    stage = Stage::Idle;
    Solution found = working;
    found.lag = std::clamp (mainLag + working.lag, -kMaxLagSeconds - kLagSpan, kMaxLagSeconds + kLagSpan);
    const double present = evaluate (now);
    shown.fitBefore = evaluate ({});
    shown.fitAfter = present;
    if (found.fit < 0.6 || coherentShare < 0.5 || found.fit < present + (now.count == 0 && now.lag == 0.0 && now.sign > 0.0 ? 0.002 : 0.01))
        return;
    adopt (found);
    shown.engaged = found.count > 0 || found.lag != 0.0 || found.sign < 0.0;
    shown.inverted = found.sign < 0.0;
    shown.lagMs = 1000.0 * found.lag;
    shown.sections = found.count;
    shown.fitAfter = found.fit;
}

} // namespace zygote::stereo
