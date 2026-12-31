#include "motion_bridge.h"
#include "motion.h"
#include <cmath>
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
enum Op { Rest, Clone, Idle, Mirror, Compile, Sample, Reset, Start, TakeYaw, Update, Stretch, Strike };
struct Method { const char* name; Op op; int arity; };
constexpr Method methods[]={
    {"rest",Rest,0}, {"clone",Clone,1}, {"idle",Idle,2}, {"mirror",Mirror,1},
    {"compile",Compile,2}, {"sample",Sample,2}, {"reset",Reset,1}, {"start",Start,1},
    {"takeYaw",TakeYaw,0}, {"update",Update,12}, {"stretch",Stretch,3}, {"strike",Strike,6}
};
} // namespace

struct MotionBridge::State {
    JSContext* ctx;
    JSAtom names[groupCount]{},fields[Count]{};
    Frame rest{};
    Mixer mixer;
    std::vector<Curve> clips;
    JSValue obj=JS_UNDEFINED;
    explicit State(JSContext* context):ctx(context) {}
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
    JSValue write(const Frame& frame,JSValueConst target=JS_UNDEFINED) const {
        bool create=JS_IsUndefined(target);
        Local pose{ctx,create?JS_NewObject(ctx):JS_DupValue(ctx,target)};
        if(JS_IsException(pose.value)) return JS_EXCEPTION;
        for(int g=0;g<groupCount;++g) {
            Local group{ctx,create?JS_NewObject(ctx):JS_GetProperty(ctx,pose.value,names[g])};
            if(JS_IsException(group.value)) return JS_EXCEPTION;
            for(int i=groups[g].first;i<endOf(g);++i)
                if(JS_SetProperty(ctx,group.value,fields[i],JS_NewFloat64(ctx,frame[i]))<0) return JS_EXCEPTION;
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
        auto num=[&](int i){ return numeric(ctx,args[i]); };
        auto sample=[&](int i){
            double id=num(i);
            if(id<0 || id>=self.clips.size() || id!=std::floor(id)) throw std::invalid_argument("Invalid clip");
            return self.clips[size_t(id)].sample(num(1));
        };
        try {
            switch(op) {
            case Rest: return self.write(self.rest);
            case Compile: return self.compile(args[0],args[1]);
            case Sample: {
                Frame frame=sample(0);
                if(argc==4) blend(frame,sample(2),num(3));
                return self.write(frame);
            }
            case Start: mixer.start(num(0)); return JS_UNDEFINED;
            case TakeYaw: return JS_NewFloat64(ctx,mixer.takeYaw());
            }
            Frame p=self.read(args[0]);
            switch(op) {
            case Clone: return self.write(p);
            case Idle: idle(p,num(1)); return self.write(p);
            case Mirror: mirror(p); return self.write(p);
            case Reset: mixer={}; mixer.previous=mixer.current=p; return JS_UNDEFINED;
            case Update:
                mixer.update(p,num(1),{num(2),num(3),num(4),num(5),num(6),num(7),num(8),num(9),num(10)!=0,num(11)!=0});
                break;
            case Stretch: stretch(p,self.read(args[1]),num(2)); break;
            case Strike: {
                double mask=num(3);
                if(mask!=1 && mask!=2 && mask!=3) throw std::invalid_argument("Invalid paw mask");
                strike(p,self.read(args[1]),self.read(args[2]),int(mask),num(4),num(5));
                break;
            }
            default: throw std::invalid_argument("Invalid motion operation");
            }
            return self.write(p,args[0]);
        } catch(const std::exception& e) { return JS_ThrowInternalError(ctx,"%s",e.what()); }
    }
};
MotionBridge::MotionBridge(JSContext* ctx):state(std::make_unique<State>(ctx)) { state->bind(); }
MotionBridge::~MotionBridge()=default;
JSValue MotionBridge::object() const { return state->obj; }
} // namespace cat
