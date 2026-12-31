// Yarn drawing adapted from the original Cat Cursor scene.
#include "geometry.h"
#include <plutovg.h>
#include <algorithm>
#include <cmath>

namespace cat {
namespace {
using Strand=std::vector<Vec3>;
// Unit-sphere lines in model space. They are identical for every ball and pose.
std::vector<Strand> strands() {
    std::vector<Strand> lines;
    for(int axis=0;axis<3;++axis) for(double sign:{1.,-1.}) for(int row=-2;row<=2;++row) {
        int next=(axis+1)%3, last=3-axis-next;
        double offset=row*.27, radius=std::sqrt(1-offset*offset);
        Strand line;
        for(int j=-9;j<=9;++j) {
            double angle=(j/9.)*.86, v[3];
            v[next]=offset;
            v[axis]=sign*radius*std::cos(angle);
            v[last]=radius*std::sin(angle);
            if(std::abs(v[axis])>=std::max(std::abs(v[next]),std::abs(v[last]))-.03)
                line.push_back({v[0],v[1],v[2]});
        }
        if(line.size()>1) lines.push_back(std::move(line));
    }
    return lines;
}
} // namespace

void drawYarn(plutovg_canvas_t* canvas,const double* data) {
    static const auto lines=strands();
    constexpr double sinEl=Geometry::B, cosEl=Geometry::VA;
    const double x=data[0], y=data[1], z=data[2], radius=data[3];
    const double centerY=z*sinEl-(y+radius)*cosEl;
    const double* m=data+4;
    auto color=[&](const char* css) {
        plutovg_color_t ink;
        plutovg_color_parse(&ink,css,-1);
        plutovg_canvas_set_color(canvas,&ink);
    };
    plutovg_canvas_save(canvas);
    plutovg_canvas_set_line_cap(canvas,PLUTOVG_LINE_CAP_ROUND);
    plutovg_canvas_set_line_join(canvas,PLUTOVG_LINE_JOIN_ROUND);
    color("rgba(0,0,0,.03)");
    for(int i=0;i<6;++i) {
        double r=radius*(1.22-i*.12);
        plutovg_canvas_new_path(canvas);
        plutovg_canvas_ellipse(canvas,float(x+radius*.5+y*.34),float(z*sinEl+radius*.1+y*.08),float(r),float(r*sinEl));
        plutovg_canvas_fill(canvas);
    }
    // Draw the string and ball twice: first their white border, then the fill.
    for(bool border:{true,false}) {
        color(border?"#F6F6F3":"#E9B53A");
        plutovg_canvas_new_path(canvas);
        plutovg_canvas_move_to(canvas,float(x),float(z*sinEl-2));
        const double* p=data+13;
        for(int i=1;i<15;++i,p+=2) {
            double a=p[1]*sinEl-1.5, b=p[3]*sinEl-1.5;
            plutovg_canvas_quad_to(canvas,float(p[0]),float(a),float((p[0]+p[2])/2),float((a+b)/2));
        }
        plutovg_canvas_line_to(canvas,float(p[0]),float(p[1]*sinEl-1.5));
        plutovg_canvas_set_line_width(canvas,float(radius*.135+(border?5:0)));
        plutovg_canvas_stroke(canvas);
        plutovg_canvas_arc(canvas,float(x),float(centerY),float(radius+(border?3.4:0)),0,6.283185307179586f,false);
        plutovg_canvas_fill_preserve(canvas);
    }
    plutovg_canvas_clip(canvas);
    color("#B98717");
    plutovg_canvas_set_line_width(canvas,float(std::max(1.3,radius*.085)));
    for(const auto& line:lines) {
        bool drawing=false;
        for(auto p:line) {
            double dx=m[0]*p.x+m[1]*p.y+m[2]*p.z;
            double dy=m[3]*p.x+m[4]*p.y+m[5]*p.z;
            double dz=m[6]*p.x+m[7]*p.y+m[8]*p.z;
            if(dz*cosEl+dy*sinEl<0) { drawing=false; continue; }
            auto draw=drawing?plutovg_canvas_line_to:plutovg_canvas_move_to;
            draw(canvas,float(x+dx*radius),float(centerY+(dz*sinEl-dy*cosEl)*radius));
            drawing=true;
        }
    }
    plutovg_canvas_stroke(canvas);
    plutovg_canvas_restore(canvas);
}
} // namespace cat
