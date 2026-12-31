#include "canvas.h"
#include "clips.h"
#include "motion_bridge.h"
#include "yarn.h"
#include "paint.h"
#include "engine.h"
#include <cmath>
#include <charconv>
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
    auto format=alpha>0 && alpha<1e-6 ? std::chars_format::scientific : std::chars_format::fixed;
    auto end=std::to_chars(css+prefix.size(),css+sizeof(css)-1,alpha,format);
    if(end.ec!=std::errc{}) throw std::runtime_error("Invalid ripple opacity");
    *end.ptr=')';
    plutovg_color_t color;
    if(!plutovg_color_parse(&color,css,int(end.ptr-css+1))) throw std::runtime_error("Invalid ripple color");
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
    Yarn& yarn;
    JSContext* ctx;
    JSValue obj=JS_UNDEFINED;
    plutovg_canvas_t* canvas=nullptr;
    Geometry geo;
    State(JSContext* context,Yarn& ball):yarn(ball),ctx(context) {}
    ~State() {
        if(canvas) plutovg_canvas_destroy(canvas);
        if(JS_IsObject(obj)) JS_SetOpaque(obj,nullptr);
        JS_FreeValue(ctx,obj);
    }

    // Scene commands only. Paths, paint state and landmarks stay in C++.
    enum Op { Animal, View, Impact, Pet, Ball };
    template<Op op>
    static JSValue draw(JSContext* ctx,JSValueConst self,int argc,JSValueConst* argv,int id) {
        auto* state=static_cast<State*>(JS_GetOpaque2(ctx,self,id));
        if(!state) return JS_EXCEPTION;
        auto canvas=state->canvas;
        if(op!=Animal && !canvas) return JS_ThrowTypeError(ctx,"No active drawing surface");
        auto number=[&](int i) {
            double n;
            if(i>=argc || JS_ToFloat64(ctx,&n,argv[i])<0 || !std::isfinite(n))
                throw std::invalid_argument("Invalid drawing argument");
            return n;
        };
        auto coat=[&](int i) {
            double n=number(i);
            if(n<0 || n>=std::size(coats) || n!=std::floor(n)) throw std::invalid_argument("Invalid coat");
            return int(n);
        };
        try {
            if constexpr(op==Animal) {
                int index=coat(0);
                return JS_NewString(ctx,index<2?"cat":coats[index]);
            } else if constexpr(op==View) {
                float dpi=float(number(0));
                plutovg_canvas_scale(canvas,dpi,dpi);
                plutovg_canvas_translate(canvas,float(number(1)),float(number(2)));
            } else if constexpr(op==Impact) ripple(canvas,number(0),number(1),number(2),number(3));
            else if constexpr(op==Ball) drawYarn(canvas,state->yarn,number(0));
            else if constexpr(op==Pet) {
                const Geometry::View view{number(1),number(2),number(3),number(4),number(5),number(6),false};
                state->geo.frame=MotionBridge::livePose(ctx);
                state->geo.paint(canvas,coat(0),view);
            }
            return JS_UNDEFINED;
        } catch(const std::exception& e) { return JS_ThrowInternalError(ctx,"%s",e.what()); }
    }
    void bind() {
        JSClassID id = 0;
        JSRuntime* rt = JS_GetRuntime(ctx);
        JS_NewClassID(rt, &id);
        JSClassDef def{};
        def.class_name = "PlutoVG";
        if (JS_NewClass(rt, id, &def) < 0) throw std::runtime_error("Cannot register PlutoVG");
        obj = JS_NewObjectClass(ctx, id);
        if (JS_IsException(obj) || JS_SetOpaque(obj, this) < 0)
            throw std::runtime_error("Cannot create PlutoVG");
        auto function = [&](const char* name, int length, JSCFunctionMagic* fn) {
            return JS_NewCFunctionMagic(ctx, fn, name, length, JS_CFUNC_generic_magic, id);
        };
        auto method = [&](const char* name, int length, JSCFunctionMagic* fn) {
            if (JS_SetPropertyStr(ctx, obj, name, function(name, length, fn)) < 0)
                throw std::runtime_error("Cannot bind PlutoVG method");
        };
        method("animal",1,draw<Animal>);
        method("view",3,draw<View>);
        method("impact",4,draw<Impact>);
        method("pet",7,draw<Pet>);
        method("yarn",1,draw<Ball>);
    }
};

Canvas::Canvas(JSContext* ctx,Yarn& yarn) : state(std::make_unique<State>(ctx,yarn)) {
    state->bind();
}

Canvas::~Canvas() = default;

JSValue Canvas::object() const {
    return state->obj;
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

void Canvas::preview(int coat,int clip,int direction,int frame,bool bones,int side) {
    const auto& info=motion::catalog[clip];
    const double yaw=direction*3.141592653589793/4;
    const double phase=double(frame)/(info.loop?info.frames:info.frames-1);
    auto kind=coat<2?motion::Gait::Cat:motion::Gait::Kind(coat-1);
    auto& geo=state->geo;
    geo.frame=motion::sampleClip(kind,motion::Clip(clip),phase,yaw);
    geo.frame[motion::Yaw]+=yaw;
    geo.paint(state->canvas,coat,{side/2.,side*.75,side/192.,1,double(side),double(side),bones});
}

void Canvas::end() {
    if (state->canvas) plutovg_canvas_destroy(state->canvas);
    state->canvas = nullptr;
}
} // namespace cat
