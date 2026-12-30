#include "win_tray.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
using namespace cat::tray;

struct Surface {
    HDC dc=CreateCompatibleDC(nullptr);
    HBITMAP bitmap{};
    HGDIOBJ original{};
    DWORD* pixels{};
    int width,height;
    Surface(int w,int h):width(w),height(h) {
        BITMAPINFO info{};
        info.bmiHeader={sizeof(BITMAPINFOHEADER),w,-h,1,32,BI_RGB};
        bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,reinterpret_cast<void**>(&pixels),nullptr,0);
        original=SelectObject(dc,bitmap);
    }
    ~Surface() {
        SelectObject(dc,original);
        DeleteObject(bitmap);
        DeleteDC(dc);
    }
    bool solid(int x1,int y1,int x2,int y2,DWORD color) const {
        for(int y=y1;y<y2;++y)
            for(int x=x1;x<x2;++x)
                if((pixels[y*width+x]&0xffffff)!=color) return false;
        return true;
    }
    bool save(const std::filesystem::path& path) {
        const DWORD offset=sizeof(BITMAPFILEHEADER)+sizeof(BITMAPINFOHEADER);
        const DWORD bytes=width*height*4;
        BITMAPFILEHEADER file{0x4d42,offset+bytes,0,0,offset};
        BITMAPINFOHEADER info{sizeof(BITMAPINFOHEADER),width,-height,1,32,BI_RGB};
        std::ofstream out(path,std::ios::binary);
        out.write(reinterpret_cast<char*>(&file),sizeof(file));
        out.write(reinterpret_cast<char*>(&info),sizeof(info));
        out.write(reinterpret_cast<char*>(pixels),bytes);
        return out.good();
    }
};

bool checkSpacing(const Surface& surface,const Panel& panel,float zoom,bool dark,bool paused) {
    auto px=[zoom](int n){ return int(std::nearbyint(n*zoom)); };
    const DWORD bg=dark?0x282826:0xfdfdfb;
    for(int i:{2,3,4}) {
        const RECT& r=panel.bounds[i];
        // Check ink on each side, and a clear strip between hint and chevron.
        if(surface.solid(r.right-px(110),r.top,r.right-px(32),r.bottom,bg) ||
           surface.solid(r.right-px(21),r.top,r.right-px(13),r.bottom,bg) ||
           !surface.solid(r.right-px(31),r.top,r.right-px(21),r.bottom,bg)) return false;
        if(panel.hit({r.right-1,r.bottom-1})!=i || panel.hit({r.right,r.top})!=-1) return false;
    }
    const RECT& header=panel.bounds.front();
    const int x=header.right,y=(header.top+header.bottom)/2;
    const DWORD pill=paused?(dark?0x494946:0xe6e6e2):(dark?0x263e34:0xe7f5ec);
    return !surface.solid(x-px(56),y-px(7),x-px(17),y+px(7),pill) &&
           surface.solid(x-px(17),y-px(6),x-px(13),y+px(6),pill) &&
           surface.solid(x-px(7),header.top,surface.width,header.bottom,bg);
}

int main(int argc,char** argv) {
    cat::Settings settings;
    settings.sound=false;
    settings.cursor=0;
    Menu menu(settings,false,true,false,1,1080);
    menu.populate(Coat,settings);
    for(auto* panel:{&menu.root,&menu.child}) {
        const bool root=panel==&menu.root;
        if(panel->width!=(root?278:204) || panel->height!=(root?502:266)) return 1;
        Surface surface(panel->width,panel->height);
        if(!surface.bitmap || !menu.paint(surface.dc,*panel)) return 2;
        GdiFlush();
        if(!root) {
            for(const auto& r:panel->bounds)
                if(surface.solid(r.left+9,r.top,r.left+35,r.bottom,0xfdfdfb)) return 7;
        }
        if(argc==2 && !surface.save(std::filesystem::path(argv[1])/(root?"native-menu.bmp":"native-pets.bmp"))) return 3;
    }
    // A short work area should constrain only the panels that need it.
    Menu compact(settings,false,false,false,2,768);
    if(compact.root.height>768 || compact.root.zoom>=2) return 8;
    for(int id:{Coat,Scale,Cursor,Action,View}) {
        compact.populate(id,settings);
        const auto& child=compact.child;
        if(child.rows.empty() || child.height>768 || (id!=Action && child.zoom!=2)) return 9;
        for(const auto& row:child.rows) if(row.group() || !row.id) return 10;
    }
    settings.coat=1;
    settings.scale=200;
    settings.cursor=1;
    for(int percent:{100,125,150,175,200}) for(bool dark:{false,true}) for(bool paused:{false,true}) {
        float z=percent/100.f;
        Menu variant(settings,paused,true,dark,z,2160);
        Surface result(variant.root.width,variant.root.height);
        if(!result.bitmap || !variant.paint(result.dc,variant.root)) return 4;
        GdiFlush();
        const auto name="native-"+std::to_string(percent)+"-"+std::to_string(dark)+"-"+std::to_string(paused);
        if(argc==2 && !result.save(std::filesystem::path(argv[1])/(name+".bmp"))) return 5;
        if(!checkSpacing(result,variant.root,z,dark,paused)) {
            std::fprintf(stderr,"Tray layout failed for %s\n",name.c_str());
            return 6;
        }
    }
    return 0;
}
