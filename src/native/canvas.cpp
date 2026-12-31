#include "canvas.h"
#include "workshop.h"
#include "clips.h"
#include "scene.h"
#include "yarn.h"
#include "paint.h"
#include "engine.h"
#include <cmath>
#ifdef CAT_USE_DOUBLE_CONVERSION
#include <double-conversion/double-conversion.h>
#else
#include <charconv>
#endif
#include <string_view>
#include <iterator>
#include <stdexcept>

namespace cat {
namespace {
// The original ripple converted the opacity to the shortest decimal first.
// PlutoVG accumulates the decimal digits in float, not as a double cast.
void rippleColor(plutovg_canvas_t* canvas,std::string_view prefix,double alpha) {
    char css[64];
    prefix.copy(css,prefix.size());
#ifdef CAT_USE_DOUBLE_CONVERSION
    // Keep the same shortest decimal and 1e-6 cutoff on older libstdc++.
    double_conversion::StringBuilder builder(css+prefix.size(),int(sizeof(css)-prefix.size()));
    if(!double_conversion::DoubleToStringConverter::EcmaScriptConverter().ToShortest(alpha,&builder))
        throw std::runtime_error("Invalid ripple opacity");
    auto last=css+prefix.size()+builder.position();
    builder.Finalize();
#else
    auto format=alpha>0 && alpha<1e-6 ? std::chars_format::scientific : std::chars_format::fixed;
    auto end=std::to_chars(css+prefix.size(),css+sizeof(css)-1,alpha,format);
    if(end.ec!=std::errc{}) throw std::runtime_error("Invalid ripple opacity");
    auto last=end.ptr;
#endif
    *last=')';
    plutovg_color_t color;
    if(!plutovg_color_parse(&color,css,int(last-css+1))) throw std::runtime_error("Invalid ripple color");
    plutovg_canvas_set_color(canvas,&color);
}
void ripple(plutovg_canvas_t* canvas,double x,double y,double scale,double time) {
    double fade=1-time/.5,radius=scale*(8+34*(1-std::pow(fade,3)));
    plutovg_canvas_new_path(canvas);
    plutovg_canvas_ellipse(canvas,float(x),float(y),float(radius),float(radius*Geometry::B));
    rippleColor(canvas,"rgba(0,0,0,",.07*fade);
    plutovg_canvas_fill_preserve(canvas);
    plutovg_canvas_set_line_width(canvas,float(2.5*fade+.5));
    rippleColor(canvas,"rgba(246,246,243,",fade);
    plutovg_canvas_stroke(canvas);
}
void drawYarn(plutovg_canvas_t* canvas,const Yarn& ball,double flash) {
    ball.draw(canvas);
    if(flash<=0) return;
    double phase=std::fmod((1.4-flash)/.7,1.),radius=ball.size()+9+32*phase;
    paint::Pen pen{canvas};
    pen.alpha(1-phase); pen.begin();
    plutovg_canvas_arc(canvas,float(ball.centerX()),float(ball.centerY()),float(radius),0,float(paint::tau),false);
    pen.stroke(0xffffff,5); pen.stroke(0xe39d12,2.5);
}
} // namespace

struct Canvas::State {
    plutovg_canvas_t* canvas=nullptr;
    Geometry geo;
};
Canvas::Canvas():state(std::make_unique<State>()) {}
Canvas::~Canvas() { end(); }
void Canvas::draw(const Rig& rig,bool yarn,double x,double y,double flash,const workshop::RigStyle* custom) {
    auto canvas=state->canvas;
    const auto& pet=rig.animal().output().pet;
    double cx=yarn?rig.ball.centerX():pet.x,cy=yarn?rig.ball.centerY():pet.y;
    plutovg_canvas_scale(canvas,float(rig.dpi),float(rig.dpi));
    plutovg_canvas_translate(canvas,float(x/rig.dpi-cx),float(y/rig.dpi-cy));
    if(yarn) { drawYarn(canvas,rig.ball,flash); return; }
    for(const auto& r:rig.ripples) ripple(canvas,r.x,r.y,r.scale,r.age);
    state->geo.frame=rig.animal().pose();
    const auto& output=rig.animal().output();
    if(custom) custom->animate(state->geo.frame,int(output.state),output.phase);
    state->geo.paint(canvas,rig.coat,{pet.x,pet.y,pet.scale,rig.dpi,rig.width,rig.height,false},custom);
}

void Canvas::begin(Bitmap& bitmap) {
    end();
    if (bitmap.width <= 0 || bitmap.height <= 0 ||
        bitmap.pixels.size() < size_t(bitmap.width) * bitmap.height * 4)
        throw std::invalid_argument("Invalid drawing surface");
    // PlutoVG's native premultiplied ARGB32 is BGRA in little-endian memory.
    auto* surface = plutovg_surface_create_for_data(bitmap.pixels.data(), bitmap.width, bitmap.height,
                                                   bitmap.width * 4);
    if (!surface) throw std::runtime_error("Cannot create drawing surface");
    state->canvas = plutovg_canvas_create(surface);
    plutovg_surface_destroy(surface);
}

void Canvas::preview(int coat,int clip,double yaw,double phase,bool bones,int side,
                     const workshop::RigStyle* custom) {
    auto kind=coat<2?motion::Gait::Cat:motion::Gait::Kind(coat-1);
    auto& geo=state->geo;
    geo.frame=motion::sampleClip(kind,motion::Clip(clip),phase,yaw);
    geo.frame[motion::Yaw]+=yaw;
    if(custom) custom->animate(geo.frame,clip,phase);
    geo.paint(state->canvas,coat,{side/2.,side*.75,side/192.,1,double(side),double(side),bones},custom);
}

void Canvas::end() {
    if (state->canvas) plutovg_canvas_destroy(state->canvas);
    state->canvas = nullptr;
}
} // namespace cat
