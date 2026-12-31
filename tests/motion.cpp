// Small deterministic checks for the native motion math, without a drawing surface.
#include "controller.h"
#include "geometry.h"
#include "yarn.h"
#include <cmath>
#include <stdexcept>

using namespace cat::motion;
#define CHECK(expr) do { if(!(expr)) throw std::runtime_error(#expr); } while(false)

static void clips() {
    for(int k=Gait::Cat;k<=Gait::Rabbit;++k) {
        auto kind=Gait::Kind(k);
        for(int i=0;i<int(Clip::Count);++i) {
            const auto& def=catalog[i];
            CHECK(def.frames>1 && def.duration>0);
            const int steps=def.loop?def.frames:def.frames-1;
            for(int j=0;j<=steps;++j) {
                auto p=sampleClip(kind,Clip(i),double(j)/steps);
                for(double v:p) CHECK(std::isfinite(v));
            }
        }
        auto times=timing(kind);
        CHECK(times.sitAt>=0 && times.sitAt<=.6 && times.riseAt>0 && times.riseAt<=1);
        CHECK(times.spin0==.75 && std::abs(times.spin-1.25)<1e-12);
        double threshold=.8*sampleClip(kind,Clip::Idle,0)[PelvisY];
        CHECK(sampleClip(kind,Clip::Wake,times.riseAt)[PelvisY]>threshold);
        CHECK(sampleClip(kind,Clip::Wake,times.riseAt-.01)[PelvisY]<=threshold);
        CHECK(sampleClip(kind,Clip::LieDown,1)[Sleep]==1);
        CHECK(sampleClip(kind,Clip::Sleep,.5)[Sleep]==1);
        CHECK(sampleClip(kind,Clip::Wake,0)[Sleep]==1);
        CHECK(sampleClip(kind,Clip::Wake,.09)[Sleep]==0);
        auto spin=sampleClip(kind,Clip::SpinFall,.74);
        CHECK(spin[Dizzy]==1 && spin[Stars]==1);
    }
    auto jump=sampleClip(Gait::Rabbit,Clip::Purr,.235);
    CHECK(std::abs(jump[RootY]-27)<1e-12 && jump[Shadow]<.6);
    CHECK(sampleClip(Gait::Hamster,Clip::Purr,.5,1)[Yaw]<0);
    CHECK(sampleClip(Gait::Pug,Clip::Idle,.5)[CurlUp]==5.5);
    CHECK(sampleClip(Gait::Dachshund,Clip::Idle,.5)[HeadY]<sampleClip(Gait::Dog,Clip::Idle,.5)[HeadY]);
    CHECK(retrigger(.1)==.1 && retrigger(.5)==meowUp);
    // A second call during release must resume at the same envelope height.
    double restart=retrigger(.84);
    CHECK(restart>0 && restart<meowUp);
    CHECK(std::abs(sampleClip(Gait::Cat,Clip::Meow,restart)[Meow]-sampleClip(Gait::Cat,Clip::Meow,.84)[Meow])<.001);
}

static void overlays() {
    Gait gait;
    Gait::Contact contact{};
    Layers layers{};
    layers.voicePhase=-1;
    layers.heading=.63;
    layers.hitting=true;
    contact.phase=hitTime;
    for(int mask=1;mask<=3;++mask) {
        contact.mask=mask;
        auto clip=mask==1?Clip::PawLeft:mask==2?Clip::PawRight:Clip::PawBoth;
        auto before=sampleClip(Gait::Cat,clip,hitTime-.001,layers.heading);
        CHECK(!before[ImpactL] && !before[ImpactR]);
        auto hit=sampleClip(Gait::Cat,clip,hitTime,layers.heading);
        auto live=compose(Gait::Cat,gait,layers,contact);
        CHECK(live[ImpactL]==((mask&1) ? 1.0 : 0.0) && live[ImpactR]==((mask&2) ? 1.0 : 0.0));
        CHECK(contact.leftX==hit[FL] && contact.leftZ==hit[FL+2]);
        CHECK(contact.rightX==hit[FR] && contact.rightZ==hit[FR+2]);
    }
    // A full grip replaces both paws but must keep the strike and voice effects.
    contact.grip=1;
    layers.height=31;
    layers.voicePhase=.5;
    layers.loudness=.8;
    auto p=compose(Gait::Cat,gait,layers,contact);
    CHECK(p[FL+1]==31 && p[FR+1]==31 && p[FL+2]==reachZ && p[FR+2]==reachZ);
    CHECK(p[ImpactL]==1 && p[ImpactR]==1 && p[Meow]==1 && p[Loud]==.8);
    gait.movement.reduced=true;
    contact={}; layers.hitting=false; layers.voicePhase=-1;
    layers.clip=Clip::SpinFall;
    CHECK(compose(Gait::Cat,gait,layers,contact)==sampleClip(Gait::Cat,Clip::SpinFall,.74));
    layers.clip=Clip::Purr;
    auto still=sampleClip(Gait::Rabbit,Clip::Purr,.5);
    still[Yaw]=0;
    CHECK(compose(Gait::Rabbit,gait,layers,contact)==still);
}

static void effects() {
    Effects fx{.875,4};
    Frame p{};
    p[FxPhase]=.99; p[EyePhase]=.4;
    fx.tick(p,.05,true,true,true);
    CHECK(p[FxPhase]==.99 && p[EyePhase]==.4);
    CHECK(p[Spinner]>0 && p[Spinner]<1 && std::abs(p[SpinPhase]-.075)<1e-12);
    p={};
    fx.tick(p,.05,false,false,true);
    CHECK(std::abs(p[FxPhase]-.0075)<1e-12 && p[EyePhase]==.4);
    for(int i=0;i<5;++i) fx.tick(p,.05,false,false,true);
    CHECK(p[Spinner]==1);
    fx.tick(p,.05,false,false,false);
    CHECK(p[Spinner]>0 && p[Spinner]<1);
    for(int i=0;i<8;++i) fx.tick(p,.05,false,false,false);
    CHECK(!p[Spinner] && p[SpinPhase]==.875);
    fx.tick(p,.05,false,false,true);
    CHECK(std::abs(p[SpinPhase]-.075)<1e-12);
}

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
    auto snapshot=[&] { return ball.snapshot(1,true,false,0); };
    const auto start=snapshot();
    CHECK(start.x==740 && start.radius==17 && start.tail.size()==15 && !start.moving);
    ball.translate(10,20,false);
    const auto moved=snapshot();
    CHECK(moved.x==750 && std::abs(moved.y-start.y-20)<1e-10);
    for(size_t i=0;i<start.tail.size();++i) {
        CHECK(std::abs(moved.tail[i].x-start.tail[i].x-10)<1e-10);
        CHECK(std::abs(moved.tail[i].y-start.tail[i].y-20)<1e-10);
    }
    // Aiming disables pet collisions but must not stop a thrown ball.
    auto tick=[&] { ball.step(1./60,{0,0,1,0},{},-1,0,0,true); };
    ball.hit(ball.centerX(),ball.centerY(),1,0,0);
    tick();
    const auto airborne=snapshot();
    CHECK(airborne.lift>0 && airborne.moving);
    for(int i=0;i<300;++i) tick();
    const auto settled=snapshot();
    CHECK(settled.lift==0 && !settled.moving);
    // At the start of a drag, zero elapsed time is distinct from no grip.
    ball.step(1./60,{0,0,1,0},{true,400,300,1},0,400,300,false);
    CHECK(ball.centerX()<settled.x && snapshot().behind);
}

static void smallPets() {
    using cat::SmallPet;
    cat::Pose pose{};
    SmallPet pet{};
    double open=.4;
    pose.tail.wave=1; pose.tail.phase=.3;
    pet.prepare(SmallPet::Rabbit,pose,open,0,0);
    CHECK(std::abs(open-.04)<1e-12 && std::abs(pet.nose-std::sin(.3))<1e-12);
    CHECK(pose.pelvis.y==3.5 && pose.tail.wave==0 && pose.tail.ground==0);
    CHECK(pet.count(false)==8 && pet.count(true)==13);
    const auto bent=pet.coarse[0][0].center;
    const auto relaxed=pet.tips[0];
    CHECK(relaxed.z!=bent.z);
    // Landmarks use the preceding flexion; the silhouette uses this frame's.
    pose={};
    pet.prepare(SmallPet::Rabbit,pose,open,0,0);
    CHECK(pet.tips[0].z==bent.z && pet.coarse[0][0].center.z==relaxed.z);
    pose={}; pose.paws[2].position.y=12; pose.paws[3].position.y=-2;
    pet.prepare(SmallPet::Hamster,pose,open,1,.25);
    CHECK(pose.paws[2].position.y==6 && pose.paws[3].position.y==-2);
    CHECK(pose.pelvis.y==11.5 && pose.tail.curlUp==.6);
    CHECK(pet.count(true)==3 && pet.cheek.x==17.5 && pet.radii.z==13);
    CHECK(pet.tips[0].x==-pet.tips[1].x && pet.tips[0].x==pet.coarse[0][0].center.x);
}

static void dogs() {
    using cat::Dog;
    cat::Anatomy body{};
    body.head=.88; body.headPull=.85; body.skull={25.2,21.3,21};
    cat::Pose pose{};
    pose.squash=1; pose.pelvis.y=pose.chest.y=22; pose.head.y=34;
    pose.tail.lift=.8;
    Dog dog{};
    dog.prepare(Dog::Brown,pose,body,.02,0);
    CHECK(pose.tail.curlUp==.45 && !dog.open && !dog.pant);
    CHECK(dog.count==8 && dog.ears[0].sections[7].center.x==18.6);
    const auto tip=dog.ears[0].sections[0].center;
    CHECK(tip.x==-dog.ears[1].sections[0].center.x);
    dog.sampleEars(true);
    CHECK(dog.count==17 && dog.ears[0].sections[16].center.x==18.6);
    CHECK(dog.ears[0].sections[0].center.x==tip.x && dog.ears[0].sections[0].center.y==tip.y);
    body.head=.95; body.skull={27,20.8,19.6};
    dog.prepare(Dog::Pug,pose,body,.6,0);
    CHECK(pose.pelvis.y==19 && dog.count==8 && dog.open && dog.pant);
    CHECK(dog.tongue[2].center.y<dog.jaw[1].center.y);
    body.head=.8; body.skull={22.2,19.4,21.6};
    pose.pelvis.y=22;
    dog.prepare(Dog::Dachshund,pose,body,.6,.1);
    CHECK(pose.pelvis.y==12 && pose.pelvis.z==-8 && pose.head.z==8);
    CHECK(dog.open && !dog.pant && dog.nose.center.z==42.4);
    dog.prepare(Dog::Other,pose,body,0,0);
    CHECK(!dog.count && !dog.open && !dog.pant);
}

static void pursuit() {
    Pursuit controller{};
    Pursuit::State p{};
    Pursuit::Target target{0,40,0,40,0,0,.55,40,0,0,0};
    controller.advance(p,1./60,target);
    CHECK(p.x==0 && p.z==0 && p.vx==0 && p.vz==0 && p.yaw==0);
    // Dash towards a distant stationary target, then settle exactly one reach away.
    target.fromZ=target.toZ=500;
    p.dashMax=800;
    controller.advance(p,.05,target);
    CHECK(p.z>0 && p.z<460 && p.vz>0 && p.dashSpeed>0);
    for(int i=0;i<120;++i) controller.advance(p,1./60,target);
    CHECK(!p.dashMax && std::abs(p.z-460)<1e-9);
    // At a turn crossing pi the short path must not flip the angular spring.
    p.yaw=p.goal=3.13;
    target.turnTo=-3.13; target.turnRate=3;
    controller.advance(p,1./60,target);
    CHECK(p.goal<0 && p.turn>0);
    // Direction hysteresis must not leak between controllers.
    Pursuit other{};
    Pursuit::State stationary{};
    other.advance(stationary,.05,{0,40,0,40,0,-100,1,40,1,0,0});
    CHECK(other.retreat>0 && !other.chasing && controller.retreat==0);
}

static void contours() {
    cat::Geometry g;
    g.FA=34; g.pA=10;
    g.edges.resize(2*g.FA*g.pA);
    g.tq=g.edges.data();
    // 3.1f lies just below the double cutoff. A rounded-down comparison
    // would lose both islands. Compare the wide scan with two scalar crops.
    std::vector<float> field(g.FA*g.pA,4.f);
    for(int y=2;y<=6;++y) for(int x:{7,8,9,28,29,30}) field[y*g.FA+x]=3.1f;
    auto wide=g.zq(field.data(),3.1,1,{0,0,33,9});
    auto left=g.zq(field.data(),3.1,1,{6,1,10,7});
    auto right=g.zq(field.data(),3.1,1,{27,1,31,7});
    CHECK(wide.size()==2 && left.size()==1 && right.size()==1);
    CHECK(wide[0]==left[0] && wide[1]==right[0]);
    CHECK(g.zq(field.data(),3.1f,1,{0,0,33,9}).empty());
}

static void gait() {
    Frame cat{},rabbit{};
    Gait::sample(cat,Gait::Cat,false,0);
    Gait::sample(rabbit,Gait::Rabbit,false,0);
    CHECK(cat[BL+1]==0 && cat[BL+2]==-17+40*.62/2 && cat[FL+1]>0);
    CHECK(rabbit[BL+1]==0 && rabbit[BL+2]==-17+40*.44/2 && rabbit[FL+1]!=cat[FL+1]);
    Gait g{};
    Gait::Input move{0,0,0,0,100,0,1,true,false,false,false};
    CHECK(g.advance(move,.05,Gait::Cat,4)==.13 && g.mode==Gait::Walk);
    move.vz=700;
    CHECK(g.advance(move,.05,Gait::Cat,4)==.11 && g.mode==Gait::Run);
    CHECK(g.strideScale>1 && g.phase>=0 && g.phase<1);
    move.grabbing=true;
    CHECK(g.advance(move,.05,Gait::Cat,4)==.11 && g.mode==Gait::Walk);
    move.vz=0;
    for(int i=0;i<10;++i) g.advance(move,.05,Gait::Cat,4);
    CHECK(g.mode==Gait::Idle && g.idleTime>0);
    g.stop(true);
    CHECK(!g.idleTime);

    // Moving the root leaves the paws planted. Equal distances must schedule
    // the left paw first on each axle, with the other two still on the ground.
    Gait feet{};
    Follow follow{};
    Gait::Contact contact{};
    contact.grounded=true;
    feet.movement.depth=1;
    Frame p{};
    feet.place(p,.02,follow,contact,0);
    feet.movement.x=5;
    feet.place(p,.02,follow,contact,0);
    CHECK(p[FL]==-5 && p[FR]==-5);
    CHECK(feet.feet[0].step.duration && !feet.feet[1].step.duration);
    CHECK(feet.feet[2].step.duration && !feet.feet[3].step.duration);
    p={}; feet.place(p,.02,follow,contact,0);
    CHECK(p[FL+1]>0 && !p[FR+1]);
    feet.translate(7,-8);
    CHECK(feet.feet[0].step.from.x==7 && feet.feet[0].step.to.x==12 && feet.feet[1].position.z==-8);
    feet.movement.x+=7; feet.movement.z-=8;
    contact.mask=3; contact.grip=1; contact.x=100; contact.z=-8;
    p={};
    auto grip=feet.place(p,.02,follow,contact,0);
    CHECK(grip.x==38 && grip.z==-8 && !feet.feet[0].step.duration && !feet.feet[1].down);
    CHECK(p[ChestX]==26*.15*2 && p[ChestZ]==0);
    contact.mask=1; contact.phase=contact.hit=.4; contact.leftZ=-1.8;
    follow.hitting=true;
    p={}; feet.place(p,.02,follow,contact,0);
    CHECK(p[ChestX]==26*.25 && !feet.feet[0].down && feet.feet[1].down);
}

static void controller() {
    Shake shake;
    CHECK(!shake.add({0,0,0}));
    CHECK(!shake.add({60,0,180}));
    CHECK(!shake.add({57,0,190})); // jitter below the reversal threshold
    CHECK(shake.add({0,0,360}));
    CHECK(shake.add({60,0,540}));
    CHECK(shake.read(540).kind==Shake::None);
    CHECK(shake.add({0,0,720}));
    auto soft=shake.read(720);
    CHECK(soft.kind==Shake::Soft && soft.count==3 && soft.x==30 && soft.length==60);
    CHECK(shake.read(960).count==0);
    shake={};
    for(int i=0;i<=30;++i) shake.add({i%2?100.:0.,0,40.*i});
    auto hard=shake.read(1200);
    CHECK(hard.kind==Shake::Hard && hard.count==24);

    Controller c(Gait::Cat,{400,320},1);
    c.layout(800,640,1);
    c.move({400,320,0});
    for(auto side:{Controller::Left,Controller::Right,Controller::Both,Controller::Left,Controller::Right})
        c.press(side,{400,320,0});
    std::vector<int> hits;
    for(int i=1;i<=80;++i) {
        auto& out=c.update(.02,i*20,Gait::Cat,false);
        if(out.hit) hits.push_back(out.hit);
    }
    CHECK((hits==std::vector<int>{1,2,3,2}));
    c.trigger(Clip::SpinFall);
    CHECK(c.update(.02,1620,Gait::Cat,false).state==Clip::SpinFall);
    CHECK(!c.grab(2,0) && !c.call(1));
}

int main() {
    controller();
    clips();
    overlays();
    effects();
    curves();
    symmetry();
    interruptions();
    yarn();
    smallPets();
    dogs();
    pursuit();
    gait();
    contours();
}
