#include "engine.h"
#include "canvas.h"
#include "motion_bridge.h"
#include "yarn.h"
#include "rig.h"
#include "eui/audio.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <limits>
#include <stdexcept>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace cat {
namespace fs = std::filesystem;
namespace {
fs::path config() {
#ifdef _WIN32
    if (auto dir = _wgetenv(L"LOCALAPPDATA")) return fs::path(dir) / "CatCursorXi/settings.txt";
#else
    if (auto dir = std::getenv("XDG_CONFIG_HOME"); dir && *dir)
        return fs::path(dir) / "catcursor/settings.txt";
    if (auto home = std::getenv("HOME")) return fs::path(home) / ".config/catcursor/settings.txt";
#endif
    return {};
}
Point operator+(Point a, Point b) { return {a.x+b.x,a.y+b.y}; }
Point operator-(Point a, Point b) { return {a.x-b.x,a.y-b.y}; }
float length(Point p) { return std::hypot(p.x,p.y); }
Point contain(Point p, const std::vector<Area>& areas, float margin) {
    auto inside = [&](float x, float y) {
        for (auto r:areas)
            if (x>=r.left && y>=r.top && x<=r.right && y<=r.bottom) return true;
        return false;
    };
    if (inside(p.x-margin,p.y-margin) && inside(p.x+margin,p.y-margin) &&
        inside(p.x-margin,p.y+margin) && inside(p.x+margin,p.y+margin)) return p;
    Point best=p;
    float distance=std::numeric_limits<float>::max();
    for (auto r:areas) {
        float pad=std::min({margin,(r.right-r.left)*.5f,(r.bottom-r.top)*.5f});
        Point next{std::clamp(p.x,r.left+pad,r.right-pad),std::clamp(p.y,r.top+pad,r.bottom-pad)};
        if (length(next-p)<distance) {
            best=next;
            distance=length(next-p);
        }
    }
    return best;
}

} // namespace

void Settings::load() {
    std::ifstream in(config());
    std::string pet;
    int s,y,n,m;
    if (!(in>>pet>>s>>y>>n>>m)) return;
    auto c=std::find(std::begin(coats),std::end(coats),pet);
    if(c==std::end(coats) || n<50 || n>200 || m<0 || m>2) return;
    coat=int(c-std::begin(coats)); sound=s!=0; yarn=y!=0; scale=n; cursor=m;
}

void Settings::save() const {
    auto path=config();
    if (path.empty()) return;
    std::error_code ec;
    fs::create_directories(path.parent_path(),ec);
    if(ec) return;
    auto temp=path;
#ifdef _WIN32
    temp+="."+std::to_string(GetCurrentProcessId());
#else
    temp+="."+std::to_string(getpid());
#endif
    std::ofstream out(temp);
    out<<coats[coat]<<'\n'<<sound<<'\n'<<yarn<<'\n'<<scale<<'\n'<<cursor<<'\n';
    out.close();
    if(out) {
#ifdef _WIN32
        if(MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING)) return;
#else
        fs::rename(temp,path,ec);
        if(!ec) return;
#endif
    }
    fs::remove(temp,ec);
}

namespace {
// See scene.js dispatch(). No filesystem, network or timer modules are loaded.
enum Command { Reset, Layout, Recall, Move, Button, Wheel, Volume, Busy,
               Action, Hold, Tick, Translate, DrawPet, DrawToy, DrawClip };
struct Rig {
    // See scene.js publish(): 17 scene values, 15 projected yarn points,
    // then the frame count and duration for each of the 16 clips.
    static constexpr int tail = 17, catalog = tail + 2*15, clips = 16;
    double result[catalog + 2*clips]{};
    std::unique_ptr<JSRuntime,decltype(&JS_FreeRuntime)> runtime{JS_NewRuntime(),JS_FreeRuntime};
    std::unique_ptr<JSContext,decltype(&JS_FreeContext)> context{nullptr,JS_FreeContext};
    Yarn yarn;
    std::unique_ptr<Canvas> canvas;
    std::unique_ptr<MotionBridge> motion;
    JSValue dispatch=JS_UNDEFINED;

    void check(JSValue v) {
        if(!JS_IsException(v)) return;
        auto* ctx=context.get();
        auto ex=JS_GetException(ctx);
        auto text=JS_ToCString(ctx,ex);
        std::string message=text ? text : "Cat Cursor rig exception";
        if(text) JS_FreeCString(ctx,text);
        auto trace=JS_GetPropertyStr(ctx,ex,"stack");
        if(JS_IsString(trace)) {
            text=JS_ToCString(ctx,trace);
            if(text) { message+="\n"; message+=text; JS_FreeCString(ctx,text); }
        }
        JS_FreeValue(ctx,trace);
        JS_FreeValue(ctx,ex);
        throw std::runtime_error(message);
    }
    Rig() {
        if(!runtime) throw std::bad_alloc();
        JS_SetMemoryLimit(runtime.get(),64*1024*1024);
        JS_SetMaxStackSize(runtime.get(),512*1024);
        context.reset(JS_NewContext(runtime.get()));
        auto* ctx=context.get();
        if(!ctx) throw std::bad_alloc();
        canvas=std::make_unique<Canvas>(ctx,yarn);
        motion=std::make_unique<MotionBridge>(ctx,yarn);
        auto factory=JS_Eval(ctx,reinterpret_cast<const char*>(catRig),sizeof(catRig)-1,
                             "CatCursor",JS_EVAL_TYPE_GLOBAL);
        check(factory);
        JSValue args[]={JS_NewArrayBuffer(ctx,reinterpret_cast<uint8_t*>(result),sizeof(result),
                                        0,nullptr,nullptr,false),canvas->object(),motion->object()};
        dispatch=JS_Call(ctx,factory,JS_UNDEFINED,3,args);
        JS_FreeValue(ctx,args[0]);
        JS_FreeValue(ctx,factory);
        check(dispatch);
    }
    ~Rig() { JS_FreeValue(context.get(),dispatch); }
    std::string call(Command command, double a=0,double b=0,double c=0,double d=0,double e=0,double f=0) {
        auto* ctx=context.get();
        JSValue args[]={JS_NewInt32(ctx,command),JS_NewFloat64(ctx,a),JS_NewFloat64(ctx,b),
            JS_NewFloat64(ctx,c),JS_NewFloat64(ctx,d),JS_NewFloat64(ctx,e),JS_NewFloat64(ctx,f)};
        auto v=JS_Call(ctx,dispatch,JS_UNDEFINED,7,args);
        check(v);
        std::string name;
        if(JS_IsString(v)) {
            auto text=JS_ToCString(ctx,v);
            if(text) { name=text; JS_FreeCString(ctx,text); }
        }
        JS_FreeValue(ctx,v);
        return name;
    }
};
} // namespace

struct Engine::State {
    std::vector<Area> areas;
    Area viewport{0,0,1920,1080};
    Point origin{}, initialBall{};
    float dpi=1, volumeTime=0, audioAge=0;
    double sleepRemainder=0;
    int sleepTicks=0;
    void interrupt() { sleepTicks=0; sleepRemainder=0; moving=true; }
    bool moving=true, placed=false, initialFlash=false, loading=false, enabled=false;
    int scale=-1,coat=-1;
    std::unique_ptr<Rig> rig;
    std::unique_ptr<eui::audio::Player> audio;
    void play(const Settings& settings, const std::string& file) {
        if(file.empty() || !settings.sound) return;
        if(!audio) audio=std::make_unique<eui::audio::Player>();
        audioAge=0;
        if(audio->load("assets/audio/"+file+".mp3")) audio->play();
    }
    void sync(const Settings& s) {
        if(!rig || (s.scale==scale && s.coat==coat && s.yarn==enabled)) return;
        interrupt();
        enabled=s.yarn; scale=s.scale; coat=s.coat;
        rig->call(Layout,viewport.right-origin.x,viewport.bottom-origin.y,dpi,scale*.01,enabled,coat);
    }
    void read(Scene& s) {
        const auto* a=rig->result;
        s.pet=origin+Point{float(a[0]),float(a[1])};
        s.scale=float(a[2]);
        s.yaw=float(a[3]);
        s.clip=int(a[4]);
        const auto next=origin+Point{float(a[5]),float(a[6])};
        bool dirty=next.x!=s.ball.x || next.y!=s.ball.y || s.radius!=float(a[7]) ||
                   s.tail.size()!=size_t(a[9]) || s.lift!=float(a[15]) || a[13]!=0;
        s.ball=next; s.radius=float(a[7]); s.ballBehind=a[8]!=0;
        s.tail.resize(size_t(a[9]));
        for(size_t i=0;i<s.tail.size();++i) {
            auto t=origin+Point{float(a[Rig::tail+i*2]),float(a[Rig::tail+i*2+1])};
            if(length(t-s.tail[i])>.001f) dirty=true;
            s.tail[i]=t;
        }
        if(dirty) ++s.ballRevision;
        s.dragging=a[10]!=0; s.grip=float(a[11]);
        s.hits=unsigned(a[12]); s.lift=float(a[15]);
    }
};
Engine::Engine():state(std::make_unique<State>()) {}
Engine::~Engine()=default;
void Engine::bounds(std::vector<Area> areas,float dpi,Area screen) {
    auto& s=*state;
    if(areas.empty()) return;
    const auto oldOrigin=s.origin;
    const float oldDpi=s.dpi;
    s.areas=std::move(areas);
    s.viewport=screen.right>screen.left && screen.bottom>screen.top ? screen : s.areas.front();
    for(const auto& r:s.areas) {
        s.viewport.left=std::min(s.viewport.left,r.left);
        s.viewport.top=std::min(s.viewport.top,r.top);
        s.viewport.right=std::max(s.viewport.right,r.right);
        s.viewport.bottom=std::max(s.viewport.bottom,r.bottom);
    }
    s.dpi=std::clamp(dpi,.5f,6.f);
    s.origin={s.viewport.left,s.viewport.top};
    s.scale=-1;
    if(s.rig && (oldOrigin.x!=s.origin.x || oldOrigin.y!=s.origin.y || oldDpi!=s.dpi)) {
        s.initialBall=scene.ball;
        s.initialFlash=false;
        reset(scene.pointer);
    } else s.sync(settings);
}
void Engine::reset(Point p) {
    auto& s=*state;
    if(!s.rig) s.rig=std::make_unique<Rig>();
    s.sync(settings);
    scene.pointer=p;
    s.rig->call(Reset,p.x-s.origin.x,p.y-s.origin.y);
    s.rig->call(Busy,s.loading);
    s.rig->call(Tick,.0001);
    s.read(scene);
    s.interrupt();
    scene.sleepFrame=-1;
    ++scene.revision;
    if(s.placed) recall(s.initialBall,s.initialFlash);
}
void Engine::recall(Point p,bool flash) {
    auto& s=*state;
    s.placed=true; s.initialBall=p; s.initialFlash=flash;
    s.interrupt();
    if(!s.rig) return;
    s.sync(settings);
    p=contain(p,s.areas,scene.radius+5*s.dpi);
    s.rig->call(Recall,p.x-s.origin.x,p.y-s.origin.y);
    s.read(scene);
    scene.flash=flash?1.4f:0;
    ++scene.ballRevision;
}
void Engine::move(Point p) {
    auto& s=*state;
    if(!s.rig) { reset(p); return; }
    if(length(p-scene.pointer)<.001f) return;
    scene.pointer=p;
    s.rig->call(Move,p.x-s.origin.x,p.y-s.origin.y);
    s.interrupt();
}
bool Engine::hit(Point p) const {
    if(!settings.yarn) return false;
    if(length(p-scene.ball)<=scene.radius+3*state->dpi) return true;
    for(auto t:scene.tail) if(length(p-t)<=std::max(5*state->dpi,scene.radius/3)) return true;
    return false;
}
void Engine::button(Point p,int button,bool down,bool ctrl) {
    move(p);
    state->sync(settings);
    state->rig->call(Button,button,down,ctrl);
    state->read(scene);
    state->interrupt();
}
void Engine::hold(bool grab) {
    state->interrupt();
    if(state->rig) state->rig->call(Hold,grab);
}
void Engine::wheel(float delta) {
    state->interrupt();
    if(state->rig) state->rig->call(Wheel,delta);
}
void Engine::volume(int value) {
    state->interrupt();
    const int before=scene.volume;
    scene.volume=std::clamp(value,-1,100);
    state->volumeTime=1.35f;
    if(state->rig) state->rig->call(Volume,value>=0 && value>before);
}
void Engine::busy(bool on) {
    state->interrupt();
    state->loading=on;
    if(state->rig) state->rig->call(Busy,on);
}
void Engine::action(int i) {
    state->interrupt();
    if(i<0 || i>=int(std::size(labels)) || !state->rig) return;
    if(i==4) settings.yarn=true;
    state->sync(settings);
    state->rig->call(Action,i);
}
void Engine::tick(float dt) {
    if(!(dt>0) || !state->rig) return;
    dt=std::min(dt,.25f);
    auto& s=*state;
    s.sync(settings);
    if(s.audio && (!settings.sound || ((s.audioAge+=dt)>1.5f && !s.audio->playing()))) s.audio.reset();
    s.volumeTime-=dt;
    if(s.volumeTime<=0) scene.volume=-2;
    auto old=scene.pet;
    // After settling, integrate the original 3.6 s sleep loop at 20 Hz.
    // Accumulate fractional time so timer jitter never slows the animation.
    // Input interrupts immediately, even between two scheduled sleep frames.
    double elapsed=dt;
    if(scene.clip==6 && !s.moving) {
        s.sleepRemainder+=elapsed;
        int steps=int(s.sleepRemainder*20);
        if(!steps) return;
        s.sleepTicks+=steps;
        elapsed=steps/20.;
        s.sleepRemainder-=elapsed;
    } else s.interrupt();
    auto sound=s.rig->call(Tick,elapsed);
    s.read(scene);
    ++scene.revision;
    const auto* a=s.rig->result;
    if(settings.yarn && !scene.dragging && !s.areas.empty()) {
        Point floor={scene.ball.x,s.origin.y+float(a[14])};
        Point delta=contain(floor,s.areas,scene.radius+5*s.dpi)-floor;
        if(length(delta)>.001f) {
            s.rig->call(Translate,delta.x,delta.y);
            s.read(scene);
        }
    }
    if(scene.flash>0) {
        scene.flash=std::max(0.f,scene.flash-dt);
        ++scene.ballRevision;
    }
    s.moving=length(old-scene.pet)>.01f || scene.dragging || a[13]!=0 || a[16]>0 || scene.flash>0;
    scene.sleepFrame=scene.clip==6 && !s.moving && s.sleepTicks>=10 ? s.sleepTicks%72 : -1;
    s.play(settings,sound);
}
int Engine::delay() const {
    if(state->moving) return 16;
    if(scene.clip==6) return 50;
    if(scene.clip==0 || scene.clip==3 || scene.clip==5) return 33;
    return 16;
}
ClipInfo Engine::clipInfo(int clip) const {
    if(!state->rig || clip<0 || clip>=Rig::clips) throw std::invalid_argument("Invalid clip");
    const double* data=state->rig->result+Rig::catalog+2*clip;
    return {int(data[0]),float(data[1])};
}
void Engine::sample(Bitmap& b,int clip,int direction,int frame,bool bones,int side) {
    if(!state->rig || clip<0 || clip>=Rig::clips || side<32 || side>2048) throw std::invalid_argument("Invalid preview");
    state->sync(settings);
    b.width=b.height=side;
    b.x=-side/2; b.y=-side*3/4;
    b.pixels.assign(size_t(side)*side*4,0);
    auto& rig=*state->rig;
    rig.canvas->begin(b);
    rig.call(DrawClip,clip,direction,frame,bones,side);
    rig.canvas->end();
    ++b.revision;
}
void Engine::paint(Bitmap& bitmap,bool yarn) const {
    if(!state->rig) return;
    auto& rig=*state->rig;
    rig.canvas->begin(bitmap);
    rig.call(yarn?DrawToy:DrawPet,-bitmap.x,-bitmap.y,scene.flash);
    rig.canvas->end();
}
} // namespace cat
