// Tabby markings adapted from the original Cat Cursor rig.
#include "geometry.h"
#include "rig_math.h"
#include <plutovg.h>

namespace cat {
namespace {
using namespace rigMath;
struct Surface { Vec3 point,normal,tangent; };
struct Screen { double x,y,depth; };
Screen projectPoint(Vec3 v) {
    return {v.x,v.z*Geometry::B-v.y*Geometry::VA,v.z*Geometry::VA+v.y*Geometry::B};
}
struct Sample {
    double u;
    Surface surface;
    Screen pixel;
    int hidden;
};
constexpr int maxSteps=28;
// A visible run has at most steps+1 samples and two refined endpoints.
struct Band {
    std::array<Sample,maxSteps+3> points;
    int count=0;
    bool startCut=false;
    void draw(plutovg_canvas_t* canvas,double width,bool taper,bool endCut) const {
        if(count<2) return;
        double lengths[maxSteps+3]={};
        for(int i=1;i<count;++i) {
            auto a=points[i-1].pixel,b=points[i].pixel;
            lengths[i]=lengths[i-1]+std::hypot(b.x-a.x,b.y-a.y);
        }
        double total=lengths[count-1], fade=width*4, weight=smooth(total,width*1.4,fade);
        if(weight<=.05) return;
        Screen left[maxSteps+3],right[maxSteps+3];
        for(int i=0;i<count;++i) {
            const auto& pt=points[i];
            double radius=width*weight*(taper?std::pow(std::max(0.,1-pt.u*pt.u),.6):1);
            if(taper && startCut) radius*=std::sqrt(std::min(1.,lengths[i]/fade));
            if(taper && endCut) radius*=std::sqrt(std::min(1.,(total-lengths[i])/fade));
            left[i]=projectPoint(add(pt.surface.point,pt.surface.tangent,radius));
            right[count-1-i]=projectPoint(add(pt.surface.point,pt.surface.tangent,-radius));
        }
        auto edge=[&](const Screen* p) {
            for(int i=1;i<count;++i) {
                auto a=p[i-1], b=p[i];
                plutovg_canvas_quad_to(canvas,float(a.x),float(a.y),float((a.x+b.x)/2),float((a.y+b.y)/2));
            }
            plutovg_canvas_line_to(canvas,float(p[count-1].x),float(p[count-1].y));
        };
        plutovg_canvas_move_to(canvas,float(left[0].x),float(left[0].y));
        edge(left);
        plutovg_canvas_line_to(canvas,float(right[0].x),float(right[0].y));
        edge(right);
        plutovg_canvas_close_path(canvas);
    }
};

template<class Curve>
void stripe(const Geometry& g,plutovg_canvas_t* canvas,Curve curve,double width,int steps,double margin,bool taper=true) {
    auto sample=[&](double u) {
        auto surface=curve(u);
        auto p=projectPoint(surface.point);
        int hidden=surface.normal.y*Geometry::B+surface.normal.z*Geometry::VA<-.12 ? 1 :
                   g.hq(p.x,p.y,0)>p.depth+margin ? 2 : 0;
        return Sample{u,surface,p,hidden};
    };
    Band run;
    auto boundary=[&](Sample visible,Sample hidden) {
        // A back-facing edge and an occlusion taper differently.
        double initial=visible.u;
        for(int i=0;i<4;++i) {
            auto mid=sample((visible.u+hidden.u)/2);
            if(mid.hidden) hidden=mid; else visible=mid;
        }
        if(visible.u!=initial) run.points[run.count++]=visible;
        return hidden.hidden==2;
    };
    Sample previous{};
    for(int i=0;i<=steps;++i) {
        auto current=sample((double(i)/steps)*2-1);
        if(current.hidden) {
            if(i && !previous.hidden) {
                bool cut=boundary(previous,current);
                run.draw(canvas,width,taper,cut);
                run.count=0;
            }
        } else {
            if(i && previous.hidden) run.startCut=boundary(current,previous);
            run.points[run.count++]=current;
        }
        previous=current;
    }
    run.draw(canvas,width,taper,false);
}
} // namespace

void Geometry::stripes(plutovg_canvas_t* canvas,bool hi,double spinner) const {
    using namespace rigMath;
    const auto& sk=skeleton;
    auto ring=[&](Vec3 center,Vec3 tangent,Vec3 dir,double radius,double angle) {
        auto normal=unit(add(dir,tangent,-dot(dir,tangent)),vertical);
        auto side=cross(tangent,normal);
        return [=](double u) {
            auto n=add(mul(normal,std::cos(u*angle)),side,std::sin(u*angle));
            return Surface{add(center,n,radius),n,tangent};
        };
    };
    plutovg_canvas_new_path(canvas);
    const auto spine=torsoCurve(sk,anatomy);
    constexpr double bands[][3]={{-.02,1.5,1.9},{.24,1.95,2.1},{.49,1.5,2.1},{.74,1.95,2.1},{.98,1.45,1.9}};
    for(auto& [u,angle,width]:bands)
        stripe(*this,canvas,ring(spine.at(u),spine.tangent(u),sk.back,spine.radius(u),angle),width,hi?maxSteps:16,4);
    for(int i=0;i<4;++i) {
        auto leg=legCurve(sk,anatomy,i);
        auto dir=sk.rotation.apply({i%2?-1.:1.,0,.35});
        for(double u:{.56,.86})
            stripe(*this,canvas,ring(leg.at(u),leg.tangent(u),dir,leg.radius(u),1.35),1.35,10,2.5);
    }
    auto tailRadius=[&](double u){ return anatomy.tailRadius.at(std::pow(u/Skeleton::segments,.9)); };
    for(double u:{2.5,4.7,6.9,9.1}) {
        int i=int(u);
        auto a=sk.tail[i], b=sk.tail[i+1];
        stripe(*this,canvas,ring(mix(a,b,u-i),unit(sub(b,a),vertical),{0,B,VA},tailRadius(u),1.75),1.25,10,2,false);
    }
    plutovg_canvas_fill(canvas);
    auto tip=projectPoint(sk.tail.back());
    if(hq(tip.x,tip.y,1<<rq)<tip.depth+1) {
        for(double u:{10.9,11.4,12.}) {
            int i=std::min(Skeleton::segments-1,int(u));
            auto p=projectPoint(mix(sk.tail[i],sk.tail[i+1],u-i));
            plutovg_canvas_move_to(canvas,float(p.x+3.2),float(p.y));
            plutovg_canvas_arc(canvas,float(p.x),float(p.y),float(tailRadius(u)+.9),0,6.283185307179586f,false);
        }
        plutovg_canvas_fill(canvas);
    }

    auto axes=sk.headAxes;
    Axes normals{unit(axes.x),unit(axes.y),unit(axes.z)};
    auto radius=anatomy.skull;
    auto mark=[&](Range azimuth,Range elevation,double width,int steps) {
        auto local=[&](double t) {
            double a=azimuth.at(t), b=elevation.at(t);
            return Vec3{radius.x*std::sin(a),radius.y*std::cos(a)*std::sin(b),radius.z*std::cos(a)*std::cos(b)};
        };
        stripe(*this,canvas,[&](double u) {
            double t=(u+1)/2;
            auto p=local(t), start=axes.transform(p,sk.head), next=axes.transform(local(t+.03),sk.head);
            auto n=unit(normals.transform({p.x/(radius.x*radius.x),p.y/(radius.y*radius.y),p.z/(radius.z*radius.z)}));
            return Surface{start,n,unit(cross(sub(next,start),n))};
        },width,steps,1.2);
    };
    for(double side:{1.,-1.}) {
        mark({side*.98,side*1.5},{.02,-.25},1.25,8);
        mark({side*.94,side*1.42},{-.42,-.95},1.2,8);
        mark({side*.36,side*.42},{1.85,2.75},1.5,10);
    }
    mark({0,0},{1.75,2.95},1.7,12);
    plutovg_canvas_fill(canvas);
    double fade=1-std::clamp(spinner,0.,1.);
    if(fade>.01) {
        float alpha=plutovg_canvas_get_opacity(canvas);
        plutovg_canvas_set_opacity(canvas,float(alpha*fade));
        mark({0,0},{.62,1.6},1.7,12);
        for(double side:{1.,-1.}) mark({side*.27,side*.3},{.68,1.5},1.5,12);
        plutovg_canvas_fill(canvas);
        plutovg_canvas_set_opacity(canvas,alpha);
    }
}
} // namespace cat
