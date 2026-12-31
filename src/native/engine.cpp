#include "engine.h"
#include "workshop.h"
#include "audio.h"
#include "canvas.h"
#include "clips.h"
#include "scene.h"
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

fs::path workshop::library() {
    auto file=config();
    return file.empty()?fs::path{}:file.parent_path()/"workshop";
}

const workshop::RigStyle* Settings::rigStyle() const {
    return pack && pack->rig ? &*pack->rig : nullptr;
}
int Settings::baseCoat() const {
    auto style=rigStyle();
    return style?style->base:coat;
}

void Settings::load() {
    std::ifstream in(config());
    std::string pet;
    int s,y,n,m;
    if (!(in>>pet>>s>>y>>n>>m)) return;
    auto c=std::find(std::begin(coats),std::end(coats),pet);
    if(c==std::end(coats) || n<50 || n>200 || m<0 || m>2) return;
    coat=int(c-std::begin(coats)); sound=s!=0; yarn=y!=0; scale=n; cursor=m;
    std::string id;
    if(!(in>>id)) pack.reset(); // Original five-line settings.
    else {
        uint32_t revision=0;
        in>>revision;
        if(pack && pack->id==id && pack->revision==revision) return;
        try { pack=workshop::load(id); }
        catch(const std::runtime_error&) { pack.reset(); }
    }
}

bool Settings::save() const {
    auto path=config();
    if (path.empty()) return false;
    std::error_code ec;
    fs::create_directories(path.parent_path(),ec);
    if(ec) return false;
    auto temp=path;
#ifdef _WIN32
    temp+="."+std::to_string(GetCurrentProcessId());
#else
    temp+="."+std::to_string(getpid());
#endif
    std::ofstream out(temp);
    out<<coats[coat]<<'\n'<<sound<<'\n'<<yarn<<'\n'<<scale<<'\n'<<cursor<<'\n';
    if(pack) out<<pack->id<<' '<<pack->revision<<'\n';
    out.close();
    if(out) {
#ifdef _WIN32
        if(MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING)) return true;
#else
        fs::rename(temp,path,ec);
        if(!ec) return true;
#endif
    }
    fs::remove(temp,ec);
    return false;
}

struct Engine::State {
    std::vector<Area> areas;
    Area viewport{0,0,1920,1080};
    Point origin{}, initialBall{};
    float dpi=1, volumeTime=0;
    double sleepRemainder=0;
    int sleepTicks=0;
    void interrupt() { sleepTicks=0; sleepRemainder=0; moving=true; }
    bool moving=true, placed=false, initialFlash=false, loading=false, enabled=false;
    int scale=-1,coat=-1;
    std::unique_ptr<Rig> rig;
    Canvas canvas;
    Yarn::Snapshot ball{};
    using Audio=AudioWorker<eui::audio::Player>;
    std::unique_ptr<Audio> audio;
    float audioLife=0;
    void stopAudio() {
        if(audioLife>0) audio->submit({});
        audioLife=0;
    }
    void play(std::string file) {
        if(file.empty()) return;
        if(!audio) {
            try { audio=std::make_unique<Audio>(); }
            catch(const std::system_error&) { return; }
        }
        audioLife=30;
        audio->submit(std::move(file));
    }
    void sync(const Settings& s) {
        if(!rig || (s.scale==scale && s.baseCoat()==coat && s.yarn==enabled)) return;
        interrupt();
        enabled=s.yarn; scale=s.scale; coat=s.baseCoat();
        rig->layout(viewport.right-origin.x,viewport.bottom-origin.y,dpi,scale*.01,enabled,coat);
    }
    void read(Scene& s) {
        const auto& out=rig->animal().output();
        s.pet=origin+Point{float(out.pet.x*dpi),float(out.pet.y*dpi)};
        s.scale=float(out.pet.scale*dpi);
        s.yaw=float(out.pet.yaw);
        s.clip=int(out.state);
        ball=rig->snapshot();
        const auto next=origin+Point{float(ball.x),float(ball.y)};
        bool dirty=next.x!=s.ball.x || next.y!=s.ball.y || s.radius!=float(ball.radius) ||
                   s.tail.size()!=ball.tail.size() || s.lift!=float(ball.lift) || ball.moving;
        s.ball=next; s.radius=float(ball.radius); s.ballBehind=ball.behind;
        s.tail.resize(ball.tail.size());
        for(size_t i=0;i<s.tail.size();++i) {
            auto t=origin+Point{float(ball.tail[i].x),float(ball.tail[i].y)};
            if(length(t-s.tail[i])>.001f) dirty=true;
            s.tail[i]=t;
        }
        if(dirty) ++s.ballRevision;
        s.dragging=rig->dragging(); s.grip=float(out.grip.amount);
        s.hits=rig->hits; s.lift=float(ball.lift);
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
    s.rig->reset(p.x-s.origin.x,p.y-s.origin.y);
    s.rig->loading=s.loading;
    s.rig->tick(.0001);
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
    s.rig->recall(p.x-s.origin.x,p.y-s.origin.y);
    s.read(scene);
    scene.flash=flash?1.4f:0;
    ++scene.ballRevision;
}
void Engine::move(Point p) {
    auto& s=*state;
    if(!s.rig) { reset(p); return; }
    if(length(p-scene.pointer)<.001f) return;
    scene.pointer=p;
    s.rig->move(p.x-s.origin.x,p.y-s.origin.y);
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
    state->rig->button(button,down,ctrl);
    state->read(scene);
    state->interrupt();
}
void Engine::hold(bool grab) {
    state->interrupt();
    if(state->rig) state->rig->hold(grab);
}
void Engine::wheel(float delta) {
    state->interrupt();
    if(state->rig) state->rig->wheel(delta);
}
void Engine::volume(int value) {
    state->interrupt();
    const int before=scene.volume;
    scene.volume=std::clamp(value,-1,100);
    state->volumeTime=1.35f;
    if(state->rig) state->rig->volume(value>=0 && value>before);
}
void Engine::busy(bool on) {
    state->interrupt();
    state->loading=on;
    if(state->rig) state->rig->loading=on;
}
void Engine::action(int i) {
    state->interrupt();
    if(i<0 || i>=int(std::size(labels)) || !state->rig) return;
    if(i==4) settings.yarn=true;
    state->sync(settings);
    state->rig->action(i);
}
void Engine::stopAudio() { state->stopAudio(); }
void Engine::tick(float dt) {
    if(!(dt>0) || !state->rig) return;
    dt=std::min(dt,.25f);
    auto& s=*state;
    s.sync(settings);
    if(s.audioLife>0) {
        if(!settings.sound || dt>=s.audioLife) s.stopAudio();
        else s.audioLife-=dt;
    }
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
    auto sound=s.rig->tick(elapsed);
    s.read(scene);
    ++scene.revision;
    if(settings.yarn && !scene.dragging && !s.areas.empty()) {
        Point floor={scene.ball.x,s.origin.y+float(s.ball.floorY)};
        Point delta=contain(floor,s.areas,scene.radius+5*s.dpi)-floor;
        if(length(delta)>.001f) {
            s.rig->translate(delta.x,delta.y);
            s.read(scene);
        }
    }
    if(scene.flash>0) {
        scene.flash=std::max(0.f,scene.flash-dt);
        ++scene.ballRevision;
    }
    s.moving=length(old-scene.pet)>.01f || scene.dragging || s.ball.moving || !s.rig->ripples.empty() || scene.flash>0;
    scene.sleepFrame=scene.clip==6 && !s.moving && s.sleepTicks>=10 ? s.sleepTicks%72 : -1;
    if(settings.sound) s.play(std::move(sound));
}
int Engine::delay() const {
    if(state->moving) return 16;
    if(scene.clip==6) return 50;
    if(scene.clip==0 || scene.clip==3 || scene.clip==5) return 33;
    return 16;
}
ClipInfo Engine::clipInfo(int clip) const { return clipInfo(clip,false); }
ClipInfo Engine::clipInfo(int clip,bool bones) const {
    if(!state->rig || clip<0 || clip>=int(motion::Clip::Count)) throw std::invalid_argument("Invalid clip");
    const auto& data=motion::catalog[clip];
    const int count=settings.pack && settings.pack->sprite() && !bones ? int(settings.pack->sequence(clip).size()) : data.frames;
    return {count,float(data.duration)};
}
void Engine::sample(Bitmap& b,int clip,int direction,int frame,bool bones,int side) {
    if(!state->rig || clip<0 || clip>=int(motion::Clip::Count) || side<32 || side>2048) throw std::invalid_argument("Invalid preview");
    state->sync(settings);
    b.width=b.height=side;
    b.x=-side/2; b.y=-side*3/4;
    b.pixels.assign(size_t(side)*side*4,0);
    if(settings.pack && settings.pack->sprite() && !bones) {
        const int count=clipInfo(clip).frames;
        settings.pack->draw(b,clip,(std::clamp(frame,0,count-1)+.5)/count,direction>=5 && direction<=7);
        ++b.revision;
        return;
    }
    const auto& info=motion::catalog[clip];
    const double phase=double(frame)/(info.loop?info.frames:info.frames-1);
    if(settings.pack && settings.pack->model) {
        const auto& model=*settings.pack->model;
        model.draw(b,model.actions[clip],phase,direction*3.141592653589793/4,bones);
        ++b.revision;
        return;
    }
    auto& canvas=state->canvas;
    canvas.begin(b);
    canvas.preview(state->coat,clip,direction*3.141592653589793/4,phase,bones,side,settings.rigStyle());
    canvas.end();
    ++b.revision;
}
void Engine::paint(Bitmap& bitmap,bool yarn) const {
    if(!state->rig) return;
    if(!yarn && settings.pack && !settings.pack->rig) {
        const auto& pose=state->rig->animal().output();
        if(auto model=settings.pack->model) {
            model->draw(bitmap,model->actions[int(pose.state)],pose.phase,pose.pet.yaw);
            return;
        }
        settings.pack->draw(bitmap,int(pose.state),pose.phase,std::sin(pose.pet.yaw)<0);
        return;
    }
    auto& canvas=state->canvas;
    canvas.begin(bitmap);
    canvas.draw(*state->rig,yarn,-bitmap.x,-bitmap.y,scene.flash,settings.rigStyle());
    canvas.end();
}
} // namespace cat
