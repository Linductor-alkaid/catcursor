// Walk/run clips and world-space paw contacts, adapted from Cat Cursor's rig.js.
#include "gait.h"
#include "rig_math.h"

namespace cat::motion {
namespace {
using rigMath::smooth;
constexpr double pi=3.141592653589793,tau=2*pi,deg=pi/180;
constexpr double walkStride=40,runStride=100;
double cosine(double t) { return std::cos(t*tau); }
double sine(double t) { return std::sin(t*tau); }
double fract(double t) { return t-std::floor(t); }
struct Paw { double x,y,z,curl; };
Paw pawAt(int i,double time,bool run,bool hop) {
    constexpr double walkOffset[]={.25,.75,0,.5},runOffset[]={.51,.43,0,.07},hopOffset[]={.52,.6,0,.02};
    const bool front=i<2;
    const double side=i%2?-1:1;
    const double phase=fract(time-(run?runOffset:hop?hopOffset:walkOffset)[i]);
    const double duty=run?.27:hop?(front?.4:.44):.62,stride=run?runStride:walkStride;
    const double half=stride*duty/2;
    double y=0,curl=0,swing=0,z=half-stride*phase;
    if(phase>=duty) {
        const double u=(phase-duty)/(1-duty),u2=u*u,u3=u2*u,v=-stride*(1-duty);
        z=(2*u3-3*u2+1)*-half+(u3-2*u2+u)*v+(3*u2-2*u3)*half+(u3-u2)*v;
        const double lift=run?(front?13:12):hop?(front?9:10):(front?10.5:9);
        y=lift*std::pow(std::sin(pi*std::pow(u,.85)),1.25);
        curl=std::pow(std::sin(pi*std::pow(u,.7)),2);
        swing=std::sin(pi*u);
    }
    if(run) return {side*(front?7.5:9),y,(front?22:-16)+z,.9*curl};
    return {side*(hop?8.6:8.6-1.4*swing),y,(front?17:-17)+z,(hop?.6:.8)*curl};
}

// Every third sample of the original 72-sample envelope is also a phase
// candidate. Only paws, not 24 complete script poses, are needed at a switch.
struct Cycle {
    struct Sample { double y,z; };
    Sample candidates[24][4];
    double mid[4],air[72];
    Cycle(bool run,bool hop) {
        double low[4]={1e9,1e9,1e9,1e9},high[4]={-1e9,-1e9,-1e9,-1e9};
        bool flying[72];
        for(int n=0;n<72;++n) {
            flying[n]=true;
            for(int i=0;i<4;++i) {
                const auto p=pawAt(i,n/72.,run,hop);
                if(n%3==0) candidates[n/3][i]={p.y,p.z};
                low[i]=std::min(low[i],p.z); high[i]=std::max(high[i],p.z);
                if(p.y<=.4) flying[n]=false;
            }
        }
        for(int i=0;i<4;++i) mid[i]=(low[i]+high[i])/2;
        for(int n=0;n<72;++n) {
            int prev=0,next=0;
            while(prev<72 && flying[(n-prev+71)%72]) ++prev;
            while(next<72 && flying[(n+next+1)%72]) ++next;
            air[n]=flying[n]?(prev+.5)/(prev+next+1):-1;
        }
    }
    double match(const Gait& gait,double c,double s) const {
        if(!gait.planted) return 0;
        double best=1e9,time=0;
        for(int n=0;n<24;++n) {
            double score=0;
            for(int i=0;i<4;++i) {
                const auto& foot=gait.feet[i];
                const double z=(foot.position.x-gait.movement.x)*s+(foot.position.z-gait.movement.z)*c;
                score+=std::pow(z-candidates[n][i].z,2)+2*std::pow(foot.y-candidates[n][i].y,2);
            }
            if(score<best) { best=score; time=n/24.; }
        }
        return time;
    }
};
const Cycle& cycle(bool run,bool rabbit) {
    static const Cycle walk(false,false),hop(false,true),gallop(true,false);
    return run?gallop:rabbit?hop:walk;
}
} // namespace

void Gait::sample(Frame& p,Kind kind,bool run,double t) {
    for(int i=0;i<4;++i) {
        auto paw=pawAt(i,t,run,kind==Rabbit);
        const int j=FL+i*4;
        p[j]=paw.x; p[j+1]=paw.y; p[j+2]=paw.z; p[j+3]=paw.curl;
    }
    if(run) {
        const double stride=cosine(t-.36),bounce=.5+.5*cosine(2*t-.74);
        p[PelvisY]=26+4*bounce+4.5*cosine(t-.86); p[ChestY]=27+4*bounce+4*cosine(t-.3);
        p[PelvisZ]=-16-4.5*stride; p[ChestZ]=14+5*stride;
        p[HeadY]=47+4*bounce+2.6*stride; p[HeadZ]=27+5*stride;
        p[HeadPitch]=7*deg-6*deg*cosine(t-.42);
        p[LeftPitch]=p[RightPitch]=18*deg+7*deg*cosine(t-.62);
        p[LeftSplay]=p[RightSplay]=6*deg;
        p[Lift]=20*deg+13*deg*cosine(t-.16); p[CurlUp]=12*deg+28*deg*cosine(t-.42);
        p[Side]=5*deg*sine(t); p[CurlSide]=10*deg*sine(t-.15); p[Wave]=.1; p[TailPhase]=-tau*t;
        p[Scale]=1-.1*bounce; p[Shadow]=1-.15*bounce;
        if(kind==Rabbit) {
            p[PelvisY]=25+5*bounce+6*cosine(t-.74); p[ChestY]=26+5*bounce+6*cosine(t-.22);
            p[PelvisZ]=-16-5*stride; p[ChestZ]=14+6*stride;
            p[HeadY]=47+5*bounce+6*cosine(t-.27); p[HeadZ]=27+5*stride;
            p[HeadPitch]=5*deg-9*deg*cosine(t-.2);
            p[LeftPitch]=p[RightPitch]=.95+.25*stride; p[LeftSplay]=p[RightSplay]=.02;
            p[Wave]=.25+.35*cosine(t-.5); p[TailPhase]=tau*2*t;
        } else if(kind==Hamster) {
            const double bob=1.6*cosine(4*t);
            p[PelvisY]=Range{27,p[PelvisY]}.at(.35)+bob; p[PelvisZ]=Range{-16.5,p[PelvisZ]}.at(.35);
            p[ChestY]=Range{26,p[ChestY]}.at(.35)+bob; p[ChestZ]=Range{15,p[ChestZ]}.at(.35);
            p[HeadY]=Range{46,p[HeadY]}.at(.35)+.6*bob; p[HeadZ]=Range{29,p[HeadZ]}.at(.35);
            p[LeftPitch]+=.2; p[RightPitch]+=.2;
        } else if(kind!=Cat) {
            const double ears=.5+.5*cosine(t-.72);
            p[LeftPitch]=p[RightPitch]=.75-.35*ears; p[LeftSplay]=p[RightSplay]=.15+.75*ears;
            p[Lift]+=12*deg; p[CurlUp]+=10*deg; p[Mouth]=.5+.1*sine(t);
        }
    } else {
        p[PelvisY]=27.4+1.3*cosine(2*t-.62); p[ChestY]=29+1.3*cosine(2*t-.62-.5);
        p[PelvisZ]=-16.5; p[ChestZ]=14;
        p[PelvisX]=1.6*cosine(t-.31); p[ChestX]=1.4*cosine(t-.56);
        p[PelvisRoll]=6*deg*cosine(t-.31); p[ChestRoll]=5*deg*cosine(t-.56);
        p[HeadY]=52+1.2*cosine(2*t-1.28); p[HeadZ]=24.5+.8*cosine(2*t-.3); p[HeadX]=cosine(t-.62);
        p[HeadPitch]=3*deg+2.2*deg*cosine(2*t-.2); p[HeadRoll]=-2*deg*cosine(t-.6);
        p[LeftPitch]=p[RightPitch]=5*deg+3*deg*cosine(2*t-.45);
        p[Lift]=48*deg+4*deg*cosine(2*t-.8); p[CurlUp]=62*deg+9*deg*cosine(2*t-1.05);
        p[Side]=12*deg*cosine(t-.45); p[CurlSide]=30*deg*cosine(t-.68);
        if(kind==Rabbit) {
            const double hop=cosine(t-.46);
            p[PelvisX]=p[ChestX]=p[PelvisRoll]=p[ChestRoll]=p[HeadX]=p[HeadRoll]=0;
            p[PelvisY]=27.5+5.5*cosine(t-.72); p[PelvisZ]=-15.5-3*hop;
            p[ChestY]=28.5+5*cosine(t-.28); p[ChestZ]=13.5+3*hop;
            p[HeadY]=53+5.5*cosine(t-.33); p[HeadZ]=24+3*hop; p[HeadPitch]=3*deg-7*deg*cosine(t-.24);
            const double pitch=.3+.26*cosine(t-.4)-p[LeftPitch];
            p[LeftPitch]+=pitch; p[RightPitch]+=pitch; p[LeftSplay]=p[RightSplay]=-.16;
            p[Wave]=.15+.4*cosine(t-.52); p[TailPhase]=tau*2*t; p[Scale]=1-.05*(.5+.5*hop);
        } else if(kind==Hamster) {
            p[PelvisX]+=1.2*cosine(t-.31); p[PelvisY]+=1.6*cosine(4*t);
            p[ChestY]+=1.6*cosine(4*t-.3); p[HeadY]-=1.5;
        } else if(kind!=Cat) {
            p[Side]+=26*deg*sine(2*t); p[CurlSide]+=26*deg*1.1*(sine(2*t-.16)+sine(.16));
            p[LeftPitch]=p[RightPitch]=.05; p[LeftSplay]=p[RightSplay]=.05+.2*(.5+.5*cosine(2*t-.55));
            p[PelvisRoll]+=2*deg*sine(2*t);
        }
    }
    if(kind==Pug) {
        const double factor=run?.2:.3,sway=sine(t-.1)*(run?.5:1);
        p[Lift]=.05; p[CurlUp]=5.5; p[Side]=sine(2*t)*factor;
        p[CurlSide]=.12+.5*((sine(2*t-.12)-sine(-.12))*factor); p[Wave]=p[TailPhase]=p[Ground]=0;
        p[PelvisRoll]+=6*deg*sway; p[PelvisX]+=1.6*sway; p[ChestRoll]+=4*deg*sway;
    }
}

void Gait::stop(bool restart) {
    mode=Idle;
    if(restart) idleTime=0;
}

double Gait::advance(const Input& in,double dt,Kind kind,double idleDuration) {
    movement=in;
    const double c=std::cos(in.yaw),s=std::sin(in.yaw),forward=in.vx*s+in.vz*c;
    speed+=(std::hypot(forward,.45*(in.vx*c-in.vz*s))-speed)*(1-std::exp(-dt/.045));
    double blendTime=0,lift=0;
    strideScale=1; slip=0;
    if(in.active) {
        const Mode previous=mode;
        const double projected=speed*std::hypot(s,c*.72);
        if(in.grabbing && mode==Run) mode=Walk;
        slow=projected<9?slow+dt:0;
        if(in.reduced) {
            if(projected>20) mode=Walk;
            else if(slow>.05) mode=Idle;
        } else if(mode==Run) {
            if(projected<130) mode=projected<20?Idle:Walk;
        } else if(projected>185 && !in.grabbing && (fast+=dt)>.07*(1-smooth(projected,190,290))) mode=Run;
        else if(mode==Walk) {
            if(slow>.05) mode=Idle;
        } else if(projected>20 && !in.turning) mode=Walk;
        if(projected<=185) fast=0;
        const bool run=mode==Run;
        if(previous!=mode) {
            if(mode==Idle) { idleTime=0; blendTime=.17; }
            else {
                phase=cycle(run,kind==Rabbit).match(*this,c,s);
                blendTime=previous==Idle?.13:.11;
            }
        }
        if(mode==Idle) idleTime+=dt/idleDuration;
        else {
            const double stride=run?runStride:walkStride,limit=(run?4.6:3.5)*1.02;
            strideScale=std::clamp(speed/(stride*(run?2.9:2.4)),1.,Range{1.32,1.8}.at(std::pow(c,4)));
            double rate=(std::abs(forward)>.4*std::hypot(in.vx,in.vz)?forward:0)/(stride*strideScale);
            const double ratio=std::abs(rate)/limit;
            if(run || in.reduced) slip=smooth(ratio,1,1.25);
            if(run && slip>0) {
                const double factor=std::clamp(ratio,1.,4.),air=cycle(true,false).air[int(fract(phase)*72)%72];
                const double k=smooth(factor,1,2);
                rate=std::copysign(air>=0?Range{limit,2.7}.at(k):limit*Range{1,1.45}.at(k),rate);
                if(air>=0) lift=std::sin(pi*air)*9*smooth(factor,1,2.4);
            } else rate=std::clamp(rate,-limit,limit);
            if(run && std::abs(rate)<1.6 && rate>=-.3) rate=1.6;
            phase=fract(phase+rate*dt);
        }
    }
    rise+=(lift-rise)*(1-std::exp(-dt/.03));
    return blendTime;
}

void Gait::sampleLive(Frame& p,Kind kind) const {
    sample(p,kind,mode==Run,phase);
    if(strideScale<=1) return;
    // The original rig measured stride centres once at controller creation,
    // but matched phase against the current animal after a live coat switch.
    const auto& profile=cycle(mode==Run,rabbitStart);
    for(int i=0;i<4;++i) {
        auto& z=p[FL+4*i+2];
        z=profile.mid[i]+(z-profile.mid[i])*strideScale;
    }
}

void Gait::translate(double dx,double dz) {
    auto shift=[&](Point& p){ p.x+=dx; p.z+=dz; };
    if(planted) for(auto& f:feet) {
        shift(f.position);
        if(f.step.duration) { shift(f.step.from); shift(f.step.to); }
    }
}

Gait::Point Gait::place(Frame& p,double dt,const Follow& follow,const Contact& contact,double wake) {
    // Apply the lift and world transform only after the mixer has recorded
    // its local history. Full follow weight identifies the active idle clip.
    const auto& m=movement;
    const double turnLift=follow.weight==1?4.5*smooth(std::abs(m.turn),9,15):0;
    const double lift=m.reduced?0:rise+11*std::sin(pi*wake)+turnLift;
    if(lift>0) { p[RootY]+=lift; p[Scale]*=1-.012*lift; p[Shadow]*=1-.015*lift; }
    const double c=std::cos(m.yaw+p[Yaw]),s=std::sin(m.yaw+p[Yaw]);
    const double x=m.x+p[RootX],z=m.z+p[RootZ];
    const bool free=lift>1.2 || !contact.grounded;
    const double motion=std::hypot(m.vx,m.vz*m.depth)+std::abs(m.turn)*20;
    const double duration=std::clamp(.17-motion*2e-4,.09,.17);
    Point base[4];
    struct Candidate { double distance; int index; } candidates[4];
    int count=0,stepping=0;
    for(int i=0;i<4;++i) {
        auto& f=feet[i];
        auto& step=f.step;
        if(step.duration) ++stepping; // Count even steps ending on this frame.
        const int j=FL+i*4;
        const double bx=x+p[j]*c+p[j+2]*s,bz=z-p[j]*s+p[j+2]*c;
        base[i]={bx,bz};
        if(!planted) f.position=base[i];
        const bool held=contact.mask&(1<<i);
        if(free || p[j+1]>.9 || held) {
            step={}; f.down=false;
            const double decay=std::exp(-dt/(held?.03:free?.05:.04));
            f.offset.x*=decay; f.offset.z*=decay; f.lift*=decay;
        } else if(step.duration) {
            const bool first=!step.time;
            step.time=std::min(1.,step.time+dt/step.duration);
            const double u=smooth(step.time,0,1),track=first?1:1-smooth(step.time,.35,.7);
            auto offset=[&](double start,double& target,double origin,double v) {
                const double next=origin+std::clamp(v*step.duration*.6,-14.,14.);
                target=track==1?next:Range{target,next}.at(track);
                return Range{start,target}.at(u)-origin;
            };
            f.offset={offset(step.from.x,step.to.x,bx,m.vx),offset(step.from.z,step.to.z,bz,m.vz)};
            const double arc=std::sin(pi*step.time);
            f.lift=step.height*arc; p[j+3]=std::max(p[j+3],.5*arc);
            if(step.time>=1) { step={}; f.down=true; f.lift=0; }
        } else {
            if(f.down) f.offset={f.position.x-bx,f.position.z-bz};
            f.down=true;
            f.lift*=std::exp(-dt/.03);
            if(slip>0 && mode!=Idle) {
                const double decay=std::exp((-dt/.05)*slip);
                f.offset.x*=decay; f.offset.z*=decay;
            }
            // Stable descending insertion: equal distances retain FL, FR, BL, BR order.
            const double d=std::hypot(f.offset.x,f.offset.z*m.depth);
            int k=count++;
            while(k && candidates[k-1].distance<d) { candidates[k]=candidates[k-1]; --k; }
            candidates[k]={d,i};
        }
    }
    planted=true;
    const double threshold=speed<14 && std::abs(m.turn)<.6 && mode==Idle?2.2:9;
    const double maximum=17*(mode==Run?1.4:1);
    for(int k=0;k<count;++k) {
        auto [distance,i]=candidates[k];
        auto& f=feet[i];
        if(distance>maximum || (distance>threshold && stepping<2 && !feet[i^1].step.duration)) {
            f.step={0,distance>maximum?duration*.75:duration,std::clamp(3+distance*.35,3.,9.),f.position,{}};
            ++stepping;
        }
    }
    Point grip{};
    for(int i=0;i<4;++i) {
        auto& f=feet[i];
        const int j=FL+i*4;
        Point pos{base[i].x+f.offset.x,base[i].z+f.offset.z};
        if(contact.mask&(1<<i)) {
            const double cosYaw=std::cos(m.yaw),sinYaw=std::sin(m.yaw);
            const bool both=contact.mask==3;
            const double side=both?0:i?contact.rightX:contact.leftX;
            const double reach=(i?contact.rightZ:contact.leftZ)+1.8;
            const double ax=follow.hitting?m.x+side*cosYaw+reach*sinYaw:m.x+follow.reach*sinYaw;
            const double az=follow.hitting?m.z-side*sinYaw+reach*cosYaw:m.z+follow.reach*cosYaw;
            double dx=contact.x-ax,dz=contact.z-az;
            const double distance=std::hypot(dx,dz);
            if(distance>26) { dx*=26/distance; dz*=26/distance; }
            if(follow.hitting) {
                const double weight=smooth(contact.phase,.12,contact.hit)*(1-smooth(contact.phase,.56,.86));
                const double lean=.25/(both?2:1);
                dx*=weight; dz*=weight;
                pos.x+=dx; pos.z+=dz;
                p[ChestX]+=(dx*cosYaw-dz*sinYaw)*lean; p[ChestZ]+=(dx*sinYaw+dz*cosYaw)*lean;
            } else {
                grip={ax+dx,az+dz};
                pos.x+=dx*contact.grip; pos.z+=dz*contact.grip;
                p[ChestX]+=(dx*cosYaw-dz*sinYaw)*.15*contact.grip;
                p[ChestZ]+=(dx*sinYaw+dz*cosYaw)*.15*contact.grip;
            }
        }
        f.position=pos; f.y=p[j+1]+f.lift+0.;
        const double dx=pos.x-x,dz=pos.z-z;
        p[j]=dx*c-dz*s; p[j+2]=dx*s+dz*c; p[j+1]=f.y;
    }
    p[Yaw]+=m.yaw;
    return grip;
}
} // namespace cat::motion
