// Facial decals from the archived Cat Cursor rig. Project each contour point
// onto the skull before testing it against the other body parts in the field.
#include "geometry.h"
#include "rig_math.h"
#include <plutovg.h>

namespace cat {
namespace {
using namespace rigMath;
constexpr double pi=3.141592653589793,tau=2*pi;
double lerp(double a,double b,double t) { return a+(b-a)*t; }
double unit(double t) { return std::clamp(t,0.,1.); }
struct Mark { double x,y,facing; bool visible; };
struct Decal {
    const Geometry& geo;
    const Vec3 radii;
    double margin;
    Vec3 center,right,up;
    Vec3 project(Vec3 p) const {
        double x=p.x/radii.x,y=p.y/radii.y,z=p.z/radii.z;
        return mul(p,1/std::sqrt(x*x+y*y+z*z));
    }
    Vec3 normal(Vec3 p) const {
        return {p.x/(radii.x*radii.x),p.y/(radii.y*radii.y),p.z/(radii.z*radii.z)};
    }
    Decal(const Geometry& g,double azimuth,double elevation,double depth=.3)
        :geo(g),radii(g.anatomy.skull),margin(depth) {
        center=project({std::sin(azimuth)*std::cos(elevation),std::sin(elevation),std::cos(azimuth)*std::cos(elevation)});
        auto n=rigMath::unit(normal(center));
        right=rigMath::unit({n.z,0,-n.x},{1,0,0}); up=cross(n,right);
    }
    Mark operator()(double x,double y) const {
        auto point=project(add(add(center,right,x),up,y)),n=normal(point);
        auto& axes=geo.skeleton.headAxes;
        auto world=axes.transform(point,geo.skeleton.head);
        double ny=axes.x.y*n.x+axes.y.y*n.y+axes.z.y*n.z;
        double nz=axes.x.z*n.x+axes.y.z*n.y+axes.z.z*n.z;
        double facing=(ny*Geometry::B+nz*Geometry::VA)/norm(n)/geo.anatomy.head;
        double v=world.z*Geometry::B-world.y*Geometry::VA,depth=world.z*Geometry::VA+world.y*Geometry::B;
        return {world.x,v,facing,facing>.06 && geo.hq(world.x,v,1<<Geometry::nA)<depth+margin};
    }
};
void color(plutovg_canvas_t* canvas,int rgb) {
    plutovg_canvas_set_rgb(canvas,((rgb>>16)&255)/255.f,((rgb>>8)&255)/255.f,(rgb&255)/255.f);
}
struct Contour {
    std::array<Mark,45> points;
    int count=0,visible=0;
    double sum=0;
    void append(Mark p) {
        points[count++]=p;
        if(p.visible) { ++visible; sum+=p.facing; }
    }
    void fill(plutovg_canvas_t* canvas,int rgb) const {
        if(visible<3) return;
        color(canvas,rgb);
        plutovg_canvas_new_path(canvas);
        bool first=true;
        for(int i=0;i<count;++i) if(points[i].visible) {
            auto p=points[i];
            if(first) plutovg_canvas_move_to(canvas,float(p.x),float(p.y));
            else plutovg_canvas_line_to(canvas,float(p.x),float(p.y));
            first=false;
        }
        plutovg_canvas_close_path(canvas);
        plutovg_canvas_fill(canvas);
    }
    void stroke(plutovg_canvas_t* canvas,int rgb,bool loop,double width,double minimum) const {
        if(visible<2) return;
        color(canvas,rgb);
        plutovg_canvas_set_line_width(canvas,float(std::max(minimum,width*(.45+.55*unit(sum/visible*1.15)))));
        plutovg_canvas_new_path(canvas);
        int start=0;
        // Break a partly hidden loop at a hidden point, not at the seam.
        if(loop && visible<count) while(points[start].visible) ++start;
        bool pen=false;
        for(int i=0;i<count;++i) {
            auto p=points[(start+i)%count];
            if(p.visible) {
                if(pen) plutovg_canvas_line_to(canvas,float(p.x),float(p.y));
                else plutovg_canvas_move_to(canvas,float(p.x),float(p.y));
            }
            pen=p.visible;
        }
        if(loop && visible==count) plutovg_canvas_close_path(canvas);
        plutovg_canvas_stroke(canvas);
    }
};
// The first ten entries are animated; the remaining style values are cached
// once per coat in drawFace. Dog muzzles are part of the breed's paint pass.
enum FaceChannel {
    Open, LookX, LookY, Happy, Dizzy, EyePhase, MouthOpen, SpinAlpha, SpinPhase, NoseMotion,
    EyeAz, EyeEl, EyeRadius, EyeWidth, SpinEl, SpinRadius, SpokeLength, SpokeWidth,
    EyeColor, LidColor, PupilColor, MouthColor, NoseColor, Muzzle, SpinFrom, SpinTo=SpinFrom+3
};
static_assert(SpinTo+3==Geometry::faceSize);
struct Face {
    const Geometry& geo;
    plutovg_canvas_t* canvas;
    const double* data;
    double alpha,minimum;
    bool hi;
    void eyes() const {
        double open=std::clamp(data[Open],0.,1.25),happy=unit(data[Happy]),dizzy=unit(data[Dizzy]);
        double lid=std::max(happy,1-smooth(open,.3,.55));
        int ink=int(data[dizzy>.5 || lid>.5 ? LidColor : EyeColor]);
        for(int side:{1,-1}) {
            Decal eye(geo,side*data[EyeAz]+std::clamp(data[LookX],-1.,1.)*.09,data[EyeEl]+std::clamp(data[LookY],-1.,1.)*.09);
            double fade=smooth(eye(0,0).facing,.08,.26);
            if(fade<=0) continue;
            plutovg_canvas_set_opacity(canvas,float(alpha*fade));
            Contour path;
            if(dizzy>.5) {
                int n=hi?44:30;
                for(int i=0;i<=n;++i) {
                    double u=double(i)/n,a=u*tau*2.15+data[EyePhase]*side,r=(data[EyeRadius]+.5)*(.06+.94*u);
                    path.append(eye(std::cos(a)*r*side,std::sin(a)*r));
                }
                path.stroke(canvas,ink,false,data[EyeWidth]*.92,minimum);
                continue;
            }
            double radius=data[EyeRadius]*lerp(1,.75,dizzy*2),s=std::min(1.,open);
            double top=s>.12?lerp(.3,1,(s-.12)/.88):lerp(-.5,.3,s/.12);
            double bottom=lerp(-.5,-1,std::min(1.,s/.3));
            double tilt=.16*smooth(s,0,.3)*(1-smooth(s,.45,.95))*(1-happy)*side;
            if(open>1) { top=open; bottom=-open; }
            top=lerp(top,.62,happy); bottom=lerp(bottom,.62,happy);
            double y=lerp(lerp(1.2,0,s),-2,happy);
            int n=hi?40:26;
            for(int i=0;i<n;++i) {
                double a=double(i)/n*tau,sn=std::sin(a),cs=std::cos(a);
                path.append(eye(cs*radius*lerp(1,1.04,std::max(happy,1-s)),
                             y+radius*((sn>0?top*sn:-bottom*sn)-(sn>0?tilt*cs*sn:0))));
            }
            if(data[PupilColor]>=0 && lid<=.5 && path.visible>5) path.fill(canvas,int(data[PupilColor]));
            path.stroke(canvas,ink,true,data[EyeWidth]*lerp(1,1.12,happy),minimum);
        }
    }
    void muzzle() const {
        double open=std::clamp(data[MouthOpen],0.,1.15),nose=data[NoseMotion];
        int kind=int(data[Muzzle]);
        if(kind==0 || (kind==1 && open<=.03)) return;
        bool cat=kind==1,hamster=kind==2;
        Decal face(geo,0,cat?-.3:hamster?-.2:-.17,cat?.6:.4);
        double fade=smooth(face(0,0).facing,cat?.06:.05,cat?.24:.22);
        if(fade<=0) return;
        plutovg_canvas_set_opacity(canvas,float(alpha*fade));
        if(cat) {
            double w=lerp(2.8,8,std::sqrt(unit(open))),h=12.5*open;
            Contour mouth,tongue;
            int n=hi?36:22;
            for(int i=0;i<n;++i) {
                double a=double(i)/n*tau,s=std::sin(a),c=std::cos(a);
                mouth.append(face(c*w*(s<0?1-.1*s*s:1),3.2-1.6*open+s*(s>0?2.2*open:h)));
                tongue.append(face(c*w*.62,3.2-1.6*open-h*.72+s*h*(s>0?.26:.2)));
            }
            mouth.fill(canvas,int(data[MouthColor])); tongue.fill(canvas,0xF2878C);
            if(open>.35) for(int side:{1,-1}) {
                Contour tooth;
                tooth.append(face(side*w*.74,3.2-.5*open)); tooth.append(face(side*w*.34,3.2+.3*open));
                tooth.append(face(side*w*.52,3.2-4.2*open)); tooth.fill(canvas,0xffffff);
            }
            return;
        }
        if(hamster && open>.03) {
            double w=lerp(2,6,std::sqrt(unit(open))),h=10.5*open;
            Contour mouth,teeth;
            for(int i=0;i<24;++i) {
                double a=i/24.*tau,s=std::sin(a);
                mouth.append(face(std::cos(a)*w*(s>0?1:1-.12*s*s),-3.2+s*(s>0?1.6:h)));
            }
            mouth.fill(canvas,int(data[MouthColor]));
            double y=-3.2-3.4*unit(open*1.5);
            teeth.append(face(-2.3,-3.2+1.4)); teeth.append(face(2.3,-3.2+1.4));
            teeth.append(face(2,y)); teeth.append(face(-2,y)); teeth.fill(canvas,0xffffff);
        }
        Contour tip;
        for(int i=0;i<16;++i) {
            double a=i/16.*tau,s=std::sin(a),c=std::cos(a);
            if(hamster) tip.append(face(c*(2.7+.25*nose)*(s<0?1+.45*s:1),.7*nose+s*(s>0?1.5:2.1)));
            else tip.append(face(c*(2.8+.3*nose)*(s<0?1+.6*s:1),.6*nose+s*(s>0?1.4:2.3)));
        }
        tip.fill(canvas,int(data[NoseColor]));
    }
    void spinner() const {
        auto z=geo.skeleton.headAxes.z;
        double opacity=unit(data[SpinAlpha])*smooth(z.y*Geometry::B+z.z*Geometry::VA,-.5,-.15);
        if(opacity<=.01) return;
        Decal wheel(geo,0,data[SpinEl],5);
        double r=data[SpinRadius],length=(data[SpokeLength]-data[SpokeWidth])/2,width=data[SpokeWidth]/2;
        auto cycle=[](double x){ return std::fmod(std::fmod(x,1.)+1,1.); };
        double phase=cycle(data[SpinPhase]);
        for(int i=0;i<8;++i) {
            double a=i/8.*tau,s=std::sin(a),c=std::cos(a);
            auto spoke=[&](double x,double y){ return wheel(-(s*x)-c*y,c*x-s*y); };
            auto center=spoke(r,0);
            double fade=center.visible?smooth(center.facing,.16,.42):0;
            if(fade<.02) continue;
            double t=smooth(cycle(phase-i/8.),.12,.98);
            auto channel=[&](int j){ return float(std::round(lerp(data[SpinFrom+j],data[SpinTo+j],t)))/255.f; };
            plutovg_canvas_set_rgba(canvas,channel(0),channel(1),channel(2),float(opacity*fade));
            plutovg_canvas_new_path(canvas);
            for(int j=0;j<14;++j) {
                int sign=j<7?1:-1;
                double theta=(j%7)/6.*pi-pi/2+(sign<0?pi:0);
                auto p=spoke(r+sign*length+std::cos(theta)*width,std::sin(theta)*width);
                if(j) plutovg_canvas_line_to(canvas,float(p.x),float(p.y));
                else plutovg_canvas_move_to(canvas,float(p.x),float(p.y));
            }
            plutovg_canvas_close_path(canvas); plutovg_canvas_fill(canvas);
        }
    }
};
} // namespace
void Geometry::face(plutovg_canvas_t* canvas,const double* data,double scale) const {
    plutovg_canvas_set_line_cap(canvas,PLUTOVG_LINE_CAP_ROUND);
    plutovg_canvas_set_line_join(canvas,PLUTOVG_LINE_JOIN_ROUND);
    Face face{*this,canvas,data,plutovg_canvas_get_opacity(canvas),.95/scale,scale>3};
    face.eyes(); face.muzzle();
    plutovg_canvas_set_opacity(canvas,float(face.alpha));
    face.spinner();
}
} // namespace cat
