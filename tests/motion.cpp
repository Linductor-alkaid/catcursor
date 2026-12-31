// Small deterministic checks for the native motion math, without a JS scene.
#include "motion.h"
#include "small_pet.h"
#include "yarn.h"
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

static void yarn() {
    cat::Yarn ball;
    ball.layout(1000,800,1,true);
    auto snapshot=[&] {
        std::array<double,cat::Yarn::outputSize> out{};
        ball.publish(out.data(),1,true,false,true,0);
        return out;
    };
    const auto start=snapshot();
    CHECK(start[5]==740 && start[7]==17 && start[9]==15 && start[13]==0);
    ball.translate(10,20,false);
    const auto moved=snapshot();
    CHECK(moved[5]==750 && std::abs(moved[6]-start[6]-20)<1e-10);
    for(int i=17;i<cat::Yarn::outputSize;i+=2) {
        CHECK(std::abs(moved[i]-start[i]-10)<1e-10);
        CHECK(std::abs(moved[i+1]-start[i+1]-20)<1e-10);
    }
    // Aiming disables pet collisions but must not stop a thrown ball.
    auto tick=[&] { ball.step(1./60,{0,0,1,0},{},-1,0,0,true); };
    ball.hit(ball.centerX(),ball.centerY(),1,0,0);
    tick();
    const auto airborne=snapshot();
    CHECK(airborne[15]>0 && airborne[13]==1);
    for(int i=0;i<300;++i) tick();
    const auto settled=snapshot();
    CHECK(settled[15]==0 && settled[13]==0);
    // At the start of a drag, zero elapsed time is distinct from no grip.
    ball.step(1./60,{0,0,1,0},{true,400,300,1},0,400,300,false);
    CHECK(ball.centerX()<settled[5] && snapshot()[8]==1);
}

static void smallPets() {
    using cat::SmallPet;
    cat::Pose pose{};
    SmallPet pet{};
    pet.prepare(SmallPet::Rabbit,1,pose);
    CHECK(pet.count(false)==8 && pet.count(true)==13);
    const auto bent=pet.coarse[0][0].center;
    const auto relaxed=pet.tips[0];
    CHECK(relaxed.z!=bent.z);
    // Landmarks use the preceding flexion; the silhouette uses this frame's.
    pet.prepare(SmallPet::Rabbit,0,pose);
    CHECK(pet.tips[0].z==bent.z && pet.coarse[0][0].center.z==relaxed.z);
    pet.prepare(SmallPet::Hamster,1,pose);
    CHECK(pet.count(true)==3 && pet.cheek.x==17.5 && pet.radii.z==13);
    CHECK(pet.tips[0].x==-pet.tips[1].x && pet.tips[0].x==pet.coarse[0][0].center.x);
}

int main() {
    curves();
    symmetry();
    interruptions();
    yarn();
    smallPets();
}
