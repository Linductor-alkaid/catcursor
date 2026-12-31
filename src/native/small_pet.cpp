// Hamster and rabbit shape and coat passes adapted from the Cat Cursor rig.
#include "geometry.h"
#include "rig_math.h"
#include <plutovg.h>
#include <optional>

namespace cat {
namespace {
using namespace rigMath;
using std::sin;
using std::cos;
using std::min;
using std::max;
using std::clamp;
using std::abs;
constexpr double pi=3.141592653589793,tau=2*pi,se=Geometry::B,ce=Geometry::VA;
double lerp(double a,double b,double t) { return a+(b-a)*t; }
void hamsterEar(SmallPet::Ear& out,int side,EarPose ear) {
    double a=-clamp(ear.pitch,-.5,1.7)*.8,b=-.52-.5*clamp(ear.splay,-.6,1.);
    double t=7.2*.95*cos(a);
    Vec3 tip{side*(15-t*sin(b)),11+t*cos(b),-2+7.2*.95*sin(a)};
    for(int i=0;i<3;++i) {
        double k=1-i*.18;
        Vec3 center{tip.x*k+side*13*(1-k),tip.y*k+9*(1-k),tip.z*k-2*(1-k)};
        out[i]={center,{7.2,7.2,7.2},a,side*b};
    }
}
void rabbitEar(SmallPet::Ear& out,int side,EarPose ear,double tip,int steps) {
    Vec3 p{side*8.5,12,-3};
    double length=35./steps;
    for(int i=0;i<=steps;++i) {
        double t=double(i)/steps;
        double a=-(clamp(ear.pitch,-.6,2.4)*lerp(.8,1.06,t)+(.12+tip)*t*t);
        double b=-(.2+clamp(ear.splay,-.7,2.2)-.16*t)*side;
        double profile=.62+.38*sin(min(1.,t/.62)*pi/2)-.5*std::pow(clamp((t-.62)/.38,0.,1.),2);
        out[steps-i]={p,{6.6*profile,2.6+.6*profile,4*profile},a,b};
        p.x+=-sin(b)*cos(a)*length; p.y+=cos(b)*cos(a)*length; p.z+=sin(a)*length;
    }
}
} // namespace
void SmallPet::prepare(Kind species,Pose& p,double& open,double spinner,double phase) {
    kind=species;
    if(kind==Other) return;
    const bool hamster=kind==Hamster;
    auto& pelvis=p.pelvis;
    auto& chest=p.chest;
    auto& head=p.head;
    const Vec3 delta=sub(head,chest);
    const double rise=chest.y-pelvis.y;
    pelvis.y=hamster?11.5+.36*pelvis.y:3.5+.74*pelvis.y;
    chest.y=hamster?pelvis.y-1+.62*rise:pelvis.y-2+.86*rise;
    pelvis.z*=hamster?.55:.72;
    chest.z*=hamster?.55:.74;
    head.x=chest.x+(hamster?.75:.85)*delta.x;
    head.y=chest.y+(hamster?.62:.76)*delta.y;
    head.z=chest.z+(hamster?.6:.66)*delta.z+(hamster?4:2.5);
    const auto& left=p.paws[0].position;
    const auto& right=p.paws[1].position;
    const double reach=smooth(min(left.y,right.y),hamster?0:8,34)*smooth(min(left.z,right.z),28,38);
    chest.y+=(hamster?11:7)*reach; chest.z+=(hamster?4:5)*reach;
    head.y+=(hamster?11:7)*reach; head.z+=(hamster?3:4)*reach;
    open=open<.42?.1*open:lerp(.042,max(open,.6),smooth(open,.42,.5));

    // Small pets reuse tail channels for the nose, cheeks and ear tips.
    auto& tail=p.tail;
    nose=sin(tail.phase);
    const double ground=clamp(tail.ground,0.,1.);
    constexpr double deg=pi/180;

    if(kind==Rabbit) {
        // The archived controller reads landmarks before updating the skull
        // callback. Only the rabbit's tip uses the preceding draw's flexion.
        for(int i=0;i<2;++i) {
            rabbitEar(coarse[i],i?-1:1,p.ears[i],flex,7);
            tips[i]=coarse[i][0].center;
        }
        flex=clamp(tail.wave,-1.6,2.2);
        const double upright=smooth(rise,8,18);
        const double length=max(4.,std::hypot(chest.x-pelvis.x,chest.z-pelvis.z));
        const double angle=clamp(std::atan2(chest.y-pelvis.y,length),-.6,.5)*(1-upright);
        tail={lerp(180,lerp(-42-22*angle,12,upright),ground)*deg,0,0,0,0,0,0};
        cheek={12,-8,8}; radii={9,8.5,9.5};
    } else {
        for(int i=2;i<4;++i) if(p.paws[i].position.y>0) p.paws[i].position.y*=.5;
        const double channel=clamp(max(tail.wave,spinner*(.72+.28*sin(phase*tau))),0.,1.);
        tail={lerp(180,lerp(-40,35,smooth(rise,4,16)),ground)*deg,
              .4*clamp(tail.side,-.6,.6),.6,0,0,0,tail.ground};
        cheek={15+2.5*channel,-8.5,6}; radii={12+3.4*channel,10+2.6*channel,11+2*channel};
    }
    for(int i=0;i<2;++i) {
        int side=i?-1:1;
        if(kind==Hamster) {
            hamsterEar(coarse[i],side,p.ears[i]);
            tips[i]=coarse[i][0].center;
        } else {
            rabbitEar(coarse[i],side,p.ears[i],flex,7);
            rabbitEar(fine[i],side,p.ears[i],flex,12);
        }
    }
}

namespace {
struct Point { double x,y,depth=0; };
Point project(Vec3 v) { return {v.x,v.z*se-v.y*ce,v.z*ce+v.y*se}; }
struct Ellipsoid {
    Vec3 view,e1,e2;
    Point center,x,y,z;
    Ellipsoid(Vec3 p,Vec3 a,Vec3 b,Vec3 c):center(project(p)),x(project(a)),y(project(b)),z(project(c)) {
        auto component=[](Vec3 v){ return dot(v,{0,se,ce})/dot(v,v); };
        view=unit({component(a),component(b),component(c)});
        e1=unit(cross(abs(view.y)<.9?vertical:Vec3{1,0,0},view));
        e2=cross(view,e1);
    }
    Point at(Vec3 v) const {
        return {center.x+x.x*v.x+y.x*v.y+z.x*v.z,center.y+x.y*v.x+y.y*v.y+z.y*v.z};
    }
    Point rim(double angle) const { return at(add(mul(e1,cos(angle)),e2,sin(angle))); }
    double angle(Vec3 v) const { return std::atan2(dot(v,e2),dot(v,e1)); }
};
// Static 64-direction cheek pattern. Smooth the merged spherical caps before
// clipping them to the visible hemisphere, not after projection.
using Pattern=std::array<Vec3,64>;
Pattern pattern(bool rabbit) {
    Vec3 normal=unit(rabbit?Vec3{0,-.55,.9}:Vec3{0,-.62,1});
    Vec3 side=unit(rabbit?Vec3{.3,-.52,.85}:Vec3{.62,-.5,.62});
    Vec3 opposite{-side.x,side.y,side.z}, middle=unit({0,-.6,1});
    double threshold=rabbit?.86:.79;
    auto at=[&](int i,double angle) {
        double a=i/64.*tau;
        Vec3 tangent{cos(a),normal.z*sin(a),-normal.y*sin(a)};
        return add(mul(normal,cos(angle)),tangent,sin(angle));
    };
    std::array<double,64> angles;
    for(int i=0;i<64;++i) {
        double a=1.6;
        for(;a>.1;a-=.005) {
            Vec3 v=at(i,a);
            if(dot(v,side)>threshold || dot(v,opposite)>threshold || (!rabbit && dot(v,middle)>.82)) break;
        }
        angles[i]=a;
    }
    for(int pass=0;pass<(rabbit?6:5);++pass) {
        auto old=angles;
        for(int i=0;i<64;++i) angles[i]=(old[(i+63)%64]+2*old[i]+old[(i+1)%64])/4;
    }
    Pattern result;
    for(int i=0;i<64;++i) result[i]=at(i,angles[i]);
    return result;
}
struct Painter {
    plutovg_canvas_t* canvas;
    const Geometry& geo;
    const Skeleton& sk;
    const SmallPet& pet;
    const int fur,light,pink;
    void begin() const { plutovg_canvas_new_path(canvas); }
    void vertex(Point p,bool first=false) const {
        (first?plutovg_canvas_move_to:plutovg_canvas_line_to)(canvas,float(p.x),float(p.y));
    }
    void close() const { plutovg_canvas_close_path(canvas); }
    void fill(int rgb) const {
        plutovg_canvas_set_rgb(canvas,((rgb>>16)&255)/255.f,((rgb>>8)&255)/255.f,(rgb&255)/255.f);
        plutovg_canvas_fill_preserve(canvas);
    }
    void arc(Point p,double radius,double a=0,double b=tau) const {
        plutovg_canvas_arc(canvas,float(p.x),float(p.y),float(radius),float(a),float(b),false);
    }
    void link(Point a,double r,Point b,double s) const {
        double d=std::hypot(b.x-a.x,b.y-a.y);
        begin();
        if(d<=abs(r-s)) {
            Point p=r>s?a:b;
            vertex({p.x+max(r,s),p.y},true); arc(p,max(r,s));
        } else {
            double axis=std::atan2(b.y-a.y,b.x-a.x),half=std::acos(clamp((r-s)/max(d,.001),-1.,1.));
            arc(a,r,axis+half,axis-half+tau); arc(b,s,axis-half,axis+half); close();
        }
        fill(fur);
    }
    void oval(const Ellipsoid& e,int count,int rgb,double scale=1) const {
        begin();
        for(int i=0;i<count;++i) {
            Point p=e.rim(double(i)/count*tau);
            if(count==20) p={lerp(e.center.x,p.x,scale),lerp(e.center.y,p.y,scale)};
            vertex(p,!i);
        }
        close(); fill(rgb);
    }
    void cap(const Ellipsoid& e,Vec3 dir,double cut,int rgb,int count=24) const {
        dir=unit(dir);
        double t=dot(dir,e.view),radius=std::sqrt(1-cut*cut);
        Vec3 v=sub(e.view,mul(dir,t));
        double len=norm(v);
        Vec3 a=unit(v,abs(dir.y)<.9?unit({dir.z,0,-dir.x}):Vec3{1,0,0}),b=cross(dir,a);
        double edge=len<1e-5?(t>0?-2:2):(-cut*t)/(radius*len);
        if(edge>=1 && t<cut) return;
        double span=edge>=1?0:edge<=-1?pi:std::acos(edge);
        if(!span) { oval(e,40,rgb); return; }
        auto at=[&](double angle){ return add(add(mul(dir,cut),a,radius*cos(angle)),b,radius*sin(angle)); };
        begin();
        int steps=max(6,int(std::ceil(count*span/pi)));
        for(int i=0;i<=steps;++i) vertex(e.at(at(span*(2.*i/steps-1))),!i);
        if(span<pi) {
            double start=e.angle(at(span)),diff=e.angle(dir)-start,delta=std::atan2(sin(diff),cos(diff));
            int n=int(std::ceil(abs(delta)*6));
            for(int i=1;i<2*n;++i) vertex(e.rim(start+delta*i/n));
        }
        close(); fill(rgb);
    }
    void mask(const Ellipsoid& e) const {
        static const Pattern hamster=pattern(false),rabbit=pattern(true);
        const auto& points=pet.kind==SmallPet::Rabbit?rabbit:hamster;
        std::array<double,64> facing;
        for(int i=0;i<64;++i) facing[i]=dot(points[i],e.view);
        int start=0;
        while(start<64 && facing[start]>0) ++start;
        std::optional<double> exit,entry;
        auto join=[&](double a,double b) {
            double span=std::fmod(b-a,tau);
            if(span<0) span+=tau;
            if(span>1.5*pi) span-=tau;
            int steps=int(std::ceil(abs(span)*6));
            for(int i=1;i<steps;++i) vertex(e.rim(a+span*i/steps));
        };
        bool first=true;
        begin();
        for(int k=0;k<64;++k) {
            int i=(start+k)%64,j=(i+1)%64;
            if(facing[i]>0) { vertex(e.at(points[i]),first); first=false; }
            if((facing[i]>0)==(facing[j]>0)) continue;
            double angle=e.angle(mix(points[i],points[j],facing[i]/(facing[i]-facing[j])));
            if(facing[j]<=0) exit=angle;
            else if(exit) join(*exit,angle);
            else entry=angle;
            vertex(e.rim(angle),first); first=false;
        }
        if(first) return;
        if(exit && entry) join(*exit,*entry);
        close(); fill(light);
    }
    void head(double scale) const;
    void hamster(const Ellipsoid& body,double depth) const;
    void rabbit(const Ellipsoid& body,double depth) const;
    void rabbitEars(double depth) const;
};

void Painter::head(double scale) const {
    if(scale<=0) return;
    const auto& axes=sk.headAxes;
    bool rabbit=pet.kind==SmallPet::Rabbit;
    Vec3 skull=geo.anatomy.skull;
    Point a[]={project(axes.x),project(axes.y),project(axes.z)};
    Point center=project(sk.head),cheek=project(axes.transform({0,pet.cheek.y*scale,pet.cheek.z*scale},sk.head));
    double dx=a[0].x*pet.cheek.x*scale,dy=a[0].y*pet.cheek.x*scale;
    double r[]={skull.x*scale,skull.y*scale,skull.z*scale},s[]={pet.radii.x,pet.radii.y,pet.radii.z};
    std::array<Point,40> hull;
    plutovg_canvas_save(canvas);
    begin();
    for(int i=0;i<40;++i) {
        double u=cos(i/40.*tau),v=sin(i/40.*tau),w[3],h[3],len=0;
        for(int k=0;k<3;++k) {
            double d=a[k].x*u+a[k].y*v;
            w[k]=d*r[k]; len+=w[k]*w[k]; h[k]=d*s[k]*scale;
        }
        len=std::sqrt(len);
        double size=norm({h[0],h[1],h[2]});
        if(!size) size=1;
        if(!len) len=1;
        double x=0,y=0,side=dx*u+dy*v>0?1:-1;
        Point p{cheek.x+side*dx,cheek.y+side*dy};
        for(int k=0;k<3;++k) {
            x+=a[k].x*r[k]*w[k]/len; y+=a[k].y*r[k]*w[k]/len;
            p.x+=a[k].x*s[k]*scale*h[k]/size; p.y+=a[k].y*s[k]*scale*h[k]/size;
        }
        vertex({center.x+x,center.y+y},!i); hull[i]=p;
    }
    close();
    if(rabbit) {
        double area=0;
        for(int i=0;i<40;++i) {
            auto p=hull[i],q=hull[(i+1)%40];
            area=area+p.x*q.y-q.x*p.y;
        }
        if(area<0) std::reverse(hull.begin(),hull.end());
    }
    for(int i=0;i<40;++i) vertex(hull[i],!i);
    close(); fill(fur); plutovg_canvas_clip_preserve(canvas);
    mask({sk.head,mul(axes.x,skull.x*(rabbit?1.08:1.14)),mul(axes.y,skull.y*1.06),mul(axes.z,skull.z*1.05)});
    plutovg_canvas_restore(canvas);
}

void Painter::hamster(const Ellipsoid& body,double depth) const {
    struct Foot { int index; double over,top; };
    std::array<Foot,4> feet;
    for(int i=0;i<4;++i) {
        double d=project(sk.legs[i].foot).depth,over=smooth(d-body.center.depth,-7,-1);
        feet[i]={i,over,min(over,smooth(d-depth,3,9))};
    }
    // Stable depth order is significant when two paws coincide.
    auto key=[&](Foot f){ return project(sk.legs[f.index].foot).depth; };
    for(int i=1;i<4;++i) for(int j=i;j>0 && key(feet[j])<key(feet[j-1]);--j) std::swap(feet[j],feet[j-1]);
    auto paws=[&](int layer) {
        for(bool pads:{false,true}) for(auto foot:feet) {
            double amount=layer==0?(foot.over<1?1:0):layer==1?(foot.top<1?foot.over:0):foot.top;
            if(amount<=0) continue;
            const auto& leg=sk.legs[foot.index];
            if(pads) {
                auto side=unit(cross(vertical,leg.dir),{1,0,0});
                oval({leg.foot,mul(side,5.4),mul(cross(leg.dir,side),4.8),mul(leg.dir,7.2)},20,pink,amount);
            } else {
                if(layer==2) amount=std::pow(amount,4);
                if(foot.index<2) {
                    double lift=smooth(leg.paw.y-geo.pose.root.y,12,26);
                    if(lift>0) link(project(mix(leg.hip,sk.chest,.22)),5*lift*amount,project(leg.paw),4.6*lift*amount);
                } else link(project(leg.knee),8.2*amount,project(leg.paw),5*amount);
            }
        }
    };
    double front=smooth(depth-body.center.depth,-8,0);
    paws(0);
    if(front<1) head(1);
    oval(body,28,fur);
    cap(body,{0,-1,lerp(.35,.1,sk.up)},lerp(.56,.42,sk.up),light);
    paws(1); head(front);
    for(int i=0;i<2;++i) {
        const auto& ear=pet.coarse[i][0];
        Vec3 center=sk.headAxes.transform(ear.center,sk.head);
        auto tip=project(center);
        constexpr int mask=(1<<Geometry::vA)|(1<<Geometry::WA)|(1<<Geometry::nA);
        double radius=ear.radii.x;
        double alpha=smooth(tip.depth+radius-geo.hq(tip.x,tip.y,mask),2,7)*smooth(tip.depth-depth,-16,-9);
        if(alpha<=0) continue;
        auto axis=[&](double x,double y,double z) {
            double t=y*cos(ear.pitch)-z*sin(ear.pitch);
            return sk.headAxes.transform({x*cos(ear.roll)-t*sin(ear.roll),x*sin(ear.roll)+t*cos(ear.roll),
                                          y*sin(ear.pitch)+z*cos(ear.pitch)});
        };
        cap({center,axis(radius,0,0),axis(0,radius,0),axis(0,0,radius)},
            {i?-.6:.6,.05,1},lerp(1,.72,alpha),pink,16);
    }
    paws(2);
}

void Painter::rabbitEars(double depth) const {
    struct Ear {
        std::array<Point,13> centers;
        std::array<double,13> radii;
        std::array<Point,20> inside;
        double face=0;
    } ears[2];
    auto& axes=sk.headAxes;
    for(int i=0;i<2;++i) {
        auto& ear=ears[i];
        double tilt=i?-.5:.5;
        for(int j=0;j<=12;++j) {
            auto section=pet.fine[i][12-j];
            auto p=axes.transform(section.center,sk.head);
            double w=section.radii.x;
            ear.centers[j]=project(p); ear.radii[j]=w*geo.anatomy.head;
            if(j<2 || j==12) continue;
            double a=section.pitch,b=section.roll;
            Vec3 side=axes.transform({cos(b),sin(b),0});
            Vec3 out=axes.transform({sin(b)*sin(a),-cos(b)*sin(a),cos(a)});
            auto normal=unit(add(mul(out,cos(tilt)),side,sin(tilt)));
            double width=std::pow(sin(pi*((j-1)/11.4)),.7)*.56*smooth(normal.y*se+normal.z*ce,.02,.4);
            ear.face=max(ear.face,width);
            Vec3 center=add(add(p,out,section.radii.z*cos(tilt)),side,w*sin(tilt)*.7);
            auto across=add(mul(side,cos(tilt)),mul(out,-sin(tilt)));
            ear.inside[j-2]=project(add(center,across,w*width));
            ear.inside[21-j]=project(add(center,across,-w*width));
        }
    }
    if(ears[1].centers[8].depth<ears[0].centers[8].depth) std::swap(ears[0],ears[1]);
    for(int i=0;i<2;++i) {
        auto& ear=ears[i];
        if(i && ears[0].face>=.05) {
            auto r=[&](int j){ return ear.radii[j]*smooth(ear.centers[j].depth-depth,-12,-4); };
            for(int j=3;j<12;++j) if(r(j)>0 && r(j+1)>0) link(ear.centers[j],r(j),ear.centers[j+1],r(j+1));
        }
        if(ear.face<.05) continue;
        begin();
        auto prev=ear.inside.back();
        for(int j=0;j<=20;++j) {
            auto next=ear.inside[j%20];
            double x=(prev.x+next.x)/2,y=(prev.y+next.y)/2;
            if(j) plutovg_canvas_quad_to(canvas,float(prev.x),float(prev.y),float(x),float(y));
            else vertex({x,y},true);
            prev=next;
        }
        close(); fill(pink);
    }
}
void Painter::rabbit(const Ellipsoid& body,double depth) const {
    double upright=1-smooth(pet.flex,.75,1.15);
    double belly=upright*max(smooth(sk.up,.5,.9),smooth(dot(body.view,{0,-1,.35}),.3,.6));
    if(belly>0) cap(body,{0,-1,.35},lerp(1,.5,belly),light);
    auto legs=[&](bool top) {
        for(int i=0;i<4;++i) {
            const auto& leg=sk.legs[i];
            Point foot=project(leg.foot),paw=project(leg.paw);
            double lift=i<2?max(smooth(leg.paw.y-geo.pose.root.y,12,24),1-smooth(sk.up,.35,.55)):1;
            double amount=upright*lift*smooth(foot.depth-body.center.depth,-16,-8);
            if(top) amount=min(amount,smooth(foot.depth-depth,6,12));
            if(amount<=0) continue;
            if(i<2) link(project(mix(leg.hip,sk.chest,.22)),5.2*amount,paw,4.8*amount);
            else link(project(leg.knee),9.5*amount,paw,5*amount);
            link(paw,4.8*amount,foot,5*amount);
        }
    };
    legs(false); head(smooth(depth-body.center.depth,-8,0)); rabbitEars(depth); legs(true);
    auto tip=project(sk.tail.back());
    double size=smooth(tip.depth+11-geo.hq(tip.x,tip.y,1<<Geometry::rq),0,5)*
                smooth(tip.depth-project(sk.pelvis).depth,-17.5,-14);
    if(size>0) { begin(); arc(tip,5*size); fill(light); }
}
} // namespace
void Geometry::paintSmallPet(plutovg_canvas_t* canvas,int fur,int light,int pink) const {
    const auto& sk=skeleton;
    Painter painter{canvas,*this,sk,pet,fur,light,pink};
    bool rabbit=pet.kind==SmallPet::Rabbit;
    auto delta=rigMath::sub(sk.chest,sk.pelvis),axis=rigMath::unit(delta,rigMath::vertical);
    double radius=rabbit?17.5:19.5;
    Ellipsoid body{rigMath::mix(sk.pelvis,sk.chest,rabbit?.55:.5),rigMath::mul(rigMath::cross(sk.back,axis),radius),
                   rigMath::mul(sk.back,radius),rigMath::mul(axis,rigMath::norm(delta)/2+radius)};
    double depth=::cat::project(sk.head).depth;
    if(rabbit) painter.rabbit(body,depth);
    else if(pet.kind==SmallPet::Hamster) painter.hamster(body,depth);
}
} // namespace cat
