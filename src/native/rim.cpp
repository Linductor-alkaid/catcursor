#include "geometry.h"
#include <plutovg.h>
#include <algorithm>
#include <cmath>
#include <utility>
#if defined(__SSE2__) || defined(_M_X64)
#include <emmintrin.h>
#endif

namespace cat {
namespace {
double smooth(double value, double lo, double hi) {
    const double f = std::clamp((value - lo) / (hi - lo), 0., 1.);
    return f*f*(3 - 2*f);
}
} // namespace

double Geometry::hq(double x, double y, int mask, double cutoff) const {
    double depth = -1e9;
    for (int i = 0; i < Z; ++i) {
        if ((mask >> t[i]) & 1) continue;
        const double dx = x - kA[i], dy = y - PA[i];
        if (dx*dx + dy*dy > Pq[i]) continue;
        const double f = 1 - (dx*dx*lV[i] + 2*dx*dy*RV[i] + dy*dy*eV[i]);
        if (f <= 0) continue;
        const double hit = Uq[i] + MV[i]*dx + M[i]*dy + std::sqrt(f*depthVar[i]);
        if (hit >= cutoff) return hit;
        depth = std::max(depth, hit);
    }
    return depth;
}

GridBox Geometry::Zq(int part) const {
    double left = 1e9, top = 1e9, right = -1e9, bottom = -1e9;
    for (int i = 0; i < Z; ++i) {
        if (t[i] != part && !(part >= vA && t[i] == nA)) continue;
        const double pad = wq[i]*1.5 + 4;
        left = std::min(left, kA[i] - pad);
        right = std::max(right, kA[i] + pad);
        top = std::min(top, PA[i] - pad);
        bottom = std::max(bottom, PA[i] + pad);
    }
    return {std::max(0, int(std::floor((left - mq) / uq))),
            std::max(0, int(std::floor((top - qV) / uq))),
            std::min(FA-1, int(std::ceil((right - mq) / uq))),
            std::min(pA-1, int(std::ceil((bottom - qV) / uq)))};
}

Paths Geometry::zq(const float* src, double level, int passes, GridBox box) {
    // Directed marching squares. Each grid point owns a horizontal and a
    // vertical edge. Preserve the original winding, including the two saddles.
    if (box.x0 >= box.x1 || box.y0 >= box.y1) return {};
    // Only cells crossing the level can contribute edges. Track each row's
    // active span so path extraction need not scan the full field again.
    edgeRows.assign(box.y1-box.y0+1, {box.x1+1,box.x0-1});
    for (int y = box.y0; y <= box.y1; ++y)
        std::fill_n(tq + 2*(y*FA + box.x0), 2*(box.x1 - box.x0 + 1), -1);
    // Round the cutoff upward to preserve float < double even for levels
    // such as 3.1 which are not exactly representable in the field.
    float cutoff = float(level);
    if (cutoff < level) cutoff = std::nextafter(cutoff, INFINITY);
    for (int y = box.y0; y < box.y1; ++y) {
        int first = box.x1+1, last = box.x0-1;
        for (int i = y*FA + box.x0, end = y*FA + box.x1; i < end; ++i) {
#if defined(__SSE2__) || defined(_M_X64)
            // Eight uniform samples on both rows rule out seven cells. Keep
            // the last column as the first sample of the following block.
            if (end-i >= 7) {
                const auto mask = [&](int k) {
                    return _mm_cmplt_ps(_mm_loadu_ps(src+k),_mm_set1_ps(cutoff));
                };
                const auto a = mask(i), b = mask(i+4), c = mask(i+FA), d = mask(i+FA+4);
                if (!_mm_movemask_ps(_mm_or_ps(_mm_or_ps(a,b),_mm_or_ps(c,d))) ||
                    _mm_movemask_ps(_mm_and_ps(_mm_and_ps(a,b),_mm_and_ps(c,d))) == 15) {
                    i += 6;
                    continue;
                }
            }
#endif
            const int bits = (src[i] < cutoff ? 1 : 0) | (src[i+1] < cutoff ? 2 : 0) |
                (src[i+FA+1] < cutoff ? 4 : 0) | (src[i+FA] < cutoff ? 8 : 0);
            if (!bits || bits == 15) continue;
            first = std::min(first, i-y*FA);
            last = i-y*FA+1;
            const int top = 2*i, right = top+3, bottom = 2*(i+FA), left = top+1;
            switch (bits) {
            case 1: tq[left] = top; break;
            case 2: tq[top] = right; break;
            case 3: tq[left] = right; break;
            case 4: tq[right] = bottom; break;
            case 5: tq[left] = top; tq[right] = bottom; break;
            case 6: tq[top] = bottom; break;
            case 7: tq[left] = bottom; break;
            case 8: tq[bottom] = left; break;
            case 9: tq[bottom] = top; break;
            case 10: tq[top] = right; tq[bottom] = left; break;
            case 11: tq[bottom] = right; break;
            case 12: tq[right] = left; break;
            case 13: tq[right] = top; break;
            case 14: tq[top] = left; break;
            }
        }
        auto& row = edgeRows[y-box.y0];
        row.first = std::min(row.first, first);
        row.last = std::max(row.last, last);
        edgeRows[y-box.y0+1] = {first,last};
    }
    Paths result;
    Path temp;
    for (int y = box.y0; y <= box.y1; ++y)
    for (int first = 2*(y*FA + edgeRows[y-box.y0].first), end = 2*(y*FA + edgeRows[y-box.y0].last+1);
         first < end; ++first) {
        if (tq[first] < 0) continue;
        Path path;
        for (int edge = first; edge >= 0 && tq[edge] >= 0; edge = std::exchange(tq[edge], -1)) {
            const int i = edge >> 1;
            const bool vertical = (edge & 1) != 0;
            const double a = src[i], b = src[vertical ? i+FA : i+1];
            const double mix = std::clamp((level-a)/(b-a), 0., 1.);
            path.push_back(mq + (i%FA + (vertical ? 0 : mix))*uq);
            path.push_back(qV + (i/FA + (vertical ? mix : 0))*uq);
        }
        const int count = int(path.size());
        if (count < 12) continue;
        temp.resize(count);
        for (int pass = 0; pass < passes; ++pass) {
            for (int k = 0; k < count; ++k) {
                const int prev = k < 2 ? k+count-2 : k-2;
                const int next = k+2 < count ? k+2 : k+2-count;
                temp[k] = (path[prev] + 2*path[k] + path[next]) * .25;
            }
            path.swap(temp);
        }
        result.push_back(std::move(path));
    }
    return result;
}

void Geometry::rim(plutovg_canvas* canvas, double scale) {
    const double thickness = std::max(.85, 1 / scale);
    plutovg_canvas_new_path(canvas);
    // Float32 arrays in the original rig round the unit normals and the
    // opacity after every filter pass. All intermediate sums use doubles.
    auto& opacity = rimOpacity;
    auto& nx = rimNx;
    auto& ny = rimNy;
    auto& scratch = rimScratch;
    for (const auto& piece : IA) {
        const int kind = piece.rim;
        if (!kind) continue;
        int mask = 1 << piece.part;
        if (kind == 2) mask |= (1 << vA) | (1 << WA);
        else if (kind != 1) mask |= 1 << nA;
        const double lo = kind == 3 ? 5 : kind == 2 ? .8 : .6;
        const double hi = kind == 3 ? 14 : kind == 2 ? 5 : 3.6;
        const double tipX = piece.part == vA ? tipLX : tipRX;
        const double tipY = piece.part == vA ? tipLY : tipRY;
        for (const auto& path : zq(j[piece.part], 0, 3, Zq(piece.part))) {
            const int count = int(path.size()) / 2;
            opacity.assign(count, 0);
            nx.resize(count);
            ny.resize(count);
            bool visible = false;
            for (int i = 0; i < count; ++i) {
                const int prev = ((i-2+count) % count)*2, next = ((i+2) % count)*2;
                const double dx = path[next] - path[prev], dy = path[next+1] - path[prev+1];
                const double len = std::hypot(dx, dy);
                nx[i] = float(dy / (len ? len : 1));
                ny[i] = float(-dx / (len ? len : 1));
                const double x = path[2*i], y = path[2*i+1];
                // Preserve the normal for the gap filter, but skip depth
                // queries where the silhouette already makes the rim invisible.
                const int gx = std::clamp(int(std::round((x - mq) / uq)), 0, FA-1);
                const int gy = std::clamp(int(std::round((y - qV) / uq)), 0, pA-1);
                const double tip = kind == 3 ? 1 - smooth(std::hypot(x-tipX, y-tipY), 7, 15) : 1;
                if (-xA[gy*FA+gx] <= .8 || tip == 0) continue;
                double depth = 0, weight = 0;
                for (int k = piece.a; k <= piece.b; ++k) {
                    const double u = x - kA[k], v = y - PA[k];
                    const double dist = std::sqrt(u*u + v*v) - wq[k];
                    if (dist > 12) continue;
                    const double factor = dist > 0 ? std::exp(-dist / 1.5) : 1;
                    depth += factor * (Uq[k] + MV[k]*u + M[k]*v);
                    weight += factor;
                }
                if (weight < 1e-9) continue;
                depth /= weight;
                const double back = hq(x + nx[i]*.6, y + ny[i]*.6, mask, depth + .4);
                if (!(back > -1e8 && back < depth + .4)) continue;
                opacity[i] = float(smooth(depth-back, lo, hi) * smooth(-xA[gy*FA+gx], .8, 2.6) * tip);
                if (opacity[i] > 0) visible = true;
            }
            if (!visible) continue;

            // Close gaps, remove isolated highlights and soften both ends.
            const int radius = std::max(1, int(std::round(2.6 / uq)));
            scratch.resize(count);
            for (bool dilate : {true, false, false, true}) {
                for (int i = 0; i < count; ++i) {
                    float value = opacity[i];
                    for (int k = -radius; k <= radius; ++k) {
                        const float sample = opacity[(i+k+count) % count];
                        value = dilate ? std::max(value, sample) : std::min(value, sample);
                    }
                    scratch[i] = value;
                }
                opacity.swap(scratch);
            }
            for (int pass = 0; pass < 2; ++pass) {
                for (int i = 0; i < count; ++i) {
                    double sum = 0;
                    for (int k = -radius; k <= radius; ++k)
                        sum += opacity[(i+k+count) % count];
                    scratch[i] = float(sum / (2*radius + 1));
                }
                opacity.swap(scratch);
            }
            int start = 0;
            while (start < count && opacity[start] > .04) ++start;
            if (start == count) start = 0;
            for (int first = 0; first < count;) {
                if (opacity[(start+first) % count] <= .04) {
                    ++first;
                    continue;
                }
                int end = first;
                double length = 0, peak = 0;
                while (end < count && opacity[(start+end) % count] > .04) {
                    const int i = (start+end) % count, next = (i+1) % count;
                    length += std::hypot(path[2*next]-path[2*i], path[2*next+1]-path[2*i+1]);
                    peak = std::max(peak, double(opacity[i]));
                    ++end;
                }
                if (length > 9 && peak > .45) {
                    for (int k = first; k < end; ++k) {
                        const int i = (start+k) % count;
                        auto draw = k == first ? plutovg_canvas_move_to : plutovg_canvas_line_to;
                        draw(canvas, float(path[2*i]), float(path[2*i+1]));
                    }
                    for (int k = end-1; k >= first; --k) {
                        const int i = (start+k) % count;
                        const double width = opacity[i]*thickness;
                        plutovg_canvas_line_to(canvas, float(path[2*i] - nx[i]*width),
                                               float(path[2*i+1] - ny[i]*width));
                    }
                    plutovg_canvas_close_path(canvas);
                }
                first = end;
            }
        }
    }
    plutovg_canvas_fill_preserve(canvas);
}
} // namespace cat
