// Cat Cursor by Bitan Paul. Recognize alternating strokes without resampling.
#include "gesture.h"
#include <algorithm>
#include <cmath>

namespace cat::motion {
bool Shake::add(Pointer p) {
    if(!active) { active=true; start=last=tip=p; return false; }
    double step=std::hypot(p.x-last.x,p.y-last.y);
    double dx=tip.x-start.x,dy=tip.y-start.y,length=std::hypot(dx,dy);
    if(step<2.5) {
        if(length<4) start.time=p.time;
        return false;
    }
    last=p; path+=step;
    double projection=(p.x-tip.x)*dx+(p.y-tip.y)*dy;
    if(length<4 || projection/length>=0) { tip=p; tipPath=path; return false; }
    if(-projection/length<std::max(5.,.1*length)) return false;
    // A short backtrack isn't a reversal. Commit only the path to the tip,
    // then begin the new stroke there (not at the confirmation sample).
    count=std::min(count+1,int(strokes.size()));
    std::move_backward(strokes.begin(),strokes.begin()+count-1,strokes.begin()+count);
    strokes[0]={length,std::max(.004,(tip.time-start.time)/1000),tipPath,dx/length,dy/length,
                start.time,tip.time,(tip.x+start.x)/2,(tip.y+start.y)/2};
    start=tip; tip=p;
    path=tipPath=std::hypot(p.x-start.x,p.y-start.y);
    return true;
}
Shake::Result Shake::read(double now) const {
    Result out;
    if(!count || now-strokes[0].end>=420) return out;
    for(int i=0;i<count;++i) {
        const auto& s=strokes[i];
        if(s.length<7 || s.duration>.6 || s.path/s.length>1.27+(s.length<32?4.5:1.5)/s.length) break;
        if(i) {
            const auto& next=strokes[i-1];
            if(s.ux*next.ux+s.uy*next.uy>-.78 || next.start-s.end>60) break;
        }
        ++out.count;
    }
    int n=std::min(2,out.count);
    for(int i=0;i<n;++i) {
        out.x+=strokes[i].x/n; out.y+=strokes[i].y/n;
        out.length=std::max(out.length,strokes[i].length);
    }
    if(out.count<3) return out;
    auto totals=[&](int first,int end) {
        struct Stats { double length=0,time=0; double speed() const { return length/time; } } a;
        for(int i=first;i<end;++i) { a.length+=strokes[i].length; a.time+=strokes[i].duration; }
        return a;
    };
    auto even=[&](int end) {
        double lo=strokes[0].length,hi=lo;
        for(int i=1;i<end;++i) { lo=std::min(lo,strokes[i].length); hi=std::max(hi,strokes[i].length); }
        return lo/hi;
    };
    if(out.count>=4) {
        auto hard=totals(0,4);
        if(hard.time<=1 && hard.length/4>=55 && hard.speed()>=1100 && even(4)>=.25 &&
           std::all_of(strokes.begin(),strokes.begin()+4,[](const Stroke& s){return s.length/s.duration>=420;})) {
            out.kind=Hard; return out;
        }
    }
    // Soft shakes must form a contiguous prefix and not be accelerating
    // into a hard shake. Include the unfinished stroke in the latter test.
    n=0;
    for(int i=0;i<out.count;++i) {
        const auto& s=strokes[i];
        if(now-s.start<2600 && s.length<=200 && s.duration>=.06) {
            if(i!=n) return out;
            ++n;
        }
    }
    if(n<3) return out;
    auto soft=totals(0,n);
    double recent=totals(0,2).speed(),length=std::hypot(tip.x-start.x,tip.y-start.y);
    double drift=std::hypot(strokes[0].x-strokes[2].x,strokes[0].y-strokes[2].y);
    if((now-strokes[n-1].start)/1000>=.45 && soft.time/n<=.36 && soft.speed()>=40 && soft.speed()<1100 &&
       recent<1100 && even(3)>=.3 && drift<1.1*soft.length/n && recent<=1.5*totals(2,n).speed() &&
       !(length>.6*strokes[0].length && length/std::max(.03,(tip.time-start.time)/1000)>1.5*1.25*soft.length/soft.time))
        out.kind=Soft;
    return out;
}
} // namespace cat::motion
