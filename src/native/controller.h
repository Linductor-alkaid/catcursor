#pragma once
#include "clips.h"
#include "gesture.h"
#include "yarn.h"
#include <deque>
#include <optional>
#include <vector>

namespace cat::motion {
// One controller per scene. Input is in logical pixels; pursuit, feet and
// contacts are in the animal's ground plane. Clip times are normalized.
class Controller {
public:
    enum Paw { Left=1, Right=2, Both=3 };
    struct Output {
        Yarn::Pet pet{};
        Yarn::Grip grip{};
        Clip state=Clip::Idle;
        double hotX=0,hotY=0,away=0,phase=0;
        int hit=0;
    };
    Controller(Gait::Kind kind,Pointer p,double scale);
    void layout(double width,double height,double scale);
    void move(Pointer p);
    void press(Paw side,Pointer p);
    void scroll(double amount,double time);
    bool call(double loudness);
    bool grab(double height,double offset);
    void drop() { if(grip) grip->on=false; }
    void trigger(Clip action);
    const Output& update(double dt,double time,Gait::Kind kind,bool loading);
    const Frame& pose() const { return live; }
    const Output& output() const { return out; }
private:
    using Ground=Gait::Point;
    static constexpr double reach=reachZ+1.8;
    double scale,width=0,height=0,now=0,idle=0,deadZone=0,wake=0;
    Pointer pointer,anchor;
    std::vector<Pointer> history;
    Shake shake;
    Shake::Result strokes;
    double lastShake=-1e9,hardUntil=-1e9,softUntil=-1e9,hold=0;
    bool seen=false,armed=true,consumed=false;
    Ground center,target;
    struct Orbit { double time,sign,yaw; Ground origin; Pointer start; };
    std::optional<Orbit> orbit;
    double turnTo=0,turnRate=0;
    struct Playback {
        Clip clip=Clip::Idle;
        double phase=0;
        bool full=false;
        Ground pivot{};
        double length=0,far=0,velocity=0,travel=0;
    } play;
    std::optional<Clip> pending;
    bool resting=false;
    struct Wheel { double delta=0,sign=1,rate=0,until=-1e9,demo=-1e9; } wheel;
    struct Swipe {
        Paw side;
        double phase=0;
        bool hit=false,chained=false;
        Ground contact{};
        double moving=-1;
    };
    std::optional<Swipe> paw;
    std::deque<Paw> queue,deferred;
    struct Grip { bool on; double weight,height,dy,offset,time; Ground point; };
    struct Voice { double phase,clock,loud,to; };
    std::optional<Grip> grip;
    std::optional<Voice> voice;
    Timing times;
    Gait gait;
    Mixer mixer;
    Effects effects;
    Pursuit pursuit;
    Pursuit::State root{};
    Output out;
    Frame live;
    Ground project(Pointer p) const;
    Pointer velocity() const;
    double facing() const;
    void dash();
    void change(Clip clip,double duration,double phase=0);
    void stand(double duration);
    void interrupt(bool fast);
    void strike(Paw side);
    void cancelPaws();
    void resetIdle(double threshold=0);
    void advanceClip(double dt,double speed,double distance,bool moved,bool loading);
    void follow(double dt,Gait::Kind kind,Pointer speed,bool moved,bool loading,Ground& aim,Ground& lead);
    void animate(double dt,Gait::Kind kind,bool loading,Ground aim,Ground lead);
};
} // namespace cat::motion
