#include "canvas.h"
#include "geometry.h"
#include "engine.h"
#include <plutovg.h>
#include <cmath>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace cat {
namespace {
// PlutoVG saves all drawing state except the distinction between stroke
// and fill paint. Keep those separately and apply them when painting.
struct Ink {
    plutovg_color_t fill{0, 0, 0, 1}, stroke{0, 0, 0, 1};
};

enum Op {
    Save, Restore, BeginPath, ClosePath, Fill, Stroke, Clip, GetTransform,
    Translate, Scale, Rotate, Transform, SetTransform, ResetTransform,
    Move, Line, Quad, Cubic, Rect, Arc, Ellipse,
    GetAlpha, SetAlpha, Width, Cap, Join, FillColor, StrokeColor
};

JSValue transform(JSContext* ctx, plutovg_canvas_t* canvas) {
    plutovg_matrix_t m;
    plutovg_canvas_get_matrix(canvas, &m);
    JSValue obj = JS_NewObject(ctx);
    if (JS_IsException(obj)) return obj;
    JS_SetPropertyStr(ctx, obj, "a", JS_NewFloat64(ctx, m.a));
    JS_SetPropertyStr(ctx, obj, "b", JS_NewFloat64(ctx, m.b));
    JS_SetPropertyStr(ctx, obj, "c", JS_NewFloat64(ctx, m.c));
    JS_SetPropertyStr(ctx, obj, "d", JS_NewFloat64(ctx, m.d));
    JS_SetPropertyStr(ctx, obj, "e", JS_NewFloat64(ctx, m.e));
    JS_SetPropertyStr(ctx, obj, "f", JS_NewFloat64(ctx, m.f));
    return obj;
}
} // namespace

struct Canvas::State {
    JSContext* ctx;
    JSValue obj = JS_UNDEFINED;
    plutovg_canvas_t* canvas = nullptr;
    std::vector<Ink> colors;

    explicit State(JSContext* context) : ctx(context) {
        // The archived rig uses a stable, shallow save/restore stack. Reserve
        // it once so drawing a frame never grows the vector on the hot path.
        colors.reserve(32);
    }
    ~State() {
        if (canvas) plutovg_canvas_destroy(canvas);
        if (JS_IsObject(obj)) JS_SetOpaque(obj, nullptr);
        JS_FreeValue(ctx, obj);
    }

    // QuickJS checks the receiver class before exposing the native pointer.
    // The rig emits thousands of vertices per shadow, so keep numeric calls
    // allocation-free and specialize their parameter counts at compile time.
    template<Op op, int count = 0>
    static JSValue draw(JSContext* ctx, JSValueConst self, int argc, JSValueConst* argv, int id) {
        auto* state = static_cast<State*>(JS_GetOpaque2(ctx, self, id));
        if (!state) return JS_EXCEPTION;
        auto* g = state->canvas;
        if (!g) return JS_ThrowTypeError(ctx, "No active drawing surface");
        if (argc < count) return JS_ThrowTypeError(ctx, "Missing drawing arguments");
        float p[7];
        for (int i = 0; i < count; ++i) {
            double v;
            if (JS_ToFloat64(ctx, &v, argv[i]) < 0) return JS_EXCEPTION;
            p[i] = static_cast<float>(v);
            if (!std::isfinite(p[i])) return JS_UNDEFINED;
        }
        auto& colors = state->colors;
        switch (op) {
        case Save:
            try {
                colors.push_back(colors.back());
            } catch (const std::bad_alloc&) {
                return JS_ThrowOutOfMemory(ctx);
            }
            plutovg_canvas_save(g);
            break;
        case Restore:
            if (colors.size() > 1) {
                colors.pop_back();
                plutovg_canvas_restore(g);
            }
            break;
        case BeginPath: plutovg_canvas_new_path(g); break;
        case ClosePath: plutovg_canvas_close_path(g); break;
        case Move: plutovg_canvas_move_to(g, p[0], p[1]); break;
        case Line: plutovg_canvas_line_to(g, p[0], p[1]); break;
        case Quad: plutovg_canvas_quad_to(g, p[0], p[1], p[2], p[3]); break;
        case Cubic: plutovg_canvas_cubic_to(g, p[0], p[1], p[2], p[3], p[4], p[5]); break;
        case Rect: plutovg_canvas_rect(g, p[0], p[1], p[2], p[3]); break;
        case Arc:
            plutovg_canvas_arc(g, p[0], p[1], p[2], p[3], p[4], argc > 5 && JS_ToBool(ctx, argv[5]));
            break;
        case Ellipse:
            // The yarn shadows and click ripples use full, axis-aligned ellipses.
            plutovg_canvas_ellipse(g, p[0], p[1], p[2], p[3]);
            break;
        case Translate: plutovg_canvas_translate(g, p[0], p[1]); break;
        case Scale: plutovg_canvas_scale(g, p[0], p[1]); break;
        case Rotate: plutovg_canvas_rotate(g, p[0]); break;
        case GetTransform: return transform(ctx, g);
        case ResetTransform: plutovg_canvas_reset_matrix(g); break;
        case Transform:
        case SetTransform: {
            plutovg_matrix_t m{p[0], p[1], p[2], p[3], p[4], p[5]};
            if (op == SetTransform) plutovg_canvas_set_matrix(g, &m);
            else plutovg_canvas_transform(g, &m);
            break;
        }
        // Canvas paths survive painting. The rig frequently follows fill()
        // with clip() or stroke() on the same outline.
        case Fill:
            plutovg_canvas_set_color(g, &colors.back().fill);
            plutovg_canvas_fill_preserve(g);
            break;
        case Stroke:
            plutovg_canvas_set_color(g, &colors.back().stroke);
            plutovg_canvas_stroke_preserve(g);
            break;
        case Clip: plutovg_canvas_clip_preserve(g); break;
        case GetAlpha: return JS_NewFloat64(ctx, plutovg_canvas_get_opacity(g));
        case SetAlpha:
            if (p[0] >= 0 && p[0] <= 1) plutovg_canvas_set_opacity(g, p[0]);
            break;
        case Width:
            if (p[0] > 0) plutovg_canvas_set_line_width(g, p[0]);
            break;
        case Cap:
        case Join:
        case FillColor:
        case StrokeColor: {
            const char* text = JS_ToCString(ctx, argv[0]);
            if (!text) return JS_EXCEPTION;
            std::string_view value(text);
            if (op == Cap) {
                plutovg_canvas_set_line_cap(g, value == "round" ? PLUTOVG_LINE_CAP_ROUND :
                    value == "square" ? PLUTOVG_LINE_CAP_SQUARE : PLUTOVG_LINE_CAP_BUTT);
            } else if (op == Join) {
                plutovg_canvas_set_line_join(g, value == "round" ? PLUTOVG_LINE_JOIN_ROUND :
                    value == "bevel" ? PLUTOVG_LINE_JOIN_BEVEL : PLUTOVG_LINE_JOIN_MITER);
            } else {
                auto& ink = colors.back();
                plutovg_color_parse(op == StrokeColor ? &ink.stroke : &ink.fill, text, -1);
            }
            JS_FreeCString(ctx, text);
            break;
        }
        }
        return JS_UNDEFINED;
    }

    Geometry geo{};

    // The rig closure holds all buffers until drawing has finished. Validate
    // bounds when binding arrays, before entering any unchecked pixel loop.
    template<class T>
    static T* buffer(JSContext* ctx, JSValueConst v, size_t count) {
        size_t bytes=0;
        auto* data=JS_GetArrayBuffer(ctx,&bytes,v);
        if(!data || count>bytes/sizeof(T)) throw std::runtime_error("Invalid rig array");
        return reinterpret_cast<T*>(data);
    }
    static JSValue kernel(JSContext* ctx,JSValueConst self,int argc,JSValueConst* argv,int magic) {
        auto* state=static_cast<State*>(JS_GetOpaque2(ctx,self,magic>>4));
        if(!state) return JS_EXCEPTION;
        auto& g=state->geo;
        auto canvas=state->canvas;
        if(!canvas) return JS_ThrowTypeError(ctx,"Missing drawing surface");
        auto number=[&](int i) {
            double n;
            if(i>=argc || JS_ToFloat64(ctx,&n,argv[i])<0 || !std::isfinite(n))
                throw std::runtime_error("Invalid rig argument");
            return n;
        };
        auto index=[&](int i) { return static_cast<int>(number(i)); };
        try {
            switch(magic&15) {
            case 0: {
                if(argc!=32) throw std::runtime_error("Missing samples");
                g.Z=index(0);
                if(g.Z<1 || g.Z>150) throw std::runtime_error("Invalid sample count");
                double** dest[]={&g.kA,&g.PA,&g.Uq,&g.pq,&g.Pq,&g.wq,&g.Bq,&g.$q,&g.xq,
                    &g.RA,&g.rV,&g.lV,&g.RV,&g.eV,&g.MV,&g.M,&g.depthVar,
                    &g.hA,&g.d,&g.DA,&g.n,&g.Y,&g.s,&g.q,&g.V,&g.r,&g.g,&g.C,&g.w};
                for(int i=0;i<29;i++)
                    *dest[i]=buffer<double>(ctx,argv[2+i],i<23?g.Z:i<25?g.l:g.Z*g.l);
                g.t=buffer<uint8_t>(ctx,argv[31],g.Z);
                auto get=[&](JSValueConst item,const char* name) {
                    int n=0;
                    auto v=JS_GetPropertyStr(ctx,item,name);
                    JS_ToInt32(ctx,&n,v);
                    JS_FreeValue(ctx,v);
                    return n;
                };
                g.IA.clear();
                int count=get(argv[1],"length");
                for(int i=0;i<count;++i) {
                    auto obj=JS_GetPropertyUint32(ctx,argv[1],i);
                    Part p{get(obj,"part"),get(obj,"a"),get(obj,"b"),get(obj,"rim")};
                    JS_FreeValue(ctx,obj);
                    if(p.part<0 || p.part>=9 || p.a<0 || p.b>=g.Z || p.b<p.a)
                        throw std::runtime_error("Invalid rig segment");
                    g.IA.push_back(p);
                }
                break;
            }
            case 1: g.vq(index(0)); break;
            case 2: return JS_NewFloat64(ctx,g.hq(number(0),number(1),index(2)));
            case 3: g.shadow(canvas,number(0),number(1),number(2),number(3),index(4)!=0); break;
            case 4: {
                if(argc!=29) throw std::runtime_error("Missing field data");
                g.FA=index(0); g.pA=index(1); g.mq=number(2); g.qV=number(3); g.uq=number(4);
                g.tipLX=number(5); g.tipLY=number(6); g.tipRX=number(7); g.tipRY=number(8);
                if(g.FA<1 || g.pA<1 || g.FA>4096 || g.pA>4096)
                    throw std::runtime_error("Invalid field size");
                size_t count=size_t(g.FA)*g.pA;
                g.xA=buffer<float>(ctx,argv[16],count);
                g.eA=buffer<float>(ctx,argv[17],count);
                g.yA=buffer<float>(ctx,argv[18],count);
                g.tq=buffer<int32_t>(ctx,argv[19],count*2);
                for(int i=0;i<9;++i) g.j[i]=buffer<float>(ctx,argv[20+i],count);
                g.field(index(9),number(10),number(11),number(12),number(13),index(14),number(15));
                break;
            }
            case 5:
                plutovg_canvas_set_color(canvas,&state->colors.back().fill);
                g.rim(canvas,number(0));
                break;
            case 6: {
                const auto paths=g.zq(g.xA,number(0),index(1),{0,0,g.FA-1,g.pA-1});
                plutovg_canvas_new_path(canvas);
                for(const auto& path:paths) {
                    size_t n=path.size();
                    if(n<4) continue;
                    plutovg_canvas_move_to(canvas,float((path[n-2]+path[0])*.5),float((path[n-1]+path[1])*.5));
                    for(size_t i=0;i<n;i+=2) {
                        size_t next=(i+2)%n;
                        plutovg_canvas_quad_to(canvas,float(path[i]),float(path[i+1]),
                            float((path[i]+path[next])*.5),float((path[i+1]+path[next+1])*.5));
                    }
                    plutovg_canvas_close_path(canvas);
                }
                break;
            }
            }
            return JS_UNDEFINED;
        } catch(const std::exception& error) { return JS_ThrowInternalError(ctx,"%s",error.what()); }
    }
    void bindKernels(JSClassID id) {
        const char* funcs[]={"samples","project","depth","shadow","field","rim","contour"};
        for(int i=0;i<7;++i)
            JS_SetPropertyStr(ctx,obj,funcs[i],JS_NewCFunctionMagic(ctx,kernel,funcs[i],0,
                              JS_CFUNC_generic_magic,(id<<4)|i));
        auto global=JS_GetGlobalObject(ctx);
        JS_SetPropertyStr(ctx,global,"__rig",JS_DupValue(ctx,obj));
        JS_FreeValue(ctx,global);
    }

    void bind() {
        JSClassID id = 0;
        JSRuntime* rt = JS_GetRuntime(ctx);
        JS_NewClassID(rt, &id);
        JSClassDef def{};
        def.class_name = "Canvas2D";
        if (JS_NewClass(rt, id, &def) < 0) throw std::runtime_error("Cannot register Canvas2D");
        obj = JS_NewObjectClass(ctx, id);
        if (JS_IsException(obj) || JS_SetOpaque(obj, this) < 0)
            throw std::runtime_error("Cannot create Canvas2D");
        bindKernels(id);
        auto function = [&](const char* name, int length, JSCFunctionMagic* fn) {
            return JS_NewCFunctionMagic(ctx, fn, name, length, JS_CFUNC_generic_magic, id);
        };
        auto method = [&](const char* name, int length, JSCFunctionMagic* fn) {
            if (JS_SetPropertyStr(ctx, obj, name, function(name, length, fn)) < 0)
                throw std::runtime_error("Cannot bind Canvas2D method");
        };
        auto style = [&](const char* name, JSCFunctionMagic* set, JSCFunctionMagic* get = nullptr) {
            JSAtom atom = JS_NewAtom(ctx, name);
            int result = JS_DefinePropertyGetSet(ctx, obj, atom,
                get ? function(name, 0, get) : JS_UNDEFINED, function(name, 1, set), JS_PROP_ENUMERABLE);
            JS_FreeAtom(ctx, atom);
            if (result < 0) throw std::runtime_error("Cannot bind Canvas2D style");
        };
        method("save", 0, draw<Save>);
        method("restore", 0, draw<Restore>);
        method("beginPath", 0, draw<BeginPath>);
        method("closePath", 0, draw<ClosePath>);
        method("moveTo", 2, draw<Move, 2>);
        method("lineTo", 2, draw<Line, 2>);
        method("quadraticCurveTo", 4, draw<Quad, 4>);
        method("bezierCurveTo", 6, draw<Cubic, 6>);
        method("rect", 4, draw<Rect, 4>);
        method("arc", 5, draw<Arc, 5>);
        method("ellipse", 7, draw<Ellipse, 7>);
        method("fill", 0, draw<Fill>);
        method("stroke", 0, draw<Stroke>);
        method("clip", 0, draw<Clip>);
        method("translate", 2, draw<Translate, 2>);
        method("scale", 2, draw<Scale, 2>);
        method("rotate", 1, draw<Rotate, 1>);
        method("transform", 6, draw<Transform, 6>);
        method("setTransform", 6, draw<SetTransform, 6>);
        method("getTransform", 0, draw<GetTransform>);
        method("resetTransform", 0, draw<ResetTransform>);
        style("globalAlpha", draw<SetAlpha, 1>, draw<GetAlpha>);
        style("lineWidth", draw<Width, 1>);
        style("lineCap", draw<Cap>);
        style("lineJoin", draw<Join>);
        style("fillStyle", draw<FillColor>);
        style("strokeStyle", draw<StrokeColor>);
    }
};

Canvas::Canvas(JSContext* ctx) : state(std::make_unique<State>(ctx)) {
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
    state->colors.assign(1, Ink{});
    // PlutoVG's native premultiplied ARGB32 is BGRA in little-endian memory.
    auto* surface = plutovg_surface_create_for_data(bitmap.pixels.data(), bitmap.width, bitmap.height,
                                                   bitmap.width * 4);
    if (!surface) throw std::runtime_error("Cannot create drawing surface");
    state->canvas = plutovg_canvas_create(surface);
    plutovg_surface_destroy(surface);
}

void Canvas::end() {
    if (state->canvas) plutovg_canvas_destroy(state->canvas);
    state->canvas = nullptr;
}
} // namespace cat
