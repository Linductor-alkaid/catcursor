#pragma once
#include <vector>
#include <array>
#include <cstdint>

struct plutovg_canvas;
namespace cat {
using Path=std::vector<double>;
using Paths=std::vector<Path>;
struct Part { int part,a,b,rim; };
struct GridBox { int x0,y0,x1,y1; };
// Native kernels for the archived rig. Member names mirror typed arrays and
// constants of the same name in rig.js for numerical comparison.
struct Geometry {
    double *kA,*PA,*Uq,*pq,*Pq,*wq,*Bq,*$q,*xq,*RA,*rV,*lV,*RV,*eV,*MV,*M,*depthVar;
    double *hA,*d,*DA,*n,*Y,*s,*q,*V,*r,*g,*C,*w;
    uint8_t* t;
    int Z=0;
    std::vector<Part> IA;
    static constexpr int l=48, zA=0,rq=5,nA=6,vA=7,WA=8,XA=7,Sq=30;
    static constexpr double B=0.374606593415912, VA=0.9271838545667874;
    int FA=0,pA=0;
    double mq=0,qV=0,uq=1;
    float *j[9],*xA,*eA,*yA;
    int32_t* tq;
    double tipLX,tipLY,tipRX,tipRY;
    // Reused by rim() on every live frame. Keeping these buffers on the
    // geometry object removes four heap allocations from the hot path while
    // preserving the exact rasterization order and values.
    std::vector<float> rimOpacity, rimNx, rimNy, rimScratch;
    void field(int step, double rootY, double up, double pelvisY, double roll, int chestAt, double earMelt);
    void bA(float* dest,int first,int last,int step,double smooth,double shrink=0);
    void Xq(float* dest,int passes,GridBox box);
    GridBox Zq(int part) const;
    Paths zq(const float* src,double level,int passes,GridBox box);
    void rim(plutovg_canvas* canvas,double scale);
    double hq(double x,double y,int mask,double cutoff=1e9) const;
    void shadow(plutovg_canvas* canvas,double alpha,double scale,double x,double z,bool hi);
    void vq(int step);
};
} // namespace cat
