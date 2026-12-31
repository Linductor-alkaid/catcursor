// Integration order and constants from the original Cat Cursor scene.
#include "yarn.h"
#include "geometry.h"
#include <algorithm>
#include <cmath>

namespace cat {
namespace {
constexpr double se=Geometry::B, ce=Geometry::VA;
using std::hypot;
using std::sin;
using std::cos;
using std::max;
using std::min;
}
double Yarn::centerY() const { return z*se-(y+radius)*ce; }
void Yarn::layout(double width,double height,double scale,bool fresh) {
    radius=17*scale;
    const double k=radius+8;
    left=k; right=width-k-radius*.4;
    top=k*1.2/se; bottom=(height-radius*.6)/se;
    if(fresh) {
        // Recall resets velocity and string, but not the ball's orientation.
        vx=vz=vy=y=0;
        x=width*(width<560?.8:.74); z=height*(width<560?.88:.78)/se;
        for(int i=0;i<segments;++i)
            thread[i]={x+radius*.2+i*radius*.2,z+radius*.5+sin(i*.62)*radius*.42};
    }
    // Small windows can have inverted bounds, so don't use std::clamp here.
    x=max(left,min(right,x)); z=max(top,min(bottom,z));
}
void Yarn::translate(double dx,double dy,bool bounce) {
    x+=dx; z+=dy/se;
    for(auto& p:thread) { p.x+=dx; p.z+=dy/se; }
    if(bounce && dx*vx<0) vx*=-.72;
    if(bounce && dy*vz<0) vz*=-.72;
}
bool Yarn::nearPointer(double px,double py,bool aim) const {
    double distance=hypot(px-x,py-centerY());
    if(aim) return distance<radius+34;
    if((hypot(vx,vz)>25 && distance<radius+130) || distance<radius+14) return true;
    for(auto p:thread) if(hypot(px-p.x,py-p.z*se)<12) return true;
    return false;
}
void Yarn::release(bool stop) {
    if(stop) { vx=vz=0; return; }
    double speed=hypot(vx,vz), factor=speed<60?0:min(1.,1100/speed);
    vx*=factor; vz*=factor;
}
void Yarn::roll(double dx,double dz) {
    const double distance=hypot(dx,dz);
    if(distance<1e-4) return;
    double a=dz/distance,b=-dx/distance,c=cos(distance/radius),s=sin(distance/radius),v=1-c;
    double r[]={v*a*a+c,-s*b,v*a*b,s*b,c,-s*a,v*a*b,s*a,v*b*b+c};
    const auto old=m;
    for(int i=0;i<9;i+=3) for(int j=0;j<3;++j)
        m[i+j]=r[i]*old[j]+r[i+1]*old[3+j]+r[i+2]*old[6+j];
}
void Yarn::push(double dx,double dz,double lift) {
    vx+=dx; vz+=dz; vy=max(vy,lift);
    double speed=hypot(vx,vz);
    if(speed>1500) { vx*=1500/speed; vz*=1500/speed; }
}
void Yarn::hit(double px,double py,double scale,double yaw,int side) {
    double dx=x-px,dz=z-py/se,d=hypot(dx,dz);
    if(d>radius+26*scale && hypot(dx,centerY()-py)>radius) return;
    double angle=yaw+side*.22, weight=d>4?.45/d:0;
    double a=sin(angle)+dx*weight,b=cos(angle)+dz*weight,len=hypot(a,b);
    if(!len) len=1;
    double speed=(760+160*scale)*(side?1:1.4);
    vx*=.2; vz*=.2;
    push(a/len*speed,b/len*speed,210);
}
void Yarn::collide(double dt,Pet p) {
    double depth=p.y/se, ux=contact?(p.x-previous.x)/dt:0,uz=contact?(depth-previous.z)/dt:0;
    previous={p.x,depth}; contact=true;
    if(y>radius*1.5) return;
    double dx=x-(p.x+sin(p.yaw)*6*p.scale), dz=z-(depth+cos(p.yaw)*6*p.scale);
    double len=hypot(dx,dz),limit=13*p.scale+radius;
    if(!len) len=1;
    if(len>=limit) return;
    double a=dx/len,b=dz/len,speed=(ux-vx)*a+(uz-vz)*b;
    x+=a*(limit-len); z+=b*(limit-len);
    if(speed>0) push(a*speed*1.12,b*speed*1.12,speed>500?90:0);
}
void Yarn::carry(double dt,Pet p,Grip grip,double held,double hotX,double hotY) {
    hotY+=radius*ce;
    double t=max(1-std::exp(-dt/.035),min(1.,held/.3));
    double gx=grip.active?grip.x+sin(p.yaw)*radius*.85:0;
    double gy=grip.active?grip.y+cos(p.yaw)*radius*.85*se:0;
    double nextX=x+(hotX+(gx-hotX)*grip.amount-x)*t;
    double nextZ=z+((hotY+(gy-hotY)*grip.amount)/se-z)*t;
    double dx=nextX-x,dz=nextZ-z,u=1-std::exp(-dt/.06),k=1/max(dt,.004);
    x=nextX; z=nextZ; y=vy=0;
    roll(dx,dz);
    vx+=(dx*k-vx)*u; vz+=(dz*k-vz)*u;
}
void Yarn::step(double dt,Pet p,Grip grip,double held,double hotX,double hotY,bool aiming) {
    bool carried=held>=0;
    if(carried || aiming) contact=false;
    if(carried) carry(dt,p,grip,held,hotX,hotY);
    else if(!aiming) collide(dt,p);
    foreground=((carried || foreground) && grip.active) ||
               (foreground && hypot(x-p.x,z-p.y/se)<30*p.scale+radius);
    if(!carried) {
        double speed=hypot(vx,vz),ease=1-std::exp(-dt/.09);
        auto constrain=[&](double& pos,double& v,double lo,double hi) {
            double d=pos<lo?lo-pos:pos>hi?hi-pos:0;
            if(d) { pos+=std::abs(d)<.5?d:d*ease; v=0; }
        };
        constrain(x,vx,left,right); constrain(z,vz,top,bottom);
        if(speed>0) {
            double decay=max(0.,speed*std::exp(-1.05*dt)-46*dt)/speed;
            vx*=decay; vz*=decay;
            x+=vx*dt; z+=vz*dt; roll(vx*dt,vz*dt);
            if(x<left && vx<0) { x=left; vx=-vx*.72; }
            if(x>right && vx>0) { x=right; vx=-vx*.72; }
            if(z<top && vz<0) { z=top; vz=-vz*.72; }
            if(z>bottom && vz>0) { z=bottom; vz=-vz*.72; }
        }
    }
    if(y>0 || vy>0) {
        vy-=1500*dt; y+=vy*dt;
        if(y<=0) { y=0; vy=vy < -90?-vy*.42:0; }
    }
    Point anchor{x,z};
    double limit=radius*.55;
    for(int i=0;i<segments;++i) {
        auto& tip=thread[i];
        double dx=tip.x-anchor.x,dz=tip.z-anchor.z,d=hypot(dx,dz);
        if(!d) d=1;
        if(d>limit) {
            double a=dx/d,b=dz/d,bend=min(d-limit,limit)*.5*sin(i*.75);
            tip={anchor.x+a*limit-b*bend,anchor.z+b*limit+a*bend};
        }
        anchor=tip; limit=radius*.24;
    }
}
void Yarn::publish(double* out,double dpi,bool enabled,bool demo,bool hasPet,double petY) const {
    out[5]=x*dpi; out[6]=centerY()*dpi; out[7]=radius*dpi;
    out[8]=foreground || !hasPet || z*se<=petY;
    out[9]=segments;
    out[13]=enabled && (hypot(vx,vz)>.01 || y>0 || vy!=0 || demo);
    out[14]=z*se*dpi-radius*ce*dpi; out[15]=y*dpi;
    for(int i=0;i<segments;++i) { out[17+2*i]=thread[i].x*dpi; out[18+2*i]=thread[i].z*se*dpi; }
}
} // namespace cat
