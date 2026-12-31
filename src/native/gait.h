#pragma once
#include "motion.h"

namespace cat::motion {
// The gallery samples a cycle without reading or advancing the live controller.
struct Gait {
    enum Kind { Cat, Dog, Pug, Dachshund, Hamster, Rabbit };
    enum Mode { Idle, Walk, Run };
    struct Input {
        double x,z,yaw,vx,vz,turn,depth;
        bool active,reduced,grabbing,turning;
    };
    struct Contact {
        bool grounded;
        int mask; // left=1, right=2, both=3
        double x,z,grip,phase,hit,leftX,leftZ,rightX,rightZ;
    };
    struct Point { double x=0,z=0; };
    struct Step {
        double time=0,duration=0,height=0;
        Point from,to;
    };
    struct Foot {
        Point position,offset;
        double y=0,lift=0;
        bool down=true;
        Step step;
    };
    Input movement{};
    std::array<Foot,4> feet{};
    bool planted=false,rabbitStart=false;
    Mode mode=Idle;
    double speed=0,phase=0,idleTime=0,slow=0,fast=0,strideScale=1,slip=0,rise=0;
    static void sample(Frame& pose,Kind kind,bool run,double time);
    void stop(bool restart);
    double advance(const Input& input,double dt,Kind kind,double idleDuration);
    void sampleLive(Frame& pose,Kind kind) const;
    void translate(double dx,double dz);
    Point place(Frame& pose,double dt,const Follow& follow,const Contact& contact,double wake);
};
} // namespace cat::motion
