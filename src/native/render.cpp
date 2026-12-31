#include "engine.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <zlib.h>

namespace cat {
namespace {
void clear(Bitmap& b, int side, int x, int y) {
    b.width=b.height=side;
    b.x=x; b.y=y;
    b.pixels.assign(size_t(side)*side*4,0);
    ++b.revision;
}

// Coverage in physical pixels. The output is premultiplied for both Windows
// layered windows and Cairo ARGB32 on little-endian Linux.
void pixel(Bitmap& b,int x,int y,unsigned rgb,float cover) {
    if(x<0 || y<0 || x>=b.width || y>=b.height || cover<=0) return;
    auto p=b.pixels.data()+(y*b.width+x)*4;
    int a=int(std::min(cover,1.f)*255+.5f);
    for(int i=0;i<3;++i) p[i]=uint8_t((((rgb>>(8*i))&255)*a+p[i]*(255-a)+127)/255);
    p[3]=uint8_t(a+(p[3]*(255-a)+127)/255);
}
void circle(Bitmap& b,float x,float y,float radius,unsigned color,float thickness=0) {
    for(int j=int(y-radius-1);j<=y+radius+1;++j)
        for(int i=int(x-radius-1);i<=x+radius+1;++i) {
            float d=std::sqrt((i-x)*(i-x)+(j-y)*(j-y));
            float c=radius+.5f-d;
            if(thickness>0) c=std::min(c,d-radius+thickness+.5f);
            pixel(b,i,j,color,c);
        }
}
void segment(Bitmap& b,Point a, Point end,float radius,unsigned color) {
    float dx=end.x-a.x,dy=end.y-a.y;
    int n=std::max(1,int(std::ceil(std::hypot(dx,dy))));
    for(int i=0;i<=n;++i) circle(b,a.x+dx*i/n,a.y+dy*i/n,radius,color);
}

void volume(Bitmap& b,int percent,float k) {
    int w=std::max(16,int(64*k)), y=int(10*k), r=std::max(2,int(5*k));
    int x=(b.width-w)/2;
    segment(b,{float(x),float(y)},{float(x+w),float(y)},r+1,0xffffff);
    segment(b,{float(x),float(y)},{float(x+w),float(y)},r,0x272626);
    if(percent>0) segment(b,{float(x),float(y)},{x+w*percent*.01f,float(y)},r*.58f,0xf6ba31);
    if(percent<0) for(int sign:{-1,1}) {
        segment(b,{float(x+w/2-r),float(y-sign*r)},{float(x+w/2+r),float(y+sign*r)},k*1.4f,0xee5a63);
    }
}
} // namespace

struct Renderer::Cache {
    Bitmap pet, yarn;
    std::shared_ptr<const workshop::Pack> pack;
    unsigned pose=0, toy=0;
    // A single loop at the current size and heading. Cold frames are drawn
    // normally. Store only compressed pixels, never a screen-sized surface.
    std::array<std::vector<uint8_t>,72> sleep;
    size_t bytes=0;
    bool replay(Bitmap& b,int index) {
        if(index<0) {
            if(bytes) { sleep={}; bytes=0; }
            return false;
        }
        const auto& data=sleep[index];
        if(data.empty()) return false;
        uLongf n=uLongf(b.pixels.size());
        return uncompress(b.pixels.data(),&n,data.data(),uLong(data.size()))==Z_OK && n==b.pixels.size();
    }
    void remember(const Bitmap& b,int index) {
        constexpr size_t budget=4*1024*1024;
        if(index<0 || bytes>=budget || b.width>1024) return;
        uLongf n=compressBound(uLong(b.pixels.size()));
        std::vector<uint8_t> out(n);
        if(compress2(out.data(),&n,b.pixels.data(),uLong(b.pixels.size()),Z_BEST_SPEED)!=Z_OK) return;
        if(bytes+n<=budget) {
            sleep[index].assign(out.begin(),out.begin()+n);
            bytes+=n;
        } else bytes=budget;
    }
};
Renderer::Renderer():cache(std::make_unique<Cache>()) {}
Renderer::~Renderer()=default;

const Bitmap& Renderer::pet(const Engine& e) {
    const auto& s=e.scene;
    auto& b=cache->pet;
    if(b.revision && cache->pose==s.revision && cache->pack==e.settings.pack) return b;
    cache->pack=e.settings.pack;
    const int unit=std::max(1,int(std::ceil(16*s.scale)));
    clear(b,unit*12,-unit*6,-unit*9);
    const int sleep=e.settings.pack ? -1 : s.sleepFrame;
    if(!cache->replay(b,sleep)) {
        e.paint(b,false);
        cache->remember(b,sleep);
    }
    if(s.volume!=-2) volume(b,s.volume,s.scale);
    cache->pose=s.revision;
    return b;
}
const Bitmap& Renderer::yarn(const Engine& e) {
    const auto& s=e.scene;
    auto& b=cache->yarn;
    if(b.revision && cache->toy==s.ballRevision) return b;
    const int half=int(std::ceil(std::max(5*s.radius+s.lift,58*s.scale+s.radius)));
    clear(b,half*2,-half,-half);
    e.paint(b,true);
    cache->toy=s.ballRevision;
    return b;
}
} // namespace cat
