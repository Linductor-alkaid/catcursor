#pragma once
#include "gait.h"

namespace cat::motion {
// Order is part of the scene and Studio frame-inspector interface.
enum class Clip { Idle, Walk, Run, Sit, Loading, LieDown, Sleep, Wake,
                  PawLeft, PawRight, PawBoth, SpinFall, Purr, Stretch, Meow, Roll, Count };
struct ClipDef { const char* name; double duration; int frames; bool loop; };
inline constexpr ClipDef catalog[]={
    {"idle",4,32,true}, {"walk",.72,16,true}, {"run",.44,12,true},
    {"sit",4,32,true}, {"loading",3.2,32,true}, {"lieDown",2.1,32,false},
    {"sleep",3.6,32,true}, {"wake",2.8,42,false}, {"pawLeft",.42,16,false},
    {"pawRight",.42,16,false}, {"pawBoth",.52,20,false}, {"spinFall",3.6,48,false},
    {"purr360",2.6,40,false}, {"stretch",2.8,24,true}, {"meow",1.1,28,false}, {"roll",.64,24,true}
};
static_assert(sizeof(catalog)/sizeof(*catalog)==int(Clip::Count));
inline constexpr double hitTime=.4, reachZ=40, meowUp=.17, meowDown=.72;
struct Timing { double sitAt,riseAt,spin0,spin; };
Timing timing(Gait::Kind kind);
double retrigger(double phase);
Frame sampleClip(Gait::Kind kind,Clip clip,double phase,double heading=-3.141592653589793/4);
struct Layers {
    Clip clip;
    double time,heading;
    bool hitting,chained;
    double moving,stretchPhase,height,voicePhase,loudness,clock;
};
// Populates the contact targets before the mixer and foot solver run.
Frame compose(Gait::Kind kind,const Gait& gait,const Layers& layers,Gait::Contact& contact);
} // namespace cat::motion
