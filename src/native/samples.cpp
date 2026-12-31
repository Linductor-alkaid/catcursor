// Ellipsoid sampling and camera projection adapted from the original Cat Cursor rig.
#include "geometry.h"
#include "rig_math.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace cat {
using namespace rigMath;
namespace {
struct Input {
    const double* data;
    size_t remaining;
    double read() {
        if(!remaining || !std::isfinite(*data)) throw std::runtime_error("Invalid pose data");
        --remaining;
        return *data++;
    }
    Vec3 vec() { return {read(),read(),read()}; }
    Range range() { return {read(),read()}; }
    int kind(int last) {
        double n=read();
        if(n<0 || n>last || n!=std::floor(n)) throw std::runtime_error("Invalid species");
        return int(n);
    }
};
struct Matrix {
    double xx,xy,xz,yy,yz,zz;
    Matrix scale(double k) const { return {xx*k,xy*k,xz*k,yy*k,yz*k,zz*k}; }
    Matrix plus(Vec3 v,double k) const {
        return {xx+v.x*v.x*k,xy+v.x*v.y*k,xz+v.x*v.z*k,yy+v.y*v.y*k,yz+v.y*v.z*k,zz+v.z*v.z*k};
    }
};
Matrix ellipsoid(Axes axes,Vec3 radii) {
    return Matrix{}.plus(axes.x,radii.x*radii.x).plus(axes.y,radii.y*radii.y).plus(axes.z,radii.z*radii.z);
}
} // namespace

Geometry::Geometry() {
    for(int i=0;i<l;++i) {
        double angle=(double(i)/l)*6.283185307179586;
        q[i]=std::cos(angle); V[i]=std::sin(angle);
    }
}

// The solver and all paint passes use a single snapshot of the animation
// channels. Species adjustments must not leak back into the live controller.
void Geometry::solve(const double* shape,double* data,bool debug) {
    using namespace motion;
    auto& p=pose;
    auto vec=[&](int i) { return Vec3{frame[i],frame[i+1],frame[i+2]}; };
    p.root=vec(RootX); p.rotation={frame[Yaw],frame[Pitch],frame[Roll]};
    p.squash=frame[Squash]; p.pivot=frame[Pivot];
    p.pelvis=vec(PelvisX); p.pelvisRoll=frame[PelvisRoll];
    p.chest=vec(ChestX); p.chestRoll=frame[ChestRoll];
    p.head=vec(HeadX); p.look={frame[HeadYaw],frame[HeadPitch],frame[HeadRoll]};
    for(int i=0;i<4;++i) p.paws[i]={vec(FL+4*i),frame[FL+4*i+3]};
    p.tail={frame[Lift],frame[Side],frame[CurlUp],frame[CurlSide],frame[Wave],frame[TailPhase],frame[Ground]};
    p.ears[0]={frame[LeftPitch],frame[LeftSplay]}; p.ears[1]={frame[RightPitch],frame[RightSplay]};
    Input in{shape,anatomySize};
    anatomy={in.vec(),in.vec(),in.read(),in.read(),in.read(),in.read(),in.read(),in.read(),in.read(),
             in.range(),in.range(),in.range(),in.range(),in.range(),in.range(),in.range(),in.range(),
             in.read(),in.read(),in.read()!=0};
    auto species=SmallPet::Kind(in.kind(SmallPet::Rabbit));
    auto breed=Dog::Breed(in.kind(Dog::Dachshund));
    pet.prepare(species,p,frame[Open],frame[Spinner],frame[SpinPhase]);
    dog.prepare(breed,p,anatomy,frame[Mouth],frame[Meow]);
    auto& sk=skeleton;
    sk.solve(p,anatomy);
    static_assert(landmarkSize>=28+9+4*12+(Skeleton::segments+1)*3);
    auto put=[&](Vec3 v){ *data++=v.x; *data++=v.y; *data++=v.z; };
    put(sk.pelvis); put(sk.chest); put(sk.head); put(sk.rotation.apply({0,0,1})); *data++=sk.headAxes.z.x;
    put(sk.legs[0].foot); put(sk.legs[1].foot);
    if(pet.kind!=SmallPet::Other) {
        for(int ear=0;ear<2;++ear) {
            put(sk.headAxes.transform(pet.tips[ear],sk.head));
            put(sk.headAxes.transform(pet.coarse[ear][pet.count(false)-1].center,sk.head));
        }
    } else if(dog.breed!=Dog::Other) {
        for(const auto& ear:dog.ears) {
            put(sk.headAxes.transform(ear.sections[0].center,sk.head));
            put(sk.headAxes.transform(ear.sections[dog.count-1].center,sk.head));
        }
    } else for(int ear=0;ear<2;++ear) for(double height:{0.,25.}) {
        auto section=catEar(ear?-1:1,p.ears[ear],height);
        put(sk.headAxes.transform(section.center,sk.head));
    }
    if(debug) {
        put(sk.spine); put(sk.neck);
        for(auto& leg:sk.legs) { put(leg.hip); put(leg.knee); put(leg.paw); put(leg.toe); }
        for(auto v:sk.tail) put(v);
    }
}

void Geometry::samples(bool hi) {
    Z=0;
    IA.clear();
    const auto& sk=skeleton;
    const auto& body=anatomy;
    auto group=[&](int part,int start,int rim) {
        if(start>=Z) throw std::runtime_error("Empty shape group");
        IA.push_back({part,start,Z-1,rim});
    };
    auto emit=[&](int part,Vec3 center,Matrix m,bool grounded=false) {
        if(Z>=maxSamples) throw std::runtime_error("Too many rig samples");
        const int i=Z++;
        if(grounded) {
            double height=std::sqrt(m.yy), gap=center.y-pose.root.y;
            if(gap<height) {
                double squash=std::max(.3,gap/height), stretch=std::pow(squash,-.22);
                m.xy*=squash*stretch; m.yz*=squash*stretch; m.yy*=squash*squash;
                m.xx*=stretch*stretch; m.xz*=stretch*stretch; m.zz*=stretch*stretch;
            }
        }
        t[i]=uint8_t(part); pq[i]=center.y; kA[i]=center.x;
        PA[i]=center.z*B-center.y*VA; Uq[i]=center.z*VA+center.y*B;
        // Camera-space covariance, its 2-D inverse and conditional depth.
        const double xx=m.xx, cross=m.xz*B-m.xy*VA, yy=m.zz*B*B-2*m.yz*B*VA+m.yy*VA*VA;
        const double xd=m.xz*VA+m.xy*B, yd=m.zz*B*VA+m.yz*(B*B-VA*VA)-m.yy*B*VA;
        const double dd=m.zz*VA*VA+2*m.yz*B*VA+m.yy*B*B;
        Bq[i]=xx; xy[i]=cross; xq[i]=yy;
        const double det=std::max(xx*yy-cross*cross,1e-6);
        lV[i]=yy/det; RV[i]=-cross/det; eV[i]=xx/det;
        MV[i]=lV[i]*xd+RV[i]*yd; M[i]=RV[i]*xd+eV[i]*yd;
        depthVar[i]=std::max(0.,dd-(MV[i]*xd+M[i]*yd));
        Pq[i]=xx+yy; wq[i]=std::sqrt((xx+yy)/2);
        // Shadow projected onto the ground, including height attenuation.
        double falloff=std::exp(-std::max(0.,center.y)/34), dx=.34*falloff,dz=.13*falloff;
        double offset=34*(1-falloff);
        hA[i]=center.x+.34*offset; d[i]=center.z+.13*offset;
        DA[i]=m.xx+2*dx*m.xy+dx*dx*m.yy;
        n[i]=m.xz+dx*m.yz+dz*m.xy+dx*dz*m.yy;
        Y[i]=m.zz+2*dz*m.yz+dz*dz*m.yy;
        double mean=(DA[i]+Y[i])/2, diff=std::hypot((DA[i]-Y[i])/2,n[i]);
        s[i]=std::sqrt(std::max(0.,part>=vA ? mean+diff : mean-diff));
    };
    const Matrix unit=ellipsoid({sk.vector({1,0,0}),sk.vector({0,1,0}),sk.vector({0,0,1})},{1,1,1});
    auto sphere=[&](int part,Vec3 center,double radius,bool grounded=true) {
        emit(part,center,unit.scale(radius*radius),grounded);
    };
    const auto spine=torsoCurve(sk,body);
    int spineSteps=hi?10:5, neckSteps=hi?8:3;
    for(int i=0;i<=spineSteps;++i) {
        double u=double(i)/spineSteps;
        sphere(zA,spine.at(u),spine.radius(u));
    }
    for(int i=1;i<=neckSteps;++i) {
        double u=double(i)/neckSteps;
        sphere(zA,bezier(sk.chest,sk.neckControl,sk.head,u),Range{spine.endRadius,body.neck.at(sk.up)}.at(std::sqrt(u)));
    }
    group(zA,0,0);
    for(int i=0;i<4;++i) {
        int start=Z, steps=hi?8:4;
        const auto& leg=sk.legs[i];
        const auto curve=legCurve(sk,body,i);
        for(int j=0;j<=steps;++j) {
            double u=double(j)/steps;
            sphere(i+1,curve.at(u),curve.radius(u));
        }
        double length=std::hypot(leg.dir.z,-leg.dir.x);
        Vec3 side=length>1e-6 ? Vec3{leg.dir.z/length,0,-leg.dir.x/length} : Vec3{1,0,0};
        auto foot=body.foot;
        double base=foot.x*foot.x;
        emit(i+1,leg.foot,unit.scale(base).plus(sk.vector(leg.dir),foot.y*foot.y-base)
                                         .plus(sk.vector(side),foot.z*foot.z-base),true);
        group(i+1,start,1);
    }
    int start=Z;
    constexpr int last=Skeleton::segments;
    auto tail=[&](double i,Vec3 v){ sphere(rq,v,body.tailRadius.at(std::pow(i/last,.9)),false); };
    for(int i=0;i<=last;++i) {
        tail(i,sk.tail[i]);
        if(!hi || i==last) continue;
        auto a=sk.tail[std::max(0,i-1)], b=sk.tail[i], c=sk.tail[i+1], e=sk.tail[std::min(last,i+2)];
        tail(i+.5,{(9*(b.x+c.x)-a.x-e.x)/16,(9*(b.y+c.y)-a.y-e.y)/16,(9*(b.z+c.z)-a.z-e.z)/16});
    }
    group(rq,start,1);
    auto axes=sk.headAxes;
    auto headPoint=[&](Vec3 v){ return axes.transform(v,sk.head); };
    emit(nA,sk.head,ellipsoid(axes,body.skull));
    group(nA,Z-1,2);
    if(pet.kind!=SmallPet::Other) {
        start=Z;
        for(double side:{1.,-1.}) {
            auto v=pet.cheek; v.x*=side;
            emit(nA,headPoint(v),ellipsoid(axes,pet.radii));
        }
        group(nA,start,0);
    }
    if(pet.kind==SmallPet::Rabbit) for(int i:{2,3}) {
        const auto& leg=sk.legs[i];
        sphere(zA,add(leg.foot,leg.dir,-1),4.4,true);
        sphere(zA,add(leg.foot,leg.dir,7),3.9,true);
        group(zA,Z-2,0);
    }
    if(dog.breed!=Dog::Other) {
        auto muzzle=[&](const EarSection* parts,int count) {
            int first=Z;
            for(int i=0;i<count;++i) emit(nA,headPoint(parts[i].center),ellipsoid(axes,parts[i].radii));
            group(nA,first,0);
        };
        muzzle(dog.upper,3);
        const EarSection bridge[]={dog.upper[2],dog.nose};
        muzzle(bridge,2);
        if(dog.open) { muzzle(dog.jaw,2); muzzle(dog.lip,4); }
        if(dog.pant) muzzle(dog.tongue+1,2);
        dog.sampleEars(hi);
    }
    for(int ear=0;ear<2;++ear) {
        start=Z;
        int part=ear?WA:vA;
        int sections=pet.kind!=SmallPet::Other?pet.count(hi):dog.breed!=Dog::Other?dog.count:(hi?12:6);
        for(int i=0;i<sections;++i) {
            double u=double(i)/(sections-1);
            EarSection section=pet.kind!=SmallPet::Other ? pet.sections(ear,hi)[i]
                : dog.breed!=Dog::Other ? dog.ears[ear].sections[i]
                : catEar(ear?-1:1,pose.ears[ear],25*(.4*u+.6*u*u));
            Rotation tilt({0,section.pitch,0});
            Rotation roll({0,0,section.roll});
            auto rotate=[&](Vec3 v){ return axes.transform(roll.apply(tilt.apply(v))); };
            Axes local{rotate({1,0,0}),rotate({0,1,0}),rotate({0,0,1})};
            emit(part,headPoint(section.center),ellipsoid(local,section.radii));
        }
        group(part,start,3);
        if(!body.looseEars) {
            // The last ear section blends into a slightly inset skull.
            auto v=body.skull;
            emit(nA,sk.head,ellipsoid(axes,{v.x*.995,v.y*.995,v.z*.995}));
            group(part,Z-2,0);
        }
    }
}

void Geometry::project(double scale) {
    if(!(scale>0) || !Z) throw std::runtime_error("Invalid projection");
    const bool hi=scale>3;
    int step=hi?1:2;
    vq(step);
    double left=1e9, top=1e9, right=-1e9, bottom=-1e9;
    for(int i=0;i<Z;++i) {
        double dx=std::sqrt(Bq[i]), dy=std::sqrt(xq[i]);
        left=std::min(left,kA[i]-dx); right=std::max(right,kA[i]+dx);
        top=std::min(top,PA[i]-dy); bottom=std::max(bottom,PA[i]+dy);
    }
    uq=hi?.55:std::clamp(3.2/scale,1.,1.25);
    mq=std::floor((left-XA)/uq)*uq; qV=std::floor((top-XA)/uq)*uq;
    double width=std::ceil((right+XA-mq)/uq)+1, height=std::ceil((bottom+XA-qV)/uq)+1;
    if(!(width>=1 && width<=4096 && height>=1 && height<=4096)) throw std::runtime_error("Invalid field size");
    FA=int(width); pA=int(height);
    size_t pixels=size_t(FA)*pA;
    if(pixels>grid.size()/12) {
        size_t capacity=size_t(std::ceil(pixels*1.3));
        edges.resize(2*capacity); grid.resize(12*capacity);
        for(int i=0;i<9;++i) j[i]=grid.data()+i*capacity;
        xA=grid.data()+9*capacity; eA=xA+capacity; yA=eA+capacity; tq=edges.data();
    }
    field(step,pose.root.y,skeleton.up,skeleton.pelvis.y,pose.rotation.roll,hi?10:5,anatomy.earMelt);
}
} // namespace cat
