#pragma once
#include "geometry.h"
#include <plutovg.h>

namespace cat::paint {
constexpr double pi=3.141592653589793, tau=2*pi;
constexpr int sticker=0xf6f6f3, amber=0xeab73c, ink=0x050505;
struct XY { double x,y; };
inline XY project(Vec3 v) { return {v.x,v.z*Geometry::B-v.y*Geometry::VA}; }
inline void color(plutovg_canvas_t* canvas,int rgb) {
    plutovg_canvas_set_rgb(canvas,((rgb>>16)&255)/255.f,((rgb>>8)&255)/255.f,(rgb&255)/255.f);
}
// Keep path coordinates in binary64 up to the PlutoVG call, just as for the rig.
struct Pen {
    plutovg_canvas_t* canvas;
    void begin() const { plutovg_canvas_new_path(canvas); }
    void move(double x,double y) const { plutovg_canvas_move_to(canvas,float(x),float(y)); }
    void line(double x,double y) const { plutovg_canvas_line_to(canvas,float(x),float(y)); }
    void quad(double x,double y,double u,double v) const { plutovg_canvas_quad_to(canvas,float(x),float(y),float(u),float(v)); }
    void close() const { plutovg_canvas_close_path(canvas); }
    void stroke(int rgb,double width) const {
        color(canvas,rgb);
        plutovg_canvas_set_line_width(canvas,float(width));
        plutovg_canvas_stroke_preserve(canvas);
    }
    void fill(int rgb) const { color(canvas,rgb); plutovg_canvas_fill_preserve(canvas); }
    void alpha(double a) const {
        const float v=float(a);
        if(v>=0 && v<=1) plutovg_canvas_set_opacity(canvas,v);
    }
    void round() const {
        plutovg_canvas_set_line_join(canvas,PLUTOVG_LINE_JOIN_ROUND);
        plutovg_canvas_set_line_cap(canvas,PLUTOVG_LINE_CAP_ROUND);
    }
};
} // namespace cat::paint
