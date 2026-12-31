#include "engine.h"
#include <array>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <fstream>
#include <chrono>
#include <set>
#include <stdexcept>

using namespace cat;
#define CHECK(x) do { if(!(x)) throw std::runtime_error(std::string(#x)+" at line "+std::to_string(__LINE__)); } while(false)

static int ink(const Bitmap& pic) {
    int count=0;
    for(size_t i=0;i<pic.pixels.size();i+=4) {
        auto a=pic.pixels[i+3];
        for(int j=0;j<3;++j) CHECK(pic.pixels[i+j]<=a);
        count+=a>200;
    }
    return count;
}

static void checkPreviewIsolation() {
    Engine e;
    e.settings.coat=6;
    e.settings.sound=false;
    e.bounds({{0,0,1280,800}});
    e.reset({420,300});
    e.move({950,500});
    for(int i=0;i<10;++i) e.tick(1.f/60);
    // A second renderer forces a redraw even though the live revision is unchanged.
    Renderer before,after;
    const auto& a=before.pet(e);
    Bitmap preview;
    e.sample(preview,14,3,0,true,640);
    const auto& b=after.pet(e);
    CHECK(ink(a)>100 && ink(preview)>100);
    CHECK(a.width==b.width && a.height==b.height && a.x==b.x && a.y==b.y && a.pixels==b.pixels);
}

static void checkDesktopBounds() {
    Engine e;
    Renderer r;
    e.settings.sound=false;
    const Area screen{-1920,0,0,1080}, work{-1920,0,0,1020};
    const auto& s=e.scene;
    for(float dpi : {1.f,1.5f,2.f}) {
        e.bounds({work},dpi,screen);
        int previousWidth=0;
        for(int percent : {50,100,200}) {
            e.settings.scale=percent;
            e.reset({-1200,850});
            const Point offset{s.pet.x+1200,s.pet.y-850};
            const int width=r.pet(e).width;
            CHECK(width>previousWidth);
            previousWidth=width;
            // The pet follows into the taskbar. Only the yarn is constrained
            // to the work area of this monitor left of the primary display.
            e.reset({-1200,1060});
            e.recall({-750,1060},false);
            CHECK(s.ball.y<work.bottom && s.ball.x==-750);
            CHECK(std::abs(s.pet.x+1200-offset.x)<.1f);
            CHECK(std::abs(s.pet.y-1060-offset.y)<.1f);
            const auto& b=r.pet(e);
            CHECK(b.width==width && b.height==width && ink(b)>100);
        }
    }

    // Replay the same motion inside the work area and across its lower
    // boundary. The pug's trajectory should differ only by the translation.
    e.settings.coat=3;
    e.settings.scale=50;
    e.settings.yarn=false;
    e.bounds({work},1.5f,screen);
    std::array<Point,20> path{};
    for(float startY : {760.f,990.f}) {
        e.reset({-960,startY});
        const int width=r.pet(e).width;
        for(int i=0;i<int(path.size());++i) {
            e.move({-960,startY+4*i});
            e.tick(1.f/60);
            if(startY==760) path[i]={s.pet.x,s.pet.y-startY};
            else {
                CHECK(std::abs(s.pet.x-path[i].x)<.1f);
                CHECK(std::abs(s.pet.y-startY-path[i].y)<.1f);
                const auto& b=r.pet(e);
                CHECK(b.width==width && ink(b)>100);
            }
        }
    }
    e.reset({-1,1079});
    CHECK(ink(r.pet(e))>100);
}

int main(int argc, char** argv) try {
    checkPreviewIsolation();
    checkDesktopBounds();
    for(const auto* coat:coats) {
        for(auto name:{"badge.png","actions.png"})
            CHECK(std::filesystem::file_size(std::string("assets/")+coat+"/"+name)>1000);
    }
    Engine e;
    Renderer r;
    e.settings.sound=false;
    e.bounds({{-1280,0,0,1080},{0,0,1920,1080}});
    auto& s=e.scene;
    auto wait=[&](int frames) { while(frames-->0) e.tick(1.f/60); };
    auto snapshot=[&](std::string name) {
        const auto& pet=r.pet(e);
        const auto& yarn=r.yarn(e);
        CHECK(ink(pet)>300 && ink(yarn)>200);
        if(argc!=2) return;
        std::ofstream out(std::filesystem::path(argv[1])/(name+".bgra"),std::ios::binary);
        out<<s.pointer.x<<" "<<s.pointer.y<<" "<<s.ballBehind<<" "<<s.yaw<<"\n";
        auto write=[&](const Bitmap& b,Point center) {
            out<<b.width<<" "<<b.height<<" "<<center.x+b.x<<" "<<center.y+b.y<<"\n";
            out.write(reinterpret_cast<const char*>(b.pixels.data()),b.pixels.size());
        };
        write(pet,s.pet);
        write(yarn,s.ball);
        CHECK(out.good());
    };
    e.reset({320,420}); e.recall({0,600},false);
    CHECK(std::abs(s.ball.x)<.01f && s.tail.size()==15);
    CHECK(e.hit(s.tail.back()) && e.hit(s.ball));
    // Original idle stance and projected distance to the paw hotspot.
    CHECK(std::abs(s.pet.x-354.286f)<.01f && std::abs(s.pet.y-407.156f)<.01f);
    auto rev=r.pet(e).revision;
    CHECK(rev && r.pet(e).revision==rev);
    snapshot("idle");
    wait(70); CHECK(s.clip==3);
    wait(70); CHECK(s.clip==5);
    wait(130); CHECK(s.clip==6 && e.delay()>=50);
    snapshot("sleep");
    for(int j=0;j<12;++j) e.tick(.05f);
    CHECK(s.sleepFrame>=0);
    const int phase=s.sleepFrame;
    auto sleepImage=r.pet(e).pixels;
    for(int j=0;j<72;++j) { e.tick(.05f); r.pet(e); }
    CHECK(s.sleepFrame==phase && r.pet(e).pixels==sleepImage);
    e.move({800,400}); wait(1); CHECK(s.clip==7);
    CHECK(s.sleepFrame==-1);
    snapshot("wake");
    wait(60);
    for(int i=0;i<30;++i) { e.move({800.f+10*i,400}); wait(1); }
    CHECK(s.clip==2 && std::abs(s.yaw-1.57f)<.15f);
    snapshot("run");
    for(int b:{0,1,2}) {
        e.button(s.pointer,b,true); e.button(s.pointer,b,false);
        wait(2); CHECK(s.clip==(b==0 ? 8:b==1 ? 10:9)); wait(35);
    }
    e.wheel(-100); wait(2); CHECK(s.clip==15);
    e.volume(-1); wait(3); CHECK(s.clip==14 && s.volume==-1);
    wait(90); CHECK(s.volume==-2);
    e.busy(true); wait(2); CHECK(s.clip==4);
    e.busy(false); wait(3);

    std::set<int> headings;
    e.reset({320,420});
    auto start=std::chrono::steady_clock::now();
    float yaw=s.yaw;
    for(int i=0;i<120;++i) {
        float angle=i*.05236f;
        e.move({500-180*std::cos(angle),420+90*std::sin(angle)});
        wait(1);
        CHECK(std::abs(std::remainder(s.yaw-yaw,6.2831853f))<.32f);
        yaw=s.yaw;
        headings.insert(int(yaw*100));
        if(i%6==0) snapshot("turn"+std::to_string(i));
        else r.pet(e);
    }
    CHECK(headings.size()>90);
    std::cout<<headings.size()<<" distinct headings. Mean time per live frame "
             <<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()/120<<" ms\n";

    for(int coat=0;coat<7;++coat) {
        e.settings.coat=coat;
        e.reset({320,420});
        Bitmap gallery;
        for(int i=0; i<16; ++i) {
            auto clip=e.clipInfo(i);
            CHECK(clip.frames>0 && clip.duration>0);
            e.sample(gallery,i,i%8,clip.frames/2,false,192);
            CHECK(ink(gallery)>100);
            auto pixels=gallery.pixels;
            e.sample(gallery,i,i%8,clip.frames/2,true,192);
            CHECK(ink(gallery)>100 && gallery.pixels!=pixels);
        }
        // The body can push a ball even with no mouse buttons pressed.
        // Target the ball's ground depth, 18 px below its projected center.
        e.reset({320,420}); e.recall({520,402},false);
        wait(5);
        const auto priorHits=s.hits;
        for(int i=0;i<55;++i) { e.move({320.f+10*i,420}); wait(1); }
        CHECK(std::hypot(s.ball.x-520,s.ball.y-402)>10 && !s.dragging && s.hits==priorHits);
        e.reset({320,420}); e.recall({320,420},false);
        wait(5);
        auto hits=s.hits;
        e.button(s.ball,0,true); e.button(s.ball,0,false);
        for(int i=0;i<24;++i) {
            wait(1);
            if(i==4) CHECK(s.clip==8 && s.hits==hits && s.ball.x==320);
            if(i==12) CHECK(s.hits==hits+1 && s.lift>0 && s.ball.x<315);
            if(i%3==0) snapshot("strike"+std::to_string(coat)+"_"+std::to_string(i));
        }
        e.reset({320,420}); e.recall({320,420},false);
        e.button(s.ball,0,true,true); CHECK(!s.dragging);
        e.button(s.ball,0,false);
        e.button(s.ball,0,true); CHECK(s.dragging);
        wait(10); CHECK(s.grip==0);
        wait(20); CHECK(s.grip>.8f && s.clip==13 && s.ballBehind);
        snapshot("hold"+std::to_string(coat));
        e.move({400,430}); wait(6);
        e.button({400,430},0,false); wait(15);
        CHECK(!s.dragging && s.ball.x>420);
        for(int i=0;i<11;++i) {
            e.reset({420,180}); e.recall({570,300},false); e.action(i);
            constexpr int expected[]={1,8,9,10,13,4,15,14,12,11,5};
            for(int j=0;j<180 && s.clip!=expected[i];++j) wait(1);
            CHECK(s.clip==expected[i]);
            wait(i==4?32:10);
            snapshot("action"+std::to_string(coat)+"_"+std::to_string(i));
        }
    }
    e.settings.coat=0;
    for(int mode=0;mode<2;++mode) {
        e.reset({300,200});
        for(int i=0;i<6;++i) {
            wait(mode?4:10);
            e.move({300.f+(i%2?0:mode?210:48),200});
        }
        wait(1); CHECK(s.clip==(mode?11:12));
    }
    e.bounds({{0,0,320,670},{320,0,1050,460}},1.5f);
    e.recall({745,555}); CHECK(s.ball.y<460);
    e.recall({320,200}); CHECK(s.ball.x==320);
    e.button(s.ball,0,true); CHECK(s.dragging);
    e.recall({120,350}); CHECK(!s.dragging && s.ball.x==120);
    e.settings.yarn=false;
    CHECK(!e.hit(s.ball));
    e.settings.scale=200;
    wait(1); CHECK(r.pet(e).width>576);
    snapshot("zoom");
    if(argc==2) {
        // Optional deterministic playback capture. The dot in the preview
        // marks only the virtual target. There is no OS input injection.
        e.settings.yarn=true;
        e.settings.scale=100;
        e.bounds({{0,0,800,600}});
        e.reset({270,320}); e.recall({530,320},false);
        for(int i=0;i<420;++i) {
            if(i<180) {
                float u=i*6.2831853f/180.f;
                e.move({270+120*std::sin(u),320+65*std::cos(u)});
            } else if(i<=226) {
                float f=float(i-180)/46;
                f=f*f*(3-2*f);
                e.move({270+260*f,385-65*f});
            }
            if(i==245) e.button(s.pointer,0,true);
            if(i>245 && i<=330) {
                float f=float(i-245)/85;
                e.move({530-162*f,320-32*std::sin(f*6.2831853f)});
            }
            if(i==330) e.button(s.pointer,0,false);
            if(i==365) {
                e.move(s.ball);
                e.button(s.pointer,0,true);
                e.button(s.pointer,0,false);
            }
            wait(1);
            if(i%2==0) snapshot("demo"+std::to_string(i/2));
        }
    }
    std::cout<<"Live clips and bones, all 7 coats, 11 actions, paw contacts, grip, idle, input, shake and DPI passed\n";
    return 0;
} catch(const std::exception& ex) {
    std::cerr<<"Native check failed: "<<ex.what()<<"\n";
    return 1;
}
