#pragma once
#include "pose.h"
#include <algorithm>
#include <cmath>

namespace cat::rigMath {
inline constexpr Vec3 vertical{0,1,0}, down{0,-1,0};
inline Vec3 add(Vec3 a, Vec3 b, double k=1) { return {a.x+b.x*k,a.y+b.y*k,a.z+b.z*k}; }
inline Vec3 sub(Vec3 a, Vec3 b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
inline Vec3 mul(Vec3 v, double k) { return {v.x*k,v.y*k,v.z*k}; }
inline double dot(Vec3 a, Vec3 b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline Vec3 cross(Vec3 a, Vec3 b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
// Preserve the original reduction: left to right, not the C++ three-argument overload.
inline double norm(Vec3 a) { return std::hypot(std::hypot(a.x,a.y),a.z); }
inline Vec3 unit(Vec3 a, Vec3 fallback={0,0,1}) {
    const double n=norm(a);
    return n>1e-6 ? Vec3{a.x/n,a.y/n,a.z/n} : fallback;
}
inline Vec3 mix(Vec3 a, Vec3 b, double t) { return add(a,sub(b,a),t); }
inline double smooth(double x, double low, double high) {
    double t=std::clamp((x-low)/(high-low),0.,1.);
    return t*t*(3-2*t);
}
inline Vec3 bezier(Vec3 a,Vec3 b,Vec3 c,double t) {
    double u=1-t, x=u*u,y=2*u*t,z=t*t;
    return {a.x*x+b.x*y+c.x*z,a.y*x+b.y*y+c.y*z,a.z*x+b.z*y+c.z*z};
}
inline double thickness(double a,double b,double c,double t) {
    return (1-t)*(1-t)*a+2*t*(1-t)*b+t*t*c;
}
// The silhouette and the tabby markings must follow the very same curves.
struct BodyCurve {
    Vec3 start, control, end;
    double startRadius, controlRadius, endRadius;
    Vec3 at(double u) const { return bezier(start,control,end,u); }
    double radius(double u) const { return thickness(startRadius,controlRadius,endRadius,u); }
    Vec3 tangent(double u) const {
        u=std::clamp(u,0.,1.);
        return unit(sub(at(std::min(1.,u+.05)),at(std::max(0.,u-.05))));
    }
};
inline BodyCurve torsoCurve(const Skeleton& sk,const Anatomy& body) {
    double factor=std::clamp(std::pow(28/std::max(sk.length,8.),.25),.93,1.13);
    return {sk.pelvis,sk.mid,sk.chest,body.pelvis.at(sk.up)*factor,
            body.mid.at(sk.up)*factor,body.chest.at(sk.up)*factor};
}
inline BodyCurve legCurve(const Skeleton& sk,const Anatomy& body,int i) {
    const auto& leg=sk.legs[i];
    Vec3 upper=mix(leg.hip,i<2?sk.chest:sk.pelvis,.22);
    Vec3 bend{leg.knee.x*1.7-(leg.hip.x+leg.paw.x)*.35,
              leg.knee.y*1.7-(leg.hip.y+leg.paw.y)*.35,
              leg.knee.z*1.7-(leg.hip.z+leg.paw.z)*.35};
    return {upper,bend,leg.paw,i<2?body.front.a:body.backUpper.at(sk.up),
            i<2?body.front.b:body.backLower.at(sk.up),body.paw};
}
} // namespace cat::rigMath
