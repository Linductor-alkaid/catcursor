// Hand-lettered callouts from the original rig. No font or text layout dependency.
#include "paint.h"
#include "rig_math.h"
#include <string_view>

namespace cat {
using namespace paint;
using rigMath::smooth;
namespace {
struct Stroke { int count; XY points[11]; };
struct Glyph { double width; Stroke strokes[3]; };
const Glyph& glyph(char ch) {
    switch(ch) {
    case 'M': { static constexpr Glyph shape={10.6,{{5,{{0.2,10.3},{0.9,0.1},{4.7,6.6},{8.5,-0.3},{9.5,10}}}}}; return shape; }
    case 'E': { static constexpr Glyph shape={6.6,{{4,{{6.3,0.2},{0.5,0},{0,9.8},{6.6,10.1}}},{2,{{-0.3,5.1},{5.3,4.6}}}}}; return shape; }
    case 'O': { static constexpr Glyph shape={9.4,{{9,{{5.4,-0.2},{1.5,0.9},{-0.1,5.2},{1.8,9.4},{5.2,10.1},{8.8,8},{9.3,4},{7.3,0.6},{4,0.1}}}}}; return shape; }
    case 'W': { static constexpr Glyph shape={12,{{5,{{0,-0.2},{2.8,10.1},{6,2.6},{8.9,9.8},{12.1,-0.6}}}}}; return shape; }
    case '!': { static constexpr Glyph shape={1.2,{{2,{{0.9,-0.9},{0.4,6.3}}},{2,{{0.1,9.7},{0.4,10}}}}}; return shape; }
    case 'F': { static constexpr Glyph shape={6.4,{{3,{{6.4,0},{0.4,0.2},{0.1,10.3}}},{2,{{-0.2,5.2},{5,4.7}}}}}; return shape; }
    case 'A': { static constexpr Glyph shape={8.6,{{3,{{-0.2,10.2},{4.4,-0.3},{8.7,9.9}}},{2,{{1.9,6.7},{6.9,6.3}}}}}; return shape; }
    case 'R': { static constexpr Glyph shape={7,{{2,{{0.3,10.3},{0.2,0.1}}},{5,{{-0.3,0.3},{4.4,-0.2},{6.4,2.4},{4.2,5.1},{0.4,5.5}}},{2,{{2.9,5.4},{7.1,10.2}}}}}; return shape; }
    case 'S': { static constexpr Glyph shape={7,{{11,{{6.9,1.6},{5.4,0.1},{2.6,-0.1},{0.5,1.7},{1.1,3.9},{3.6,5},{6.1,6.3},{6.6,8.3},{4.7,10},{2,10},{-0.2,8.3}}}}}; return shape; }
    case 'Q': { static constexpr Glyph shape={10.2,{{11,{{5.4,-0.2},{2.3,0.4},{0.3,2.8},{0,6},{1.5,9},{4.4,10.2},{7.4,9},{9.1,6.2},{9,3},{7.1,0.6},{4.2,-0.1}}},{2,{{5.4,6.9},{9.8,10.9}}}}}; return shape; }
    case 'U': { static constexpr Glyph shape={8.4,{{9,{{0.1,-0.2},{0,4.2},{0.5,7.6},{1.9,9.6},{4.1,10.2},{6.3,9.6},{7.8,7.5},{8.2,4},{8.3,-0.4}}}}}; return shape; }
    case 'a': { static constexpr Glyph shape={8.8,{{3,{{-0.2,10.2},{4.3,-0.4},{8.9,10}}},{2,{{1.7,6.8},{7.2,6.5}}}}}; return shape; }
    case 'K': { static constexpr Glyph shape={7.4,{{2,{{0.4,-0.3},{0.2,10.2}}},{2,{{7,-0.2},{0.6,5.6}}},{2,{{2.5,4.2},{7.6,10.2}}}}}; return shape; }
    case 'T': { static constexpr Glyph shape={8,{{2,{{-0.2,0.3},{8.3,-0.1}}},{2,{{4.2,0.2},{3.9,10.3}}}}}; return shape; }
    case 'H': { static constexpr Glyph shape={8.2,{{2,{{0.3,-0.3},{0.1,10.2}}},{2,{{8,-0.2},{8.1,10}}},{2,{{0.2,5.2},{8,4.8}}}}}; return shape; }
    case 'P': { static constexpr Glyph shape={7,{{2,{{0.4,10.3},{0.2,0}}},{6,{{0.1,0.2},{4.4,-0.1},{6.6,1.2},{6.8,3.4},{5.2,5.2},{0.4,5.8}}}}}; return shape; }
    default: { static constexpr Glyph shape={}; return shape; }
    }
}
double noise(double seed) {
    const double v=std::sin(seed*127.1+3.7)*43758.5453;
    return (v-std::floor(v))*2-1;
}
void letter(Pen pen,char ch,int i,double left,double y,double scale,double boil) {
    constexpr XY offsets[]={{-7,.7},{4,-.8},{-3,.5},{6,-.3},{9,-.9}};
    const auto offset=offsets[i%5];
    const double angle=(offset.x+1.6*noise(i+boil))*pi/180,c=std::cos(angle),s=std::sin(angle);
    const auto& shape=glyph(ch);
    for(int j=0;j<3;++j) {
        const auto& path=shape.strokes[j];
        if(!path.count) break;
        XY points[11];
        for(int k=0;k<path.count;++k) {
            double seed=i*40+j*9+k+boil;
            double dx=(path.points[k].x-shape.width/2+noise(seed)*.32)*scale;
            double dy=(path.points[k].y-5+noise(seed+.5)*.32)*scale;
            points[k]={left+shape.width/2*scale+dx*c-dy*s,y+offset.y*scale+dx*s+dy*c};
        }
        pen.begin(); pen.move(points[0].x,points[0].y);
        for(int k=1;k<path.count;++k) {
            auto a=points[k-1],b=points[k];
            if(ch=='O') {
                if(k+1==path.count) pen.line(b.x,b.y);
                else pen.quad(b.x,b.y,(b.x+points[k+1].x)/2,(b.y+points[k+1].y)/2);
            } else {
                double bend=.045*noise(i*7+j*3+k);
                pen.quad((a.x+b.x)/2-(b.y-a.y)*bend,(a.y+b.y)/2+(b.x-a.x)*bend,b.x,b.y);
            }
        }
        pen.stroke(ink,(2.45+.35*noise(i*3+j))*scale);
    }
}
void cloud(Pen pen,double x,double y,double rx,double ry,double scale,double seed,double wave,double overlap,double width) {
    const bool large=rx>9*scale;
    const int count=large?64:24;
    auto sample=[&](double a) {
        double r=1+wave*(std::sin(2*a+seed)*.5+std::sin(3*a+seed*1.7)*.35+std::sin(5*a+seed*2.3)*.18);
        auto power=[&](double v) { return large?std::copysign(std::pow(std::abs(v),.86),v):v; };
        return XY{x+power(std::cos(a))*rx*r,y+power(std::sin(a))*ry*r};
    };
    pen.begin();
    for(int i=0;i<count;++i) {
        auto p=sample(-2.2+double(i)/count*tau);
        if(i) pen.line(p.x,p.y); else pen.move(p.x,p.y);
    }
    pen.close(); pen.fill(0xffffff);
    if(!large) pen.stroke(0xffffff,width+3*scale);
    // The taper extends past the seam. Trace its two edges in opposite order.
    XY path[65],other[65];
    for(int i=0;i<=count;++i) {
        double t=double(i)/count;
        XY p=sample(-2.2+t*(tau+overlap));
        double r=1+wave*1.5*(smooth(t,.8,1)-smooth(1-t,.86,1)*.5);
        path[i]={x+(p.x-x)*r,y+(p.y-y)*r};
    }
    auto radius=[&](double t) {
        return width*(.8+.3*std::sin(t*9+seed)*std::sin(t*4+1))*(.45+.55*smooth(std::min(t,1-t),0,.09))/2;
    };
    pen.begin();
    for(int i=0;i<=count;++i) {
        auto a=path[std::max(0,i-1)],b=path[std::min(count,i+1)];
        double length=std::hypot(b.x-a.x,b.y-a.y),r=radius(double(i)/count);
        if(!length) length=1;
        double dx=-(b.y-a.y)/length*r,dy=(b.x-a.x)/length*r;
        if(i) pen.line(path[i].x+dx,path[i].y+dy); else pen.move(path[i].x+dx,path[i].y+dy);
        other[i]={path[i].x-dx,path[i].y-dy};
    }
    for(int i=count;i>=0;--i) pen.line(other[i].x,other[i].y);
    pen.close(); pen.fill(ink);
    for(int i:{0,count}) {
        pen.begin();
        plutovg_canvas_arc(pen.canvas,float(path[i].x),float(path[i].y),float(radius(double(i)/count)),0,float(tau),false);
        pen.fill(ink);
    }
}
} // namespace

void Geometry::bubble(plutovg_canvas* canvas,const View& view,double alpha) const {
    double loud=std::clamp(frame[motion::Loud],0.,1.),amount=std::clamp(frame[motion::Meow],0.,1.);
    double boil=frame[motion::Boil]*31,scale=Range{.72,1}.at(loud)*Range{.35,1}.at(amount);
    std::string_view word=pet.kind==SmallPet::Rabbit?"THUMP!":pet.kind==SmallPet::Hamster?"SQUEAK!":
        dog.breed==Dog::Pug?"ARF!":dog.breed!=Dog::Other?"WOOF!":"MEOW!";
    if(loud<=.5) word.remove_suffix(1);
    auto key=[&](char ch) { return ch=='A' && alphabet==Rodent?'a':ch; };
    double width=-3.1;
    for(char ch:word) width=width+glyph(key(ch)).width+3.1;
    double rx=(width/2+10.5)*scale,ry=13.6*scale;
    const auto head=paint::project(skeleton.head);
    double direction=std::clamp(skeleton.headAxes.z.x/anatomy.head*1.5,-1.,1.);
    // In a small viewport the bounds may cross; the low test has priority.
    auto bound=[](double x,double low,double high) { return x<low?low:x>high?high:x; };
    double x=bound(head.x+direction*24,-view.x/view.scale+rx+5,(view.width-view.x)/view.scale-rx-5);
    double y=bound(head.y-53.5-4*loud-(pet.kind==SmallPet::Rabbit?18:0),
                   -view.y/view.scale+ry+4.5,(view.height-view.y)/view.scale);
    Pen pen{canvas};
    pen.alpha(alpha*smooth(amount,.05,.4)); pen.round();
    double aim=head.x+direction*5,anchor=x+std::clamp((aim-x)*.55,-rx*.62,rx*.62);
    double dy=ry*std::sqrt(1-std::pow((anchor-x)/rx,2))+1.2*scale,dx=std::clamp(aim-anchor,-8.,8.)*scale;
    cloud(pen,anchor+dx*.35,y+dy+4.6*scale,3.9*scale,3*scale,scale,1.3+boil,.1,.4,1.7*scale);
    cloud(pen,anchor+dx,y+dy+11.2*scale,2.2*scale,1.8*scale,scale,4.1+boil,.1,.4,1.4*scale);
    cloud(pen,x,y,rx,ry,scale,.6+boil*.4,.045,.3,3*scale);
    double left=x-width/2*scale;
    int i=0;
    for(char ch:word) {
        letter(pen,key(ch),i++,left,y,scale,boil);
        left+=(glyph(key(ch)).width+3.1)*scale;
    }
}
} // namespace cat
