// Cat Cursor's dog markings: a chain of projected ellipsoids or spheres.
// Adjacent pairs form convex contours within a single nonzero-winding fill.
#include "geometry.h"
#include <cmath>
#include <plutovg.h>

namespace cat {
void Geometry::marking(plutovg_canvas* canvas,const double* data,int count) const {
    constexpr int steps=24;
    static_assert(l==steps*2); // reuse every other field normal
    struct Point { double x,y,support; };
    using Ring=std::array<Point,steps>;
    Ring rings[2];
    for(int i=0;i<count;++i,data+=markingStride) {
        auto& ring=rings[i%2];
        const bool local=data[0]!=0;
        Vec3 center{data[1],data[2],data[3]};
        double xx=0,xy=0,yy=0;
        if(local) {
            const auto& axes=skeleton.headAxes;
            center=axes.transform(center,skeleton.head);
            const double ca=std::cos(data[7]),sa=std::sin(data[7]),cb=std::cos(data[8]),sb=std::sin(data[8]);
            auto axis=[&](double x,double y,double z,double radius) {
                double dx=axes.x.x*x+axes.y.x*y+axes.z.x*z;
                double dy=axes.x.y*x+axes.y.y*y+axes.z.y*z;
                double dz=axes.x.z*x+axes.y.z*y+axes.z.z*z;
                // Scale after rotation and projection, as in the source rig.
                double u=dx*radius*data[10],v=(dz*B-dy*VA)*radius*data[10];
                xx+=u*u; xy+=u*v; yy+=v*v;
            };
            axis(cb,sb,0,data[4]);
            axis(-ca*sb,ca*cb,sa,data[5]);
            axis(sa*sb,-sa*cb,ca,data[6]);
        }
        double x=center.x,y=center.z*B-center.y*VA;
        for(int j=0;j<steps;++j) {
            double nx=q[2*j],ny=V[2*j],px,py;
            if(local) {
                double u=xx*nx+xy*ny,v=xy*nx+yy*ny;
                double length=std::sqrt(u*nx+v*ny);
                if(!length) length=1e-6;
                px=x+u/length+data[9]*nx; py=y+v/length+data[9]*ny;
            } else {
                px=x+data[4]*nx; py=y+data[4]*ny;
            }
            ring[j]={px,py,px*nx+py*ny};
        }
        if(!i && count>1) continue;
        const auto& prev=i?rings[1-i%2]:ring;
        auto outer=[&](int j) { return prev[j].support>=ring[j].support ? prev[j] : ring[j]; };
        auto p=outer(steps-1);
        for(int j=0;j<=steps;++j) {
            auto next=outer(j%steps);
            float mx=float((p.x+next.x)/2),my=float((p.y+next.y)/2);
            if(j) plutovg_canvas_quad_to(canvas,float(p.x),float(p.y),mx,my);
            else plutovg_canvas_move_to(canvas,mx,my);
            p=next;
        }
        plutovg_canvas_close_path(canvas);
    }
}
} // namespace cat
