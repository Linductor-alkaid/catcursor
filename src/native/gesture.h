#pragma once
#include <array>

namespace cat::motion {
// Positions are logical screen pixels, timestamps are milliseconds. Stroke
// duration is in seconds, matching the speed thresholds in the controller.
struct Pointer { double x=0,y=0,time=0; };
struct Shake {
    enum Kind { None, Soft, Hard };
    struct Result { Kind kind=None; int count=0; double x=0,y=0,length=0; };
    bool add(Pointer p); // true on a confirmed reversal
    Result read(double now) const;
private:
    struct Stroke { double length,duration,path,ux,uy,start,end,x,y; };
    std::array<Stroke,24> strokes{};
    int count=0;
    bool active=false;
    Pointer start,last,tip;
    double path=0,tipPath=0;
};
} // namespace cat::motion
