// Small deterministic checks for the native motion math, without a JS scene.
#include "motion.h"
#include <cmath>
#include <stdexcept>

using namespace cat::motion;
#define CHECK(expr) do { if(!(expr)) throw std::runtime_error(#expr); } while(false)

static void curves() {
    Frame a{},b{},c{};
    b[HeadY]=b[Lift]=1;
    c[HeadY]=c[Lift]=2;
    Curve curve{{{0,false,a},{.5,true,b},{1,false,c}},{{0,Lift,0},{Lift,Count,.125}}};
    curve.prepare();
    CHECK(curve.sample(0)==a && curve.sample(1)==c);
    // A hit arrives at twice the secant speed, then comes to a full stop.
    CHECK(curve.sample(.25)[HeadY]==.25);
    CHECK(curve.sample(.5)[HeadY]==1);
    CHECK(curve.sample(.5)[Lift]==.5625);
    CHECK(curve.sample(.75)[HeadY]==1.5);
    curve.keys[1].hit=false;
    curve.prepare();
    CHECK(curve.sample(.25)[HeadY]==.375);
    CHECK(curve.sample(.75)[HeadY]==1.625);
}

static void symmetry() {
    Frame a{},b{};
    a[Yaw]=3; b[Yaw]=-3;
    a[FL]=1; b[FL]=5;
    blend(a,b,.5);
    CHECK(std::abs(a[Yaw]-std::acos(-1.))<1e-14 && a[FL]==3);
    a[LeftPitch]=.5; a[ImpactL]=1;
    auto copy=a;
    mirror(a);
    CHECK(a[FR]==-3 && a[RightPitch]==.5 && a[ImpactR]==1);
    mirror(a);
    CHECK(a==copy);
}

static void interruptions() {
    Mixer mixer;
    mixer.current[RootX]=mixer.current[Side]=1;
    mixer.previous=mixer.current;
    Follow f{};
    f.reduced=true; // isolate the transition from secondary motion
    Frame pose{};
    pose[Open]=4; pose[SpinPhase]=.75;
    mixer.start(1);
    mixer.update(pose,.5,f);
    CHECK(pose[RootX]==.5 && pose[Side]>.5);
    CHECK(pose[Open]==1 && mixer.current[Open]==2 && pose[SpinPhase]==.75);
    // Interrupt before the tail has settled. Keep velocity from the old
    // transition, but cap it to avoid overshooting a nearby new target.
    pose={}; pose[RootX]=.625;
    mixer.start(1);
    mixer.update(pose,.25,f);
    CHECK(mixer.offset[RootX]==-.125 && mixer.velocity[RootX]==-.1875);
    pose={};
    mixer.update(pose,.75,f);
    CHECK(pose[RootX]==0 && pose[Side]>0);
    pose={};
    mixer.update(pose,.625,f);
    CHECK(pose[Side]==0 && mixer.duration==0);
}

int main() {
    curves();
    symmetry();
    interruptions();
}
