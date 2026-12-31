// Dog markings, in the original rig's back-to-front order. Adjacent pairs of
// projected ellipsoids form convex contours within a single winding fill.
#include "geometry.h"
#include "rig_math.h"
#include <plutovg.h>
#include <type_traits>

namespace cat {
namespace {
using namespace rigMath;
constexpr double B=Geometry::B,VA=Geometry::VA;
constexpr Vec3 view{0,B,VA};
constexpr int trunk=31,withTail=63,skull=1<<Geometry::nA,all=511;
struct Sample { double x,y,depth; };
Sample project(Vec3 p,double offset=0) { return {p.x,p.z*B-p.y*VA,p.z*VA+p.y*B+offset}; }
double length(Vec3 p) { double n=norm(p); return n?n:1; }
Vec3 normalize(Vec3 p) { double n=length(p); return {p.x/n,p.y/n,p.z/n}; }
struct Sphere { Vec3 center; double radius; };
struct Painter {
    plutovg_canvas* canvas;
    const Geometry& geo;
    const Skeleton& sk;
    const Anatomy& body;
    const Dog& dog;
    DogColors color;
    void begin() const { plutovg_canvas_new_path(canvas); }
    void ink(int rgb) const {
        plutovg_canvas_set_rgb(canvas,((rgb>>16)&255)/255.f,((rgb>>8)&255)/255.f,(rgb&255)/255.f);
    }
    void fill(int rgb) const { ink(rgb); plutovg_canvas_fill_preserve(canvas); }
    void quad(Sample p,Sample next) const {
        plutovg_canvas_quad_to(canvas,float(p.x),float(p.y),float((p.x+next.x)/2),float((p.y+next.y)/2));
    }
    Vec3 world(Vec3 p) const { return sk.headAxes.transform(p,sk.head); }
    template<class Shape> void chain(const Shape* data,int count,double pad=0,double scale=1) const;
    void paint(int rgb,const EarSection* parts,int count,double pad,double scale=1) const {
        begin(); chain(parts,count,pad,scale); fill(rgb);
    }
    void coverHead(double pad,double scale=1) const {
        EarSection head{{},body.skull,0,0};
        paint(color.fur,&head,1,pad,scale);
    }
    double tailRadius(int i) const { return body.tailRadius.at(std::pow(double(i)/sk.segments,.9)); }
    void coverPart(int part) const;
    void occlude(const Sample* points,int count,int mask) const;
    void tail(bool front) const;
    void socks() const;
    void brows() const;
    void muzzle(double facing) const;
    void draw() const;
};

template<class Shape>
void Painter::chain(const Shape* data,int count,double pad,double scale) const {
    constexpr int steps=24;
    static_assert(Geometry::l==steps*2); // reuse every other field normal
    struct Point { double x,y,support; };
    using Ring=std::array<Point,steps>;
    Ring rings[2];
    for(int i=0;i<count;++i,++data) {
        auto& ring=rings[i%2];
        constexpr bool local=std::is_same_v<Shape,EarSection>;
        Vec3 center=data->center;
        double xx=0,xy=0,yy=0;
        if constexpr(local) {
            const auto& axes=sk.headAxes;
            center=axes.transform(center,sk.head);
            const double ca=std::cos(data->pitch),sa=std::sin(data->pitch),cb=std::cos(data->roll),sb=std::sin(data->roll);
            auto axis=[&](double x,double y,double z,double radius) {
                double dx=axes.x.x*x+axes.y.x*y+axes.z.x*z;
                double dy=axes.x.y*x+axes.y.y*y+axes.z.y*z;
                double dz=axes.x.z*x+axes.y.z*y+axes.z.z*z;
                // Scale after rotation and projection, as in the source rig.
                double u=dx*radius*scale,v=(dz*B-dy*VA)*radius*scale;
                xx+=u*u; xy+=u*v; yy+=v*v;
            };
            axis(cb,sb,0,data->radii.x);
            axis(-ca*sb,ca*cb,sa,data->radii.y);
            axis(sa*sb,-sa*cb,ca,data->radii.z);
        }
        double x=center.x,y=center.z*B-center.y*VA;
        for(int j=0;j<steps;++j) {
            double nx=geo.q[2*j],ny=geo.V[2*j],px,py;
            if constexpr(local) {
                double u=xx*nx+xy*ny,v=xy*nx+yy*ny;
                double length=std::sqrt(u*nx+v*ny);
                if(!length) length=1e-6;
                px=x+u/length+pad*nx; py=y+v/length+pad*ny;
            } else {
                px=x+data->radius*nx; py=y+data->radius*ny;
            }
            ring[j]={px,py,px*nx+py*ny};
        }
        if(!i && count>1) continue;
        const auto& prev=i?rings[1-i%2]:ring;
        auto outer=[&](int j) { return prev[j].support>=ring[j].support ? prev[j] : ring[j]; };
        auto p=outer(steps-1);
        for(int j=0;j<=steps;++j) {
            auto next=outer(j%steps);
            float mx=float((p.x+next.x)/2),my=float((p.y+next.y)/2);
            if(j) plutovg_canvas_quad_to(canvas,float(p.x),float(p.y),mx,my);
            else plutovg_canvas_move_to(canvas,mx,my);
            p=next;
        }
        plutovg_canvas_close_path(canvas);
    }
}

void Painter::coverPart(int part) const {
    if(part==Geometry::rq) {
        Sphere tail[Skeleton::segments+1];
        for(int i=0;i<=sk.segments;++i) tail[i]={sk.tail[i],tailRadius(i)};
        chain(tail,sk.segments+1);
        return;
    }
    // Unlike the main field, the occlusion patch doesn't stretch with spine length.
    BodyCurve curve=part?legCurve(sk,body,part-1):BodyCurve{sk.pelvis,sk.mid,sk.chest,
        body.pelvis.at(sk.up),body.mid.at(sk.up),body.chest.at(sk.up)};
    Sphere patch[6];
    for(int i=0;i<5;++i) {
        double t=i*.25;
        patch[i]={curve.at(t),curve.radius(t)*(part?1:.96)};
    }
    if(part) patch[5]={sk.legs[part-1].foot,5};
    chain(patch,part?6:5);
}

// hq takes an exclusion mask. Test all eligible parts first, then paint each
// blocking part once, in first-hit order, with a single shared fill.
void Painter::occlude(const Sample* points,int count,int mask) const {
    int remaining=mask;
    for(int i=0;i<count && remaining;++i) {
        auto p=points[i];
        if(geo.hq(p.x,p.y,all^mask)<=p.depth+1) continue;
        for(int part=0;part<=Geometry::rq;++part) {
            int bit=1<<part;
            if((remaining&bit) && geo.hq(p.x,p.y,all^bit)>p.depth+1) {
                if(remaining==mask) begin();
                coverPart(part);
                remaining^=bit;
            }
        }
    }
    if(remaining!=mask) fill(color.fur);
}

void Painter::tail(bool front) const {
    constexpr int n=Skeleton::segments;
    const auto& t=sk.tail;
    Sample points[n];
    int count=0;
    if(dog.breed==Dog::Brown) {
        auto tip=project(t[n]);
        if(geo.hq(tip.x,tip.y,1<<Geometry::rq)>tip.depth+14) return;
        Sphere cap[5];
        for(double u:{.72,.8,.88,.94,1.}) {
            int i=std::min(n-1,int(u*n));
            Vec3 center=mix(t[i],t[i+1],u*n-i);
            cap[count]={center,4.6+(.4*(count+1))/5};
            points[count++]=project(center);
        }
        begin(); chain(cap,count); fill(color.tan);
    } else if(dog.breed==Dog::Pug) {
        Vec3 normal=unit(cross(sub(t[1],t[0]),sub(t[4],t[3])));
        double width=1.5*smooth(std::abs(dot(normal,view)),.2,.5);
        if(width<.1) return;
        for(int i=2;i<n;++i) {
            Vec3 v=normalize(sub(sub(t[i+1],t[i]),sub(t[i],t[i-1])));
            points[count++]=project(add(t[i],v,tailRadius(i)*Range{.4,.95}.at(double(i)/n)),8);
        }
        ink(color.rim);
        plutovg_canvas_set_line_width(canvas,float(width));
        plutovg_canvas_set_line_cap(canvas,PLUTOVG_LINE_CAP_ROUND);
        plutovg_canvas_set_line_join(canvas,PLUTOVG_LINE_JOIN_ROUND);
        begin(); plutovg_canvas_move_to(canvas,float(points[0].x),float(points[0].y));
        for(int i=1;i<count-1;++i) quad(points[i],points[i+1]);
        plutovg_canvas_stroke_preserve(canvas);
    } else return;
    occlude(points,count,trunk);
    if(front && dog.breed==Dog::Pug) return;
    int mask=dog.breed==Dog::Pug?skull:all^skull;
    for(int i=0;i<count;++i) {
        auto p=points[i];
        if(geo.hq(p.x,p.y,mask)>p.depth) { coverHead(1.2); break; }
    }
}

void Painter::socks() const {
    auto facing=[](Vec3 v){return dot(v,view)/length(v);};
    double forward=facing(sub(sk.chest,sk.pelvis)),side=facing(sub(sk.legs[0].hip,sk.legs[1].hip));
    struct Foot { int leg; Sample point; } feet[4];
    for(int i=0;i<4;++i) {
        Foot foot{i,project(sk.legs[i].paw,12)};
        int j=i;
        while(j && feet[j-1].point.depth>foot.point.depth) {feet[j]=feet[j-1]; --j;}
        feet[j]=foot;
    }
    for(auto [i,p]:feet) {
        double angle=std::max(0.,i<2?-forward:forward)+std::max(0.,i%2?side:-side);
        double w=1-smooth(angle,.68,.86);
        if(w<.05) continue;
        auto& leg=sk.legs[i];
        auto draw=[&](double pad,int rgb) {
            Sphere sock[]={{mix(leg.paw,leg.knee,.2),6.6*w+pad},{leg.paw,7.2*w+pad},{leg.foot,7*w+pad}};
            begin(); chain(sock,3); fill(rgb);
        };
        draw(1.3*w,color.fur); draw(0,color.tan);
        occlude(&p,1,trunk^(1<<(i+1)));
    }
}

void Painter::brows() const {
    const auto& axes=sk.headAxes;
    Axes shell{mul(axes.x,body.skull.x),mul(axes.y,body.skull.y),mul(axes.z,body.skull.z)};
    auto component=[](Vec3 v){return dot(v,view)/dot(v,v);};
    Vec3 camera=normalize({component(shell.x),component(shell.y),component(shell.z)});
    Sample probes[14];
    int count=0;
    begin();
    for(int sign:{1,-1}) {
        Vec3 center=normalize({sign*std::sin(.34)*std::cos(.64),std::sin(.64),std::cos(.34)*std::cos(.64)});
        Vec3 right=normalize(cross(center,vertical)),up=cross(center,right);
        bool visible=dot(center,camera)>0;
        Sample ring[28];
        for(int i=0;i<28;++i) {
            double a=(i/28.)*2*3.141592653589793;
            Vec3 v=add(add(mul(center,std::cos(.18)),right,std::cos(a)*std::sin(.18)),up,std::sin(a)*std::sin(.18));
            double d=dot(v,camera);
            if(d>0) visible=true;
            else v=mul(normalize(add(v,camera,-d)),1.05);
            ring[i]=project(shell.transform(v,sk.head),1.5);
        }
        if(!visible) continue;
        plutovg_canvas_move_to(canvas,float((ring[27].x+ring[0].x)/2),float((ring[27].y+ring[0].y)/2));
        for(int i=0;i<28;++i) {
            quad(ring[i],ring[(i+1)%28]);
            if(i%4==0) probes[count++]=ring[i];
        }
        plutovg_canvas_close_path(canvas);
    }
    fill(color.tan);
    occlude(probes,count,withTail);
}

void Painter::muzzle(double facing) const {
    const bool reverse=facing<-.1;
    if(dog.breed==Dog::Dachshund) paint(color.fur,dog.upper+1,2,2.2);
    if(reverse) paint(color.nose,&dog.nose,1,.2);
    if(reverse && dog.pant) paint(color.tongue,dog.tongue,3,.2);
    if(dog.open) {
        paint(color.tan,dog.jaw,2,.7);
        paint(color.mouth,dog.lip,4,.2);
        if(!reverse && dog.pant) paint(color.tongue,dog.tongue,3,.2);
    }
    paint(color.tan,dog.upper+1,2,.7);
    if(!reverse) paint(color.nose,&dog.nose,1,.2);
    if(dog.breed==Dog::Pug && facing<.3) coverHead(0,Range{.05,1}.at(smooth(-facing,-.3,.12)));
    if(dog.breed!=Dog::Pug && facing<0) coverHead(0,Range{.74,1}.at(smooth(-facing,-.12,.38-.12)));
}

void Painter::draw() const {
    const bool tailFront=project(sk.tail.back()).depth>project(sk.head).depth;
    if(!tailFront) tail(false);
    struct Ear { const EarSection* parts; double facing; } ears[2];
    for(int i=0;i<2;++i) {
        const auto* parts=dog.ears[i].sections.data();
        Vec3 v{};
        for(int j=0;j<=dog.count/2;++j) {
            auto p=parts[j].center;
            v=add(v,{p.x/body.skull.x,p.y/body.skull.y,p.z/body.skull.z});
        }
        ears[i]={parts,dot(sk.headAxes.transform(v),view)/body.head/length(v)};
    }
    if(ears[0].facing>ears[1].facing) std::swap(ears[0],ears[1]);
    constexpr double threshold=.12;
    auto paintEar=[&](Ear ear) {
        if(ear.facing>=threshold && color.ear==color.tan) paint(color.fur,ear.parts,dog.count,2.4);
        paint(color.ear,ear.parts,dog.count,.6);
        Sample probes[27];
        int count=0;
        for(int i=0;i<dog.count;i+=2) for(double z:{-.75,0.,.75}) {
            auto& section=ear.parts[i];
            probes[count++]=project(add(world(section.center),sk.headAxes.z,section.radii.z*z),2);
        }
        occlude(probes,count,withTail);
        if(ear.facing<threshold) coverHead(0,Range{.74,1}.at(smooth(-ear.facing,-threshold,.38-threshold)));
    };
    double facing=dot(sk.headAxes.z,view)/body.head;
    if(facing<0) muzzle(facing);
    for(auto ear:ears) if(ear.facing<threshold) paintEar(ear);
    if(dog.breed==Dog::Dachshund) { socks(); brows(); }
    if(facing>=0) muzzle(facing);
    Sample probes[3];
    int count=0;
    for(auto part:{dog.upper[1],dog.upper[2],dog.nose}) probes[count++]=project(world(part.center),part.radii.z*.6);
    occlude(probes,count,withTail);
    for(auto ear:ears) if(ear.facing>=threshold) paintEar(ear);
    if(tailFront) tail(true);
}
} // namespace
void Geometry::paintDog(plutovg_canvas* canvas,DogColors colors) const {
    if(dog.breed!=Dog::Other) Painter{canvas,*this,skeleton,anatomy,dog,colors}.draw();
}
} // namespace cat
