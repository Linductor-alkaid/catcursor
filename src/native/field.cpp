#include "geometry.h"

#include <algorithm>
#include <cmath>

namespace cat {
namespace {
double smoothstep(double value, double lo, double hi) {
    const double x = std::clamp((value - lo) / (hi - lo), 0., 1.);
    return x * x * (3 - 2 * x);
}

double blend(double a, double b, double radius) {
    const double amount = radius - std::abs(a - b);
    return std::min(a, b) - (amount > 0 ? amount * amount / radius / 4 : 0);
}
} // namespace

// Rasterize one pair of adjacent projected ellipsoids. The support function
// of their convex hull is the maximum of their two directional supports.
void Geometry::bA(float* dest, int first, int last, int step, double smooth, double shrink) {
    constexpr int octant = l / 8;
    constexpr double invSqrt2 = 0.70710678118654752440;
    for (int i = 0; i < l; i += step)
        w[i] = std::max(C[first*l+i], C[last*l+i]) - shrink;

    const int left = std::max(0, int(std::floor((-w[l/2] - XA - mq) / uq)));
    const int right = std::min(FA-1, int(std::ceil((w[0] + XA - mq) / uq)));
    const int top = std::max(0, int(std::floor((-w[3*l/4] - XA - qV) / uq)));
    const int bottom = std::min(pA-1, int(std::ceil((w[l/4] + XA - qV) / uq)));
    const double cx = (kA[first] + kA[last]) / 2;
    const double cy = (PA[first] + PA[last]) / 2;
    const auto radius = [&](int i) {
        return std::sqrt(std::max(Bq[i], xq[i]) + std::abs(xy[i]));
    };
    const double bound = std::max(radius(first), radius(last)) +
        std::hypot(kA[first]-kA[last], PA[first]-PA[last]) / 2 - shrink;
    for (int row = top; row <= bottom; ++row) {
        const double y = qV + row * uq;
        const double dy2 = (y - cy) * (y - cy);
        // The two vertical supports are constant along the scanline. Their
        // maximum is already a lower bound for the eight-way peak.
        const double south = y - w[2*octant], north = -y - w[6*octant];
        const double vertical = std::max(south, north);
        for (int col = left; col <= right; ++col) {
            const double x = mq + col * uq;
            const int index = row * FA + col;
            const double old = dest[index];
            if (old < -7) continue;
            const double limit = std::min(old + smooth, double(XA));
            if (vertical > limit) continue;
            const double reach = bound + limit;
            if (reach < 0 || (x - cx) * (x - cx) + dy2 > reach * reach) continue;

            // Pick an octant, refine along the normal ring, then interpolate
            // the local peak from the winning normal and its two neighbors.
            const double east = x - w[0], west = -x - w[4*octant];
            const double horizontal = std::max(east, west);
            if (horizontal > limit) continue;
            const double plus = (x + y) * invSqrt2, minus = (y - x) * invSqrt2;
            const double se = plus - w[octant], sw = minus - w[3*octant];
            const double nw = -plus - w[5*octant], ne = -minus - w[7*octant];
            const double diagonal = std::max(std::max(se, sw), std::max(nw, ne));
            if (diagonal > limit) continue;
            // Preserve the first maximum in ring order, including exact ties.
            double peak = std::max(std::max(horizontal, vertical), diagonal);
            int best = peak == east ? 0 : peak == se ? octant : peak == south ? 2*octant :
                       peak == sw ? 3*octant : peak == west ? 4*octant : peak == nw ? 5*octant :
                       peak == north ? 6*octant : 7*octant;
            const auto next = [&] { return best + step == l ? 0 : best + step; };
            const auto previous = [&] { return best ? best - step : l - step; };
            const auto project = [&](int i) { return x * q[i] + y * V[i] - w[i]; };
            double forward = project(next());
            double backward = project(previous());
            if (forward > peak) {
                do {
                    backward = peak;
                    peak = forward;
                    best = next();
                    forward = project(next());
                } while (forward > peak);
            } else {
                while (backward > peak) {
                    forward = peak;
                    peak = backward;
                    best = previous();
                    backward = project(previous());
                }
            }
            const double curvature = 2 * peak - backward - forward;
            const double diff = forward - backward;
            if (curvature > 1e-6) peak += diff * diff / (8 * curvature);
            if (smooth != 0) {
                const double weight = std::max(smooth - std::abs(peak - old), 0.) / smooth;
                dest[index] = float(std::min(peak, old) - weight * weight * smooth / 4);
            } else if (peak < old) dest[index] = float(peak);
        }
    }
}

// The source rig computes in double and rounds once per typed-array store.
void Geometry::Xq(float* dest, int passes, GridBox box) {
    const auto [left, top, right, bottom] = box;
    if (left > right || top > bottom) return;
    while (passes-- > 0) {
        for (int row = top; row <= bottom; ++row) {
            const int start = row * FA + left, end = row * FA + right;
            yA[start] = dest[start];
            yA[end] = dest[end];
            for (int i = start + 1; i < end; ++i)
                yA[i] = float((dest[i-1] + 2. * dest[i] + dest[i+1]) * .25);
        }
        for (int row = top + 1; row < bottom; ++row)
            for (int i = row * FA + left, end = row * FA + right; i <= end; ++i)
                dest[i] = float((yA[i-FA] + 2. * yA[i] + yA[i+FA]) * .25);
    }
}

void Geometry::field(int step, double rootY, double up, double pelvisY, double roll,
                     int chestAt, double earMelt) {
    const int count = FA * pA;
    bool used[9]{};
    for (const auto& part : IA) {
        float* dest = j[part.part];
        if (!used[part.part]) {
            used[part.part] = true;
            std::fill_n(dest, count, float(Sq));
        }
        const int end = std::max(part.b, part.a + 1);
        const bool foot = part.rim == 1 && part.part != rq;
        for (int i = part.a; i < end; ++i)
            bA(dest, i, std::min(i+1, part.b), step, foot && i == end-1 ? 2.5 : 0.);
    }

    // When lying down, merge low paws into the torso and bridge nearby legs.
    const double rest = (1 - smoothstep(pelvisY - rootY, 17, 24)) *
                        (1 - smoothstep(std::abs(roll), .2, .6));
    if (rest > .02) {
        int feet[4], found = 0;
        double lift[4];
        for (const auto& part : IA) {
            if (part.rim != 1 || part.part == rq) continue;
            feet[found] = part.b;
            lift[found] = std::max(0., pq[part.b] - rootY - 5);
            if (++found == 4) break;
        }
        for (int a = 0; a < found; ++a) {
            for (int b = a+1; b < found; ++b)
                bA(j[zA], feet[a], feet[b], step, 0., 14 * (1-rest) + 1.2 * std::max(lift[a], lift[b]));
            if (a < 2 && up > .05)
                bA(j[zA], chestAt, feet[a], step, 0., 14 * (1-rest*up) + 1.2 * lift[a]);
        }
    }
    const auto passes = [&](double width) { return int(std::round(2 * width * width / (uq * uq))); };
    const double melt = .5 + 4.5 * (1-rest);
    for (int leg = 1; leg <= 4; ++leg)
        if (used[leg]) Xq(j[leg], passes(1.1), Zq(leg));
    for (int i = 0; i < count; ++i) {
        const double body = j[zA][i], head = j[nA][i];
        // Smooth minimum is monotone in either argument. All four legs
        // share the same melt radius, so only the nearest needs blending.
        const double leg = std::min(std::min(j[1][i], j[2][i]), std::min(j[3][i], j[4][i]));
        const double value = std::min(blend(body, head, 4.), blend(body, leg, melt));
        xA[i] = float(std::min(value, blend(head, std::min(j[vA][i], j[WA][i]), earMelt)));
    }
    const GridBox all{0, 0, FA-1, pA-1};
    std::copy_n(xA, count, eA);
    Xq(xA, passes(1.7), all);
    for (int row = 0, i = 0; row < pA; ++row) {
        const double y = qV + row * uq;
        for (int col = 0; col < FA; ++col, ++i) {
            const double x = mq + col * uq;
            const double left = (x-tipLX)*(x-tipLX) + (y-tipLY)*(y-tipLY);
            const double right = (x-tipRX)*(x-tipRX) + (y-tipRY)*(y-tipRY);
            const double distance = std::min(left, right);
            if (distance < 144)
                xA[i] = float(eA[i] + (double(xA[i])-eA[i]) * smoothstep(std::sqrt(distance),4,12));
            xA[i] = float(blend(xA[i], j[rq][i], 5.));
        }
    }
    Xq(xA, 1, all);
}
} // namespace cat
