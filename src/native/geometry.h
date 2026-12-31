#pragma once
#include "dog.h"
#include "motion.h"
#include "small_pet.h"
#include <vector>
#include <array>
#include <cstdint>
#include <cstddef>

struct plutovg_canvas;
namespace cat {
namespace workshop { struct RigStyle; }
using Path=std::vector<double>;
using Paths=std::vector<Path>;
struct Part { int part,a,b,rim; };
struct GridBox { int x0,y0,x1,y1; };
// Dimensions and colors are immutable per coat. Animated channels come
// from the same native frame that supplied the skeleton.
enum FaceChannel {
    EyeAz, EyeEl, EyeRadius, EyeWidth, SpinEl, SpinRadius, SpokeLength, SpokeWidth,
    EyeColor, LidColor, PupilColor, MouthColor, NoseColor, Muzzle, SpinFrom, SpinTo=SpinFrom+3
};
// Per-canvas working set shared by live frames and gallery previews.
struct Geometry {
    static constexpr int l=48, zA=0,rq=5,nA=6,vA=7,WA=8,XA=7,Sq=30;
    static constexpr int maxSamples=150;
    static constexpr std::size_t faceSize=20;
    Geometry();
    motion::Frame frame{};
    struct View { double x,y,scale,dpi,width,height; bool debug; };
    struct Ear { Vec3 tip,base; } ears[2];
    void solve(SmallPet::Kind species,Dog::Breed breed);
    void paint(plutovg_canvas* canvas,int coat,const View& view,const workshop::RigStyle* custom);
    void effects(plutovg_canvas* canvas,bool front,const View& view);
    void bones(plutovg_canvas* canvas,double scale) const;
    void bubble(plutovg_canvas* canvas,const View& view,double alpha) const;
    // The first dog or hamster drawn supplies the shared letter A in this scene.
    enum Alphabet { Unset,Canine,Rodent } alphabet=Unset;
    void samples(bool hi);
    void project(double scale);
    Pose pose{};
    Anatomy anatomy{};
    Skeleton skeleton{};
    SmallPet pet{};
    Dog dog{};
    void paintSmallPet(plutovg_canvas* canvas,int fur,int light,int pink) const;
    using Values=std::array<double,maxSamples>;
    Values kA,PA,Uq,pq,Pq,wq,Bq,xy,xq,lV,RV,eV,MV,M,depthVar,hA,d,DA,n,Y,s;
    std::array<double,l> q,V;
    std::array<double,maxSamples*l> r,g,C,w;
    std::array<uint8_t,maxSamples> t;
    int Z=0;
    std::vector<Part> IA;
    struct ShadowPiece { int a,b; double center; };
    std::vector<ShadowPiece> shadowPieces;
    std::vector<float> grid;
    std::vector<int32_t> edges;
    static constexpr double B=0.374606593415912, VA=0.9271838545667874;
    int FA=0,pA=0;
    double mq=0,qV=0,uq=1;
    float *j[9],*xA,*eA,*yA;
    int32_t* tq;
    struct EdgeSpan { int first,last; };
    std::vector<EdgeSpan> edgeRows;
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
    void paintDog(plutovg_canvas* canvas,DogColors colors) const;
    void face(plutovg_canvas* canvas,const double* data,double scale) const;
    void stripes(plutovg_canvas* canvas,bool hi,double spinner) const;
    void rim(plutovg_canvas* canvas,double scale);
    double hq(double x,double y,int mask,double cutoff=1e9) const;
    void shadow(plutovg_canvas* canvas,double alpha,double scale,double x,double z,bool hi);
    void vq(int step);
};
} // namespace cat
