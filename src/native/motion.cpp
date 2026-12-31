// Cat Cursor clip interpolation and controller dynamics, adapted from rig.js.
#include "motion.h"
#include "rig_math.h"
#include <stdexcept>

namespace cat::motion {
namespace {
using rigMath::smooth;
constexpr double pi=3.141592653589793, deg=pi/180;
double wrap(double x) { return std::atan2(std::sin(x),std::cos(x)); }
bool angular(int i) { return i==Yaw || i==Roll || i==Pitch || i==HeadYaw || i==TailPhase; }
double unit(double x) { return std::clamp(x,0.,1.); }
double limit(double x,double range) { return range*std::tanh(x/range); }
struct Fade { double position, velocity; };
Fade decay(double duration,double elapsed) {
    double t=std::min(1.,elapsed/duration), t3=t*t*t,t4=t3*t,t5=t4*t;
    return {1-10*t3+15*t4-6*t5,(t-6*t3+8*t4-3*t5)*duration};
}
} // namespace

void Effects::tick(Frame& p,double dt,bool clipPhase,bool dizzy,bool loading) {
    auto fraction=[](double v) { return v-std::floor(v); };
    if(clipPhase) phase=p[FxPhase];
    else p[FxPhase]=phase=fraction(phase+dt*.35);
    if(dizzy) eyes=p[EyePhase];
    else p[EyePhase]=eyes;
    alpha+=((loading?1.:0.)-alpha)*(1-std::exp(-dt/.06));
    if(alpha<.004) alpha=spin=0;
    else spin+=dt*rate;
    p[Spinner]=std::min(1.,alpha*1.02);
    p[SpinPhase]=fraction(origin+spin);
}

void Pursuit::advance(State& p,double dt,const Target& t) {
    if(!(dt>0 && dt<=.05)) throw std::invalid_argument("Invalid pursuit interval");
    const int steps=int(std::ceil(dt/.006));
    const double h=dt/steps;
    const double speed=std::hypot(t.vx,t.vz*t.depthScale),fast=smooth(speed,150,420);
    const double lead=Range{.045,.115}.at(fast)*(1-t.hold);
    double leadX=t.vx*lead,leadZ=t.vz*lead;
    const double ahead=std::hypot(leadX,leadZ),cap=1.6*t.reach;
    if(ahead>cap) { leadX*=cap/ahead; leadZ*=cap/ahead; }
    p.vx=p.vz=0;
    for(int i=1;i<=steps;++i) {
        const double fraction=double(i)/steps;
        const double x=t.fromX+(t.toX-t.fromX)*fraction,z=t.fromZ+(t.toZ-t.fromZ)*fraction;
        double dx=x-p.x,dz=z-p.z,distance=std::hypot(dx,dz);
        if(!distance) distance=1e-6;
        if(!chasing && retreat>7 && speed>110 && !t.hold && !t.turnRate) chasing=true;
        if(chasing && (speed<70 || t.hold || dx*t.vx+dz*t.vz>.3*t.reach*std::hypot(t.vx,t.vz))) chasing=false;
        if(t.turnRate) p.goal=wrap(p.goal+std::clamp(wrap(t.turnTo-p.goal),-t.turnRate*h,t.turnRate*h));
        else if(chasing) p.goal=std::atan2(t.vx,t.vz);
        else if(t.hold<.3 && std::hypot(dx+leadX,dz+leadZ)>Range{.45,.2}.at(fast)*t.reach)
            p.goal=std::atan2(dx+leadX,dz+leadZ);

        // Keep turning in the chosen direction across the -pi/pi seam.
        double angle=wrap(p.goal-p.yaw);
        if(std::abs(angle)>2.6 && !turnSide) turnSide=std::sin(p.yaw)>0?-1:1;
        int sign=angle>0?1:-1;
        if(std::abs(angle)>2.4 && turnSide && sign!=turnSide) angle+=2*pi*turnSide;
        else turnSide=std::abs(angle)>.6?sign:0;
        p.turn=std::clamp(p.turn+(21*21*angle-2*21*p.turn)*h,-17.,17.);
        p.yaw=wrap(p.yaw+p.turn*h);
        const double oldX=p.x,oldZ=p.z,s=std::sin(p.yaw),c=std::cos(p.yaw);
        if(t.turnRate) {
            double ux=x-t.reach*s-p.x,uz=z-t.reach*c-p.z,d=std::hypot(ux,uz);
            double weight=std::min(1.,700*h/(d?d:1));
            p.x+=ux*weight; p.z+=uz*weight;
        } else if(distance>t.reach) {
            double extra=distance-t.reach,remaining;
            if(p.dashMax) {
                p.dashMax=std::max(p.dashMax,extra/.35);
                p.dashSpeed=std::min({p.dashSpeed+(p.dashMax/.07)*h,p.dashMax,extra/.055+40});
                remaining=std::max(0.,extra-p.dashSpeed*h);
                if(remaining<5) p.dashMax=0;
            } else remaining=std::min(extra*std::exp(-h/.026),34.);
            p.x+=(dx/distance)*(extra-remaining);
            p.z+=(dz/distance)*(extra-remaining);
        } else p.dashMax=0;

        if(!t.turnRate && !p.dashMax) {
            dx=x-p.x; dz=z-p.z; distance=std::hypot(dx,dz);
            if(!distance) distance=1e-6;
            const double facing=distance<.45*t.reach?1:smooth((dx*s+dz*c)/distance,-.1,.7);
            const double ux=dx-t.reach*s,uz=dz-t.reach*c;
            const double d=std::hypot(ux,uz),projected=std::hypot(ux,uz*t.depthScale);
            const double back=200*(d/(projected?projected:1))*facing*(1-.92*smooth(speed,260,700))*
                              (distance<t.reach+.5?1:.4)*(chasing?.15:1);
            const double weight=smooth(retreat,4,13)*(1-smooth(speed,95,125)),forward=t.vx*s+t.vz*c;
            const double step=(1-.85*weight*smooth(-forward,4,25))*std::min(d*(1-std::exp(-h/.06)),back*h);
            if(d>1e-6) { p.x+=(ux/d)*step; p.z+=(uz/d)*step; }
            if(forward<-4) {
                retreat=std::min(60.,retreat-forward*h*std::hypot(s,c*t.depthScale));
                double side=t.vx*c-t.vz*s;
                if(std::abs(side)>.3*speed) {
                    if(retreat<10) avoid=side>0?-1:1;
                } else if(!avoid) avoid=s>0?1:-1;
                double offset=std::min(5.5*weight*-forward,430.)*h;
                p.x+=c*offset*avoid; p.z-=s*offset*avoid;
            } else {
                retreat=std::max(0.,retreat-40*h-std::max(0.,forward)*h);
                if(!retreat) avoid=0;
            }
        }
        // Retain the substep average rather than differencing the endpoints:
        // the gait selector is sensitive to rounding near a threshold.
        p.vx+=(p.x-oldX)/h/steps; p.vz+=(p.z-oldZ)/h/steps;
    }
}

void Curve::prepare() {
    if(keys.size()<2) throw std::invalid_argument("Missing keyframes");
    for(size_t i=1;i<keys.size();++i)
        if(!(keys[i].time>keys[i-1].time)) throw std::invalid_argument("Unordered keyframes");
    // Monotone Hermite tangents. Impact keys arrive at double speed and
    // leave at rest; neither endpoints nor changes in slope overshoot.
    for(size_t i=1;i+1<keys.size();++i) {
        auto& key=keys[i];
        const double left=key.time-keys[i-1].time,right=keys[i+1].time-key.time;
        const double a=2*right+left,b=right+2*left;
        for(int j=0;j<Count;++j) {
            double in=(key.value[j]-keys[i-1].value[j])/left;
            double out=(keys[i+1].value[j]-key.value[j])/right;
            if(key.hit) key.incoming[j]=2*in;
            else if(in*out>0) key.incoming[j]=key.outgoing[j]=(a+b)/(a/in+b/out);
        }
    }
}
Frame Curve::sample(double phase) const {
    Frame result{};
    for(auto [begin,end,delay]:tracks) {
        double t=phase;
        if(delay) t=unit(t-delay*smooth(t,0,3*delay)*(1-smooth(t,1-3*delay,1)));
        size_t i=0;
        while(i+2<keys.size() && t>=keys[i+1].time) ++i;
        const auto& a=keys[i]; const auto& b=keys[i+1];
        double span=b.time-a.time,u=unit((t-a.time)/span),u2=u*u,u3=u2*u;
        double p=2*u3-3*u2+1,q=(u3-2*u2+u)*span,r=3*u2-2*u3,s=(u3-u2)*span;
        for(int j=begin;j<end;++j)
            result[j]=p*a.value[j]+q*a.outgoing[j]+r*b.value[j]+s*b.incoming[j];
    }
    return result;
}
void blend(Frame& a,const Frame& b,double weight) {
    for(int i=0;i<Count;++i) {
        double delta=b[i]-a[i];
        a[i]+=(angular(i)?wrap(delta):delta)*weight;
    }
}
void mirror(Frame& p) {
    for(int i=0;i<2;++i) std::swap(p[LeftPitch+i],p[RightPitch+i]);
    for(int i=0;i<4;++i) { std::swap(p[FL+i],p[FR+i]); std::swap(p[BL+i],p[BR+i]); }
    for(auto i:{RootX,Yaw,Roll,PelvisX,PelvisRoll,ChestX,ChestRoll,HeadX,HeadYaw,HeadRoll,
                FL,FR,BL,BR,Side,CurlSide,LookX}) p[i]=p[i] ? -p[i] : 0;
    std::swap(p[ImpactL],p[ImpactR]);
}
void idle(Frame& p,double phase) {
    auto sine=[](double t){ return std::sin(t*(pi*2)); };
    auto breath=[](double t){ return .5-.5*std::cos(t*(pi*2)); };
    auto bump=[phase](double center,double width) {
        double t=std::abs(phase-center)/width;
        return t>=1 ? 0. : (1+std::cos(t*pi))/2;
    };
    double rise=breath(2*phase),sway=sine(phase);
    p[ChestY]+=.9*rise; p[PelvisY]+=.5*rise; p[HeadY]+=1.4*breath(2*phase-.08);
    p[HeadX]+=.9*sway; p[HeadYaw]+=6*deg*bump(.62,.2); p[HeadRoll]+=4*deg*bump(.62,.22);
    p[PelvisX]+=.7*sway; p[ChestX]+=.7*sway;
    p[Side]+=14*deg*sway; p[CurlSide]+=30*deg*sine(phase-.14); p[CurlUp]+=8*deg*sine(2*phase-.2);
    p[Open]=1-bump(.3,.035);
    double twitch=bump(.545,.022)+.7*bump(.6,.022);
    p[LeftSplay]+=24*deg*twitch; p[LeftPitch]+=14*deg*twitch;
}
void stretch(Frame& p,const Frame& reach,double weight) {
    for(int i=PelvisX;i<Open;++i) {
        if(i>=BL && i<Lift) continue;
        double k=i<ChestX ? .85 : i<LeftPitch || i>=Lift ? .9 : 1;
        p[i]+=(reach[i]-p[i])*(weight*k);
    }
    p[BL+2]+=-5*weight; p[BR+2]+=-5*weight;
}
void strike(Frame& p,const Frame& paw,const Frame& rest,int mask,double weight,double moving) {
    for(int i=0;i<FxPhase;++i) {
        if(i>=Spinner && i<Sleep) continue;
        if((i>=FL && i<FR && (mask&1)) || (i>=FR && i<BL && (mask&2))) {
            p[i]+=(paw[i]-p[i])*weight;
            continue;
        }
        double k=i>=Sleep ? 1 : i>=FL && i<Lift ? 1-moving : i<PelvisX ? 1-.6*moving :
                 i<ChestX ? 1-.55*moving : i<HeadX ? 1-.3*moving : 1-.15*moving;
        p[i]+=(paw[i]-rest[i])*k;
    }
}
void Mixer::start(double seconds) { duration=seconds; elapsed=0; }
double Mixer::takeYaw() {
    double yaw=current[Yaw];
    previous[Yaw]-=yaw; current[Yaw]=0;
    return yaw;
}
void Mixer::update(Frame& p,double dt,const Follow& input) {
    bool active=duration>0;
    if(active) {
        if(elapsed==0) for(int i=0;i<Count;++i) {
            double delta=current[i]-p[i],speed=current[i]-previous[i];
            if(angular(i)) { delta=wrap(delta); speed=wrap(speed); }
            speed/=lastStep;
            double cap=3*std::abs(delta)/duration;
            if(speed*delta>0) cap*=.5;
            offset[i]=delta; velocity[i]=std::clamp(speed,-cap,cap);
        }
        elapsed+=dt;
        auto body=decay(duration,elapsed),tail=decay(duration*1.6,elapsed);
        for(int i=0;i<Count;++i) {
            // These phases have independent clocks in the controller.
            if(i==EyePhase || i==FxPhase || i==Spinner || i==SpinPhase) continue;
            auto fade=i>=Lift && i<Open ? tail : body;
            p[i]+=offset[i]*fade.position+velocity[i]*fade.velocity;
        }
        if(elapsed>=duration*1.6) duration=0;
    }
    // Preserve the unclipped history, without secondary motion. Otherwise a
    // second transition in mid-flight inherits the wrong incoming velocity.
    previous=current; current=p; lastStep=dt;
    if(active) {
        for(int i=Sleep;i<=Loud;++i) p[i]=unit(p[i]);
        for(auto i:{Open,Happy,Dizzy}) p[i]=unit(p[i]);
        for(auto i:{FL,FR,BL,BR}) {
            p[i+3]=unit(p[i+3]);
            if(!p[Roll]) p[i+1]=std::max(p[i+1],0.);
        }
    }
    weight+=(input.weight-weight)*(1-std::exp(-dt/.09));
    double h=dt/4,k=1-std::exp(-h/.03);
    for(int i=0;i<4;++i) {
        vx+=(input.vx-vx)*k; vz+=(input.vz-vz)*k;
        ax+=((vx-tx)*300-ax*17)*h; az+=((vz-tz)*300-az*17)*h;
        tx+=ax*h; tz+=az*h;
        angularSpeed+=((std::clamp(input.turn,-9.,9.)*.075-turn)*210-angularSpeed*13)*h;
        turn+=angularSpeed*h;
    }
    if(input.reduced) return;
    double c=std::cos(input.yaw),s=std::sin(input.yaw);
    double forward=limit(((tx-vx)*s+(tz-vz)*c)*.02,6)*weight;
    double side=limit(((tx-vx)*c-(tz-vz)*s)*.016,4)*weight;
    p[PelvisZ]+=forward*.4; p[ChestZ]+=forward*.8; p[HeadZ]+=forward*1.35;
    p[HeadY]-=std::abs(forward)*.3; p[ChestY]-=std::abs(forward)*.15; p[HeadPitch]+=forward*.022;
    p[PelvisX]+=side*.3; p[ChestX]+=side*.6; p[HeadX]+=side*1.1; p[HeadRoll]-=side*.02;
    for(auto i:{LeftPitch,RightPitch}) p[i]+=std::max(0.,-forward)*.02;
    double lag=limit(turn,.75)*weight;
    p[Side]-=lag*.6; p[CurlSide]-=lag*1.5; p[CurlUp]+=limit(forward*.05,.3);
    double yaw=0,x=0,y=0,distance=std::hypot(input.dx,input.dz);
    if(input.weight==1 && distance>.5*input.reach) {
        double angle=wrap(std::atan2(input.dx,input.dz)-input.yaw);
        yaw=std::clamp(angle,-.85,.85)*(std::abs(angle)>2.6?.3:1);
        x=std::clamp(angle*1.4,-1.,1.);
        y=-std::clamp((input.reach-distance)/input.reach,0.,.6)-(input.hitting?.35:0);
    }
    k=1-std::exp(-dt/.055);
    lookYaw+=(yaw*.8-lookYaw)*k; lookX+=(x-lookX)*k; lookY+=(y-lookY)*k;
    p[HeadYaw]+=lookYaw*weight; p[HeadRoll]-=lookYaw*.12*weight;
    p[LookX]=std::clamp(p[LookX]+lookX*weight,-1.,1.);
    p[LookY]=std::clamp(p[LookY]+lookY*weight,-1.,1.);
}
} // namespace cat::motion
