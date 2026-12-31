// Linux A/B driver: use the same executable with two ABI-compatible engines.
#include "engine.h"
#include <chrono>
#include <cmath>
#include <cstring>
#include <iostream>
#include <stdexcept>

using namespace cat;
using Clock=std::chrono::steady_clock;

struct Replay {
    bool compare=false, bench=false, allClips=false, largeGallery=false;
    bool pursuit=false, gait=false, effects=false, controller=false;
    int frames=0, coat=0;
    struct Timing {
        int count=0;
        double ms=0;
        void add(Clock::time_point start,int frames) {
            ms+=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
            count+=frames;
        }
    } standard, detail, update;
    std::vector<char> reference;

    void bytes(const void* data,size_t size,const char* layer) {
        if(!compare) {
            std::cout.write(static_cast<const char*>(data),size);
            if(!std::cout) throw std::runtime_error("writing reference");
            return;
        }
        reference.resize(size);
        std::cin.read(reference.data(),size);
        if(!std::cin) throw std::runtime_error("short reference");
        if(std::memcmp(reference.data(),data,size)) {
            size_t i=0;
            while(reference[i]==static_cast<const char*>(data)[i]) ++i;
            throw std::runtime_error(std::string(coats[coat])+" frame "+std::to_string(frames)+
                " "+layer+" differs at byte "+std::to_string(i));
        }
    }
    void image(const Bitmap& b,const char* layer) {
        int dimensions[]={b.width,b.height,b.x,b.y};
        bytes(dimensions,sizeof dimensions,"bitmap bounds");
        if(b.pixels.empty() || b.pixels.size()!=size_t(b.width)*b.height*4)
            throw std::runtime_error("invalid bitmap");
        bytes(b.pixels.data(),b.pixels.size(),layer);
    }
    // The parent schedules matching short batches on the same logical CPU.
    // Never include pipe I/O, the other engine, or initialization in a timing.
    Clock::time_point startBatch() const {
        if(bench) {
            std::cout<<"ready"<<std::endl;
            if(std::cin.get()!='+') throw std::runtime_error("missing benchmark cue");
        }
        return Clock::now();
    }
    void run() {
        Engine e;
        Renderer r;
        e.settings.coat=coat;
        e.settings.sound=false;
        const auto& s=e.scene;
        auto tick=[&](int i,bool updateOnly=false,float dt=0) {
            e.tick(dt ? dt : (i%3==0 ? 1.f/30 : 1.f/60));
            if(updateOnly) return;
            const auto& pet=r.pet(e);
            const auto& ball=r.yarn(e);
            if(!bench) {
                float placement[]={s.pet.x,s.pet.y,s.ball.x,s.ball.y,s.pointer.x,s.pointer.y,
                                   s.scale,s.yaw,s.radius,s.grip,s.lift,s.flash,float(s.ballBehind),float(s.dragging)};
                bytes(placement,sizeof placement,"placement");
                int state[]={s.clip,s.sleepFrame,int(s.hits),int(s.tail.size())};
                bytes(state,sizeof state,"scene");
                for(auto p:s.tail) {
                    float point[]={p.x,p.y};
                    bytes(point,sizeof point,"thread");
                }
                image(pet,"pet"); image(ball,"yarn");
            }
            ++frames;
        };
        for(float dpi:{1.f,1.5f,2.f}) {
            e.settings.scale=dpi==2 ? 175 : 100;
            e.bounds({{0,0,1280,800}},dpi);
            e.reset({420,300}); e.recall({505,340},false);
            for(int i=0;i<6;++i) tick(i); // warm caches, include in parity only
            int first=frames;
            auto start=startBatch();
            for(int i=0;i<(bench?20:50);++i) {
                if(bench && i && i%4==0) {
                    (s.scale>3 ? detail : standard).add(start,frames-first);
                    first=frames;
                    start=startBatch();
                }
                if(i==3) e.button(s.ball,0,true);
                if(i==12) e.button(s.pointer,0,false);
                if(i==15) e.button(s.pointer,2,true);
                if(i==16) e.button(s.pointer,2,false);
                e.move({float(530+180*std::sin(i*.19)),float(350+90*std::cos(i*.31))});
                tick(i);
            }
            (s.scale>3 ? detail : standard).add(start,frames-first);
        }
        e.settings.scale=100;
        e.bounds({{0,0,1280,800}},1);
        for(int action=0;action<11;++action) {
            e.reset({420,180}); e.recall({570,300},false);
            int first=frames;
            auto start=startBatch();
            e.action(action);
            for(int i=0;i<(bench?6:20);++i) tick(i);
            standard.add(start,frames-first);
        }
        // Interrupt transitions without resetting between actions. Compare the
        // rendered sequence once; time the same inputs without either renderer.
        constexpr int length=320;
        for(int pass=0;pass<(bench?3:1);++pass) {
            e.reset({420,180}); e.recall({570,300},false);
            auto start=startBatch();
            for(int i=0;i<length;++i) {
                if(i<194 || i>=288)
                    e.move({float(560+150*std::sin(i*.12)),float(325+80*std::cos(i*.17))});
                switch(i) {
                case 5: case 13: e.action(1); break;
                case 9: case 17: e.action(2); break;
                case 21: e.action(3); break;
                case 38: e.wheel(120); break;
                case 57: e.wheel(-120); break;
                case 69: e.busy(true); break;
                case 114: e.busy(false); break;
                case 121: e.button(s.ball,0,true); break;
                case 145: e.button(s.pointer,0,false); break;
                case 155: e.action(9); break;
                case 194: e.action(10); break;
                case 296: e.action(7); break;
                }
                tick(i,bench);
            }
            update.add(start,length);
        }
        if(!bench && effects) {
            // Alternate live frames and previews in one scene. Exercise both
            // orders of the shared pug/hamster lettering, near viewport edges.
            e.bounds({{0,0,480,320}},coat%2?1.5f:1.f);
            e.reset({30,32}); e.recall({370,220},true);
            Bitmap preview;
            for(int i=0;i<96;++i) {
                if(i==0) e.volume(90);
                if(i==16) e.busy(true);
                if(i==24) e.settings.coat=coat==5?3:5;
                if(i==32) e.volume(10);
                if(i==42) e.busy(false);
                if(i==52) e.move({452,45});
                if(i==56) e.settings.coat=coat==5?5:3;
                if(i==64) e.volume(100);
                if(i==80) e.settings.coat=coat;
                if(i%8==0) {
                    e.sample(preview,14,(i/8)%8,0,true,192);
                    image(preview,"interleaved preview"); ++frames;
                }
                tick(i,false,1.f/40);
            }
            e.bounds({{0,0,1280,800}},1);
        }
        if(!bench) gallery(e,192,allClips);
        if(!bench && pursuit) {
            // Cross the angle seam, reverse, jump across the screen, then stop
            // abruptly. Vary dt around the 6 ms substep and 50 ms clamp.
            constexpr float intervals[]={.004f,.006f,.007f,.013f,.016f,.032f,.05f,.08f};
            e.reset({640,400}); e.recall({600,420},false);
            for(int i=0;i<256;++i) {
                if(i<96) {
                    int phase=i<48?i:95-i;
                    e.move({float(640+260*std::sin(phase*.14)),float(400+140*std::cos(phase*.14))});
                } else if(i<176 && i%16==0) {
                    e.move({i%32?55.f:1225.f,i%48?65.f:735.f});
                } else if(i==176) e.move({640,400});
                tick(i,false,intervals[i%std::size(intervals)]);
            }
        }
        if(!bench && gait) {
            // Keep the controller alive while changing both stride profile and
            // world scale. Alternate slow tracking, sprint, braking and contact.
            e.reset({240,400}); e.recall({940,500},false);
            for(int i=0;i<224;++i) {
                if(i==23 || i==118) e.settings.scale=i==23?150:75;
                if(i==45 || i==144) e.settings.coat=i==45?(coat==6?0:6):coat;
                if(i==64 || i==154) e.action(3);
                if(i==80) e.action(1);
                if(i==128) e.action(2);
                if(i<48) e.move({240+1.75f*i,400});
                else if(i<88) e.move({324+20.f*(i-48),400+2.f*(i-48)});
                else if(i<124) e.move({1124,480});
                else if(i<172) e.move({1124-17.f*(i-124),480-3.f*(i-124)});
                tick(i,false,1.f/60);
            }
        }
        if(!bench && controller) {
            // Trigger both shakes from real reversals, not action shortcuts.
            // Let them run through cooldown, then sleep and wake in two stages.
            e.settings.scale=100;
            e.reset({420,320}); e.recall({900,550},false);
            for(int i=0;i<256;++i) {
                if(i<24) e.move({420+12.f*(i%8<4?i%8:8-i%8),320});
                if(i>=76 && i<83) e.move({i%2?560.f:420.f,320});
                if(i==242) e.move({427,320});
                if(i==248) e.move({90,70});
                tick(i,false,.049f);
                if((i==20 && s.clip!=12) || (i==82 && s.clip!=11) || (i==241 && s.clip!=6))
                    throw std::runtime_error("missed shake or sleep transition");
            }
            // Exercise deferred strikes during a dash, queue overflow, wheel
            // reversals, a long press and a complete yarn demo with substeps.
            e.reset({36,44}); e.recall({904,540},false);
            for(int i=0;i<256;++i) {
                if(i==0) e.action(0);
                if(i>=32 && i<40) e.button({1150,710},i%3,true,i==35);
                if(i>=54 && i<67) e.wheel(i<60?720:-120);
                if(i==74) e.action(5);
                if(i==85) e.action(5);
                if(i==90) e.button(s.ball,0,true);
                if(i==96) e.move({648,380});
                if(i==101) e.button(s.pointer,0,false);
                if(i==110) e.action(4);
                if(i==117) e.settings.scale=80;
                if(i==195) e.hold(true);
                if(i==203) e.hold(false);
                if(i==212) e.action(10);
                if(i==230) e.busy(true);
                if(i==242) e.busy(false);
                tick(i,false,i<32?.1f:i%5==0?.125f:.037f);
            }
        }
    }
    void largePreviews() {
        // Start with a fresh rig so landmarks do not depend on the last
        // standard-size draw, or on whether --all-clips was supplied.
        Engine e;
        e.settings.coat=coat;
        e.settings.sound=false;
        e.bounds({{0,0,1280,800}},1);
        e.reset({420,300});
        gallery(e,640,false);
    }
    void gallery(Engine& e,int side,bool everyFrame) {
        Bitmap gallery;
        for(int clip=0;clip<16;++clip) {
            int count=e.clipInfo(clip).frames;
            for(int dir=0;dir<8;++dir) {
                int phase=side==192 ? dir : (clip+dir*3)%8;
                int first=everyFrame ? 0 : (count-1)*phase/7;
                int end=everyFrame ? count : first+1;
                for(int frame=first;frame<end;++frame) {
                    e.sample(gallery,clip,dir,frame,(dir+clip)%2,side);
                    image(gallery,side==192?"gallery":"large gallery"); ++frames;
                }
            }
        }
    }
};

int main(int argc,char** argv) try {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    Replay replay;
    std::string mode=argc>=2?argv[1]:"";
    replay.compare=mode=="check"; replay.bench=mode=="bench";
    if(!replay.compare && !replay.bench && mode!="write") throw std::runtime_error("use write, check or bench");
    if(replay.bench) {
        if(argc!=3) throw std::runtime_error("bench requires a coat index");
        replay.coat=std::stoi(argv[2]);
        if(replay.coat<0 || replay.coat>=int(std::size(coats))) throw std::runtime_error("invalid coat");
        replay.run();
    } else {
        for(int i=2;i<argc;++i) {
            std::string option=argv[i];
            if(option=="--pursuit") replay.pursuit=true;
            else if(option=="--gait") replay.gait=true;
            else if(option=="--controller") replay.controller=true;
            else if(option=="--effects") replay.effects=true;
            else if(option=="--all-clips") replay.allClips=true;
            else if(option=="--large-gallery") replay.largeGallery=true;
            else throw std::runtime_error("unknown option: "+option);
        }
        for(;replay.coat<int(std::size(coats));++replay.coat) {
            replay.run();
            if(replay.largeGallery) replay.largePreviews();
        }
    }
    if(replay.compare) {
        if(std::cin.peek()!=EOF) throw std::runtime_error("trailing reference data");
        std::cout<<replay.frames<<" identical frames\n";
    }
    if(replay.bench) {
        auto a=replay.standard, b=replay.detail;
        if(!a.count || !b.count) throw std::runtime_error("missing detail tier");
        std::cout<<a.ms<<' '<<a.count<<' '<<b.ms<<' '<<b.count<<' '<<replay.update.ms<<' '<<replay.update.count<<'\n';
    }
} catch(const std::exception& e) {
    std::cerr<<e.what()<<'\n'; return 1;
}
