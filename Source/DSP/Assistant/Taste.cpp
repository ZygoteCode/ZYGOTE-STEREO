#include "DSP/Assistant/Taste.h"

namespace zygote::stereo::assistant
{
namespace
{
    constexpr double kUnreliable = 0.17;   // of a comparison, in units of u: proposals 0.4 apart, one of them right, are told apart four times in five
    constexpr int kGrid = 20;              // places on each axis
    constexpr double kSameSound = 0.10;    // closer than this two proposals sound alike

    double density (double z) noexcept { return 0.39894228040143268 * std::exp (-0.5 * z * z); }
    double cumulative (double z) noexcept { return 0.5 * std::erfc (-z * kSqrtHalf); }
} // namespace

void Taste::learn (Belief& b, Point preferred, Point other) noexcept
{
    const double dx = preferred.amount - other.amount, dy = preferred.character - other.character;
    if (std::abs (dx) + std::abs (dy) < 1.0e-6)
        return;
    // y = 2 d . (t - middle) + noise > 0
    const double gx = 2.0 * dx, gy = 2.0 * dy;
    const double middle = gx * 0.5 * (preferred.amount + other.amount) + gy * 0.5 * (preferred.character + other.character);
    const double cx = b.vAmount * gx + b.cov * gy, cy = b.cov * gx + b.vCharacter * gy; // covariance of t with y
    const double s2 = gx * cx + gy * cy + kUnreliable * kUnreliable, s = std::sqrt (s2);
    const double z = (gx * b.mean[0] + gy * b.mean[1] - middle) / s;
    const double ratio = z > -8.0 ? density (z) / cumulative (z) : -z; // inverse Mills ratio
    const double shift = ratio / s, shrink = ratio * (z + ratio) / s2;
    b.mean[0] = std::clamp (b.mean[0] + cx * shift, 0.0, 1.0);
    b.mean[1] = std::clamp (b.mean[1] + cy * shift, 0.0, 1.0);
    b.vAmount = std::max (1.0e-5, b.vAmount - cx * cx * shrink);
    b.vCharacter = std::max (1.0e-5, b.vCharacter - cy * cy * shrink);
    b.cov -= cx * cy * shrink;
}

namespace
{
    /** A normal belief by precision and precision times mean: beliefs from independent evidence add up. */
    struct Evidence
    {
        double xx = 0.0, yy = 0.0, xy = 0.0, hx = 0.0, hy = 0.0;

        static Evidence of (const Belief& b) noexcept
        {
            const double det = std::max (1.0e-12, b.vAmount * b.vCharacter - b.cov * b.cov);
            Evidence e { b.vCharacter / det, b.vAmount / det, -b.cov / det, 0.0, 0.0 };
            e.hx = e.xx * b.mean[0] + e.xy * b.mean[1];
            e.hy = e.xy * b.mean[0] + e.yy * b.mean[1];
            return e;
        }
        void write (Belief& b) const noexcept
        {
            const double det = std::max (1.0e-12, xx * yy - xy * xy);
            b.vAmount = yy / det;
            b.vCharacter = xx / det;
            b.cov = -xy / det;
            b.mean[0] = std::clamp (b.vAmount * hx + b.cov * hy, 0.0, 1.0);
            b.mean[1] = std::clamp (b.cov * hx + b.vCharacter * hy, 0.0, 1.0);
        }
        /** The same evidence about a place that differs by an unknown amount, with these variances: J - J (J + D^-1)^-1 J. */
        [[nodiscard]] Evidence loosened (double dx, double dy) const noexcept
        {
            const double a = xx + 1.0 / dx, c = yy + 1.0 / dy, det = a * c - xy * xy; // J + D^-1
            const double ia = c / det, ic = a / det, ib = -xy / det;
            const double kx = ia * hx + ib * hy, ky = ib * hx + ic * hy;
            // K = (J + D^-1)^-1 J
            const double k11 = ia * xx + ib * xy, k12 = ia * xy + ib * yy, k21 = ib * xx + ic * xy, k22 = ib * xy + ic * yy;
            return { xx - (xx * k11 + xy * k21), yy - (xy * k12 + yy * k22), xy - (xx * k12 + xy * k22), hx - (xx * kx + xy * ky), hy - (xy * kx + yy * ky) };
        }
    };
} // namespace

Belief Taste::about (Goal goal, Source source, bool narrow) const noexcept
{
    // What the choices on each other kind of sound say about its own favourite place reaches this one loosened by how much tastes
    // differ between them; then come the choices made on this kind.
    const Belief fresh;
    const Evidence start = Evidence::of (fresh);
    Evidence sum = start;
    for (int k = (int) Source::Voice; k <= (int) Source::Mix; ++k)
        for (bool n : { false, true })
        {
            if ((Source) k == source && n == narrow)
                continue;
            Belief there;
            int answers = 0;
            for (const auto& c : choices)
                if (c.goal == goal && c.source == (Source) k && c.narrow == n)
                {
                    learn (there, c.preferred, c.other);
                    ++answers;
                }
            if (answers == 0)
                continue;
            Evidence e = Evidence::of (there);
            e = { std::max (0.0, e.xx - start.xx), std::max (0.0, e.yy - start.yy), e.xy - start.xy, e.hx - start.hx, e.hy - start.hy }; // without the common prior
            const double limit = std::sqrt (e.xx * e.yy);
            e.xy = std::clamp (e.xy, -limit, limit);
            const double amount = (Source) k == source ? 0.12 : 0.18; // standard deviations of the difference
            const Evidence x = e.loosened (amount * amount, 0.6 * 0.6);
            sum = { sum.xx + x.xx, sum.yy + x.yy, sum.xy + x.xy, sum.hx + x.hx, sum.hy + x.hy };
        }
    Belief b;
    sum.write (b);
    for (const auto& c : choices)
        if (c.goal == goal && c.source == source && c.narrow == narrow)
        {
            learn (b, c.preferred, c.other);
            ++b.answers;
        }
    return b;
}

/** E[max (u(a), u(c))] up to a constant: the utilities are jointly normal once |t|^2, common to both, is left out. */
double Taste::worth (const Belief& b, Point a, Point c) noexcept
{
    auto expected = [&b] (Point p) {
        const double dx = p.amount - b.mean[0], dy = p.character - b.mean[1];
        return -(dx * dx + dy * dy);
    };
    const double gx = 2.0 * (a.amount - c.amount), gy = 2.0 * (a.character - c.character);
    const double s = std::sqrt (std::max (1.0e-12, gx * gx * b.vAmount + gy * gy * b.vCharacter + 2.0 * gx * gy * b.cov));
    const double ua = expected (a), uc = expected (c), z = (ua - uc) / s;
    return ua * cumulative (z) + uc * cumulative (-z) + s * density (z);
}

std::array<Point, 2> Taste::pair (const Belief& b) noexcept
{
    std::array<Point, 2> best { Point { std::max (0.05, b.mean[0] - 0.1), b.mean[1] }, Point { std::min (1.0, b.mean[0] + 0.1), b.mean[1] } };
    double most = -1.0e9;
    auto place = [] (int i) { return (double) i / kGrid; };
    for (int x = 1; x <= kGrid; ++x)
        for (int y = 0; y <= kGrid; y += 2)
            for (int x2 = x; x2 <= kGrid; ++x2)
                for (int y2 = 0; y2 <= kGrid; y2 += 2)
                {
                    const Point a { place (x), place (y) }, c { place (x2), place (y2) };
                    if (std::hypot (a.amount - c.amount, a.character - c.character) < kSameSound)
                        continue;
                    if (const double w = worth (b, a, c); w > most)
                    {
                        most = w;
                        best = { a, c };
                    }
                }
    return best;
}

Point Taste::challenger (const Belief& b, Point champion) noexcept
{
    Point best { std::clamp (b.mean[0], 0.05, 1.0), std::clamp (b.mean[1], 0.0, 1.0) };
    double most = -1.0e9;
    for (int x = 1; x <= kGrid; ++x)
        for (int y = 0; y <= kGrid; ++y)
        {
            const Point p { (double) x / kGrid, (double) y / kGrid };
            if (std::hypot (p.amount - champion.amount, p.character - champion.character) < kSameSound)
                continue;
            if (const double w = worth (b, champion, p); w > most)
            {
                most = w;
                best = p;
            }
        }
    return best;
}

} // namespace zygote::stereo::assistant
