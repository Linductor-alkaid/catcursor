// Cat Cursor by Bitan Paul. Each engine owns its input, contacts and clocks.
#include "scene.h"
#include "engine.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace cat {
namespace {
using motion::Clip;
using motion::Controller;
using motion::Gait;
constexpr double pi=3.141592653589793;
struct Voice {
    const char *loud,*soft,*happy,*sleep;
    int count;
    double again;
};
constexpr Voice voices[]={
    {"meow","mew","purr","sleep",4,0},
    {"bark","boof","pant","dogsleep",4,.36},
    {"arf","boof","pant","dogsleep",3,.36},
    {"ruff","boof","pant","dogsleep",3,.36},
    {"squeak","peep","nibble","hamsleep",4,.3},
    {"thump","thumplow","munch","rabbitsleep",3,.36}
};
}
void Rig::layout(double w,double h,double density,double size,bool enabled,int index) {
    if(index<0 || index>=int(std::size(coats))) throw std::invalid_argument("Invalid coat");
    dpi=density; width=w/dpi; height=h/dpi;
    if(!enabled && yarn && controller) drop();
    yarn=enabled;
    if(coat!=index) { coat=index; repeat.clear(); }
    kind=coat<2?Gait::Cat:Gait::Kind(coat-1);
    bool small=std::min(width,height)<560;
    scale=size*(small?1.3:1.16)*(kind==Gait::Pug?.95:kind==Gait::Hamster?.94:1);
    toyScale=size*(small?1.2:1.15);
    if(controller) resize(false);
}
void Rig::resize(bool fresh) {
    controller->layout(width,height,scale);
    ball.layout(width,height,toyScale,fresh);
}
void Rig::reset(double x,double y) {
    cursor={x/dpi,y/dpi,now};
    drag.reset(); demo.reset(); loadTime=0; ripples.clear(); sound.clear();
    controller.emplace(kind,cursor,scale);
    controller->layout(width,height,scale);
    controller->move(cursor);
    ball=Yarn{};
    ball.layout(width,height,toyScale,true);
}
void Rig::recall(double x,double y) {
    drop(); resize(true);
    ball.translate(x/dpi-ball.centerX(),y/dpi-ball.centerY(),false);
    sound.clear();
}
void Rig::translate(double dx,double dy) { ball.translate(dx/dpi,dy/dpi,true); }
void Rig::move(double x,double y) {
    cursor={x/dpi,y/dpi,now};
    if(demo) return;
    if(drag && !drag->on && std::hypot(cursor.x-drag->x,cursor.y-drag->y)>4) grip();
    controller->move(cursor);
}
void Rig::button(int button,bool down,bool ctrl) {
    sound.clear();
    if(!down) {
        if(!button && drag && !drag->demo) release(true);
        return;
    }
    stopDemo();
    if(!button && !ctrl && yarn && ball.nearPointer(cursor.x,cursor.y,false)) {
        // A short click strikes the yarn. Holding for 220 ms or moving four
        // pixels turns the pending click into a grip instead.
        drag=Drag{false,false,cursor.x,cursor.y,0,now+220};
    } else controller->press(button==1?Controller::Both:button==2 || ctrl?Controller::Right:Controller::Left,
                             {cursor.x,cursor.y,now});
}
void Rig::hold(bool on) {
    if(on) controller->grab(2,0); else controller->drop();
}
bool Rig::grab() { return controller->grab(ball.size()*1.45/scale,ball.size()*std::cos(22*pi/180)); }
void Rig::grip() {
    if(grab()) drag->on=true;
    else drag.reset();
}
void Rig::release(bool clicked) {
    auto gesture=*drag; drag.reset();
    if(gesture.on) { controller->drop(); ball.release(false); }
    else if(clicked) controller->press(Controller::Left,{gesture.x,gesture.y,now});
}
void Rig::drop() {
    stopDemo();
    if(drag) release(false);
    ball.drop();
}
void Rig::startDemo() {
    if(demo || (drag && drag->on)) return;
    double x=ball.centerX(),y=ball.centerY();
    demo=Demo{0,0,x,y,x>width/2?-1.:1.,std::min(300.,width*.5),std::min(110.,y*.4)};
    controller->move({x,y,now});
}
void Rig::advanceDemo(double dt,double away) {
    auto& d=*demo;
    if(!drag) {
        d.wait+=dt; d.x=ball.centerX(); d.y=ball.centerY();
        controller->move({d.x,d.y,now});
        if(away>40 && d.wait<2.5) return;
        if(!grab()) { stopDemo(); return; }
        drag=Drag{true,true,0,0,0,0};
    }
    d.time+=dt;
    double t=std::clamp((d.time-.35)/2.9,0.,1.),phase=t*t*(3-2*t)*(2*pi);
    controller->move({d.x+d.dir*d.w*(1-std::cos(phase))/2,
                      d.y-d.h*(1-std::cos(phase))/2-d.h*.35*std::sin(phase),now});
    if(d.time>3.6) stopDemo();
}
void Rig::stopDemo() {
    if(!demo) return;
    demo.reset();
    if(drag && drag->demo) { drag.reset(); controller->drop(); ball.release(true); }
    controller->move({cursor.x,cursor.y,now});
}
void Rig::volume(bool loud) {
    if(!controller->call(loud?1:0) || now-lastCall<(loud?700:350)) return;
    lastCall=now;
    const auto& v=voices[kind];
    int count=loud?v.count:2;
    previousVoice=(previousVoice+1+int(random()%2))%count;
    sound=(loud?v.loud:v.soft)+std::to_string(previousVoice+1);
    repeat.clear();
    if(loud && v.again) {
        repeatTime=now+v.again*1000;
        repeat=v.loud+std::to_string((previousVoice+1)%count+1);
    }
}
void Rig::action(int id) {
    constexpr Clip actions[]={Clip::Walk,Clip::PawLeft,Clip::PawRight,Clip::PawBoth,Clip::Stretch,
        Clip::Loading,Clip::Roll,Clip::Meow,Clip::Purr,Clip::SpinFall,Clip::LieDown};
    static_assert(std::size(actions)==std::size(labels));
    auto clip=actions[id];
    if(clip==Clip::Loading) { stopDemo(); loadTime=loadTime>0?0:4; return; }
    loadTime=0;
    if(clip==Clip::Stretch) { startDemo(); return; }
    stopDemo();
    controller->trigger(clip);
    if(clip==Clip::Meow) volume(true);
}
void Rig::advance(double dt) {
    now+=dt*1000;
    if(!repeat.empty() && now>=repeatTime) { sound=repeat; repeat.clear(); }
    if(drag && !drag->on && now>=drag->late) grip();
    loadTime=std::max(0.,loadTime-dt);
    // Contact uses the previous visible heading, before
    // publishing this step. Demo moves feed the *next* controller step.
    auto previous=controller->output().state;
    double yaw=controller->output().pet.scale?controller->output().pet.yaw:-pi/4;
    const auto& c=controller->update(dt,now,kind,loading || loadTime>0);
    if(c.state!=previous) {
        switch(c.state) {
        case Clip::Stretch: sound="rub"; break;
        case Clip::SpinFall: sound="fall"; break;
        case Clip::Purr: sound=voices[kind].happy; break;
        case Clip::Sleep: sound=voices[kind].sleep; break;
        case Clip::Roll: sound="roll"; break;
        default: if(previous==Clip::Stretch) sound="drop";
        }
    }
    if(c.hit) {
        bool both=c.hit==Controller::Both;
        ripples.push_back({c.hotX,c.hotY,both?scale*1.4:scale,0});
        if(yarn) ball.hit(c.hotX,c.hotY,scale,yaw,both?0:c.hit==Controller::Left?-1:1);
        ++hits; sound=both?"pats":"pat";
    }
    if(yarn) {
        if(demo) advanceDemo(dt,c.away);
        double held=drag && drag->on?(drag->time+=dt):-1;
        bool aiming=held<0 && !demo && ball.nearPointer(cursor.x,cursor.y,true);
        ball.step(dt,c.pet,c.grip,held,held<0?0:c.hotX,held<0?0:c.hotY,aiming);
    }
    for(auto& r:ripples) r.age+=dt;
    ripples.erase(std::remove_if(ripples.begin(),ripples.end(),[](const Ripple& r){return r.age>=.5;}),ripples.end());
}
std::string Rig::tick(double elapsed) {
    int steps=int(std::ceil(elapsed/.05));
    for(int i=0;i<steps;++i) advance(elapsed/steps);
    return std::exchange(sound,{});
}
Yarn::Snapshot Rig::snapshot() const { return ball.snapshot(dpi,yarn,bool(demo),controller->output().pet.y); }
} // namespace cat
