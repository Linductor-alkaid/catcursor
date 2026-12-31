// Cat Cursor by Bitan Paul. Preserve the original order of input, pursuit,
// gait, clip transitions, contacts and secondary motion within a tick.
#include "controller.h"
#include <algorithm>
#include <cmath>

namespace cat::motion {
namespace {
constexpr double pi=3.141592653589793,tau=2*pi,heading=-pi/4;
const double elevation=std::sin(22*pi/180),depth=std::pow(elevation,.62);
double wrap(double a) { return std::atan2(std::sin(a),std::cos(a)); }
double mix(double a,double b,double t) { return a+(b-a)*t; }
double ease(double dt,double duration) { return 1-std::exp(-dt/duration); }
bool special(Clip c) { return c==Clip::Purr || c==Clip::SpinFall; }
bool rest(Clip c) { return c==Clip::Sit || c==Clip::LieDown || c==Clip::Sleep; }
double duration(Clip c) { return catalog[int(c)].duration; }
Clip swipe(int side) { return side==1?Clip::PawLeft:side==2?Clip::PawRight:Clip::PawBoth; }
}
Controller::Controller(Gait::Kind kind,Pointer p,double size):scale(size),pointer(p),anchor(p),times(timing(kind)) {
    target=project(p);
    root={target.x-reach*std::sin(heading),target.z-reach*std::cos(heading),heading,heading,0,0,0};
    gait.rabbitStart=kind==Gait::Rabbit;
    effects={times.spin0,times.spin};
    mixer.previous=mixer.current=live=sampleClip(kind,Clip::Idle,0);
}
Controller::Ground Controller::project(Pointer p) const { return {p.x/scale,p.y/(scale*elevation)}; }
void Controller::layout(double w,double h,double size) {
    width=w; height=h;
    double x=std::clamp(pointer.x,0.,w),y=std::clamp(pointer.y,0.,h);
    if(x!=pointer.x || y!=pointer.y) {
        pointer.x=x; pointer.y=y; history.clear(); shake={}; dash();
    }
    if(size==scale) return;
    auto old=project(pointer);
    scale=size;
    auto p=project(pointer);
    double dx=p.x-old.x,dz=p.z-old.z;
    auto shift=[&](Ground& v) { v.x+=dx; v.z+=dz; };
    root.x+=dx; root.z+=dz;
    shift(target); shift(center); shift(play.pivot);
    if(grip) shift(grip->point);
    if(orbit) shift(orbit->origin);
    if(paw && paw->hit) shift(paw->contact);
    gait.translate(dx,dz);
}
void Controller::dash() {
    auto p=project(pointer);
    root.dashSpeed=0;
    root.dashMax=std::clamp((std::hypot(p.x-root.x,p.z-root.z)-reach)/.3,500.,9000.);
}
void Controller::move(Pointer p) {
    if(!std::isfinite(p.x) || !std::isfinite(p.y)) return;
    p.x=std::clamp(p.x,0.,width); p.y=std::clamp(p.y,0.,height);
    bool jump=std::hypot(p.x-pointer.x,p.y-pointer.y)>150 && (!seen || p.time-pointer.time>70);
    p.time=std::max(pointer.time,p.time);
    pointer=p; seen=true;
    if(jump) { dash(); shake={}; history.clear(); }
    history.push_back(p);
    if(history.size()>400) history.erase(history.begin(),history.begin()+200);
    if(orbit && std::hypot(p.x-orbit->start.x,p.y-orbit->start.y)>18) orbit.reset();
    if(jump || orbit || !shake.add(p)) return;
    strokes=shake.read(p.time);
    if(strokes.count>=2) lastShake=p.time;
    if(!strokes.kind || play.clip==Clip::SpinFall || grip || !armed || p.time<hardUntil) return;
    if(strokes.kind==Shake::Soft && (consumed || p.time<softUntil || play.clip==Clip::Purr)) return;
    pending=strokes.kind==Shake::Hard?Clip::SpinFall:Clip::Purr;
    armed=false;
}
Pointer Controller::velocity() const {
    if(history.size()<2) return {};
    auto end=history.back();
    double cutoff=std::max(now,end.time)-50;
    size_t i=history.size()-1;
    while(i && history[i].time>cutoff) --i;
    auto start=history[i];
    if(start.time<cutoff && i+1<history.size()) {
        auto next=history[i+1];
        double t=std::clamp((cutoff-start.time)/std::max(1.,next.time-start.time),0.,1.);
        start=next.time-start.time>120?next:Pointer{mix(start.x,next.x,t),mix(start.y,next.y,t)};
    }
    return {(end.x-start.x)/.05,(end.y-start.y)/.05};
}
double Controller::facing() const {
    // Prefer a three-quarter view, avoiding a seated pose outside the screen.
    double a=wrap(root.yaw);
    auto p=project(pointer);
    auto penalty=[&](double yaw) {
        double x=(p.x-reach*std::sin(yaw))*scale,y=(p.z-reach*std::cos(yaw))*scale*elevation;
        return .06*std::max({0.,20-x/scale,x/scale-(width/scale-20)})+(y>60*scale && y<height?0:50);
    };
    if(a>-1.35 && a<-.5 && !penalty(a)) return a;
    double best=1e9,result=0;
    for(int i=-20;i<=20;++i) {
        double yaw=i*pi/20;
        double cost=std::abs(wrap(yaw-a))+3*std::abs(wrap(yaw-std::clamp(yaw,-1.35+.25,-.75)))+penalty(yaw);
        if(cost<best) { best=cost; result=yaw; }
    }
    return result;
}
void Controller::scroll(double amount,double time) {
    if(!amount || !std::isfinite(amount)) return;
    wheel.delta+=std::clamp(amount,-600.,600.);
    wheel.sign=amount>0?1:-1;
    wheel.until=std::max(wheel.until,std::min(time,now+100)+160);
}
void Controller::change(Clip clip,double seconds,double phase) {
    if(special(play.clip) || play.clip==Clip::LieDown) {
        double yaw=mixer.takeYaw();
        root.yaw=wrap(root.yaw+yaw); root.goal=wrap(root.goal+yaw); root.turn=0;
    }
    play={clip,phase}; mixer.start(seconds);
}
void Controller::stand(double seconds) { change(Clip::Idle,seconds); gait.stop(true); }
void Controller::resetIdle(double threshold) { idle=0; anchor=pointer; deadZone=threshold; }
void Controller::interrupt(bool fast) {
    auto c=play.clip;
    if(c==Clip::Sit || c==Clip::Loading || c==Clip::Roll || (c==Clip::LieDown && play.phase<times.sitAt+.12)) stand(.17);
    else if(c==Clip::Purr) stand(.14);
    else if(c==Clip::LieDown || c==Clip::Sleep) {
        change(Clip::Wake,c==Clip::Sleep?.05:.12); play.full=!fast;
        if(fast) wake=1;
    } else if(c==Clip::Wake && fast && play.full) {
        if(play.phase>times.riseAt) stand(.16); else play.full=false;
    }
}
void Controller::press(Paw side,Pointer p) {
    move(p); orbit.reset(); resting=false; resetIdle();
    if(play.clip==Clip::SpinFall || (grip && grip->on)) return;
    if(!deferred.empty() || root.dashMax) {
        if(deferred.empty()) interrupt(true);
        deferred.push_back(side);
        if(deferred.size()>3) deferred.pop_front();
    } else strike(side);
}
void Controller::strike(Paw side) {
    if(play.clip==Clip::Purr) change(Clip::Idle,.12);
    if(rest(play.clip) || play.clip==Clip::Wake || play.clip==Clip::Loading || play.clip==Clip::Roll) stand(.13);
    if(!paw) { paw=Swipe{side}; queue.clear(); }
    else if(queue.size()<3) queue.push_back(side);
    else queue.back()=side;
}
void Controller::cancelPaws() { paw.reset(); queue.clear(); deferred.clear(); }
bool Controller::call(double loudness) {
    if(play.clip==Clip::SpinFall) return false;
    resetIdle();
    if(play.clip==Clip::LieDown || play.clip==Clip::Sleep || play.clip==Clip::Wake) stand(.16);
    if(!voice) voice=Voice{0,0,loudness,loudness};
    else { voice->to=loudness; voice->phase=retrigger(voice->phase); }
    return true;
}
bool Controller::grab(double h,double offset) {
    if(play.clip==Clip::SpinFall) return false;
    orbit.reset(); turnRate=0; resting=false; cancelPaws(); deadZone=0;
    if(play.clip!=Clip::Idle) stand(.16);
    grip=Grip{true,grip?grip->weight:0,h,offset,grip?grip->offset:0,grip?grip->time:0,{}};
    return true;
}
void Controller::trigger(Clip action) {
    orbit.reset(); root.dashMax=0; turnRate=0; resting=false;
    if(action>=Clip::PawLeft && action<=Clip::PawBoth) {
        if(play.clip!=Clip::SpinFall) { strike(Paw(int(action)-int(Clip::PawLeft)+1)); idle=0; }
        return;
    }
    cancelPaws();
    if(action==Clip::Meow) return; // Scene calls call() and schedules the sound.
    if(action==Clip::Walk) {
        auto p=project({width/2,height/2});
        double sign=(p.x-root.x)*std::cos(root.yaw)-(p.z-root.z)*std::sin(root.yaw)>=0?1:-1;
        interrupt(true);
        if(play.clip==Clip::SpinFall) return;
        orbit=Orbit{0,sign,root.yaw,project(pointer),pointer};
    } else if(special(action)) { pending=action; armed=false; }
    else if(action==Clip::Roll) {
        wheel.sign=1; wheel.rate=1800; wheel.until=wheel.demo=now+1600;
    } else if(action==Clip::LieDown) {
        if(std::abs(wrap(facing()-root.yaw))>.05 || play.clip==Clip::SpinFall) {
            bool restart=play.clip!=Clip::Idle;
            if(restart) change(Clip::Idle,.16);
            gait.stop(restart); resting=true;
        } else change(Clip::LieDown,.16);
    }
    resetIdle(24);
    if(action==Clip::LieDown && !resting) idle=1;
}
void Controller::advanceClip(double dt,double speed,double distance,bool moved,bool loading) {
    if(pending) {
        auto clip=*pending; pending.reset();
        if(clip!=Clip::Purr || play.clip!=Clip::SpinFall) {
            cancelPaws(); turnRate=0; orbit.reset(); root.dashMax=0;
            change(clip,.1);
            play.pivot=hold>0?center:target;
            play.length=(strokes.length?strokes.length:40)/scale;
            if(clip==Clip::Purr) armed=true;
            consumed=true;
        }
    }
    wheel.rate+=((now<wheel.demo?1800:std::abs(wheel.delta)/dt)-wheel.rate)*ease(dt,.14);
    wheel.delta=0;
    const bool rolling=now<wheel.until;
    if(rolling && play.clip!=Clip::Roll && play.clip!=Clip::SpinFall && !paw && deferred.empty() && !grip) {
        orbit.reset(); turnRate=0; resting=false; change(Clip::Roll,.15);
        if(!root.dashMax && gait.speed<20) {
            turnTo=(65*pi/180)*(std::sin(root.yaw)>0?1:-1); turnRate=260/reach;
        }
    }
    const double seconds=duration(play.clip);
    if(play.clip==Clip::SpinFall) {
        play.phase+=dt/seconds; idle=0; anchor=pointer;
        if(play.phase>=1) {
            stand(.12); hardUntil=now+1200; armed=false;
            auto p=project(pointer);
            if(std::hypot(p.x-root.x,p.z-root.z)>reach+30) dash();
        }
    } else if(play.clip==Clip::Purr) {
        play.phase+=dt/seconds; idle=0; anchor=pointer;
        auto p=project(pointer);
        play.far=std::hypot(p.x-play.pivot.x,p.z-play.pivot.z)>std::max(80.,play.length*1.2)?play.far+dt:0;
        if(play.phase>=1 || play.far>.14) { stand(play.far>.14?.14:.1); softUntil=now+1200; }
    } else if(play.clip==Clip::Wake) {
        bool fast=!play.full;
        play.phase+=dt/(fast?.26/times.riseAt:seconds);
        bool done=play.phase>=(fast?times.riseAt:1);
        if(play.full && (distance>std::max(26.,deadZone) || (speed>260 && distance>deadZone+8))) interrupt(true);
        if(done) { stand(fast?.18:.05); resetIdle(); }
    } else if(rest(play.clip)) {
        play.phase+=dt/seconds;
        if(moved || (loading && !paw)) interrupt(distance>26 || speed>260 || loading);
        else if(play.clip==Clip::LieDown && play.phase>=1) change(Clip::Sleep,.05);
        else if(play.clip==Clip::Sit && idle>2.2) change(Clip::LieDown,.12,times.sitAt);
    } else if(play.clip==Clip::Loading) play.phase+=dt/seconds;
    else if(play.clip==Clip::Roll) {
        idle=0;
        double t=std::clamp((wheel.rate-250)/4250,0.,1.);
        double goal=rolling?wheel.sign*mix(1.15,3,t*t*(3-2*t)):
            (play.velocity<0?-1:1)*std::max(std::abs(play.velocity),3.3);
        play.velocity+=(goal-play.velocity)*ease(dt,.07);
        double before=play.phase-.9;
        play.phase+=play.velocity*dt; play.travel+=std::abs(play.velocity)*dt;
        if(!rolling && std::floor(before)!=std::floor(play.phase-.9) && play.travel>.6) {
            stand(.26); anchor=pointer; deadZone=0;
        }
    }
    if(moved && play.clip!=Clip::Wake) { resetIdle(); turnRate=0; }
    if(paw || root.dashMax || orbit) idle=std::min(idle,.05);
}
void Controller::follow(double dt,Gait::Kind kind,Pointer speed,bool moved,bool loading,Ground& aim,Ground& lead) {
    bool shaking=!grip && strokes.count>=2 && !special(play.clip) && !orbit;
    if(grip) grip->offset+=((grip->on?grip->dy:0)-grip->offset)*ease(dt,.06);
    aim=project({pointer.x,pointer.y+(grip?grip->offset:0)});
    lead=project(speed);
    Ground desired=aim;
    if(shaking) {
        auto p=project({strokes.x,strokes.y});
        if(hold<.02) center=p;
        center.x+=(p.x-center.x)*ease(dt,.1); center.z+=(p.z-center.z)*ease(dt,.1);
        if(std::hypot(aim.x-center.x,aim.z-center.z)>strokes.length/scale*1.25+40) strokes={};
    }
    hold+=((shaking?1:0)-hold)*ease(dt,.05);
    if(hold<.003) hold=0;
    if(hold) {
        desired={mix(aim.x,center.x,hold),mix(aim.z,center.z,hold)};
        lead.x*=1-hold; lead.z*=1-hold;
    }
    if(play.clip==Clip::Purr) { desired=play.pivot; lead={}; }
    if(orbit) {
        constexpr double radius=46;
        auto& o=*orbit;
        o.time+=dt;
        double t=std::min(1.,o.time/(tau*radius/105));
        double angle=o.yaw-o.sign*pi/2+o.sign*((t-std::sin(tau*t)/tau*.35)*tau);
        desired={o.origin.x+o.sign*radius*std::cos(o.yaw)+radius*std::sin(angle),
                 o.origin.z-o.sign*radius*std::sin(o.yaw)+radius*std::cos(angle)};
        lead={(desired.x-target.x)/dt,(desired.z-target.z)/dt};
        if(t>=1) orbit.reset();
    }
    if(moved || play.clip!=Clip::Idle) resting=false;
    if(resting && !turnRate && std::hypot(aim.x-root.x-reach*std::sin(root.yaw),aim.z-root.z-reach*std::cos(root.yaw))<6) {
        turnTo=facing();
        if(std::abs(wrap(turnTo-root.yaw))>.05) turnRate=150/reach;
        else { resting=false; idle=1; change(Clip::LieDown,.16); }
    }
    // Sitting requires a settled gait both before and after this step.
    bool settled=play.clip==Clip::Idle && !grip && !paw && !root.dashMax && !hold && gait.mode==Gait::Idle && !resting;
    if(settled && !turnRate && idle>(loading?.2:.5)) {
        turnTo=facing();
        if(std::abs(wrap(turnTo-root.yaw))>.25) turnRate=95/reach;
    }
    if(settled && !turnRate && voice && voice->phase<.5 && std::cos(root.yaw)<.45) {
        turnTo=facing(); turnRate=330/reach;
    }
    if(turnRate && (std::abs(wrap(turnTo-root.yaw))<.03 || paw)) turnRate=0;
    if(play.clip==Clip::SpinFall && play.phase>.05 && play.phase<.4) {
        root.yaw=wrap(root.yaw+wrap(heading-root.yaw)*std::min(1.,dt/(.4-play.phase)/duration(Clip::SpinFall)));
        root.goal=root.yaw;
    }
    if(play.clip!=Clip::SpinFall && !rest(play.clip) && !(play.clip==Clip::Wake && play.full)) {
        if(!root.dashMax) root.dashSpeed=0;
        pursuit.advance(root,dt,{target.x,target.z,desired.x,desired.z,lead.x,lead.z,depth,reach,hold,turnTo,turnRate});
    } else { root.vx=root.vz=0; root.turn*=std::exp(-dt/.05); }
    target=desired;
    if(!deferred.empty() && (!root.dashMax || (std::hypot(aim.x-root.x,aim.z-root.z)-reach)/std::max(root.dashSpeed,1.)<.07)) {
        for(auto side:deferred) strike(side);
        deferred.clear();
    }
    double transition=gait.advance({root.x,root.z,root.yaw,root.vx,root.vz,root.turn,depth,play.clip==Clip::Idle,
                                    false,bool(grip),bool(turnRate)},dt,kind,duration(Clip::Idle));
    if(transition) mixer.start(transition);
    if(settled && play.clip==Clip::Idle && !paw && deferred.empty() && !root.dashMax && !orbit && !turnRate &&
       !hold && gait.mode==Gait::Idle && !resting) {
        if(loading) { if(idle>.22) change(Clip::Loading,.3); }
        else if(idle>1) change(Clip::Sit,.34);
    }
    if(play.clip==Clip::Loading) {
        if(moved) stand(.16);
        else if(!loading) { change(Clip::Sit,.2,std::fmod(play.phase,1.)); idle=std::max(idle,1.); }
    }
}
void Controller::animate(double dt,Gait::Kind kind,bool loading,Ground aim,Ground lead) {
    const auto clip=play.clip;
    bool hit=false;
    if(paw) {
        double rate=queue.empty()?1:1.7;
        paw->phase+=dt/duration(swipe(paw->side))*(paw->phase<hitTime?rate:rate*1.25);
        if(paw->phase>=hitTime && !paw->hit) { paw->hit=hit=true; paw->contact=target; }
        if(!queue.empty() && paw->hit && !hit && paw->phase>hitTime+.08) {
            paw=Swipe{queue.front(),.1,false,true}; queue.pop_front(); mixer.start(.07);
        }
        if(paw->phase>=1) { paw.reset(); idle=0; }
        else {
            double moving=gait.mode==Gait::Idle?0:1;
            paw->moving=paw->moving<0?moving:paw->moving+(moving-paw->moving)*ease(dt,.05);
        }
    }
    if(grip) {
        bool close=!root.dashMax && std::hypot(aim.x-root.x,aim.z-root.z)<reach+34;
        grip->time+=dt;
        grip->weight+=((grip->on && close && clip==Clip::Idle?1:0)-grip->weight)*ease(dt,.075);
        if(clip==Clip::SpinFall || (!grip->on && grip->weight<.01)) grip.reset();
    }
    if(voice) {
        voice->phase+=dt/duration(Clip::Meow); voice->clock+=dt;
        voice->loud+=(voice->to-voice->loud)*ease(dt,.05);
        idle=std::min(idle,.1);
        if(voice->phase>=1 || clip==Clip::SpinFall) voice.reset();
    }
    const bool holding=grip && grip->weight>.02;
    int mask=paw?int(paw->side):holding?3:0;
    wake=std::max(0.,wake-dt/.3);
    const auto& m=gait.movement;
    bool seated=clip==Clip::Sit || clip==Clip::Loading;
    double weight=clip==Clip::Idle?1:seated?.25:0;
    Follow look{m.vx,m.vz,m.turn,m.yaw,aim.x+lead.x*.12-root.x,aim.z+lead.z*.12-root.z,reach,weight,false,bool(paw)};
    auto point=paw && paw->hit?paw->contact:target;
    Gait::Contact contact{clip==Clip::Idle || seated,mask,point.x,point.z,grip?grip->weight:0,paw?paw->phase:0,hitTime,0,0,0,0};
    double stretch=grip?grip->time/duration(Clip::Stretch):0;
    Layers layers{clip,play.phase,root.yaw,bool(paw),paw && paw->chained,paw?paw->moving:0,stretch-std::floor(stretch),
                  grip?grip->height:0,voice?voice->phase:-1,voice?voice->loud:0,voice?voice->clock:0};
    live=compose(kind,gait,layers,contact);
    mixer.update(live,dt,look);
    auto pos=gait.place(live,dt,look,contact,wake);
    bool dizzy=clip==Clip::SpinFall;
    effects.tick(live,dt,clip==Clip::Sleep || clip==Clip::Purr || dizzy,dizzy,loading);
    if(holding && !paw) grip->point=pos;
    Clip state=clip;
    if(!dizzy) {
        if(paw) state=swipe(paw->side);
        else if(grip && grip->on) state=Clip::Stretch;
        else if(voice) state=Clip::Meow;
        else if(loading && clip!=Clip::Purr && clip!=Clip::Roll) state=Clip::Loading;
        else if(clip==Clip::Idle) state=turnRate || gait.mode==Gait::Walk?Clip::Walk:gait.mode==Gait::Run?Clip::Run:Clip::Idle;
    }
    out.pet={root.x*scale,root.z*scale*elevation,scale,live[Yaw]};
    // Sprite packs follow the same action clocks, including reverse rolls.
    double phase=play.phase;
    if(state==Clip::Idle) phase=gait.idleTime;
    else if(state==Clip::Walk || state==Clip::Run) phase=gait.phase;
    else if(state==Clip::Stretch) phase=stretch;
    else if(state==Clip::Meow) phase=voice->phase;
    else if(state==Clip::Loading && clip!=state) phase=now*.001/duration(state);
    else if(paw && state==swipe(paw->side)) phase=paw->phase;
    out.phase=phase-std::floor(phase);
    out.state=state; out.hotX=pointer.x; out.hotY=pointer.y;
    out.grip=holding?Yarn::Grip{true,grip->point.x*scale,grip->point.z*scale*elevation,grip->weight}:Yarn::Grip{};
    out.away=std::hypot((root.x+reach*std::sin(root.yaw))*scale-pointer.x,(root.z+reach*std::cos(root.yaw))*scale*elevation-pointer.y);
    out.hit=paw && hit?int(paw->side):0;
}
const Controller::Output& Controller::update(double dt,double time,Gait::Kind kind,bool loading) {
    now=time;
    dt=std::clamp(dt,0.,.05);
    if(dt<.0001) {
        if(out.pet.scale) { out.hit=0; return out; }
        dt=.0001;
    }
    auto speed=velocity();
    double distance=std::hypot(pointer.x-anchor.x,pointer.y-anchor.y);
    idle+=dt;
    double threshold=play.clip==Clip::Sleep || play.clip==Clip::LieDown?5:play.clip==Clip::Sit?3.5:2.5;
    bool moved=distance>std::max(deadZone,threshold);
    if(now-lastShake>350) {
        strokes={};
        if(now>hardUntil && !special(play.clip)) { armed=true; consumed=false; }
    }
    if(grip) idle=0;
    advanceClip(dt,std::hypot(speed.x,speed.y),distance,moved,loading);
    Ground aim,lead;
    follow(dt,kind,speed,moved,loading,aim,lead);
    animate(dt,kind,loading,aim,lead);
    return out;
}
} // namespace cat::motion
