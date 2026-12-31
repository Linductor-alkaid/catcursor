// Continuous animation and species variations adapted from the Cat Cursor rig.
#include "keyframes.h"
#include "rig_math.h"
#include <stdexcept>

namespace cat::motion {
namespace {
using Kind=Gait::Kind;
constexpr double pi=3.141592653589793,tau=2*pi,deg=pi/180;
bool canine(Kind k) { return k>=Gait::Dog && k<=Gait::Dachshund; }
double unit(double t) { return std::clamp(t,0.,1.); }
double frac(double t) { return t-std::floor(t); }
double mix(double a,double b,double t) { return a+(b-a)*t; }
double sine(double t) { return std::sin(t*tau); }
double cosine(double t) { return std::cos(t*tau); }
double breath(double t) { return .5-.5*cosine(t); }
double ss(double a,double b,double t) { return rigMath::smooth(t,a,b); }
double window(double t,double a,double b,double edge) { return ss(a,a+edge,t)*(1-ss(b-edge,b,t)); }
double bump(double t,double center,double width) {
    double u=std::abs(t-center)/width;
    return u>=1?0:(1+std::cos(u*pi))/2;
}
void ears(Frame& p,double pitch,double splay=0) {
    p[LeftPitch]+=pitch; p[RightPitch]+=pitch; p[LeftSplay]+=splay; p[RightSplay]+=splay;
}
void add(Frame& p,const Frame& delta,double weight) {
    if(weight) for(int i=0;i<Count;++i) p[i]+=delta[i]*weight;
}
void wag(Frame& p,double cycles,double amount) {
    p[Side]+=amount*sine(cycles);
    p[CurlSide]+=amount*1.1*(sine(cycles-.16)+sine(.16));
}
void pant(Frame& p,double amount,double cycles) { p[Mouth]=std::max(p[Mouth],amount*(.5+.1*sine(cycles))); }
void shake(Frame& p,double t,double from,double to,double turns,bool dog=false) {
    if(t<=from || t>=to) return;
    double u=(t-from)/(to-from),a=std::pow(std::sin(pi*u),1.2),r=turns*u;
    double sway=sine(r),lag=sine(r-(dog?.17:.16));
    p[HeadRoll]+=(dog?17:15)*deg*a*sway; p[HeadYaw]+=(dog?14:13)*deg*a*sway;
    p[ChestRoll]+=(dog?6:4)*deg*a*sine(r-.1);
    if(dog) {
        p[PelvisRoll]+=5*deg*a*sine(r-.22);
        p[LeftSplay]+=a*(.55-.5*lag); p[RightSplay]+=a*(.55+.5*lag);
        p[Side]-=.3*a*sine(r-.3);
    } else {
        p[LeftSplay]+=20*deg*a*(.6-lag); p[RightSplay]+=20*deg*a*(.6+lag);
        p[CurlSide]-=14*deg*a*sine(r-.3);
    }
    p[Open]*=1-.95*ss(0,.2,u)*(1-ss(.8,1,u));
}
// While the body turns, alternate diagonal feet between support and swing.
void circle(Frame& p,double yaw,double stride,double stance,double lift,double weight) {
    constexpr double delays[]={0,.5,.54,.04};
    for(int i=FL;i<=BR;i+=4) {
        double phase=frac(yaw/stride-delays[(i-FL)/4]),angle,up=0;
        if(phase<stance) angle=stride*(stance/2-phase);
        else {
            double u=(phase-stance)/(1-stance);
            angle=stride*stance*(ss(0,1,u)-.5); up=std::sin(pi*u);
        }
        angle*=weight;
        double x=p[i],z=p[i+2],c=std::cos(angle),s=std::sin(angle);
        p[i]=x*c+z*s; p[i+2]=z*c-x*s;
        p[i+1]+=lift*weight*up; p[i+3]=std::max(p[i+3],.9*weight*(up*up));
    }
}
} // namespace

Frame Keyframes::sit(bool loading,double t) const {
    Frame p=sitting;
    p[ChestY]+=(loading?.8:.9)*breath(2*t); p[HeadY]+=1.3*breath(2*t-.08);
    p[CurlSide]+=16*deg*sine(t-.1); p[Side]+=4*deg*sine(t);
    if(loading) {
        double a=window(t,.12,.46,.09),b=window(t,.58,.92,.09);
        p[HeadRoll]+=9*deg*a-8*deg*b; p[HeadX]+=1.6*a-1.4*b;
        p[LeftSplay]+=5*deg*a; p[RightSplay]+=5*deg*b;
        p[Open]=1-bump(t,.53,.03); p[Spinner]=1; p[SpinPhase]=frac(.75+4*t);
    } else {
        p[HeadX]+=.5*sine(t); p[HeadRoll]+=3*deg*sine(t); p[CurlUp]+=14*deg*bump(t,.55,.13);
        p[Open]=1-bump(t,.4,.035);
        double twitch=bump(t,.7,.025);
        p[RightSplay]+=22*deg*twitch; p[RightPitch]+=12*deg*twitch;
    }
    return p;
}
Frame Keyframes::sleep(bool dog,double t) const {
    Frame p=dog?dogBed:sleeping;
    double a=breath(t);
    p[Squash]=1+.035*a; p[ChestY]+=(dog?1.4:1.3)*a; p[PelvisY]+=a;
    p[HeadY]+=(dog?.6:.7)*breath(t-.08);
    if(dog) {
        double twitch=bump(t,.7,.03)+.7*bump(t,.77,.03);
        p[LeftSplay]+=.25*twitch; p[CurlSide]+=16*deg*twitch;
    } else {
        p[CurlSide]+=5*deg*a; p[LeftSplay]+=14*deg*(bump(t,.72,.03)+.6*bump(t,.79,.03));
    }
    p[Sleep]=1; p[FxPhase]=t;
    return p;
}
void Keyframes::sitUp(Frame& p,bool rabbit) {
    p[PelvisY]+=rabbit?1:2; p[ChestY]+=rabbit?1:6; p[HeadY]+=rabbit?1:5; p[HeadRoll]+=rabbit?-.06:-.05;
    if(!rabbit) for(int i:{FL,FR}) { p[i]=i==FL?5.4:-5.4; p[i+1]=21; p[i+2]=20.5; p[i+3]=.4; }
}
Frame Keyframes::smallSleep(bool rabbit,double t) const {
    Frame p=sleep(false,t);
    double a=breath(t);
    p[PelvisX]=rabbit?1:2; p[PelvisY]=rabbit?20:22; p[PelvisZ]=rabbit?-11:-7;
    p[ChestX]=0; p[ChestY]=rabbit?14.5:19; p[ChestZ]=rabbit?7:3;
    p[HeadX]=rabbit?1:3; p[HeadY]=rabbit?26:8; p[HeadZ]=rabbit?17:7;
    p[HeadYaw]=(rabbit?14:38)*deg; p[HeadPitch]=(rabbit?7:20)*deg; p[HeadRoll]=(rabbit?4:8)*deg;
    p[FL]=rabbit?7:12; p[FL+2]=rabbit?14:6; p[FR]=rabbit?-6:-5; p[FR+2]=rabbit?15:9;
    p[FL+3]=p[FR+3]=rabbit?.4:0; p[BL]=11; p[BL+2]=rabbit?-1:2; p[BR]=rabbit?-11:-9; p[BR+2]=rabbit?-1:-6;
    p[PelvisY]+=(rabbit?2:3)*a; p[ChestY]+=(rabbit?2:3)*a;
    if(rabbit) {
        p[BL+3]=p[BR+3]=0; p[LeftPitch]=p[RightPitch]=1.42; p[LeftSplay]=p[RightSplay]=-.1;
        p[Wave]=.45; p[TailPhase]=0; p[HeadY]+=1.6*breath(t-.08);
        p[LeftPitch]-=.25*(bump(t,.72,.03)+.6*bump(t,.79,.03));
    } else { p[Ground]=0; p[HeadY]+=1.2*a; }
    return p;
}

namespace {
Frame lieDown(const Keyframes& k,bool dog,double t) {
    Frame p=(dog?k.dogDown:k.down).sample(t);
    if(dog) {
        double yaw=tau*(ss(.22,.68,t)*.45+unit((t-.22)/.46)*.55),a=window(t,.21,.69,.08),r=yaw/tau*4;
        p[Yaw]=yaw; circle(p,yaw,tau/4,.56,8,a);
        p[ChestY]+=1.2*a*cosine(2*r); p[PelvisY]+=1.1*a*cosine(2*r-.2); p[HeadY]+=1.5*a*cosine(2*r-.15);
        p[PelvisRoll]+=4*deg*a*sine(r); ears(p,0,.12*a*(1+cosine(2*r-.3))); ears(p,0,.35*bump(t,.91,.06));
        p[Side]+=.3*window(t,.02,.26,.06)*sine(t*14); p[Sleep]=ss(.93,1,t);
    } else {
        p[Open]*=1-bump(t,.33,.045); p[BL+1]+=3.5*bump(t,.12,.07); p[BR+1]+=3.5*bump(t,.19,.07);
        p[FL+1]+=3*bump(t,.43,.05); p[FR+1]+=3*bump(t,.5,.05); p[Sleep]=ss(.92,1,t);
    }
    p[FxPhase]=0;
    return p;
}
Frame wakeUp(const Keyframes& k,bool dog,double t) {
    Frame p=(dog?k.dogWake:k.wake).sample(t);
    p[Sleep]=1-ss(0,.09,t); p[FxPhase]=0;
    p[FL+1]+=4*bump(t,.27,.05)+3*bump(t,.4,.05)+5*bump(t,.66,.05);
    p[FR+1]+=4*bump(t,.31,.05)+3*bump(t,.43,.05)+5*bump(t,.7,.05);
    p[Open]*=1-bump(t,.17,.03);
    if(dog) {
        shake(p,t,.71,.9,4,true);
        p[Side]+=.45*window(t,.46,.7,.06)*sine(t*20)+.4*window(t,.88,1,.05)*sine(t*20);
    } else {
        p[CurlSide]+=8*deg*(window(t,.44,.62,.05)*std::sin(t*230)); shake(p,t,.76,.93,3.5);
    }
    return p;
}
Frame paw(const Keyframes& k,Clip clip,double t,double heading) {
    const bool both=clip==Clip::PawBoth,right=clip==Clip::PawRight;
    Frame p;
    double turn;
    if(both) {
        p=k.both.sample(t);
        turn=-38*deg*std::sin(heading)*ss(.04,.24,t)*(1-ss(.28,hitTime,t)); p[Yaw]+=turn;
    } else {
        const auto& curves=k.paw[right];
        double weight=std::max(ss(-.6,.6,(right?1:-1)*std::sin(heading)),ss(-.1,.6,-std::cos(heading)));
        p=curves[0].sample(t); blend(p,curves[1].sample(t),weight); turn=p[Yaw];
    }
    double c=std::cos(turn),s=std::sin(turn);
    for(int i=both?BL:FR;i<=BR;i+=4) {
        double x=p[i],z=p[i+2]; p[i]=x*c-z*s; p[i+2]=z*c+x*s;
    }
    p[ImpactL]=t<hitTime?0:std::pow(unit(1-(t-hitTime)/.36),1.4);
    if(both) p[ImpactR]=p[ImpactL];
    if(t>=hitTime) p[FxPhase]=t<1?unit((t-hitTime)/.36):0;
    if(right) mirror(p);
    return p;
}
Frame purr(const Keyframes& k,double t) {
    Frame p=k.purr.sample(t);
    double a=window(t,.07,.95,.1),u=unit((t-.09)/.8);
    constexpr double edge=.16;
    double angle=u<edge?u*u/(2*edge):u>1-edge?1-edge-(1-u)*(1-u)/(2*edge):u-edge/2;
    p[Yaw]=t>=.89?tau:tau*angle/(1-edge);
    double r=p[Yaw]/tau*6;
    circle(p,p[Yaw],tau/6,.56,12,window(t,.08,.92,.07));
    p[ChestY]+=1.9*a*breath(2*r-.05); p[PelvisY]+=1.6*a*breath(2*r-.12); p[HeadY]+=2*a*breath(2*r-.16);
    p[HeadRoll]+=7*deg*a*sine(r-.1); p[HeadYaw]+=14*deg*a;
    p[ChestRoll]+=4*deg*a*sine(r); p[PelvisRoll]-=4*deg*a*sine(r);
    p[Wave]+=.1*a; p[TailPhase]=-tau*9*t;
    p[CurlSide]+=9*deg*a*std::sin(tau*17*t)-10*deg*a*window(t,.1,.9,.15);
    return p;
}
Frame spinFall(const Keyframes& k,double t) {
    // Integrated turn speed, not quantized poses. Interpolate between the
    // original 200 midpoint samples to keep the heading continuous.
    static const auto distance=[] {
        std::array<double,201> d{};
        for(int i=0;i<200;++i) {
            double u=(i+.5)/200;
            d[i+1]=d[i]+std::min(1.,u/.14)*std::pow(1-u,.75);
        }
        return d;
    }();
    Frame p=k.spin.sample(t);
    double x=p[RootX],z=p[RootZ],c=std::cos(p[Roll]),s=std::sin(p[Roll]);
    p[RootX]=p[RootZ]=0;
    for(int i:{PelvisX,ChestX,HeadX,FL,FR,BL,BR}) { p[i]+=x*c; p[i+1]-=x*s; p[i+2]+=z; }
    double u=unit((t-.05)/(.4-.05)),sample=u*200;
    int index=std::min(199,int(sample));
    double yaw=3*tau*mix(distance[index],distance[index+1],sample-index)/distance.back();
    double a=window(t,.07,.43,.05);
    p[Yaw]+=yaw; circle(p,yaw,tau*.42,.5,12,a);
    p[RootX]+=3.5*a*sine(yaw/tau); p[RootZ]+=3.5*a*cosine(yaw/tau);
    p[Roll]+=6*deg*a*sine(u*3); p[HeadRoll]+=9*deg*a*sine(u*3-.12);
    double kick=window(t,.64,.85,.05),r=(t-.64)/.115;
    p[FL+2]+=3.5*kick*sine(r); p[BL+2]+=3*kick*sine(r-.3); p[FR+2]+=2*kick*sine(r-.5);
    p[BR+1]+=2*kick*sine(r-.2); p[HeadRoll]+=7*deg*kick*sine(r*.5); p[CurlUp]+=40*deg*bump(t,.745,.05);
    p[Dizzy]=ss(.12,.2,t)*(1-ss(.885,.9,t)); shake(p,t,.885,.985,3);
    p[EyePhase]=t<.92?3*t*tau:0; p[Stars]=ss(.52,.6,t)*(1-ss(.85,.9,t)); p[FxPhase]=t<.95?frac(t*3):0;
    return p;
}
void pugTail(Frame& p,Clip clip,double t) {
    double cycles=0,amount=0;
    bool periodic=true;
    switch(clip) {
    case Clip::Idle: cycles=9; amount=.34; break;
    case Clip::Sit: cycles=10; amount=.36; break;
    case Clip::Loading: cycles=5; amount=.26; break;
    case Clip::Stretch: cycles=8; amount=.5; break;
    case Clip::Purr: cycles=12; amount=.6*window(t,.05,.97,.06); periodic=false; break;
    case Clip::Wake: cycles=20; amount=.4*window(t,.46,1,.06); periodic=false; break;
    case Clip::LieDown: cycles=14; amount=.3*window(t,.02,.26,.06); periodic=false; break;
    default: break;
    }
    p[Lift]=.05; p[CurlUp]=5.5; p[Side]=sine(cycles*t)*amount;
    p[CurlSide]=.12+.5*((sine(cycles*t-.12)-(periodic?sine(-.12):0))*amount);
    p[Wave]=p[TailPhase]=p[Ground]=0;
    if(clip==Clip::Sit || clip==Clip::Loading) { p[Lift]=0; p[CurlUp]=4.4; }
    if(clip==Clip::Roll) { p[Lift]=1.4; p[CurlUp]=6; }
    if(clip==Clip::Sit) p[HeadRoll]+=17*deg*window(t,.2,.44,.05)-15*deg*window(t,.58,.8,.05);
}
void dogPose(Frame& p,Kind kind,Clip clip,double t) {
    switch(clip) {
    case Clip::Idle: {
        double tilt=window(t,.4,.8,.09);
        wag(p,9*t,24*deg); p[HeadRoll]+=12*deg*tilt; p[HeadY]-=tilt; p[PelvisX]+=.8*sine(9*t);
        if(kind==Gait::Dachshund) {
            double a=window(t,.28,.92,.25);
            p[HeadRoll]-=12*deg*a; p[HeadY]-=7*a; p[HeadZ]+=2*a;
            p[HeadPitch]+=deg*a*(17+4*sine(9*t)); p[HeadYaw]+=14*deg*a*sine(4*t);
        }
        break;
    }
    case Clip::Sit: {
        double a=window(t,.05,.93,.05);
        p[RightSplay]=p[RightPitch]=0; p[CurlSide]=-100*deg; p[Side]=128*deg; p[CurlUp]=0;
        wag(p,10*t,17*deg); p[ChestY]+=.5*a*breath(16*t); pant(p,a,16*t); p[HeadPitch]-=4*deg*a;
        break;
    }
    case Clip::Loading: {
        double a=window(t,.1,.48,.08),b=window(t,.56,.94,.08);
        p[HeadRoll]+=3*deg*a-17*deg*b; p[HeadPitch]+=7*deg; p[HeadX]+=1.5*a-2*b; p[HeadYaw]-=8*deg*b;
        p[LeftSplay]=p[RightSplay]=.14*(bump(t,.19,.07)+bump(t,.65,.07));
        p[CurlSide]=-100*deg; p[Side]=128*deg; wag(p,5*t,13*deg);
        break;
    }
    case Clip::Purr: {
        double a=window(t,.05,.97,.09),r=.5+.5*cosine(12*t-.2),sway=a*sine(12*t);
        p[Purr]=p[Wave]=0; p[Lift]=mix(p[Lift],62*deg,a); p[CurlUp]=mix(p[CurlUp],45*deg,a);
        p[Side]=42*deg*sway; p[CurlSide]=50*deg*a*sine(12*t-.15)+keyframes().neutral[CurlSide]*(1-a);
        p[PelvisX]+=2.6*sway; p[PelvisRoll]-=6*deg*sway; p[ChestX]-=1.2*sway;
        ears(p,0,.1*a+.4*a*r); pant(p,window(t,.1,.92,.07),9*t);
        break;
    }
    case Clip::SpinFall: {
        double a=window(t,.07,.46,.06);
        ears(p,0,.75*a); p[LeftPitch]*=1-a; p[RightPitch]*=1-a; pant(p,window(t,.6,.87,.04),14*t);
        break;
    }
    case Clip::Roll:
        p[LeftPitch]=p[RightPitch]=2; p[LeftSplay]=p[RightSplay]=-.1;
        if(kind==Gait::Dachshund) {
            for(int i:{PelvisX,ChestX,HeadX}) { p[i+1]+=10; p[i+2]+=i==PelvisX?8:-8; }
            p[HeadZ]-=4; p[HeadPitch]+=.25;
        }
        break;
    default: break;
    }
    if(kind==Gait::Pug) pugTail(p,clip,t);
}
void hamsterPose(Frame& p,Clip clip,double t) {
    auto twitch=[&](double a,double b,double cycles) {
        p[TailPhase]=1.5*window(t,a,b,(b-a)*.25)*sine(cycles*(t-a)/(b-a));
    };
    if(clip==Clip::Idle) {
        if(t>.6) twitch(.76,.96,6); else twitch(.08,.26,5);
        p[Wave]=.75*window(t,.36,.72,.08)*(.85+.15*cosine(8*t));
    } else if(clip==Clip::Sit) {
        if(t>.5) twitch(.62,.94,10); else twitch(.06,.34,9);
        double sway=window(t,.62,.94,.08)*sine(5*t),a=window(t,.08,.36,.08);
        p[FL+1]+=1.5*sway; p[FR+1]-=1.5*sway; p[HeadY]+=1.5*a; p[HeadPitch]-=7*deg*a;
    } else if(clip==Clip::Loading) {
        double a=sine(4*t); p[FL+1]+=.8*a; p[FR+1]+=.8*a; p[HeadY]+=.5*a; twitch(0,1,16);
    }
}
void rabbitPose(Frame& p,Clip clip,double t) {
    if(clip==Clip::Idle || clip==Clip::Sit || clip==Clip::Loading) {
        p[Wave]=0; p[TailPhase]=tau*(clip==Clip::Loading?12:14)*t;
        if(clip==Clip::Idle) {
            double a=window(t,.66,.92,.06);
            p[RightSplay]+=.3*a; p[RightPitch]+=.2*a; ears(p,.04*(1-cosine(t)));
        } else if(clip==Clip::Sit) {
            double a=window(t,.14,.36,.05),b=window(t,.58,.86,.05);
            p[LeftSplay]+=.45*a; p[LeftPitch]+=.25*a; p[RightSplay]+=.45*b; p[RightPitch]+=.3*b;
            p[HeadYaw]+=5*deg*(a-b);
        } else for(int i:{LeftPitch,RightPitch}) {
            double u=2*t+(i==LeftPitch?0:.5);
            p[i]+=.38-.38*cosine(u); p[i+1]+=.1-.1*cosine(u-.08);
        }
    } else if(clip==Clip::LieDown) {
        p[TailPhase]=tau*6*std::min(1.,t/.8); p[Wave]=.45*ss(.5,.88,t);
    } else if(clip==Clip::Wake) {
        double a=window(t,.4,.68,.1);
        p[TailPhase]=tau*9*t; p[Wave]=.45*(1-ss(.04,.3,t))+.3*a; ears(p,.6*a);
    } else if(clip>=Clip::PawLeft && clip<=Clip::PawBoth) {
        double a=.35*bump(t,.3,.14)-.3*bump(t,.47,.1);
        p[TailPhase]=tau*2*t; ears(p,a); p[Wave]=.9*a;
    }
}
void smallPose(Frame& p,const Keyframes& k,bool rabbit,Clip clip,double t) {
    if(clip==Clip::Sit || clip==Clip::Loading) k.sitUp(p,rabbit);
    if(clip==Clip::LieDown) {
        add(p,k.sitDelta[rabbit],ss(.05,.24,t)*(1-ss(.36,.56,t)));
        add(p,k.sleepDelta[rabbit],rabbit?ss(.5,.88,t):ss(.56,.9,t));
    } else if(clip==Clip::Wake) add(p,k.sleepDelta[rabbit],1-(rabbit?ss(.04,.3,t):ss(.06,.32,t)));
    else if(clip==Clip::SpinFall) {
        double a=ss(.5,.57,t)*(1-ss(.86,.91,t));
        p[Pivot]=(rabbit?20:20.5)*ss(0,.05,t)*(1-ss(.95,1,t)); p[RootY]*=1-a;
        for(int i:{FL,FR,BL,BR}) {
            if(p[i+1]<0) p[i+1]*=rabbit?.6:.45;
            p[i]*=1-(rabbit?.3:.35)*a; p[i+2]*=1-(rabbit?.15:.2)*a;
        }
        if(rabbit) {
            double spin=window(t,.07,.46,.08),kick=.3*sine((t-.64)/.115)*window(t,.62,.86,.05);
            ears(p,.35*spin+.5*a+kick,spin+.25*a); p[Wave]=.2*spin+kick; p[TailPhase]=0; p[Ground]=1;
        } else p[Ground]=1-a;
    }
    if(rabbit) rabbitPose(p,clip,t); else hamsterPose(p,clip,t);
}
Frame hamsterTurn(const Keyframes& k,double t,double heading) {
    Frame p=k.hamsterTurn.sample(t);
    double angle=-.9*std::atan2(std::sin(heading),std::cos(heading)),a=window(t,.2,.86,.08),r=6*(t-.2)/.66;
    p[Yaw]=angle*ss(.06,.2,t)*(1-ss(.86,.98,t));
    double up=(bump(t,.13,.07)+bump(t,.92,.06))*std::min(1.,.35+std::abs(angle));
    p[RootY]=9*up; p[Scale]=1-.1*up;
    for(int i:{FL,FR}) {
        double u=sine(r+(i==FL?0:.08));
        p[i]+=(i==FL?1:-1)*(7.5-1.5*u)*a; p[i+1]+=(10+6*u)*a; p[i+2]+=(8+2*u)*a;
        p[i+3]=mix(p[i+3],.3,a);
    }
    p[HeadPitch]+=(7+6*sine(r-.1))*deg*a; p[HeadRoll]=5*deg*a*sine(r/2); p[HeadY]-=1.5*a*sine(r);
    return p;
}
Frame rabbitJump(const Keyframes& k,double t) {
    Frame p=k.rabbitJump.sample(t);
    double up=0,yaw=0,tilt=0;
    for(double start:{.12,.45}) {
        double u=unit((t-start)/.23);
        up+=4*u*(1-u); yaw+=pi*ss(0,1,u);
        if(u>0 && u<1) tilt+=(start<.3?1:-1)*std::sin(tau*u)*std::sin(pi*u);
    }
    p[Yaw]=yaw; p[RootY]=27*up; p[Scale]=1-.3*up; p[Shadow]=1-.45*up;
    p[PelvisRoll]=.5*tilt; p[ChestRoll]=-.3*tilt; p[Roll]=.26*tilt; p[HeadRoll]+=.35*tilt;
    p[BL]+=7*tilt; p[BR]+=7*tilt;
    auto bounce=[](double u) {
        double a=0;
        for(double start:{.12,.45}) a+=.55*bump(u,start+.05,.07)-.35*bump(u,start+.18,.07)+.45*bump(u,start+.27,.05);
        return a;
    };
    ears(p,bounce(t)+.12*window(t,.74,.95,.06),.25*up);
    p[Wave]=1.2*bounce(t-.02)*window(t,.02,.98,.04); p[TailPhase]=tau*8*t;
    return p;
}
Frame reach(Kind kind,double t,double height) {
    Frame p=keyframes().neutral;
    double a=unit(height/34),b=breath(2*t),c=breath(t);
    p[PelvisX]=0; p[PelvisY]=32-2*a; p[PelvisZ]=-20-1.5*c;
    p[ChestX]=0; p[ChestY]=15.5+8*a+.6*b; p[ChestZ]=11-c;
    p[HeadX]=0; p[HeadY]=32+27*a+.8*b; p[HeadZ]=21-9*a-c;
    p[HeadYaw]=0; p[HeadRoll]=3*deg*sine(t); p[HeadPitch]=(4-2*a)*deg;
    p[LeftPitch]=p[RightPitch]=14*deg; p[LeftSplay]=p[RightSplay]=8*deg;
    p[Lift]=74*deg; p[CurlUp]=34*deg; p[Side]=12*deg*sine(t); p[CurlSide]=34*deg*sine(t-.14);
    for(int i:{FL,FR}) { p[i]=(i==FL?1:-1)*(6.5-a); p[i+1]=height; p[i+2]=reachZ; p[i+3]=0; }
    p[BL+2]=p[BR+2]=-22; p[Open]=1-bump(t,.5,.05);
    if(canine(kind)) {
        p[HeadY]+=3.5-2*a; p[HeadPitch]-=9*deg; p[HeadRoll]+=5*deg*sine(t); p[PelvisY]+=1.2*breath(4*t);
        p[LeftPitch]=p[RightPitch]=.04; p[LeftSplay]=p[RightSplay]=.08+.06*cosine(4*t-.2);
        p[Side]=p[CurlSide]=0; wag(p,8*t,34*deg); p[PelvisX]+=1.5*sine(8*t-.1); pant(p,1,8*t);
        if(kind==Gait::Pug) pugTail(p,Clip::Stretch,t);
    } else if(kind==Gait::Rabbit) {
        p[PelvisY]-=3-2.4*unit(height/32); ears(p,1.05-.4*a+.05*sine(t)); p[Wave]=.15; p[TailPhase]=tau*10*t;
    }
    return p;
}
double envelope(double t) { return ss(.03,meowUp,t)*(1-ss(meowDown,.95,t))-.16*bump(t,.03,.05); }
void thump(Frame& p,double value,double loud,double clock) {
    double a=unit(value),weight=ss(0,.1,value)*(.6+.4*loud),up=0,down=0;
    double beat=std::floor((clock-.12)/.36+.5);
    for(int offset=-1;offset<=1;++offset) {
        double i=beat+offset;
        if(i<0 || std::fmod(i,3)==2) continue;
        double t=clock-.12-.36*i;
        if(t>-.12 && t<0) { double u=(t+.05)/.05; up+=t<-.05?ss(-.12,-.05,t):1-u*u; }
        if(t>=0 && t<.24) { double u=1-t/.24; down+=ss(0,.03,t)*(u*u)*std::cos(t*26); }
    }
    p[PelvisY]+=(-2.5*a+7*up-3.5*down)*weight; p[PelvisRoll]+=.14*up*weight;
    p[ChestY]+=(2.5*a-1.6*down)*weight; p[HeadY]+=(3.5*a-2.4*down)*weight; p[HeadPitch]-=5*deg*a*weight;
    p[BL+1]+=22*up*weight; p[BL+2]-=5*up*weight; p[BL]+=3*up*weight;
    for(int i:{LeftPitch,RightPitch}) {
        p[i]=mix(p[i],.02+.16*down*loud,a); p[i+1]=mix(p[i+1],-.06+.05*down,a);
    }
    p[Wave]=mix(p[Wave],.35*down*loud,a); p[Open]=std::max(p[Open],mix(p[Open],1.12,a)); p[Meow]=std::max(p[Meow],a);
}
void voice(Frame& p,Kind kind,double t,double loud,double clock) {
    double value=envelope(t),a=unit(value);
    p[Loud]=loud; p[Boil]=std::fmod(std::floor(clock*7),3.);
    if(kind==Gait::Rabbit) { thump(p,value,loud,clock); return; }
    double beat=clock/.36,bark=canine(kind)?std::pow(breath(beat-.02),.7):0;
    double amp=canine(kind)?value*(.3+.7*bark):value;
    double w=amp*(.6+.4*loud),v=std::max(0.,amp)*loud;
    p[PelvisY]+=-1.5*w; p[ChestY]+=3*w; p[ChestZ]+=1.5*w;
    p[HeadY]+=6*w; p[HeadZ]+=3*w; p[HeadPitch]+=-19*deg*w; ears(p,20*deg*w,16*deg*w);
    p[Lift]+=16*deg*w; p[CurlUp]+=-22*deg*w;
    p[HeadX]+=.5*v*std::sin(clock*67); p[HeadRoll]+=1.6*deg*v*std::sin(clock*53);
    p[Happy]=std::max(p[Happy],ss(.3,.7,value)); p[Meow]=std::max(p[Meow],a);
    if(canine(kind)) {
        p[Mouth]=mix(p[Mouth],a*(.3+.75*bark)*(.7+.3*loud),ss(0,.3,a));
        double u=a*(.55+.45*loud);
        p[HeadPitch]-=5*deg*u*bark; p[HeadZ]+=2.5*u*bark; p[ChestY]+=1.5*u*bark; p[PelvisY]-=u*bark;
        p[LeftPitch]=p[RightPitch]=mix((p[LeftPitch]+p[RightPitch])/2,.15,a);
        p[LeftSplay]=p[RightSplay]=mix((p[LeftSplay]+p[RightSplay])/2,.1+.6*std::pow(breath(beat-.2),.7),a);
    } else p[Mouth]=std::max(p[Mouth],a*(.62+.38*loud)*(1+.07*std::sin(clock*41)));
}
} // namespace

double retrigger(double phase) {
    if(phase<=meowDown) return std::min(phase,meowUp);
    double value=envelope(phase),lo=.05,hi=meowUp;
    for(int i=0;i<12;++i) {
        double mid=(lo+hi)/2;
        if(envelope(mid)<value) lo=mid; else hi=mid;
    }
    return lo;
}
Frame sampleClip(Kind kind,Clip clip,double t,double heading) {
    const auto& k=keyframes();
    const bool dog=canine(kind),rabbit=kind==Gait::Rabbit,small=rabbit || kind==Gait::Hamster;
    Frame p;
    switch(clip) {
    case Clip::Walk: case Clip::Run:
        p=k.rest; Gait::sample(p,kind,clip==Clip::Run,t); return p;
    case Clip::Idle: p=k.standing; idle(p,t); break;
    case Clip::Sit: case Clip::Loading: p=k.sit(clip==Clip::Loading,t); break;
    case Clip::LieDown: p=lieDown(k,dog,t); break;
    case Clip::Sleep: p=small?k.smallSleep(rabbit,t):k.sleep(dog,t); break;
    case Clip::Wake: p=wakeUp(k,dog,t); break;
    case Clip::PawLeft: case Clip::PawRight: case Clip::PawBoth: p=paw(k,clip,t,heading); break;
    case Clip::SpinFall: p=spinFall(k,t); break;
    case Clip::Purr:
        p=rabbit?rabbitJump(k,t):small?hamsterTurn(k,t,heading):purr(k,t);
        p[Happy]=ss(.09,.14,t)*(1-ss(.9,.95,t)); p[Purr]=window(t,.07,.95,.1);
        p[Hearts]=window(t,.16,.97,.1); p[FxPhase]=t<1?frac(t*2):0;
        break;
    case Clip::Stretch: return reach(kind,t,0);
    case Clip::Meow:
        p=k.neutral;
        if(kind==Gait::Pug || kind==Gait::Dachshund) dogPose(p,kind,Clip::Idle,0);
        voice(p,kind,t,1,t*1.1);
        if(rabbit) p[TailPhase]=tau*3*t;
        return p;
    case Clip::Roll:
        p=small?k.smallRoll[rabbit]:k.rolling; p[Pitch]=tau*t;
        if(!small) {
            double a=std::pow(.5+.5*std::cos(p[Pitch]-130*deg),1.5);
            p[LeftPitch]=p[RightPitch]=(10+85*a)*deg; p[RootY]=2*a; p[Scale]=1-.06*a;
        }
        break;
    default: throw std::invalid_argument("Invalid animation clip");
    }
    if(dog) dogPose(p,kind,clip,t);
    if(small) smallPose(p,k,rabbit,clip,t);
    return p;
}
Timing timing(Kind kind) {
    // Find the nearest seated pose and first standing frame on the original
    // controller search grids, including the species-specific offsets.
    Frame seat=sampleClip(kind,Clip::Sit,0),base=sampleClip(kind,Clip::Idle,0);
    double best=1e9,sitAt=0,riseAt=.35;
    for(int i=0;i<=80;++i) {
        double t=.6*(i/80.);
        Frame p=sampleClip(kind,Clip::LieDown,t);
        double distance=0;
        for(int j:{PelvisX,ChestX,HeadX}) for(int c=j;c<j+3;++c) {
            double d=p[c]-seat[c]; distance+=d*d;
        }
        if(distance<best) { best=distance; sitAt=t; }
    }
    for(int i=0;i<=100;++i) if(sampleClip(kind,Clip::Wake,i/100.)[PelvisY]>.8*base[PelvisY]) {
        riseAt=i/100.; break;
    }
    double start=sampleClip(kind,Clip::Loading,0)[SpinPhase];
    double step=std::fmod(sampleClip(kind,Clip::Loading,.02)[SpinPhase]-start+1,1.);
    return {sitAt,riseAt,start,step/.02/catalog[int(Clip::Loading)].duration};
}
Frame compose(Kind kind,const Gait& gait,const Layers& layers,Gait::Contact& contact) {
    const auto clip=layers.clip;
    const bool reduced=gait.movement.reduced;
    Frame p;
    if(clip==Clip::Idle) {
        if(gait.mode==Gait::Idle || (reduced && gait.slip>0)) p=sampleClip(kind,clip,reduced?0:frac(gait.idleTime));
        else { p=keyframes().rest; gait.sampleLive(p,kind); }
    } else if(reduced && (clip==Clip::SpinFall || clip==Clip::Purr || clip==Clip::Roll)) {
        p=sampleClip(kind,clip,clip==Clip::Roll?.86:clip==Clip::SpinFall?.74:.5);
        if(clip==Clip::Purr) p[Yaw]=0;
    } else p=sampleClip(kind,clip,catalog[int(clip)].loop?frac(layers.time):std::min(1.,layers.time),layers.heading);
    // Overlay order is observable when a call overlaps a strike or drag.
    if(layers.hitting) {
        Clip swipe=contact.mask==1?Clip::PawLeft:contact.mask==2?Clip::PawRight:Clip::PawBoth;
        double t=contact.phase,weight=(layers.chained?1:ss(0,.1,t))*(1-ss(.76,1,t));
        strike(p,sampleClip(kind,swipe,t,layers.heading),sampleClip(kind,swipe,0,layers.heading),contact.mask,weight,layers.moving);
        Frame target=sampleClip(kind,swipe,hitTime,layers.heading);
        contact.leftX=target[FL]; contact.leftZ=target[FL+2]; contact.rightX=target[FR]; contact.rightZ=target[FR+2];
    }
    if(contact.grip) stretch(p,reach(kind,layers.stretchPhase,layers.height),contact.grip);
    if(layers.voicePhase>=0) voice(p,kind,layers.voicePhase,layers.loudness,layers.clock);
    return p;
}
} // namespace cat::motion
