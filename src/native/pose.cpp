// Inverse kinematics and ground constraints adapted from the original Cat Cursor rig.
#include "rig_math.h"
#include <algorithm>
#include <cmath>

namespace cat {
namespace {
using std::clamp;
using std::max;
using std::min;
using std::cos;
using std::sin;
using namespace rigMath;
Vec3 aroundY(Vec3 v, double angle) {
    const double c=cos(angle),s=sin(angle);
    return {v.x*c+v.z*s,v.y*c+v.y*(1-c),v.z*c-v.x*s};
}
// Soft stretch followed by a hard reach limit; bend in the supplied plane.
void bend(Vec3 hip, Vec3& paw, Vec3& knee, double upper, double lower, Vec3 plane) {
    Vec3 delta=sub(paw,hip);
    double distance=norm(delta), reach=(upper+lower)*.985;
    if(distance>reach) {
        double scale=min(distance/reach,1.7);
        upper*=scale; lower*=scale;
        if(distance>reach*1.7) {
            paw=add(hip,delta,(reach*1.7)/distance);
            delta=sub(paw,hip);
            distance=reach*1.7;
        }
    }
    auto axis=unit(delta,down);
    double d=max(distance,std::abs(upper-lower)+.5);
    auto normal=add(plane,axis,-dot(plane,axis));
    if(norm(normal)<.05) normal=add(vertical,axis,-axis.y);
    double along=clamp((upper*upper-lower*lower+d*d)/(2*d),-upper,upper);
    knee=add(add(hip,axis,along),unit(normal,vertical),std::sqrt(max(0.,upper*upper-along*along)));
}
} // namespace

Rotation::Rotation(Angles a):cy(cos(a.yaw)),sy(sin(a.yaw)),cp(cos(a.pitch)),sp(sin(a.pitch)),cr(cos(a.roll)),sr(sin(a.roll)) {}
Vec3 Rotation::apply(Vec3 v) const {
    double x=v.x*cr-v.y*sr, y=v.x*sr+v.y*cr;
    double z=y*sp+v.z*cp;
    return {x*cy+z*sy,y*cp-v.z*sp,-x*sy+z*cy};
}
Vec3 Axes::transform(Vec3 p, Vec3 origin) const {
    return add(add(add(origin,x,p.x),y,p.y),z,p.z);
}
Vec3 Skeleton::vector(Vec3 v) const {
    return rotation.apply({v.x*stretch,v.y*squash,v.z*stretch});
}
void Skeleton::solve(const Pose& p, const Anatomy& a) {
    rotation=Rotation(p.rotation);
    squash=clamp(p.squash,.4,2.);
    stretch=1/std::sqrt(squash);
    double lift=0;
    auto world=[&](Vec3 v) {
        auto r=rotation.apply({v.x*stretch,v.y*squash-p.pivot,v.z*stretch});
        return Vec3{r.x+p.root.x,r.y+p.pivot+p.root.y+lift,r.z+p.root.z};
    };
    Vec3 delta=sub(p.chest,p.pelvis), axis=unit(delta);
    length=norm(delta);
    up=smooth(axis.y,.05,.85);
    Vec3 forward=unit({delta.x,0,max(delta.z,-6.)+9+6*up});
    Vec3 right{forward.z,0,-forward.x};
    Vec3 normal{-forward.x*up,1-up,-forward.z*up};
    normal=unit(add(normal,axis,-dot(normal,axis)),vertical);
    auto center=mix(p.pelvis,p.chest,.5);
    auto control=add(center,normal,clamp(1.5+(28-length)*.35,-2.,7.));
    lift=max(0.,8-min(world(p.pelvis).y-p.root.y,world(p.chest).y-p.root.y));
    pelvis=world(p.pelvis); chest=world(p.chest); mid=world(control);
    spine=world(mix(center,control,.5)); back=rotation.apply(normal);
    neckControl=world(add(p.chest,axis,6));
    Rotation look(p.look);
    headAxes={vector(look.apply({a.head,0,0})),vector(look.apply({0,a.head,0})),vector(look.apply({0,0,a.head}))};
    head=world(mix(p.chest,p.head,a.headPull));
    double radius=norm({headAxes.x.y*a.skull.x,headAxes.y.y*a.skull.y,headAxes.z.y*a.skull.z});
    head.y+=max(0.,radius-(head.y-p.root.y));
    neck=mix(neckControl,head,.45);

    for(int i=0;i<4;++i) {
        bool front=i<2;
        double side=i%2?-1:1, sign=front?-1:1;
        auto hip=front?p.chest:p.pelvis;
        double roll=front?p.chestRoll:p.pelvisRoll, lateral=side*(front?8.6:9.2+2*up);
        double verticalOffset=-(front?5+up:5-4*up);
        hip.y+=lateral*sin(roll)+verticalOffset*cos(roll);
        hip=add(add(hip,right,lateral*cos(roll)-verticalOffset*sin(roll)),forward,front?1+9.5*up:2.5*up);
        auto target=p.paws[i];
        auto paw=target.position;
        paw.y+=4.6;
        Vec3 direction=unit(sub(paw,hip),down), knee;
        double lateralDot=dot(direction,right);
        auto plane=add(add(mul(cross(direction,right),sign),front?vertical:forward,
                           .7*sign*std::pow(lateralDot,2.)),right,.28*side);
        bend(hip,paw,knee,front?a.upper:a.thigh,front?a.fore:a.shin,plane);
        auto rest=unit(add({.1*side,0,1},forward,.6));
        auto extended=unit(add(unit(sub(paw,knee),down),forward,front?.9:0));
        auto dir=unit(mix(rest,extended,smooth(target.position.y,4,16)*.85),rest);
        dir=unit(mix(dir,{0,-1,-.25},clamp(target.curl,0.,1.)*.8),rest);
        auto foot=add(paw,dir,1.8); foot.y-=.2;
        legs[i]={world(hip),world(knee),world(paw),world(foot),world(add(foot,dir,6.5)),dir};
    }

    // Transport an orthogonal frame along the tail. Ground contact alters the
    // heading of subsequent segments, not just the height of the current one.
    const auto& t=p.tail;
    const double step=a.tailLength/segments, ground=clamp(t.ground,0.,1.);
    auto rotate=[&](Vec3 v){ return rotation.apply(aroundY(v,-t.side)); };
    Vec3 tangent=rotate({-forward.x*cos(t.lift),sin(t.lift),-forward.z*cos(t.lift)});
    Vec3 localUp=rotate({forward.x*sin(t.lift),cos(t.lift),forward.z*sin(t.lift)});
    tail[0]=world(add(add(add(p.pelvis,axis,-9-up),forward,-3-7*up),normal,3*(1-up)));
    auto floor=[&](double u){ return p.root.y+a.tailRadius.at(std::pow(u,.9)); };
    if(ground) tail[0].y=max(tail[0].y,Range{tail[0].y,floor(0)}.at(ground));
    Vec3 heading=rotate({-forward.x,0,-forward.z});
    double horiz=std::hypot(heading.x,heading.z);
    heading=horiz>.05 ? Vec3{heading.x/horiz,0,heading.z/horiz}:Vec3{0,0,1};
    double previousWave=0, pitch=t.curlUp/segments;
    for(int i=1;i<=segments;++i) {
        double u=double(i)/segments, wave=t.wave*sin(t.phase-3.6*u)*(.15+.85*u);
        double yaw=t.curlSide/segments+(wave-previousWave);
        previousWave=wave;
        auto turn=unit(add(tangent,cross(localUp,tangent),-std::tan(clamp(yaw,-1.2,1.2))));
        tangent=unit(add(mul(turn,cos(pitch)),localUp,sin(pitch)));
        localUp=unit(add(localUp,turn,-sin(pitch)/max(.2,cos(pitch))));
        localUp=unit(add(localUp,tangent,-dot(localUp,tangent)));
        Vec3 prev=tail[i-1], next=add(prev,tangent,step);
        double limit=floor(u);
        if(ground && next.y<limit) {
            Vec3 freePoint=next, freeUp=localUp;
            double pressure=min(1.,(limit-next.y)/step), height=Range{next.y,limit}.at(ground);
            double dy=clamp(height-prev.y,-step,step), span=std::sqrt(max(.05,step*step-dy*dy));
            double bias=max(0.,.45-(tangent.x*heading.x+tangent.z*heading.z));
            double dx=tangent.x+heading.x*bias,dz=tangent.z+heading.z*bias;
            double len=std::hypot(dx,dz);
            next={prev.x+(dx/len)*span,height,prev.z+(dz/len)*span};
            tangent=unit(sub(next,prev));
            localUp=add(localUp,vertical,3*pressure*ground);
            localUp=unit(add(localUp,tangent,-dot(localUp,tangent)),vertical);
            if(ground<1) {
                next=mix(freePoint,next,ground);
                tangent=unit(sub(next,prev));
                localUp=mix(freeUp,localUp,ground);
                localUp=unit(add(localUp,tangent,-dot(localUp,tangent)),freeUp);
            }
        }
        double keep=1-std::hypot(tangent.x,tangent.z);
        double dx=heading.x*keep+tangent.x,dz=heading.z*keep+tangent.z;
        double len=std::hypot(dx,dz);
        if(!len) len=1;
        heading={dx/len,0,dz/len};
        tail[i]=next;
    }
}

EarSection catEar(int side, EarPose ear, double d) {
    auto taper=[&](double size,double power) {
        return 1+size*std::pow(1-std::pow(1-min(d/34,1.),power),.86);
    };
    double outer=taper(10.4,1.9), inner=taper(12.5,1.6);
    double x=15.5+(outer-inner)/2-15, y=41-d-13, z=-2.5+.06*d-(-2);
    double weight=smooth(-d,-34,-10), pitch=-ear.pitch*weight, roll=-ear.splay*weight;
    double h=y*cos(pitch)-z*sin(pitch);
    return {{side*(15+(x*cos(roll)-h*sin(roll))),13+(x*sin(roll)+h*cos(roll)),-2+(y*sin(pitch)+z*cos(pitch))},
            {(outer+inner)/2,1+.03*d,taper(9.5,1.5)},pitch,side*roll};
}
} // namespace cat
