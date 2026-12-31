#include "motion_bridge.h"
#include "yarn.h"
#include "clips.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <iterator>
#include <stdexcept>

namespace cat {
namespace {
using namespace motion;
struct Local {
    JSContext* ctx;
    JSValue value;
    ~Local() { JS_FreeValue(ctx,value); }
    JSValue release() { auto v=value; value=JS_UNDEFINED; return v; }
};
double numeric(JSContext* ctx,JSValueConst value) {
    double n;
    if(!JS_IsNumber(value) || JS_ToFloat64(ctx,&n,value)<0 || !std::isfinite(n))
        throw std::invalid_argument("Invalid animation channel");
    return n;
}
enum Op { Catalog, Reset, Retrigger, AdvanceGait, StopGait, ShiftFeet, Start, TakeYaw, Pursue, Update,
                BallReset, BallLayout, BallX, BallY, BallSize, BallNear, BallHit, BallDrop,
                BallRelease, BallMove, BallStep, BallPublish };
struct Method { const char* name; Op op; int arity; };
constexpr Method methods[]={
    {"catalog",Catalog,0}, {"reset",Reset,1}, {"retrigger",Retrigger,1}, {"start",Start,1},
    {"takeYaw",TakeYaw,0}, {"pursue",Pursue,20}, {"update",Update,23}, {"advanceGait",AdvanceGait,14},
    {"stopGait",StopGait,1}, {"shiftFeet",ShiftFeet,2},
    {"ballReset",BallReset,0}, {"ballLayout",BallLayout,4}, {"ballX",BallX,0}, {"ballY",BallY,0},
    {"ballSize",BallSize,0}, {"ballNear",BallNear,3}, {"ballHit",BallHit,5}, {"ballDrop",BallDrop,0},
    {"ballRelease",BallRelease,1}, {"ballMove",BallMove,3}, {"ballStep",BallStep,13}, {"ballPublish",BallPublish,6}
};
} // namespace

struct MotionBridge::State {
    Yarn& yarn;
    JSContext* ctx;
    Frame live{};
    Gait::Kind species=Gait::Cat;
    Effects effects;
    Mixer mixer;
    Pursuit pursuit;
    Gait gait;
    JSValue obj=JS_UNDEFINED;
    State(JSContext* context,Yarn& ball):yarn(ball),ctx(context) {}
    ~State() {
        JS_SetContextOpaque(ctx,nullptr);
        JS_FreeValue(ctx,obj);
    }
    void bind() {
        JS_SetContextOpaque(ctx,this);
        obj=JS_NewObject(ctx);
        if(JS_IsException(obj)) throw std::bad_alloc();
        for(int i=0;i<int(std::size(methods));++i) {
            const auto& m=methods[i];
            auto fn=JS_NewCFunctionMagic(ctx,call,m.name,m.arity,JS_CFUNC_generic_magic,i);
            if(JS_IsException(fn) || JS_SetPropertyStr(ctx,obj,m.name,fn)<0) throw std::bad_alloc();
        }
    }
    JSValue definitions() const {
        Local result{ctx,JS_NewObject(ctx)};
        if(JS_IsException(result.value)) return JS_EXCEPTION;
        for(int i=0;i<int(Clip::Count);++i) {
            Local clip{ctx,JS_NewObject(ctx)};
            if(JS_IsException(clip.value) ||
               JS_SetPropertyStr(ctx,clip.value,"id",JS_NewInt32(ctx,i))<0 ||
               JS_SetPropertyStr(ctx,clip.value,"duration",JS_NewFloat64(ctx,catalog[i].duration))<0 ||
               JS_SetPropertyStr(ctx,result.value,catalog[i].name,clip.release())<0) return JS_EXCEPTION;
        }
        return result.release();
    }
    JSValue reset(Gait::Kind kind) {
        species=kind;
        const auto times=timing(kind);
        pursuit={}; gait={}; gait.rabbitStart=kind==Gait::Rabbit;
        live=sampleClip(kind,Clip::Idle,0); effects={times.spin0,times.spin};
        mixer={}; mixer.previous=mixer.current=live;
        Local result{ctx,JS_NewObject(ctx)};
        if(JS_IsException(result.value)) return JS_EXCEPTION;
        auto set=[&](const char* name,double value) {
            return JS_SetPropertyStr(ctx,result.value,name,JS_NewFloat64(ctx,value))>=0;
        };
        if(!set("sitAt",times.sitAt) || !set("riseAt",times.riseAt) ||
           !set("hit",hitTime) || !set("reach",reachZ+1.8)) return JS_EXCEPTION;
        return result.release();
    }
    static JSValue call(JSContext* ctx,JSValueConst,int argc,JSValueConst* args,int index) {
        const auto& method=methods[index];
        auto op=method.op;
        if(argc!=method.arity)
            return JS_ThrowTypeError(ctx,"Invalid arguments to motion.%s",method.name);
        auto* state=static_cast<State*>(JS_GetContextOpaque(ctx));
        if(!state) return JS_ThrowInternalError(ctx,"No animation state");
        auto& self=*state;
        auto& mixer=self.mixer;
        auto& ball=self.yarn;
        auto& gait=self.gait;
        auto num=[&](int i){ return numeric(ctx,args[i]); };
        auto kind=[&](int i) {
            double value=num(i);
            if(value<Gait::Cat || value>Gait::Rabbit || value!=std::floor(value))
                throw std::invalid_argument("Invalid gait kind");
            return Gait::Kind(int(value));
        };
        auto gaitBuffer=[&](int i) {
            size_t bytes=0;
            auto out=JS_GetArrayBuffer(ctx,&bytes,args[i]);
            if(!out || bytes<4*sizeof(double)) throw std::invalid_argument("Invalid gait buffer");
            return out;
        };
        try {
            switch(op) {
            case BallReset: ball=Yarn{}; return JS_UNDEFINED;
            case BallLayout: ball.layout(num(0),num(1),num(2),num(3)!=0); return JS_UNDEFINED;
            case BallX: return JS_NewFloat64(ctx,ball.centerX());
            case BallY: return JS_NewFloat64(ctx,ball.centerY());
            case BallSize: return JS_NewFloat64(ctx,ball.size());
            case BallNear: return JS_NewBool(ctx,ball.nearPointer(num(0),num(1),num(2)!=0));
            case BallHit: ball.hit(num(0),num(1),num(2),num(3),int(std::clamp(num(4),-1.,1.))); return JS_UNDEFINED;
            case BallDrop: ball.drop(); return JS_UNDEFINED;
            case BallRelease: ball.release(num(0)!=0); return JS_UNDEFINED;
            case BallMove: ball.translate(num(0),num(1),num(2)!=0); return JS_UNDEFINED;
            case BallStep:
                ball.step(num(0),{num(1),num(2),num(3),num(4)},{num(5)!=0,num(6),num(7),num(8)},
                          num(9),num(10),num(11),num(12)!=0);
                return JS_UNDEFINED;
            case BallPublish: {
                size_t bytes=0;
                auto out=JS_GetArrayBuffer(ctx,&bytes,args[0]);
                if(!out || bytes<Yarn::outputSize*sizeof(double)) throw std::invalid_argument("Invalid scene buffer");
                ball.publish(reinterpret_cast<double*>(out),num(1),num(2)!=0,num(3)!=0,num(4)!=0,num(5));
                return JS_UNDEFINED;
            }
            case Catalog: return self.definitions();
            case Reset: return self.reset(kind(0));
            case Retrigger: return JS_NewFloat64(ctx,retrigger(num(0)));
            case Pursue: {
                size_t bytes=0;
                auto out=JS_GetArrayBuffer(ctx,&bytes,args[0]);
                if(!out || bytes<9*sizeof(double)) throw std::invalid_argument("Invalid pursuit buffer");
                Pursuit::State p{num(2),num(3),num(4),num(5),num(6),num(7),num(8)};
                self.pursuit.advance(p,num(1),{num(9),num(10),num(11),num(12),num(13),num(14),
                                             num(15),num(16),num(17),num(18),num(19)});
                const double result[]={p.x,p.z,p.yaw,p.goal,p.turn,p.dashSpeed,p.dashMax,p.vx,p.vz};
                std::memcpy(out,result,sizeof result);
                return JS_UNDEFINED;
            }
            case StopGait: gait.stop(num(0)!=0); return JS_UNDEFINED;
            case ShiftFeet: gait.translate(num(0),num(1)); return JS_UNDEFINED;
            case AdvanceGait: {
                auto out=gaitBuffer(0);
                const Gait::Input input{num(3),num(4),num(5),num(6),num(7),num(8),num(9),
                                        num(10)!=0,num(11)!=0,num(12)!=0,num(13)!=0};
                self.species=kind(2);
                const double transition=gait.advance(input,num(1),self.species,catalog[int(Clip::Idle)].duration);
                if(transition) mixer.start(transition);
                const double result[]={double(gait.mode),gait.speed};
                std::memcpy(out,result,sizeof result);
                return JS_UNDEFINED;
            }
            case Update: {
                auto out=gaitBuffer(0);
                const double dt=num(1),id=num(2),mask=num(10);
                if(id<0 || id>=int(Clip::Count) || id!=std::floor(id)) throw std::invalid_argument("Invalid clip");
                if(mask<0 || mask>3 || mask!=std::floor(mask)) throw std::invalid_argument("Invalid paw mask");
                const auto clip=Clip(int(id));
                const auto& m=gait.movement;
                const bool seated=clip==Clip::Sit || clip==Clip::Loading;
                const double weight=clip==Clip::Idle && !m.reduced?1:seated?.25:0;
                const Follow follow{m.vx,m.vz,m.turn,m.yaw,num(5),num(6),num(7),weight,m.reduced,num(14)!=0};
                Gait::Contact contact{clip==Clip::Idle || seated,int(mask),num(11),num(12),num(17),num(13),hitTime,0,0,0,0};
                const Layers layers{clip,num(3),num(4),follow.hitting,num(15)!=0,num(16),num(18),num(19),num(20),num(21),num(22)};
                Frame p=compose(self.species,gait,layers,contact);
                mixer.update(p,dt,follow);
                const auto grip=gait.place(p,dt,follow,contact,num(8));
                const double result[]={grip.x,grip.z};
                std::memcpy(out+2*sizeof(double),result,sizeof result);
                const bool dizzy=clip==Clip::SpinFall;
                self.effects.tick(p,dt,clip==Clip::Sleep || clip==Clip::Purr || dizzy,dizzy,num(9)!=0);
                self.live=p;
                return JS_NewFloat64(ctx,p[Yaw]);
            }
            case Start: mixer.start(num(0)); return JS_UNDEFINED;
            case TakeYaw: return JS_NewFloat64(ctx,mixer.takeYaw());
            }
            throw std::invalid_argument("Invalid motion operation");
        } catch(const std::exception& e) { return JS_ThrowInternalError(ctx,"%s",e.what()); }
    }
};
MotionBridge::MotionBridge(JSContext* ctx,Yarn& yarn):state(std::make_unique<State>(ctx,yarn)) { state->bind(); }
MotionBridge::~MotionBridge()=default;
motion::Frame MotionBridge::livePose(JSContext* ctx) {
    auto* state=static_cast<State*>(JS_GetContextOpaque(ctx));
    if(!state) throw std::runtime_error("No animation state");
    // Gallery poses never overwrite the last live tick, even across repeated draws.
    return state->live;
}
JSValue MotionBridge::object() const { return state->obj; }
} // namespace cat
