#include "geometry.h"
#include <plutovg.h>

#include <algorithm>
#include <cmath>

namespace cat {
namespace {
// Sample the point on an ellipse furthest along each unit direction,
// and its signed distance along that direction. Shadows use the same
// support points as the silhouette, with an extra limit on erosion.
template<bool shadow>
void sample(Geometry& geo, int index, int step, double x, double y,
            double xx, double xy, double yy) {
    const int base=index*Geometry::l;
    for (int i=0; i<Geometry::l; i+=step) {
        const double a=geo.q[i], b=geo.V[i];
        const double dx=xx*a+xy*b, dy=xy*a+yy*b;
        const double radius=std::sqrt(dx*a+dy*b);
        geo.C[base+i]=x*a+y*b+radius;
        if constexpr (shadow) {
            geo.r[base+i]=x+dx/radius;
            geo.g[base+i]=y+dy/radius;
            geo.w[base+i]=radius*.95;
        }
    }
}
} // namespace

void Geometry::vq(int step) {
    for (int i=0; i<Z; ++i)
        sample<false>(*this,i,step,kA[i],PA[i],Bq[i],xy[i],xq[i]);
}

void Geometry::shadow(plutovg_canvas_t* canvas, double alpha, double scale,
                      double x, double z, bool hi) {
    const double opacity=std::clamp(alpha,0.,1.)*.16;
    if (opacity<=.002) return;
    const int layers=hi?11:8;
    constexpr int step=4;
    plutovg_canvas_save(canvas);
    plutovg_canvas_scale(canvas,1,float(B));
    for (int i=0; i<Z; ++i)
        sample<true>(*this,i,step,x+(hA[i]-x)*scale,z+(d[i]-z)*scale,
                     DA[i]*scale*scale,n[i]*scale*scale,Y[i]*scale*scale);

    // Each layer is one nonzero-winding fill. Subpath order cannot change
    // its coverage, but PlutoVG inserts edges into a left-to-right list per
    // scanline. Submit rightmost pieces first to shorten the list walks.
    shadowPieces.clear();
    for (const auto& part:IA) {
        // Ears connect tip to base, the tail uses alternate samples, and a
        // lone ellipsoid still contributes one closed outline.
        const int stride=part.part>=vA && part.b>part.a ? part.b-part.a :
                         part.part==rq && part.a!=part.b ? 2 : 1;
        const int end=std::max(part.b,part.a+1);
        for (int a=part.a; a<end; a+=stride) {
            const int b=std::min(a+stride,part.b);
            shadowPieces.push_back({a,b,hA[a]+hA[b]});
        }
    }
    std::sort(shadowPieces.begin(),shadowPieces.end(),
              [](const ShadowPiece& a,const ShadowPiece& b){ return a.center>b.center; });

    // The rig rounds the opacity of each overlapping black fill to
    // five decimal places before passing its CSS color to the canvas.
    const double layerAlpha=1-std::pow(1-opacity,1./layers);
    plutovg_canvas_set_rgba(canvas,0,0,0,float(std::round(layerAlpha*1e5)/1e5));
    for (int layer=0; layer<layers; ++layer) {
        const double spread=-4.5+9.*(double(layer)/(layers-1));
        plutovg_canvas_new_path(canvas);
        for (const auto& piece:shadowPieces) {
            const int a=piece.a, b=piece.b;
            const double da=spread*(.55+std::max(0.,pq[a])/38);
            const double db=spread*(.55+std::max(0.,pq[b])/38);
            if (da < -s[a] && db < -s[b]) continue;
            for (int i=0; i<l; i+=step) {
                const int u=a*l+i, v=b*l+i;
                const double du=std::max(da,-w[u]), dv=std::max(db,-w[v]);
                const bool first=C[u]+du>=C[v]+dv;
                const int k=first?u:v;
                const double offset=first?du:dv;
                const float px=float(r[k]+q[i]*offset), py=float(g[k]+V[i]*offset);
                if (!std::isfinite(px) || !std::isfinite(py)) continue;
                if (i==0) plutovg_canvas_move_to(canvas,px,py);
                else plutovg_canvas_line_to(canvas,px,py);
            }
            plutovg_canvas_close_path(canvas);
        }
        plutovg_canvas_fill_preserve(canvas);
    }
    plutovg_canvas_restore(canvas);
}
} // namespace cat
