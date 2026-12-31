#pragma once
#include <array>
#include <vector>

namespace cat::motion {
// Pre-skeleton animation channels, in clip order. Angles are radians. Keep
// complete poses here: facial expressions and effects also have keyframes.
enum Channel {
    RootX, RootY, RootZ, Yaw, Pitch, Roll, Pivot, Squash,
    PelvisX, PelvisY, PelvisZ, PelvisRoll, ChestX, ChestY, ChestZ, ChestRoll,
    HeadX, HeadY, HeadZ, HeadYaw, HeadPitch, HeadRoll,
    LeftPitch, LeftSplay, RightPitch, RightSplay,
    FL, FR=FL+4, BL=FR+4, BR=BL+4, // x, y, z, curl
    Lift=BR+4, Side, CurlUp, CurlSide, Wave, TailPhase, Ground,
    Open, LookX, LookY, Happy, Dizzy, EyePhase, Mouth,
    Spinner, SpinPhase, Shadow, Scale,
    Sleep, Hearts, Stars, ImpactL, ImpactR, Purr, Meow, Loud, Boil, FxPhase, Count
};
using Frame=std::array<double,Count>;
struct Key {
    double time;
    bool hit;
    Frame value, incoming{}, outgoing{};
};
struct Curve {
    std::vector<Key> keys;
    struct Track { int begin,end; double delay; };
    std::vector<Track> tracks;
    void prepare();
    Frame sample(double phase) const;
};
void blend(Frame& a,const Frame& b,double weight);
void mirror(Frame& pose);
void idle(Frame& pose,double phase);
void stretch(Frame& pose,const Frame& reach,double weight);
void strike(Frame& pose,const Frame& paw,const Frame& rest,int mask,double weight,double moving);

// The controller supplies a linear pointer segment and may interrupt a dash
// or request an explicit heading. Hysteresis belongs to the current pursuit.
struct Pursuit {
    struct Target {
        double fromX,fromZ,toX,toZ,vx,vz,depthScale,reach,hold,turnTo,turnRate;
    };
    struct State {
        double x,z,yaw,goal,turn,dashSpeed,dashMax,vx=0,vz=0;
    };
    double retreat=0;
    int avoid=0,turnSide=0;
    bool chasing=false;
    void advance(State& state,double dt,const Target& target);
};

// These clocks continue between clips, but must not feed back into the mixer.
struct Effects {
    double origin=0,rate=0,phase=0,eyes=0,alpha=0,spin=0;
    void tick(Frame& pose,double dt,bool clipPhase,bool dizzy,bool loading);
};

struct Follow {
    double vx,vz,turn,yaw,dx,dz,reach,weight;
    bool reduced,hitting;
};
struct Mixer {
    Frame previous{}, current{}, offset{}, velocity{};
    double duration=0,elapsed=0,lastStep=1./60;
    double vx=0,vz=0,tx=0,tz=0,ax=0,az=0,turn=0,angularSpeed=0;
    double weight=1,lookYaw=0,lookX=0,lookY=0;
    void start(double seconds);
    double takeYaw();
    void update(Frame& pose,double dt,const Follow& input);
};
} // namespace cat::motion
