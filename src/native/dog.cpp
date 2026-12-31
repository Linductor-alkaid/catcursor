// Floppy ears, muzzle and breed proportions from the original Cat Cursor rig.
#include "dog.h"
#include "rig_math.h"

namespace cat {
namespace {
using namespace rigMath;
struct Profile {
    Vec3 base;
    double length, flare, thickness[5], width[5];
    EarSection upper[3],nose,corner,lip;
    double hingeY,hingeZ,jawY,jawZ,jawRadius,lipRadius;
};
constexpr EarSection shape(double y,double z,double xRadius,double yRadius,double zRadius) {
    return {{0,y,z},{xRadius,yRadius,zRadius},0,0};
}
constexpr Profile profiles[]={
    {{18.6,12.6,-3},27.5,.16,{2.6,3.5,4.1,3.9,3},{6.6,8.4,9,8.5,5.4},
     {shape(-6.8,11,13,8.4,9),shape(-7.2,20.5,10.6,7.6,8),shape(-7.4,27.8,8.8,6.4,6.4)},
     shape(-3.6,32.2,4.4,3.4,3.1),shape(-9.2,18,5.4,1.6,2.6),shape(-9.6,27,6.9,2.8,5),
     -8.5,11,-2,14,7.4,5.6},
    {{20,14.6,-1},14,.45,{2.4,3,3.2,3,2.4},{6,7,6.6,5.4,3.2},
     {shape(-5.8,9,13.6,9,8.5),shape(-6.8,11.8,15.4,9.4,8.6),shape(-7,19.6,11.4,8,6.2)},
     shape(-1.6,24.8,4.4,3,2.4),shape(-9.6,13,6,1.6,2.6),shape(-9.8,18.8,8.4,2.6,5),
     -9,6,-2,12.4,8.8,6.8},
    {{17,11.4,-4},31,.12,{2.6,3.4,4,3.8,3},{6,7.6,9,9,6},
     {shape(-5.8,11,11,8,9),shape(-6.8,25,8.4,6.6,9),shape(-7.4,38,6.6,5.2,6)},
     shape(-4.4,42.4,3.9,3.1,2.8),shape(-8.6,21,4.4,1.6,2.6),shape(-9,36,5.4,2.4,5),
     -8,12,-2,22,5.8,4.3},
};
Vec3 inverse(Vec3 v,Rotation r) {
    double x=v.x*r.cy-v.z*r.sy, z=v.x*r.sy+v.z*r.cy;
    double y=v.y*r.cp+z*r.sp;
    return {x*r.cr+y*r.sr,-x*r.sr+y*r.cr,-v.y*r.sp+z*r.cp};
}
Vec3 divide(Vec3 v,double n) { return {v.x/n,v.y/n,v.z/n}; }
Vec3 normalized(Vec3 v) { double n=norm(v); return n?divide(v,n):v; }
void bend(Dog::Ear& ear,int sign,EarPose pose,const Profile& b,Vec3 skull,Vec3 gravity,double floor) {
    const Vec3 direction=normalized({gravity.x+sign*(1.5*pose.splay+b.flare),gravity.y-.25,
                                     std::clamp(gravity.z,-.8,.4)-1.1*pose.pitch});
    auto& curve=ear.curve;
    Vec3 p=curve[0]={sign*b.base.x,b.base.y,b.base.z};
    for(int i=1;i<=20;++i) {
        const double t=smooth(i/20.,0,.45);
        Vec3 v{sign*.5*(1-t)+direction.x*t,-.8*(1-t)+direction.y*t,direction.z*t};
        double gap=dot(p,gravity)-floor;
        if(gap>-3) {
            const double weight=smooth(gap,-3,0),push=std::max(0.,dot(v,gravity))*weight;
            v.x+=sign*.35*weight-push*gravity.x;
            v.y-=push*gravity.y; v.z-=push*gravity.z;
        }
        const double n=norm(v);
        p=add(p,v,b.length/20/(n?n:1));
        gap=dot(p,gravity)-floor;
        if(gap>0) p=add(p,gravity,-gap);
        const double radius=norm({p.x/(skull.x+1.6),p.y/(skull.y+1.6),p.z/(skull.z+1.6)});
        if(radius<1) p=divide(p,radius);
        curve[i]=p;
    }
    // Each pass needs both neighbours from the preceding pass, including at bends.
    for(int pass=0;pass<14;++pass) {
        Vec3 prev=curve[0];
        for(int i=1;i<20;++i) {
            Vec3 curr=curve[i];
            curve[i]=mul(add(add(prev,curr,2),curve[i+1]),.25);
            prev=curr;
        }
    }
}
} // namespace

void Dog::prepare(Breed kind,Pose& p,const Anatomy& a,double mouth,double meow) {
    breed=kind;
    open=pant=false;
    count=0;
    if(kind==Other) return;
    const auto& b=profiles[kind-1];
    if(kind==Brown) p.tail.curlUp+=.45*std::clamp((p.tail.lift-.2)/.5,0.,1.);
    else {
        double t=smooth(p.pelvis.y,12,22),lower=(kind==Pug?3:10)*t,extend=kind==Pug?0:8*t;
        p.pelvis.y-=lower; p.chest.y-=lower; p.head.y-=lower;
        p.pelvis.z-=extend; p.chest.z+=extend; p.head.z+=extend;
    }
    const Rotation root(p.rotation);
    Vec3 gravity=inverse(inverse(down,root),Rotation(p.look));
    double squash=p.squash?p.squash:1,stretch=1/std::sqrt(squash);
    auto height=[&](Vec3 v) {
        return (v.x*stretch*root.sr+(v.y*squash-p.pivot)*root.cr)*root.cp-v.z*stretch*root.sp+p.pivot;
    };
    double lift=std::max(0.,8-std::min(height(p.pelvis),height(p.chest)));
    double radius=norm({gravity.x*a.skull.x,gravity.y*a.skull.y,gravity.z*a.skull.z});
    double floor=std::max(height(mix(p.chest,p.head,a.headPull))+lift,radius*a.head)/a.head;
    for(int i=0;i<2;++i) bend(ears[i],i?-1:1,p.ears[i],b,a.skull,gravity,floor-2.6);
    sampleEars(false);

    std::copy_n(b.upper,3,upper);
    nose=b.nose;
    mouth=std::clamp(mouth,0.,1.1);
    if(mouth<=.02) return;
    open=true;
    const double c=std::cos(.95*mouth),s=std::sin(.95*mouth);
    const double y=b.hingeY+b.jawY*c-b.jawZ*s,z=b.hingeZ+b.jawY*s+b.jawZ*c;
    jaw[0]=upper[1]; jaw[1]=shape(y,z,b.jawRadius,3.5,5);
    lip[0]=lip[3]=b.corner; lip[1]=b.lip; lip[2]=shape(y+2.7,z+.2,b.lipRadius,1.8,3.8);
    const double amount=smooth(mouth,.12,.42)*(1-std::clamp(meow*10,0.,1.));
    if(amount<=.02) return;
    pant=true;
    tongue[0]=shape(y+2.2,z-3,4.4,2,4);
    tongue[1]=shape(y+1.4-.6*amount,z+3.4,4.5,1.9,2.6);
    tongue[2]=shape(y-1-5.6*amount,z+3.6+1.5*amount,4.1,2.6,1.7);
}

void Dog::sampleEars(bool hi) {
    if(breed==Other || count==(hi?17:8)) return;
    count=hi?17:8;
    const auto& b=profiles[breed-1];
    for(auto& ear:ears) for(int i=0;i<count;++i) {
        const auto& curve=ear.curve;
        double t=1-double(i)/(count-1);
        int k=std::min(19,int(t*20)),j=std::min(3,int(t*4));
        Vec3 tangent=normalized(sub(curve[std::min(20,k+2)],curve[std::max(0,k-1)]));
        double u=smooth(t*4-j,0,1);
        auto radius=[&](const double* r){return r[j]+(r[j+1]-r[j])*u;};
        ear.sections[i]={mix(curve[k],curve[k+1],t*20-k),{radius(b.thickness),3.6,radius(b.width)},
                         std::asin(std::clamp(-tangent.z,-.96,.96)),std::atan2(tangent.x,-tangent.y)};
    }
}
} // namespace cat
