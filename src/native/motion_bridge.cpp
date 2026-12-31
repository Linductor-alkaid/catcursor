#include "motion_bridge.h"
#include "yarn.h"
#include "gait.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <iterator>
#include <stdexcept>

namespace cat {
namespace {
using namespace motion;
constexpr double deg=3.141592653589793/180;
struct Field { const char* name; double rest=0; };
struct Group { int first; const char* name; Field fields[10]; };
constexpr Group groups[]={
    {RootX,"root",{{"x"},{"y"},{"z"},{"yaw"},{"pitch"},{"roll"},{"pivotY"},{"squash",1}}},
    {PelvisX,"pelvis",{{"x"},{"y",25},{"z",-15},{"roll"}}},
    {ChestX,"chest",{{"x"},{"y",27},{"z",13},{"roll"}}},
    {HeadX,"head",{{"x"},{"y",50},{"z",22},{"yaw"},{"pitch"},{"roll"}}},
    {LeftPitch,"earL",{{"pitch"},{"splay"}}}, {RightPitch,"earR",{{"pitch"},{"splay"}}},
    {FL,"legFL",{{"x",10},{"y"},{"z",17},{"curl"}}}, {FR,"legFR",{{"x",-10},{"y"},{"z",17},{"curl"}}},
    {BL,"legBL",{{"x",10},{"y"},{"z",-17},{"curl"}}}, {BR,"legBR",{{"x",-10},{"y"},{"z",-17},{"curl"}}},
    {Lift,"tail",{{"lift",35*deg},{"side"},{"curlUp",40*deg},{"curlSide"},{"wave"},{"phase"},{"ground",1}}},
    {Open,"eyes",{{"open",1},{"lookX"},{"lookY"},{"happy"},{"dizzy"},{"phase"}}},
    {Mouth,"mouth",{{"open"}}}, {Spinner,"spinner",{{"alpha"},{"phase"}}},
    {Shadow,"shadow",{{"alpha",1},{"scale",1}}},
    {Sleep,"fx",{{"zzz"},{"hearts"},{"stars"},{"impactL"},{"impactR"},{"purr"},{"meow"},{"loud",1},{"boil"},{"phase"}}},
};
constexpr int groupCount=std::size(groups);
constexpr int endOf(int g) { return g+1<groupCount ? groups[g+1].first : Count; }
static_assert([] {
    for(int g=0;g<groupCount;++g) {
        int n=0;
        for(const auto& f:groups[g].fields) if(f.name) ++n;
        if(groups[g].first+n!=endOf(g)) return false;
    }
    return true;
}());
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
enum Op { GaitPose, LivePose, AdvanceGait, StopGait, ShiftFeet, Rest, Clone, Idle, Mirror, Compile, Sample, Reset, Start, TakeYaw, Pursue, Update, Stretch, Strike, SetIdle,
                BallReset, BallLayout, BallX, BallY, BallSize, BallNear, BallHit, BallDrop,
                BallRelease, BallMove, BallStep, BallPublish };
struct Method { const char* name; Op op; int arity; };
constexpr Method methods[]={
    {"rest",Rest,0}, {"clone",Clone,1}, {"setIdle",SetIdle,1}, {"idle",Idle,1}, {"mirror",Mirror,1},
    {"compile",Compile,2}, {"sample",Sample,2}, {"reset",Reset,4}, {"start",Start,1},
    {"takeYaw",TakeYaw,0}, {"pursue",Pursue,20}, {"update",Update,24}, {"stretch",Stretch,3}, {"strike",Strike,6},
    {"gaitPose",GaitPose,3}, {"livePose",LivePose,1}, {"advanceGait",AdvanceGait,15},
    {"stopGait",StopGait,1}, {"shiftFeet",ShiftFeet,2},
    {"ballReset",BallReset,0}, {"ballLayout",BallLayout,4}, {"ballX",BallX,0}, {"ballY",BallY,0},
    {"ballSize",BallSize,0}, {"ballNear",BallNear,3}, {"ballHit",BallHit,5}, {"ballDrop",BallDrop,0},
    {"ballRelease",BallRelease,1}, {"ballMove",BallMove,3}, {"ballStep",BallStep,13}, {"ballPublish",BallPublish,6}
};
} // namespace

struct MotionBridge::State {
    Yarn& yarn;
    JSContext* ctx;
    JSAtom names[groupCount]{},fields[Count]{};
    Frame rest{},idlePose{},live{};
    Effects effects;
    Mixer mixer;
    Pursuit pursuit;
    Gait gait;
    std::vector<Curve> clips;
    JSValue obj=JS_UNDEFINED;
    State(JSContext* context,Yarn& ball):yarn(ball),ctx(context) {}
    ~State() {
        JS_SetContextOpaque(ctx,nullptr);
        JS_FreeValue(ctx,obj);
        for(auto a:names) JS_FreeAtom(ctx,a);
        for(auto a:fields) JS_FreeAtom(ctx,a);
    }
    void bind() {
        JS_SetContextOpaque(ctx,this);
        obj=JS_NewObject(ctx);
        if(JS_IsException(obj)) throw std::bad_alloc();
        for(int g=0;g<groupCount;++g) {
            names[g]=JS_NewAtom(ctx,groups[g].name);
            if(!names[g]) throw std::bad_alloc();
            for(int i=groups[g].first;i<endOf(g);++i) {
                auto field=groups[g].fields[i-groups[g].first];
                fields[i]=JS_NewAtom(ctx,field.name);
                if(!fields[i]) throw std::bad_alloc();
                rest[i]=field.rest;
            }
        }
        for(int i=0;i<int(std::size(methods));++i) {
            const auto& m=methods[i];
            auto fn=JS_NewCFunctionMagic(ctx,call,m.name,m.arity,JS_CFUNC_generic_magic,i);
            if(JS_IsException(fn) || JS_SetPropertyStr(ctx,obj,m.name,fn)<0) throw std::bad_alloc();
        }
    }
    Frame read(JSValueConst pose) const {
        Frame frame;
        for(int g=0;g<groupCount;++g) {
            Local group{ctx,JS_GetProperty(ctx,pose,names[g])};
            for(int i=groups[g].first;i<endOf(g);++i) {
                Local v{ctx,JS_GetProperty(ctx,group.value,fields[i])};
                frame[i]=numeric(ctx,v.value);
            }
        }
        return frame;
    }
    // For overlays, update the caller's pose in place. A new sampled pose
    // must own all its groups: species callbacks mutate them independently.
    JSValue write(const Frame& frame,JSValueConst target=JS_UNDEFINED,const Frame* before=nullptr) const {
        bool create=JS_IsUndefined(target);
        Local pose{ctx,create?JS_NewObject(ctx):JS_DupValue(ctx,target)};
        if(JS_IsException(pose.value)) return JS_EXCEPTION;
        for(int g=0;g<groupCount;++g) {
            const int first=groups[g].first;
            // Preserve signed zero. An unchanged group needs no QuickJS property access.
            if(before && !std::memcmp(&frame[first],&(*before)[first],(endOf(g)-first)*sizeof(double))) continue;
            Local group{ctx,create?JS_NewObject(ctx):JS_GetProperty(ctx,pose.value,names[g])};
            if(JS_IsException(group.value)) return JS_EXCEPTION;
            for(int i=groups[g].first;i<endOf(g);++i)
                if((!before || std::memcmp(&frame[i],&(*before)[i],sizeof(double))) &&
                   JS_SetProperty(ctx,group.value,fields[i],JS_NewFloat64(ctx,frame[i]))<0) return JS_EXCEPTION;
            if(create && JS_SetProperty(ctx,pose.value,names[g],group.release())<0) return JS_EXCEPTION;
        }
        return pose.release();
    }
    JSValue compile(JSValueConst keys,JSValueConst delays) {
        int64_t count;
        if(JS_GetLength(ctx,keys,&count)<0 || count<2 || count>1024) throw std::invalid_argument("Invalid clip size");
        Curve curve;
        curve.keys.reserve(count);
        for(int i=0;i<count;++i) {
            Local key{ctx,JS_GetPropertyUint32(ctx,keys,i)};
            Local time{ctx,JS_GetPropertyUint32(ctx,key.value,0)},pose{ctx,JS_GetPropertyUint32(ctx,key.value,1)},
                  type{ctx,JS_GetPropertyUint32(ctx,key.value,2)};
            curve.keys.push_back({numeric(ctx,time.value),JS_IsBool(type.value) && JS_ToBool(ctx,type.value),read(pose.value)});
        }
        for(int g=0;g<groupCount;++g) {
            Local lag{ctx,JS_GetProperty(ctx,delays,names[g])};
            double d=JS_IsUndefined(lag.value)?0:numeric(ctx,lag.value);
            if(!curve.tracks.empty() && curve.tracks.back().delay==d) curve.tracks.back().end=endOf(g);
            else curve.tracks.push_back({groups[g].first,endOf(g),d});
        }
        curve.prepare();
        clips.push_back(std::move(curve));
        return JS_NewInt32(ctx,int(clips.size()-1));
    }
    static JSValue call(JSContext* ctx,JSValueConst,int argc,JSValueConst* args,int index) {
        const auto& method=methods[index];
        auto op=method.op;
        if(argc!=method.arity && !(op==Sample && argc==4))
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
            if(!out || bytes<6*sizeof(double)) throw std::invalid_argument("Invalid gait buffer");
            return out;
        };
        auto sample=[&](int i){
            double id=num(i);
            if(id<0 || id>=self.clips.size() || id!=std::floor(id)) throw std::invalid_argument("Invalid clip");
            return self.clips[size_t(id)].sample(num(1));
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
            case SetIdle: self.idlePose=self.read(args[0]); return JS_UNDEFINED;
            case Idle: { Frame p=self.idlePose; idle(p,num(0)); return self.write(p); }
            case Rest: return self.write(self.rest);
            case Compile: return self.compile(args[0],args[1]);
            case Sample: {
                Frame frame=sample(0);
                if(argc==4) blend(frame,sample(2),num(3));
                return self.write(frame);
            }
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
            case GaitPose: case LivePose: {
                Frame frame=self.rest;
                if(op==LivePose) gait.sampleLive(frame,kind(0));
                else Gait::sample(frame,kind(0),num(1)!=0,num(2));
                return self.write(frame);
            }
            case StopGait: gait.stop(num(0)!=0); return JS_UNDEFINED;
            case ShiftFeet: gait.translate(num(0),num(1)); return JS_UNDEFINED;
            case AdvanceGait: {
                auto out=gaitBuffer(0);
                const Gait::Input input{num(3),num(4),num(5),num(6),num(7),num(8),num(9),
                                        num(10)!=0,num(11)!=0,num(12)!=0,num(13)!=0};
                const double transition=gait.advance(input,num(1),kind(2),num(14));
                if(transition) mixer.start(transition);
                const double result[]={double(gait.mode),gait.speed,gait.idleTime,gait.slip};
                std::memcpy(out,result,sizeof result);
                return JS_UNDEFINED;
            }
            case Update: {
                const auto& m=gait.movement;
                const Follow follow{m.vx,m.vz,m.turn,m.yaw,num(2),num(3),num(4),num(5),m.reduced,num(6)!=0};
                const double mask=num(8);
                if(mask<0 || mask>3 || mask!=std::floor(mask)) throw std::invalid_argument("Invalid paw mask");
                const Gait::Contact contact{num(7)!=0,int(mask),num(9),num(10),num(11),num(12),num(13),
                                            num(14),num(15),num(16),num(17)};
                const double dt=num(1),wake=num(18);
                auto out=gaitBuffer(19);
                Frame p;
                if(!JS_IsNull(args[0])) p=self.read(args[0]);
                else if(gait.mode==Gait::Idle || (m.reduced && gait.slip>0)) {
                    p=self.idlePose;
                    idle(p,m.reduced?0:gait.idleTime-std::floor(gait.idleTime));
                } else {
                    p=self.rest;
                    gait.sampleLive(p,kind(20));
                }
                mixer.update(p,dt,follow);
                const auto grip=gait.place(p,dt,follow,contact,wake);
                const double result[]={grip.x,grip.z};
                std::memcpy(out+4*sizeof(double),result,sizeof result);
                self.effects.tick(p,dt,num(21)!=0,num(22)!=0,num(23)!=0);
                self.live=p;
                return JS_NewFloat64(ctx,p[Yaw]);
            }
            case Start: mixer.start(num(0)); return JS_UNDEFINED;
            case TakeYaw: return JS_NewFloat64(ctx,mixer.takeYaw());
            }
            const Frame before=self.read(args[0]);
            Frame p=before;
            switch(op) {
            case Clone: return self.write(p);
            case Mirror: mirror(p); return self.write(p);
            case Reset:
                self.pursuit={}; gait={}; gait.rabbitStart=kind(1)==Gait::Rabbit;
                self.live=p; self.effects={num(2),num(3)};
                mixer={}; mixer.previous=mixer.current=p; return JS_UNDEFINED;
            case Stretch: stretch(p,self.read(args[1]),num(2)); break;
            case Strike: {
                double mask=num(3);
                if(mask!=1 && mask!=2 && mask!=3) throw std::invalid_argument("Invalid paw mask");
                strike(p,self.read(args[1]),self.read(args[2]),int(mask),num(4),num(5));
                break;
            }
            default: throw std::invalid_argument("Invalid motion operation");
            }
            return self.write(p,args[0],&before);
        } catch(const std::exception& e) { return JS_ThrowInternalError(ctx,"%s",e.what()); }
    }
};
MotionBridge::MotionBridge(JSContext* ctx,Yarn& yarn):state(std::make_unique<State>(ctx,yarn)) { state->bind(); }
MotionBridge::~MotionBridge()=default;
motion::Frame MotionBridge::readPose(JSContext* ctx,JSValueConst pose) {
    auto* state=static_cast<State*>(JS_GetContextOpaque(ctx));
    if(!state) throw std::runtime_error("No animation state");
    // Gallery poses never overwrite the last live tick, even across repeated draws.
    return JS_IsNull(pose)?state->live:state->read(pose);
}
JSValue MotionBridge::object() const { return state->obj; }
} // namespace cat
