#include "workshop.h"
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>

namespace fs=std::filesystem;
namespace ws=cat::workshop;
#define CHECK(x) do { if(!(x)) throw std::runtime_error(std::string(#x)+" at line "+std::to_string(__LINE__)); } while(false)

struct Profile {
    fs::path path=fs::temp_directory_path()/("cat-workshop-"+std::to_string(std::random_device{}()));
    Profile() {
        CHECK(fs::create_directory(path));
#ifdef _WIN32
        CHECK(!_wputenv_s(L"LOCALAPPDATA",path.c_str()));
#else
        CHECK(!setenv("XDG_CONFIG_HOME",path.c_str(),1));
#endif
        CHECK(ws::library().parent_path().parent_path()==path);
    }
    ~Profile() { std::error_code ec; fs::remove_all(path,ec); }
};

template<class F> void rejected(F f) {
    try { f(); } catch(const std::runtime_error&) { return; }
    throw std::runtime_error("Expected package rejection");
}

static void checkRigs(const fs::path& folder) {
    auto dir=ws::library();
    // A rig is self-contained, even when unrelated files sit next to it.
    auto mint=ws::copyPack("assets/workshop/mint",dir);
    CHECK(mint->rig && mint->rig->base==1 && !mint->sheet.width);
    auto copy=ws::copyPack(dir/"mint",folder/"out");
    CHECK(copy->revision==mint->revision && !fs::exists(folder/"out/mint/pet.png"));
    auto manifest=[&](const std::string& rig) {
        std::ofstream(folder/"manifest.json")<<"{\"version\":1,\"type\":\"rig\",\"id\":\"test\",\"name\":\"Test\",\"rig\":{"
            <<rig<<"}}";
    };
    for(auto fields:{R"("base":"unknown")", R"("base":"rabbit","head":10)",
                    R"("base":"orange","fur":"#124")", R"("base":"black","tailWidth":0)",
                    R"("base":"dog","animations":{"walk":{"headYaw":[0,60,0]}})",
                    R"("base":"pug","animations":{"jump":{"headYaw":[0,2,0]}})",
                    R"("base":"rabbit","animations":{"idle":{"oops":[0,2,0]}})",
                    R"("base":"rabbit","animations":{"idle":{"headRoll":[0,2,1]}})"}) {
        manifest(fields);
        rejected([&]{ ws::copyPack(folder,dir); });
    }
    for(auto fields:{R"("type":"other")",R"("type":"rig","rig":{"base":"dog"},"cell":32)",
                    R"("type":"sprite","cell":32,"clips":{"idle":[0]},"rig":{"base":"dog"})"}) {
        std::ofstream(folder/"manifest.json")<<R"({"version":1,"id":"test","name":"Test",)"<<fields<<"}";
        rejected([&]{ ws::copyPack(folder,dir); });
    }
    CHECK(!fs::exists(dir/"test"));
    cat::motion::Frame pose{};
    mint->rig->animate(pose,0,.125);
    CHECK(std::abs(pose[cat::motion::HeadRoll]+3.141592653589793/30)<1e-8);
    CHECK(pose[cat::motion::Yaw]==0);

    // A neutral pack must give exactly the selected template including bones,
    // regardless of the user's previous built-in selection.
    // Keep independent canvases in lockstep. Rabbit landmarks depend on
    // ear flex from the preceding draw.
    cat::Engine engine,reference;
    reference.settings.sound=false;
    reference.reset({340,400});
    engine.settings.sound=false;
    engine.reset({340,400});
    cat::Bitmap a,b;
    for(int coat=0;coat<int(std::size(cat::coats));++coat) {
        manifest(std::string("\"base\":\"")+cat::coats[coat]+"\"");
        auto neutral=ws::read(folder);
        for(bool bones:{false,true}) {
            reference.settings.coat=coat;
            reference.sample(a,1,3,6,bones,192);
            engine.settings.coat=(coat+1)%7;
            engine.settings.pack=neutral;
            engine.sample(b,1,3,6,bones,192);
            if(a.pixels!=b.pixels) std::cerr<<"mismatch coat "<<coat<<" bones "<<bones<<" base "<<engine.settings.baseCoat()<<"\n";
            CHECK(a.pixels==b.pixels);
        }
    }
    engine.settings.pack=mint;
    CHECK(engine.settings.save());
    cat::Settings saved;
    saved.load();
    CHECK(saved.pack && saved.baseCoat()==1 && saved.coat==0);
    for(int clip=0;clip<16;++clip) {
        const int frames=engine.clipInfo(clip).frames;
        CHECK(frames==cat::motion::catalog[clip].frames && engine.clipInfo(clip,true).frames==frames);
        for(int d=0;d<8;++d) {
            engine.sample(a,clip,d,frames/2,false,192);
            engine.sample(b,clip,d,frames/2,true,192);
            CHECK(a.pixels!=b.pixels);
        }
    }
    // In live pursuit compare against the native controller while sweeping
    // through headings that are not on the gallery's 45 degree grid.
    cat::Engine base;
    base.settings.coat=1;
    base.settings.sound=false;
    cat::Renderer custom,standard;
    engine.reset({440,400});
    base.reset({440,400});
    int between=0;
    for(int i=0;i<160;++i) {
        cat::Point target{320+120*std::cos(i*.04f),400+120*std::sin(i*.04f)};
        for(auto* e:{&engine,&base}) {
            e->move(target);
            e->tick(.016f);
        }
        CHECK(engine.scene.yaw==base.scene.yaw && engine.scene.clip==base.scene.clip);
        if(std::abs(std::sin(4*engine.scene.yaw))>.2) ++between;
        if(i%8==0) CHECK(custom.pet(engine).pixels!=standard.pet(base).pixels);
    }
    CHECK(between>80);
    engine.settings.pack.reset();
    engine.settings.coat=1;
    CHECK(custom.pet(engine).pixels==standard.pet(base).pixels);
}

static void checkModels(const fs::path& folder) {
    const auto dir=ws::library();
    auto pack=ws::copyPack("assets/workshop/ember",dir);
    CHECK(pack->model && !pack->sprite() && !pack->rig);
    auto& model=*pack->model;
    CHECK(model.joints.size()==10 && model.joints[1]=="Head");
    CHECK(model.actions[0].source==0 && model.actions[1].source==1 && model.actions[8].source==-1);
    auto direct=ws::importModel(dir/"ember/model.glb");
    CHECK(direct->model && direct->id!=pack->id && direct->name=="model");
    rejected([&]{ws::importModel(dir/"ember/model.glb");});
    auto read=[](const fs::path& path) {
        std::ifstream input(path,std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(input),{});
    };
    const auto glb=read(dir/"ember/model.glb");
    // Mimic a separate Blender export without any authored clips.
    uint32_t length;
    std::memcpy(&length,glb.data()+12,sizeof(length));
    std::string json=glb.substr(20,length);
    json.replace(json.find("\"animations\""),12,"\"extras\"");
    json.insert(json.find("\"buffers\":[{")+12,"\"uri\":\"static.bin\",");
    auto bin=glb.substr(28+length);
    std::ofstream(folder/"static.gltf",std::ios::binary)<<json;
    rejected([&]{ws::importModel(folder/"static.gltf");});
    std::ofstream(folder/"static.bin",std::ios::binary)<<bin;
    auto still=ws::importModel(folder/"static.gltf");
    CHECK(still->model->animations.empty());
    CHECK(read(dir/still->id/"model.gltf").find("base64,")!=std::string::npos);
    auto pose=still->model->actions;
    pose[0].keys[1][50]={0,0,15};
    CHECK(ws::saveActions(*still,pose)->model->actions[0].angles(1,50).z==15);
    pose[0].source=0;
    rejected([&]{ws::saveActions(*ws::load(still->id),pose);});
    rejected([&]{ ws::loadModel(glb.substr(0,glb.size()-1),""); });
    rejected([&]{ ws::loadModel(R"({"asset":{"version":"2.0"},"buffers":[{"uri":"../data.bin","byteLength":1}]})",""); });
    for(auto edit:{R"({"idle":{"source":4}})",R"({"jump":{}})",R"({"walk":{"keys":[[10,0,0,0,0]]}})",
                   R"({"idle":{"keys":[[0,0,181,0,0]]}})",R"({"run":{"keys":[[1,1,0,0,0],[1,1,0,0,0]]}})"})
        rejected([&]{ws::loadModel(glb,edit);});
    // Same sized corrupted JSON chunks exercise bounds and graph checks.
    for(auto pair:{std::pair{"\"children\":[1", "\"children\":[0"},
                   std::pair{"\"buffer\":0","\"buffer\":1"},std::pair{"\"JOINTS_0\":1","\"JOINTS_0\":2"}}) {
        auto broken=glb;
        auto pos=broken.find(pair.first);
        CHECK(pos!=std::string::npos);
        broken.replace(pos,std::string(pair.first).size(),pair.second);
        rejected([&]{ws::loadModel(broken,"");});
    }
    cat::Engine engine;
    engine.settings.sound=false;
    engine.settings.pack=pack;
    engine.reset({420,380});
    cat::Bitmap a,b;
    engine.sample(a,0,0,0,false,192);
    engine.sample(b,0,0,8,false,192);
    CHECK(a.pixels!=b.pixels);
    for(int clip=0;clip<16;++clip) {
        engine.sample(a,clip,0,3,false,192);
        engine.sample(b,clip,0,3,true,192);
        CHECK(a.pixels!=b.pixels);
        CHECK(std::count(a.pixels.begin(),a.pixels.end(),255)>500);
    }
    auto draw=[&](const ws::Action& action,double yaw) {
        cat::Bitmap image;
        image.width=image.height=192;
        image.pixels.resize(192*192*4);
        model.draw(image,action,.25,yaw);
        return image.pixels;
    };
    auto& idle=model.actions[0];
    CHECK(draw(idle,.04)!=draw(idle,.11));
    auto draft=model.actions;
    draft[8].source=3;
    draft[8].keys[1]={{0,{}},{50,{10,20,30}},{100,{}}};
    CHECK(draft[8].angles(1,25).z==15);
    CHECK(draw(draft[8],0)!=draw(model.actions[8],0));
    auto edited=ws::saveActions(*pack,draft);
    CHECK(edited->revision!=pack->revision && ws::load("ember")->revision==edited->revision);
    rejected([&]{ws::saveActions(*pack,draft);});
    auto restored=ws::saveActions(*edited,model.actions);
    CHECK(restored->model->actions[8].source==-1);
    edited=ws::saveActions(*restored,draft);
    auto exported=ws::copyPack(dir/"ember",folder/"out");
    CHECK(exported->revision==edited->revision && read(folder/"out/ember/model.glb")==glb);
    CHECK(exported->model->actions[8].source==3 && exported->model->actions[8].angles(1,75).x==5);
    engine.settings.pack=edited;
    CHECK(engine.settings.save());
    cat::Settings settings;
    settings.load();
    CHECK(settings.pack && settings.pack->revision==edited->revision);
    cat::Renderer renderer;
    auto initial=renderer.pet(engine).pixels;
    engine.move({250,200});
    for(int i=0;i<20;++i) engine.tick(.016f);
    CHECK(renderer.pet(engine).pixels!=initial);
}

int main() try {
    Profile profile;
    const auto dir=ws::library(), source=profile.path/"input";
    CHECK(ws::list().empty());
    auto pack=ws::copyPack("assets/workshop/sprout",dir);
    CHECK(pack->id=="sprout" && pack->name=="豆芽啾" && pack->clips.size()==16);
    CHECK(ws::list()==std::vector<std::string>{"sprout"});
    rejected([&]{ ws::copyPack("assets/workshop/sprout",dir); });
    rejected([&]{ ws::load("../sprout"); });
    CHECK(ws::load("sprout")->revision==pack->revision);
    fs::create_directory(source);
    fs::copy_file(dir/"sprout/pet.png",source/"pet.png");
    std::ofstream(source/"ignored.txt")<<"private";
    auto manifest=[&](std::string clips,std::string id="buddy",int cell=32,int version=1) {
        std::ofstream(source/"manifest.json")<<"{\"id\":\""<<id<<"\",\"type\":\"sprite\",\"name\":\"Buddy\",\"version\":"<<version
            <<",\"cell\":"<<cell<<",\"clips\":{"<<clips<<"}}";
    };
    const std::string idle=R"("idle":[0])";
    for(auto id:{"../escape","x/y","C:","con","a.b",""}) {
        manifest(idle,id);
        rejected([&]{ ws::copyPack(source,dir); });
    }
    for(auto clips:{R"("idle":[])",R"("walk":[0])",R"("idle":[16])",R"("idle":[-1])",
                    R"("idle":[0],"jump":[1])",R"("idle":[0],"idle":[1])",R"("idle":[1.5])"}) {
        manifest(clips);
        rejected([&]{ ws::copyPack(source,dir); });
    }
    manifest(idle,"buddy",31);
    rejected([&]{ ws::copyPack(source,dir); });
    manifest(idle,"buddy",32,2);
    rejected([&]{ ws::copyPack(source,dir); });
    CHECK(!fs::exists(dir/"buddy"));
    manifest(idle+R"(,"walk":[1,3])");
    auto buddy=ws::copyPack(source,dir);
    CHECK(!fs::exists(dir/"buddy/ignored.txt"));
    CHECK(buddy->sequence(2)==buddy->clips[1] && buddy->sequence(8)==buddy->clips[0]);
    auto exported=ws::copyPack(dir/"buddy",profile.path/"export");
    CHECK(exported->revision==buddy->revision && exported->sheet.pixels==buddy->sheet.pixels);

    cat::Engine engine;
    auto& s=engine.settings;
    s.coat=4; s.scale=125; s.sound=false; s.cursor=0; s.yarn=false; s.pack=pack;
    CHECK(s.save());
    cat::Settings restored;
    restored.load();
    CHECK(restored.pack && restored.pack->id=="sprout" && restored.coat==4 && restored.scale==125);
    CHECK(!restored.sound && !restored.yarn && !restored.cursor);
    engine.bounds({{0,0,900,700}});
    engine.reset({320,300});
    cat::Renderer renderer;
    const auto idlePixels=renderer.pet(engine).pixels;
    engine.action(1);
    bool paw=false;
    for(int i=0;i<24;++i) {
        engine.tick(.016f);
        if(engine.scene.clip==8 && renderer.pet(engine).pixels!=idlePixels) paw=true;
    }
    CHECK(paw);
    cat::Bitmap right,left;
    for(int i=0;i<16;++i) {
        auto info=engine.clipInfo(i);
        CHECK(info.frames==int(pack->clips[i].size()));
        for(int j=0;j<info.frames;++j) {
            engine.sample(right,i,2,j,false,192);
            engine.sample(left,i,6,j,false,192);
            CHECK(std::any_of(right.pixels.begin(),right.pixels.end(),[](uint8_t x){return x!=0;}));
            for(int y=0;y<192;++y) for(int x=0;x<192;++x) {
                auto a=&right.pixels[4*(192*y+x)], b=&left.pixels[4*(192*y+191-x)];
                CHECK(std::equal(a,a+4,b));
            }
        }
    }
    s.pack=buddy;
    CHECK(engine.clipInfo(0).frames==1 && engine.clipInfo(0,true).frames==32);
    CHECK(s.save());
    restored.load();
    CHECK(restored.pack->id=="buddy");
    manifest(R"("idle":[2,1])");
    fs::copy_file(source/"manifest.json",dir/"buddy/manifest.json",fs::copy_options::overwrite_existing);
    s.pack=ws::load("buddy");
    CHECK(s.save());
    restored.load();
    CHECK(restored.pack->sequence(0).size()==2);
    std::ofstream(dir/"buddy/pet.png",std::ios::binary)<<"broken png";
    cat::Settings fallback;
    fallback.load();
    CHECK(!fallback.pack && fallback.coat==4);
    rejected([&]{ ws::load("buddy"); });
    std::ofstream(dir.parent_path()/"settings.txt")<<"orange\n1\n1\n75\n2\n";
    restored.load();
    CHECK(!restored.pack && restored.coat==1 && restored.cursor==2 && restored.scale==75);
    checkRigs(source);
    checkModels(source);
    return 0;
} catch(const std::exception& e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
