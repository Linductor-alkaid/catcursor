#pragma once
#include "controller.h"
#include <random>
#include <string>

namespace cat {
// Coordinates are logical pixels internally. Inputs from Engine are physical
// pixels relative to the viewport origin, time advances only on tick().
class Rig {
public:
    struct Ripple { double x,y,scale,age; };
    void layout(double w,double h,double density,double size,bool enabled,int coat);
    void reset(double x,double y);
    void recall(double x,double y);
    void translate(double dx,double dy);
    void move(double x,double y);
    void button(int button,bool down,bool ctrl);
    void hold(bool on);
    void wheel(double amount) { controller->scroll(amount,now); }
    void volume(bool loud);
    void action(int id);
    std::string tick(double elapsed);
    bool dragging() const { return drag.has_value(); }
    Yarn::Snapshot snapshot() const;
    const motion::Controller& animal() const { return *controller; }
    double width=1920,height=1080,dpi=1;
    int coat=0;
    bool loading=false;
    unsigned hits=0;
    Yarn ball;
    std::vector<Ripple> ripples;
private:
    struct Drag { bool demo,on; double x,y,time,late; };
    struct Demo { double time,wait,x,y,dir,w,h; };
    std::optional<motion::Controller> controller;
    std::optional<Drag> drag;
    std::optional<Demo> demo;
    motion::Pointer cursor;
    motion::Gait::Kind kind=motion::Gait::Cat;
    bool yarn=true;
    double now=0,scale=1,toyScale=1,loadTime=0;
    int previousVoice=0;
    double lastCall=-1e6,repeatTime=0;
    std::minstd_rand random{std::random_device{}()};
    std::string sound,repeat;
    void resize(bool fresh);
    void drop();
    bool grab();
    void grip();
    void release(bool clicked);
    void startDemo();
    void advanceDemo(double dt,double away);
    void stopDemo();
    void advance(double dt);
};
} // namespace cat
