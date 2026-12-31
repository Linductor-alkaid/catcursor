// Coat dimensions, palettes and paint order adapted from the Cat Cursor rig.
#include "paint.h"
#include "engine.h"
#include "workshop.h"
#include <iterator>
#include <stdexcept>

namespace cat {
namespace {
struct Coat {
    const Anatomy& anatomy;
    SmallPet::Kind pet;
    Dog::Breed dog;
    int fur,rim,stripe,light,pink,tongue;
    double face[Geometry::faceSize];
};
constexpr Anatomy catBody{
    {26,20,21.5},{4.5,7,5.2},0.8,0.85,10.5,10.5,11.5,11,52,{4.5,1.7},
    {14.8,19},{14.4,19},{14.6,16.4},{10.6,12.6},{7.4,6.4},{8.6,12},{7.2,9.5},5.1,2,false};
constexpr Anatomy dogBody{
    {25.2,21.3,21},{4.5,7,5.2},0.88,0.85,10.5,10.5,11.5,11,36,{5.3,3.3},
    {14.2,18.4},{13.6,18.4},{15.6,17.4},{11.6,13.4},{7.4,6.4},{8.6,12},{7.2,9.5},5.1,3,true};
constexpr Anatomy pugBody{
    {27,20.8,19.6},{4.5,7,5.2},0.95,0.85,10.5,10.5,11.5,11,45,{5.5,5},
    {14,19},{14.8,19.4},{17,18.8},{13.6,15.4},{7.4,6.4},{8.6,12},{7.2,9.5},5.1,3,true};
constexpr Anatomy dachshundBody{
    {22.2,19.4,21.6},{4.5,7,5.2},0.8,0.85,10.5,10.5,11.5,11,40,{4.2,1.9},
    {12,16.4},{11.6,16.4},{13.4,15.6},{10,12},{7.4,6.4},{8.6,12},{7.2,9.5},5.1,3,true};
constexpr Anatomy hamsterBody{
    {24.5,20.5,21},{4.2,6.4,4.8},0.92,1,10,10,9,8.5,11.5,{3,2.6},
    {20,20.5},{19,19},{16.5,17},{16,17.5},{6.4,5.4},{8,10},{6.6,8},4.5,3,true};
constexpr Anatomy rabbitBody{
    {22.5,20.5,21.5},{4.3,6.8,4.9},0.84,1,10.5,10.5,11,10,13,{5.6,6},
    {18.5,19.5},{19.5,18},{13.8,14.5},{11.5,13},{6.6,5.4},{10.5,13},{8.5,10.5},4.6,3,true};

// In engine.h coat order. Face channels follow the layout in geometry.h.
constexpr Coat palette[]={
    {catBody,SmallPet::Other,Dog::Other,0x050505,0x414141,-1,-1,-1,-1,
     {0.485,0.12,5.6,1.5,0.99,7.4,5.4,3.5,0xeab73c,0xeab73c,-1,0xa32a38,-1,1,255,255,255,62,62,62}},
    {catBody,SmallPet::Other,Dog::Other,0xee8e35,0xb4520f,0xc55f14,-1,-1,-1,
     {0.485,0.12,5.6,1.5,0.99,7.4,5.4,3.5,0xfff3d6,0x4a1f06,0x1d0d04,0x6b1420,-1,1,255,255,255,190,92,20}},
    {dogBody,SmallPet::Other,Dog::Brown,0x93603c,0x56331e,-1,0xefcb99,-1,0xf08c91,
     {0.44,0.24,5.3,1.5,1.14,7,5.4,3.5,0xffe9c6,0x2b1509,0x1d0d04,0x701b27,0x17100d,0,255,255,255,84,48,25}},
    {pugBody,SmallPet::Other,Dog::Pug,0xd8c2a0,0x46362f,-1,0x46362f,-1,0xf08c91,
     {0.55,0.17,5.8,1.5,1.12,7,5.4,3.5,0xffe9c6,0x2b1509,0x1d0d04,0xb4384a,0x120c0b,0,255,255,255,128,102,68}},
    {dachshundBody,SmallPet::Other,Dog::Dachshund,0x2d221e,0x584336,-1,0xcb8742,-1,0xf08c91,
     {0.44,0.26,4.9,1.5,1.14,6.6,5.4,3.5,0xffe9c6,0xf0cb98,0x1d0d04,0x701b27,0x17100d,0,255,255,255,90,76,70}},
    {hamsterBody,SmallPet::Hamster,Dog::Other,0xedbb72,0xd99f52,-1,0xfff3dc,0xf2a79b,-1,
     {0.45,0.16,5.7,1.5,0.92,6.6,4.8,3.1,0xfff6e2,0x5a3512,0x1d0d04,0x7a1e2a,0xd9695f,2,255,255,255,176,112,42}},
    {rabbitBody,SmallPet::Rabbit,Dog::Other,0x98a2af,0x78828f,-1,0xedeff2,0xf0a9ac,-1,
     {0.52,0.12,5.5,1.5,0.86,6.4,4.7,3,0xffffff,0x2e343c,0x14171b,0x7a1e2a,0xe07c86,3,255,255,255,92,101,112}},
};
static_assert(std::size(palette)==std::size(coats));
} // namespace

void Geometry::paint(plutovg_canvas* canvas,int coat,const View& view,const workshop::RigStyle* custom) {
    if(coat<0 || size_t(coat)>=std::size(palette)) throw std::invalid_argument("Invalid coat");
    auto style=palette[coat];
    anatomy=style.anatomy;
    if(custom) {
        if(custom->fur>=0) style.fur=custom->fur;
        if(custom->rim>=0) style.rim=custom->rim;
        if(custom->accent>=0) {
            if(coat<2) style.stripe=custom->accent;
            else style.light=custom->accent;
        }
        if(custom->eyes>=0) style.face[EyeColor]=custom->eyes;
        // Modify the local anatomy before solving contacts and projecting
        // markings, so the debugger, silhouette and shadows agree.
        auto scale=[](Range& r,double factor) { r.a*=factor; r.b*=factor; };
        anatomy.head*=custom->head;
        scale(anatomy.pelvis,custom->body);
        scale(anatomy.mid,custom->body);
        scale(anatomy.chest,custom->body);
        anatomy.paw*=custom->paws;
        anatomy.foot.x*=custom->paws;
        anatomy.foot.y*=custom->paws;
        anatomy.foot.z*=custom->paws;
        anatomy.tailLength*=custom->tailLength;
        scale(anatomy.tailRadius,custom->tailWidth);
    }
    solve(style.pet,style.dog);
    if(alphabet==Unset) {
        if(style.dog!=Dog::Other) alphabet=Canine;
        else if(style.pet==SmallPet::Hamster) alphabet=Rodent;
    }
    const double scale=view.scale*view.dpi;
    const bool hi=scale>3;
    samples(false);
    plutovg_canvas_save(canvas);
    plutovg_canvas_translate(canvas,float(view.x),float(view.y));
    plutovg_canvas_scale(canvas,float(view.scale),float(view.scale));
    shadow(canvas,frame[motion::Shadow],frame[motion::Scale],pose.root.x,pose.root.z,hi);
    effects(canvas,false,view);
    if(hi) samples(true);
    const auto left=paint::project(ears[0].tip),right=paint::project(ears[1].tip);
    tipLX=left.x; tipLY=left.y; tipRX=right.x; tipRY=right.y;
    project(scale);
    const paint::Pen pen{canvas};
    auto contour=[&](double level,int passes) {
        pen.begin();
        for(const auto& path:zq(xA,level,passes,{0,0,FA-1,pA-1})) {
            const size_t count=path.size();
            if(count<4) continue;
            pen.move((path[count-2]+path[0])*.5,(path[count-1]+path[1])*.5);
            for(size_t i=0;i<count;i+=2) {
                const size_t next=(i+2)%count;
                pen.quad(path[i],path[i+1],(path[i]+path[next])*.5,(path[i+1]+path[next+1])*.5);
            }
            pen.close();
        }
    };
    contour(3.1,6);
    pen.fill(paint::sticker);
    contour(0,1);
    if(style.pet!=SmallPet::Other || style.dog!=Dog::Other || style.stripe>=0) {
        plutovg_canvas_save(canvas);
        // Paint through the same coverage mask used by the markings instead
        // of rasterizing the entire silhouette separately for fill and clip.
        plutovg_canvas_clip_preserve(canvas);
        paint::color(canvas,style.fur);
        plutovg_canvas_paint(canvas);
        if(style.pet!=SmallPet::Other) paintSmallPet(canvas,style.fur,style.light,style.pink);
        else if(style.dog!=Dog::Other)
            paintDog(canvas,{style.fur,style.light,style.rim,int(style.face[MouthColor]),style.tongue,int(style.face[NoseColor]),style.rim});
        else {
            paint::color(canvas,style.stripe);
            stripes(canvas,hi,frame[motion::Spinner]);
        }
        plutovg_canvas_restore(canvas);
    } else pen.fill(style.fur);
    face(canvas,style.face,scale);
    paint::color(canvas,style.rim);
    rim(canvas,scale);
    effects(canvas,true,view);
    if(view.debug) bones(canvas,view.scale);
    plutovg_canvas_restore(canvas);
}
} // namespace cat
