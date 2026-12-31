// Animated stickers and the frame inspector, adapted from the Cat Cursor rig.
#include "paint.h"
#include "rig_math.h"

namespace cat {
using namespace paint;
using rigMath::smooth;
using rigMath::mix;
namespace {
void stars(Pen pen,Vec3 head,double phase,double amount,bool front,double alpha) {
    const double radius=24*(.7+.3*amount);
    Vec3 orbit[5];
    for(int i=0;i<5;++i) {
        double a=(i/5.+phase)*tau;
        Vec3 point{head.x+std::cos(a)*radius,head.y+40+1.5*std::sin(a*2),head.z+std::sin(a)*radius};
        // Stable depth order, including ties on the layer boundary.
        int j=i;
        while(j && orbit[j-1].z>point.z) { orbit[j]=orbit[j-1]; --j; }
        orbit[j]=point;
    }
    pen.round();
    pen.alpha(alpha*std::clamp(amount*1.5,0.,1.));
    for(auto point:orbit) {
        if((point.z>=head.z)!=front) continue;
        XY center=project(point);
        double size=4.1*(.85+.15*(point.z-head.z)/radius)*Range{.4,1}.at(amount);
        pen.begin();
        for(int i=0;i<10;++i) {
            double angle=-pi/2+i*pi/5,radiusAtPoint=i&1?size*.52:size;
            double x=center.x+std::cos(angle)*radiusAtPoint,y=center.y+std::sin(angle)*radiusAtPoint;
            if(i) pen.line(x,y); else pen.move(x,y);
        }
        pen.close(); pen.stroke(sticker,2.6); pen.fill(amber);
    }
}
void floating(Pen pen,XY head,double phase,double strength,double alpha,bool heart) {
    auto canvas=pen.canvas;
    for(int i=0;i<3;++i) {
        double t=std::fmod(phase+i/3.,1.);
        double fade=smooth(t,0,heart?.15:.18)*(1-smooth(t,heart?.7:.72,1))*strength;
        if(fade<.02) continue;
        pen.alpha(alpha*fade);
        plutovg_canvas_save(canvas);
        if(heart) {
            double scale=Range{2.6,4.8}.at(smooth(t,0,.5));
            double x=head.x+(i==1?-1:1)*(22+9*t+2.5*std::sin(t*9+i));
            plutovg_canvas_translate(canvas,float(x),float(head.y-14-t*32));
            plutovg_canvas_rotate(canvas,float(.16*std::sin(t*8+i)));
            plutovg_canvas_scale(canvas,float(scale),float(scale));
            plutovg_canvas_set_line_join(canvas,PLUTOVG_LINE_JOIN_ROUND);
            pen.begin(); pen.move(0,1);
            plutovg_canvas_cubic_to(canvas,-1.5f,-.05f,-1.15f,-1.15f,-.5f,-1.05f);
            plutovg_canvas_cubic_to(canvas,-.2f,-1,0,-.75f,0,-.5f);
            plutovg_canvas_cubic_to(canvas,0,-.75f,.2f,-1,.5f,-1.05f);
            plutovg_canvas_cubic_to(canvas,1.15f,-1.15f,1.5f,-.05f,0,1);
            pen.close(); pen.stroke(sticker,2.6/scale); pen.fill(amber);
        } else {
            double h=Range{2.4,5.4}.at(t),w=h*.8,width=Range{1.5,2.2}.at(t);
            plutovg_canvas_translate(canvas,float(head.x+17+t*17+std::sin(t*7)*2.2),float(head.y-20-t*30));
            plutovg_canvas_rotate(canvas,float(-.14+.1*std::sin(t*6)));
            pen.round(); pen.begin(); pen.move(-w,-h); pen.line(w,-h); pen.line(-w,h); pen.line(w,h);
            pen.stroke(sticker,width+2.6); pen.stroke(0x3a3a3a,width);
        }
        plutovg_canvas_restore(canvas);
    }
}
void purr(Pen pen,const Skeleton& sk,double phase,double strength,double alpha) {
    double y=project(mix(sk.chest,sk.head,.15)).y;
    double left=std::min({sk.pelvis.x-17,sk.chest.x-18,sk.head.x-24});
    double right=std::max({sk.pelvis.x+17,sk.chest.x+18,sk.head.x+24});
    plutovg_canvas_set_line_cap(pen.canvas,PLUTOVG_LINE_CAP_ROUND);
    for(int side:{-1,1}) for(int i=0;i<3;++i) {
        double t=std::fmod(phase*2+i/3.,1.);
        double fade=smooth(t,0,.25)*(1-smooth(t,.55,1))*strength;
        if(fade<.02) continue;
        double a=side>0?0:pi;
        pen.alpha(alpha*fade); pen.begin();
        plutovg_canvas_arc(pen.canvas,float(side>0?right-24:left+24),float(y),float(29+t*11),float(a-.3),float(a+.3),false);
        pen.stroke(0x8d8d8d,1.5);
    }
}
void impact(Pen pen,Vec3 foot,double angle,double height,double strength,double alpha,bool both) {
    if(strength<.01) return;
    double r=(both?17:11)+(1-strength)*7,length=(3+5*strength)*(both?1.15:1);
    pen.alpha(alpha*std::clamp(strength*1.8,0.,1.));
    plutovg_canvas_set_line_cap(pen.canvas,PLUTOVG_LINE_CAP_ROUND);
    pen.begin();
    for(int i=-2;i<=2;++i) {
        double a=angle+i*.62,s=std::sin(a),c=std::cos(a),outer=r+length*(i&1?.6:1);
        pen.move(foot.x+s*r,(foot.z+c*r)*Geometry::B-height*Geometry::VA);
        pen.line(foot.x+s*outer,(foot.z+c*outer)*Geometry::B-height*Geometry::VA);
    }
    pen.stroke(sticker,4.4); pen.stroke(0x2b2b2b,2);
}
} // namespace

void Geometry::effects(plutovg_canvas* canvas,bool front,const View& view) {
    using namespace motion;
    if(std::none_of(frame.begin()+Sleep,frame.begin()+Meow+1,[](double x){ return x>.01; })) return;
    const auto& sk=skeleton;
    const Pen pen{canvas};
    double phase=std::fmod(std::fmod(frame[FxPhase],1.)+1,1.),alpha=plutovg_canvas_get_opacity(canvas);
    plutovg_canvas_save(canvas);
    if(frame[Stars]>.01) stars(pen,sk.head,phase,frame[Stars],front,alpha);
    if(front) {
        if(frame[Sleep]>.01) floating(pen,paint::project(sk.head),phase,frame[Sleep],alpha,false);
        if(frame[Hearts]>.01) floating(pen,paint::project(sk.head),phase,frame[Hearts],alpha,true);
        if(frame[Meow]>.01) bubble(canvas,view,alpha);
    } else if(frame[Purr]>.01) purr(pen,sk,phase,frame[Purr],alpha);
    const double left=frame[ImpactL],right=frame[ImpactR];
    const Vec3 forward=sk.rotation.apply({0,0,1});
    if((forward.z>.1)==front && (left>=.01 || right>=.01)) {
        const double a=std::atan2(forward.x,forward.z);
        const Vec3 l=sk.legs[0].foot,r=sk.legs[1].foot;
        if(left>.01 && right>.01) impact(pen,mix(l,r,.5),a,frame[RootY],std::max(left,right),alpha,true);
        else {
            impact(pen,l,a,frame[RootY],left,alpha,false);
            impact(pen,r,a,frame[RootY],right,alpha,false);
        }
    }
    plutovg_canvas_restore(canvas);
}

void Geometry::bones(plutovg_canvas* canvas,double scale) const {
    const Pen pen{canvas};
    pen.round();
    const double inv=1/scale;
    auto chain=[&](const Vec3* points,int count,int rgb) {
        pen.begin();
        for(int i=0;i<count;++i) {
            auto p=paint::project(points[i]);
            if(i) pen.line(p.x,p.y); else pen.move(p.x,p.y);
        }
        pen.stroke(rgb,std::max(1.1,1.4*inv));
        for(int i=0;i<count;++i) {
            auto p=paint::project(points[i]);
            pen.begin();
            plutovg_canvas_arc(canvas,float(p.x),float(p.y),float(std::max(1.15,1.5*inv)),0,float(tau),false);
            pen.fill(0xffffff); pen.stroke(rgb,std::max(.5,.7*inv));
        }
    };
    const auto& sk=skeleton;
    for(int i:{0,2,1,3}) {
        const auto& leg=sk.legs[i];
        const Vec3 points[]={i<2?sk.chest:sk.pelvis,leg.hip,leg.knee,leg.paw,leg.toe};
        chain(points,5,i&1?0xff5d73:0x33b5e5);
    }
    Vec3 tail[Skeleton::segments+2]={sk.pelvis};
    std::copy(sk.tail.begin(),sk.tail.end(),tail+1);
    chain(tail,Skeleton::segments+2,0xb07cff);
    for(auto ear:ears) {
        const Vec3 points[]={sk.head,ear.base,ear.tip};
        chain(points,3,0x5fd38d);
    }
    const Vec3 spine[]={sk.pelvis,sk.spine,sk.chest,sk.neck,sk.head};
    chain(spine,5,amber);
}
} // namespace cat
