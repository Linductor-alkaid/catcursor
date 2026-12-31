#pragma once
#include "clips.h"

namespace cat::motion {
// Immutable after preparation. Shared between scenes, never used for live state.
struct Keyframes {
    Frame rest{},standing{},neutral{},sitting{},sleeping{},dogBed{},rolling{};
    Frame sitDelta[2],sleepDelta[2],smallRoll[2]; // hamster, rabbit
    Curve down,wake,dogDown,dogWake,paw[2][2],both,spin,purr,hamsterTurn,rabbitJump;
    Keyframes();
    Frame sit(bool loading,double phase) const;
    Frame sleep(bool dog,double phase) const;
    Frame smallSleep(bool rabbit,double phase) const;
    static void sitUp(Frame& pose,bool rabbit);
};
const Keyframes& keyframes();
} // namespace cat::motion
