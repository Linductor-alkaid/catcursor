#include "eui_neo.h"
#include "engine.h"
#include "workshop.h"
#include "canvas.h"
#include "diagnostics.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

#define GLFW_INCLUDE_NONE
#ifdef _WIN32
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>
#elif defined(__linux__)
#include <GLFW/glfw3.h>
#include <atomic>
#include <cstdlib>
#include <thread>
#include <sys/socket.h>
#include <unistd.h>
#endif
#include <glad/glad.h>

namespace app {
namespace {
using std::string;
using std::to_string;
using Clock = std::chrono::steady_clock;
using cat::Point;
using eui::PointerButton;

constexpr char bg[] = "#EAEAE9", ink[] = "#171714", muted[] = "#575754";
constexpr char paper[] = "#FAFAF8", gold[] = "#F1B831", clear[] = "#00000000";
constexpr float pi = 3.14159265f;
constexpr float speeds[] = {.25f, .5f, 1.f};
constexpr const char* clipNames[] = {
    "待机", "走路", "奔跑", "坐下", "加载", "趴下", "睡觉", "醒来",
    "左爪", "右爪", "双爪", "转晕摔倒", "打呼噜", "伸懒腰", "叫一声", "翻滚"
};
constexpr int actionClips[] = {1, 8, 9, 10, 13, 4, 15, 14, 12, 11, 6};
enum Page { Play, Sheet, Bones, Workshop };

Page initialPage() {
    // EUI's default entry point has no argc/argv. Support direct launches
    // with the same arguments and resource paths as launches from the tray.
    std::error_code ec;
    Page page = Play;
#ifdef _WIN32
    std::wstring path(32768, L'\0');
    const DWORD n = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (n && n < path.size()) {
        path.resize(n);
        std::filesystem::current_path(std::filesystem::path(path).parent_path(), ec);
    }
    int argc = 0;
    if (auto args = CommandLineToArgvW(GetCommandLineW(), &argc)) {
        for (int i=1; i<argc; ++i) {
            if (std::wstring(args[i]) == L"--sheet") page = Sheet;
            if (std::wstring(args[i]) == L"--bones") page = Bones;
            if (std::wstring(args[i]) == L"--workshop") page = Workshop;
        }
        LocalFree(args);
    }
#elif defined(__linux__)
    const auto path = std::filesystem::read_symlink("/proc/self/exe", ec);
    if (!ec) std::filesystem::current_path(path.parent_path(), ec);
    std::ifstream args("/proc/self/cmdline", std::ios::binary);
    for (string arg; std::getline(args, arg, '\0');) {
        if (arg == "--sheet") page = Sheet;
        if (arg == "--bones") page = Bones;
        if (arg == "--workshop") page = Workshop;
    }
#endif
    return page;
}

struct Document {
    string name;
    Point p;
    bool compressed = false;
    int tag = -1;
};

// Play uses the same continuous pose and yarn simulation as the desktop.
// EUI retains each imported texture until its last draw has finished.
struct LiveImage {
    struct Texture {
        GLuint id=0;
        Texture() { glGenTextures(1,&id); }
        ~Texture() { glDeleteTextures(1,&id); }
    };
    std::shared_ptr<const eui::GpuImage> image;
    std::vector<uint8_t> pixels;
    unsigned revision=0;

    void draw(eui::Ui& ui, const char* id, const cat::Bitmap& bitmap, Point origin, float z, float scale=1) {
        const int w=bitmap.width, h=bitmap.height;
        if (w<=0 || h<=0) return;
        const bool resize=!image || image->descriptor().width!=w || image->descriptor().height!=h;
        if (resize || revision!=bitmap.revision) {
            // The native compositor takes premultiplied BGRA. EUI samples
            // straight alpha, so only translucent pixels need conversion.
            pixels=bitmap.pixels;
            for (size_t i=0; i<pixels.size(); i+=4) {
                const int a=pixels[i+3];
                if (a && a!=255)
                    for (int c=0;c<3;++c)
                        pixels[i+c]=uint8_t(std::min(255,(pixels[i+c]*255+a/2)/a));
            }
            GLint previous=0;
            glGetIntegerv(GL_TEXTURE_BINDING_2D,&previous);
            if (resize) {
                auto texture=std::make_shared<Texture>();
                glBindTexture(GL_TEXTURE_2D,texture->id);
                glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_BGRA,GL_UNSIGNED_BYTE,pixels.data());
                image=eui::image::importGpuImage({eui::image::gpuDevice(),w,h,texture->id},texture);
            } else {
                glBindTexture(GL_TEXTURE_2D,image->descriptor().texture);
                glTexSubImage2D(GL_TEXTURE_2D,0,0,0,w,h,GL_BGRA,GL_UNSIGNED_BYTE,pixels.data());
            }
            glBindTexture(GL_TEXTURE_2D,GLuint(previous));
            revision=bitmap.revision;
        }
        if (image)
            ui.image(id).position((origin.x+bitmap.x*scale)*z,(origin.y+bitmap.y*scale)*z)
                .size(w*z*scale,h*z*scale).texture(image,revision).stretch().build();
    }
};

void hidePlayCursor(bool hide) {
    if (auto window=glfwGetCurrentContext())
        glfwSetInputMode(window,GLFW_CURSOR,hide?GLFW_CURSOR_HIDDEN:GLFW_CURSOR_NORMAL);
}

struct Studio {
    Page page = initialPage();
    cat::Engine engine;
    cat::Renderer renderer;
    LiveImage petImage, yarnImage;
    struct Preview {
        LiveImage image;
        cat::Bitmap bitmap;
        int key=-1;
    };
    // The large preview and eight visible thumbnails own nine textures in all.
    std::array<Preview,9> previews;
    std::array<Preview,std::size(actionClips)> actionImages;
    int clip = 1, dir = 6, speed = 2;
    float phase = 0;
    bool paused = false;
    float width = 0, height = 0, sync = 0;
    int volume = 50;
    bool volumeOpen = false, volumeMuted = false;
    std::vector<Document> docs;
    enum Panel { Closed, Menu, Read, Info, Rename } panel = Closed;
    Point menuPos, grab;
    int selected = -1, moving = -1;
    bool holdingFile=false;
    Clock::time_point pressTime{};
    Clock::time_point lastTick{};
    string draft;

    std::vector<string> ids;
    int first=0, selectedPack=-1, demoClip=0;
    static constexpr int pageSize=5;
    cat::workshop::Pet demo;
    Preview demoPreview;
    cat::Canvas demoCanvas;
    float demoPhase=0, demoAngle=.375f;
    bool demoTurn=true, demoBones=false;
    string notice;

    bool editing=false, playing=false, changed=false;
    int joint=0;
    cat::workshop::Actions actions;
    std::vector<Point> projected;

    void importModel() {
        eui::platform::FileDialogOptions options;
        options.prompt="导入带骨骼的 GLB 或 glTF";
        options.allowedExtensions={"glb","gltf"};
        options.filterName="glTF 2.0";
        auto selection=eui::platform::openFileDialog(options);
        if(!selection.selected()) {
            if(selection.status==eui::platform::FileDialogStatus::Failed) notice="无法打开文件选择器";
            return;
        }
        try {
            auto added=cat::workshop::importModel(std::filesystem::u8path(selection.paths.front()));
            refreshPacks(added->id);
            notice="已导入模型，点击「编辑动画」绑定动作或添加关键帧";
        } catch(const std::runtime_error& e) { notice=e.what(); }
    }
    void edit() {
        editing=demoBones=true;
        playing=changed=demoTurn=false;
        demoAngle=.39f;
        demoPhase=0;
        joint=0;
        actions=demo->model->actions;
        notice.clear();
    }
    void finish(bool save) {
        if(save && changed) {
            try {
                demo=cat::workshop::saveActions(*demo,actions);
            } catch(const std::runtime_error& e) { notice=e.what(); return; }
            notice="已保存动画，可导出作品或继续试玩";
            cat::Settings settings;
            settings.load();
            if(settings.pack && settings.pack->id==demo->id) {
                settings.pack=demo;
                if(!settings.save()) notice="动画已保存，请重新点击「使用作品」刷新桌面";
                engine.settings.pack=demo;
                invalidatePreviews();
            }
        } else notice.clear();
        editing=changed=demoBones=false;
    }
    int timeCode() const { return int(std::round(demoPhase*100)); }
    void keyframe(int axis=-1,double value=0) {
        auto& action=actions[demoClip];
        int t=timeCode();
        auto angles=action.angles(joint,t);
        if(axis==0) angles.x=value;
        if(axis==1) angles.y=value;
        if(axis==2) angles.z=value;
        action.keys[joint][t]=angles;
        demoPhase=t*.01f;
        playing=false;
        changed=true;
        notice.clear();
    }

    Studio() {
        syncSettings();
        if(page==Workshop) refreshPacks();
    }
    void inspect(int index) {
        selectedPack=index;
        notice.clear();
        demo.reset();
        demoClip=0;
        demoPhase=0;
        demoAngle=.375f;
        demoTurn=true;
        demoBones=false;
        demoPreview.key=-1;
        try {
            demo=index<0 ? cat::workshop::read("assets/workshop/mint") : cat::workshop::load(ids.at(index));
        }
        catch(const std::runtime_error& e) { notice=e.what(); }
    }
    void refreshPacks(string focus={}) {
        ids=cat::workshop::list();
        if(focus.empty() && engine.settings.pack) focus=engine.settings.pack->id;
        auto found=std::find(ids.begin(),ids.end(),focus);
        int index=found==ids.end()?0:int(found-ids.begin());
        first=index/pageSize*pageSize;
        inspect(ids.empty()?-1:index);
    }
    void transfer(bool exporting,const string& example={}) {
        namespace fs=std::filesystem;
        namespace ws=cat::workshop;
        fs::path folder=fs::path("assets/workshop")/example;
        if(!example.empty() && std::find(ids.begin(),ids.end(),example)!=ids.end()) {
            refreshPacks(example);
            return;
        }
        if(example.empty()) {
            eui::platform::FileDialogOptions options;
            options.prompt=exporting?"选择导出位置":"选择包含 manifest.json 的作品文件夹";
            const auto selection=eui::platform::selectDirectoryDialog(options);
            if(!selection.selected()) {
                if(selection.status==eui::platform::FileDialogStatus::Failed)
                    notice="无法打开目录选择器，请检查系统文件对话框";
                return;
            }
            folder=fs::u8path(selection.paths.front());
        }
        try {
            if(exporting) {
                auto saved=ws::copyPack(ws::library()/demo->id,folder);
                notice="已导出到子目录 "+saved->id;
            } else {
                auto added=ws::copyPack(folder,ws::library());
                refreshPacks(added->id);
                notice="导入成功，点击「使用作品」启用";
            }
        } catch(const std::runtime_error& e) { notice=e.what(); }
    }
    void invalidatePreviews() {
        for(auto& p:previews) p.key=-1;
        for(auto& p:actionImages) p.key=-1;
    }
    void applyPack() {
        cat::Settings settings;
        settings.load();
        settings.pack=demo;
        if(!settings.save()) { notice="无法保存设置"; return; }
        engine.settings.pack=demo;
        invalidatePreviews();
        select(Play);
    }
    void syncSettings() {
        auto before=engine.settings.pack;
        engine.settings.load();
        if(before!=engine.settings.pack) invalidatePreviews();
        // The demo toy belongs to the playground. Trying it must not enable
        // a mouse target on the user's actual desktop.
        engine.settings.yarn = true;
    }
    void save(int coat, bool sound, bool builtin=false) {
        // Merge with the latest tray preferences even if the preview was paused.
        cat::Settings settings;
        settings.load();
        settings.coat = coat;
        settings.sound = sound;
        if(builtin) {
            settings.pack.reset();
            engine.settings.pack.reset();
            invalidatePreviews();
        }
        settings.save();
        engine.settings.coat = coat;
        engine.settings.sound = sound;
    }
    void resize(float w, float h) {
        if (width == w && height == h) return;
        const bool first = !width;
        width = w;
        height = h;
        engine.bounds({{16, 90, w-16, h-115}});
        if (first) {
            engine.reset({w*.5f, h*.55f});
            engine.recall({w*.73f, h*.64f}, false);
            engine.tick(1.f/60);
            docs.push_back({"meow.txt", {w-58, 130}});
        }
        for (auto& doc : docs) doc.p = constrain(doc.p);
    }
    Point constrain(Point p) const {
        return {std::clamp(p.x, 53.f, width-53), std::clamp(p.y, 128.f, height-159)};
    }
    void select(Page view) {
        if(editing && changed) { notice="切换页面前，请保存动画或放弃修改"; return; }
        editing=false;
        lastTick={};
        if(view!=Play) engine.stopAudio();
        if (engine.scene.dragging) engine.button(engine.scene.pointer, 0, false);
        stopMoving();
        if(view!=Workshop) demo.reset();
        if (view!=Play) hidePlayCursor(false);
        page = view;
        panel = Closed;
        volumeOpen = false;
        syncSettings();
        if(view==Workshop) refreshPacks();
        requestUpdate();
    }
    float spriteDuration() const { return float(cat::motion::catalog[demoClip].duration); }
    cat::ClipInfo sprite() const {
        return engine.clipInfo(clip,page==Bones);
    }
    int current(int frames) const { return std::min(frames-1, int(phase*frames)); }
    void seek(int frame) {
        const int count = sprite().frames;
        phase = ((frame + count) % count + .01f) / count;
        paused = true;
    }
    void step(int delta) { seek(current(sprite().frames) + delta); }
    void tick(float dt) {
        auto now=Clock::now();
        cat::FrameTimer timer("studio-tick",lastTick==Clock::time_point{} ? 0 :
            std::chrono::duration<double,std::milli>(now-lastTick).count());
        lastTick=page==Play ? now : Clock::time_point{};
        dt = std::clamp(dt, 0.f, .1f);
        if ((sync += dt) >= .6f) {
            syncSettings();
            sync = 0;
        }
        if (page == Play) engine.tick(dt);
        else if(page==Workshop) {
            if(!editing || playing) demoPhase=std::fmod(demoPhase+dt/spriteDuration(),1.f);
            if(demoTurn) demoAngle=std::fmod(demoAngle+dt/9.f,1.f);
        }
        else if (!paused) phase = std::fmod(phase + dt*speeds[speed]/sprite().duration, 1.f);
        timer.afterUpdate();
        timer.finish(page==Play ? engine.scene.clip : clip);
    }
    void action(int i) {
        volumeOpen = i == 7;
        engine.action(i);
    }
    void key(const eui::KeyEvent& k) {
        using Key = eui::InputKey;
        if (!k.isDown() || k.modifiers.control || k.modifiers.alt || k.modifiers.super) return;
        if (k.key == Key::Escape) {
            panel = Closed;
            volumeOpen = false;
        } else if (panel != Closed) {
            if (panel == Rename && k.key == Key::Enter) acceptRename();
        } else if (page == Play) {
            if (k.key == Key::L && k.action == eui::KeyAction::Press) action(5);
            if (selected >= 0 && k.key == Key::Enter) panel = Read;
            if (selected >= 0 && k.key == Key::Delete) trash();
        } else if(page!=Workshop) {
            if (k.key == Key::Space && k.action == eui::KeyAction::Press) paused = !paused;
            if (k.key == Key::Left) step(-1);
            if (k.key == Key::Right) step(1);
            if (k.key == Key::Up) dir = (dir+1)%8;
            if (k.key == Key::Down) dir = (dir+7)%8;
        }
        requestUpdate();
    }
    void trash() {
        stopMoving();
        docs.erase(docs.begin()+selected);
        panel = Closed;
        selected = -1;
    }
    void acceptRename() {
        if (!draft.empty() && draft.size() <= 128) docs[selected].name = draft;
        panel = Closed;
    }
    void copyFile(int option) {
        auto file = docs[selected];
        file.p = constrain({file.p.x-94, file.p.y});
        if (option == 0) file.compressed = true;
        file.name += option == 0 ? ".zip" : option == 1 ? " 副本" : " 替身";
        docs.push_back(file);
        selected = int(docs.size())-1;
        panel = Closed;
    }
    void press(Point p, int button, bool ctrl) {
        volumeOpen = false;
        int hit = -1;
        if (!engine.hit(p) || ctrl)
            for (int i=int(docs.size())-1; i>=0; --i) {
                const auto q = docs[i].p;
                if (std::abs(q.x-p.x)<47 && std::abs(q.y-p.y)<45) { hit = i; break; }
            }
        const auto now = Clock::now();
        if (hit >= 0 && button == 2) {
            panel = Menu;
            menuPos = p;
        } else if (hit >= 0 && button == 0) {
            if (hit == selected && now-pressTime < std::chrono::milliseconds(400))
                panel = Read;
            else {
                moving = hit;
                grab = {p.x-docs[hit].p.x, p.y-docs[hit].p.y};
                engine.action(1);
            }
        } else engine.button(p,button,true,ctrl);
        selected = hit;
        pressTime = now;
    }
    void drag(Point p) {
        if (moving >= 0) {
            if (!holdingFile) {
                engine.hold(true);
                holdingFile=true;
                pressTime={};
            }
            docs[moving].p = constrain({p.x-grab.x, p.y-grab.y});
        }
        engine.move(p);
    }
    void stopMoving() {
        if (holdingFile) engine.hold(false);
        holdingFile=false;
        moving=-1;
    }
    void release(Point p, int button, bool ctrl) {
        if (moving < 0) engine.button(p,button,false,ctrl);
        stopMoving();
    }
};

std::unique_ptr<Studio> studio;

#ifdef __linux__
// Only a Studio spawned by the local GTK host receives the socket. A blocked
// read wakes EUI for tray commands even while the timeline is paused.
struct StudioChannel {
    int fd=-1;
    GLFWwindow* window=nullptr;
    GLFWwindowfocusfun previous=nullptr;
    std::thread listener;
    std::atomic<char> command{0};
    void report(int focused) {
        const char value=focused?'1':'0';
        send(fd,&value,1,MSG_NOSIGNAL);
    }
    void receive() {
        char page;
        while(recv(fd,&page,1,0)==1) {
            command=page;
            requestUpdate();
        }
    }
    void handle() {
        char page=command.exchange(0);
        if(!page || !window) return;
        if(page>='0' && page<='3') {
            studio->select(Page(page-'0'));
            glfwRestoreWindow(window);
            glfwFocusWindow(window);
        }
    }
    void stop() {
        if(fd<0) return;
        glfwSetWindowFocusCallback(window,previous);
        ::shutdown(fd,SHUT_RDWR);
        listener.join();
        close(fd);
        fd=-1;
    }
} channel;
#endif

#ifdef _WIN32
LRESULT CALLBACK studioMessages(HWND hwnd, UINT msg, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR) {
    if (msg==WM_APP+120 && studio && w<=Workshop) {
        studio->select(Page(w));
        return 0;
    }
    if (msg==WM_NCDESTROY) RemoveWindowSubclass(hwnd,studioMessages,id);
    return DefSubclassProc(hwnd,msg,w,l);
}
#endif

void start() {
    studio=std::make_unique<Studio>();
#ifdef _WIN32
    // Sheet and Bones can be requested from the tray while Studio is open.
    if (auto window=glfwGetCurrentContext())
        SetWindowSubclass(glfwGetWin32Window(window),studioMessages,1,0);
#elif defined(__linux__)
    if (auto fd=std::getenv("CATCURSOR_STUDIO_FD"); fd && string(fd)=="3") {
        channel.fd=3;
        channel.window=glfwGetCurrentContext();
        channel.previous=glfwSetWindowFocusCallback(channel.window,[](GLFWwindow* window,int focused) {
            if(channel.previous) channel.previous(window,focused);
            channel.report(focused);
        });
        channel.listener=std::thread([] { channel.receive(); });
        channel.report(glfwGetWindowAttrib(channel.window,GLFW_FOCUSED));
    }
#endif
}

const char* speakerSvg = R"(<path fill="#191918" d="M2 9h4l6-5v16l-6-5H2Z"/>)";
const char* volumeSvg = R"(<path stroke="#191918" stroke-width="2" fill="none" stroke-linecap="round" d="M15 8q4 4 0 8M18 5q7 7 0 14"/>)";
const char* muteSvg = R"(<path stroke="#191918" stroke-width="2" fill="none" stroke-linecap="round" d="M16 9l6 6m0-6l-6 6"/>)";
const char* arrowSvg = R"(<path stroke="#191918" stroke-width="2.6" fill="none" stroke-linecap="round" stroke-linejoin="round" d="M12 4v16m-7-7l7 7 7-7"/>)";
const char* nextSvg = R"(<path stroke="#191918" stroke-width="2.6" fill="none" stroke-linecap="round" stroke-linejoin="round" d="M9 5l7 7-7 7"/>)";
const char* playSvg = R"(<path fill="#191918" d="M6 3 L21 12 L6 21Z"/>)";
const char* pauseSvg = R"(<path fill="#191918" d="M5 4h5v16H5zm9 0h5v16h-5z"/>)";
const char* fileSvg = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 48 60">
 <path fill="#fff" stroke="#b9babd" d="M3 1H30L45 16V59H3Z"/>
 <path fill="#eeeeef" stroke="#b9babd" d="M30 1V16H45Z"/>
 <path stroke="#d4d4d8" stroke-width="2" d="M10 23H38 M10 28H34 M10 33H38 M10 38H26"/></svg>)";
// Short-lived layout object. Event handlers only capture the persistent Studio
// state or values, never this object or a reference into its document vector.
struct Canvas {
    eui::Ui& ui;
    Studio& s;
    float z, w, h;

    void text(const string& id, float x, float y, float width, float height, const string& value,
              float size=14, const eui::Color& color=ink, int weight=400,
              eui::HorizontalAlign align=eui::HorizontalAlign::Center) {
        ui.text(id).position(x*z,y*z).size(width*z,height*z).text(value).fontSize(size*z)
            .fontWeight(weight).color(color).horizontalAlign(align).verticalAlign(eui::VerticalAlign::Center)
            .overflow(eui::overflow::Ellipsis).wrap(false).maxLines(1).build();
    }
    void rect(const string& id, float x, float y, float width, float height, float radius, const eui::Color& color) {
        ui.rect(id).position(x*z,y*z).size(width*z,height*z).radius(radius*z).color(color).build();
    }
    void button(const string& id, float x, float y, float width, float height, const string& label,
                bool active, std::function<void()> click, const eui::Color& normal=paper,
                const eui::Color& selected=gold) {
        ui.rect(id).position(x*z,y*z).size(width*z,height*z).radius(height*.5f*z)
            .states(active?selected:normal,active?"#FFC94A":"#FFFFFF","#E8AA27")
            .onClick(std::move(click)).build();
        if (!label.empty()) text(id+".name",x,y,width,height,label,15,active?ink:muted,active?700:400);
    }
    void icon(const string& id, float x, float y, const string& path, float size=20, float angle=0) {
        ui.svg(id).position((x-size*.5f)*z,(y-size*.5f)*z).size(size*z,size*z)
            .source("<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 24 24\">"+path+"</svg>")
            .rotate(angle).build();
    }
    void slider(const string& id, float x, float y, float width, float fraction,
                std::function<void(float)> set) {
        rect(id+".bar",x,y-3,width,6,3,"#D0D0CD");
        rect(id+".filled",x,y-3,width*fraction,6,3,"#EDB32C");
        ui.rect(id+".thumb").position((x+width*fraction-10)*z,(y-10)*z).size(20*z,20*z)
            .radius(10*z).color(ink).border(3*z,paper).build();
        const auto update = [span=width*z,set](const components::MouseEvent& e) {
            set(std::clamp(e.x/span,0.f,1.f));
        };
        components::mouseArea(ui,id+".input").position(x*z,(y-16)*z).size(width*z,32*z)
            .cursor(eui::CursorShape::Hand).dragThreshold(0).onPress(update).onDrag(update).build();
    }
    void preview(const string& id,int slot,int frame,Point center,float scale) {
        auto& cache=s.previews[slot];
        const int key=(((s.engine.settings.coat*16+s.clip)*8+s.dir)*2+(s.page==Bones))*128+frame;
        const int side=slot?144:480;
        if(cache.key!=key) {
            s.engine.sample(cache.bitmap,s.clip,s.dir,frame,s.page==Bones,side);
            cache.key=key;
        }
        cache.image.draw(ui,id.c_str(),cache.bitmap,center,z,192.f*scale/side);
    }
    void header();
    void play();
    void documents();
    void fileDialog();
    void sheet();
    void workshop();
    void library(float x,float y);
    void editor(float x,float y);
};

void Canvas::header() {
    auto* state = &s;
    const auto& settings = s.engine.settings;
    ui.image("logo").position(24*z,18*z).size(40*z,40*z).source("assets/cat.png").contain()
        .onClick([]{ eui::platform::openUrl(cat::website); }).build();
    text("brand",73,12,172,28,"Cat Cursor",21,ink,700,eui::HorizontalAlign::Left);
    ui.text("support").position(73*z,40*z).size(181*z,20*z).text("支持原作 · Bitan Paul ↗")
        .fontSize(12*z).color(muted).verticalAlign(eui::VerticalAlign::Center)
        .onClick([]{ eui::platform::openUrl(cat::website); }).build();
    const float left = (w-544)*.5f;
    constexpr const char* tabs[] = {"试玩", "动作图鉴", "骨骼视图", "创意工坊"};
    for (int i=0;i<4;++i)
        button("tab"+to_string(i),left+94*i,16,90,42,tabs[i],s.page==i,
               [state,i]{ state->select(Page(i)); },clear,paper);
    button("sound",w-413,16,42,42,"",false,[state]{
        state->save(state->engine.settings.coat,!state->engine.settings.sound);
    },clear);
    icon("volume",w-392,37,string(speakerSvg)+(settings.sound?volumeSvg:muteSvg),23);
    for (int i=0; i<7; ++i) {
        const auto id = "coat"+to_string(i);
        const float x = w-363+i*49;
        ui.rect(id).position(x*z,14*z).size(46*z,46*z).radius(23*z)
            .border(2*z,!settings.pack && i==settings.coat ? gold : clear)
            .states(!settings.pack && i==settings.coat?paper:clear,paper,"#FCDA76")
            .onClick([state,i]{ state->save(i,state->engine.settings.sound,true); }).build();
        ui.image(id+".badge").position((x+3)*z,17*z).size(40*z,40*z).radius(20*z)
            .source(string("assets/")+cat::coats[i]+"/badge.png").contain().build();
    }
}

void Canvas::documents() {
    for (int i=0; i<int(s.docs.size()); ++i) {
        const auto& doc=s.docs[i];
        const string id="file"+to_string(i);
        const auto p=doc.p;
        if (s.selected==i) rect(id+".bg",p.x-48,p.y-46,96,94,10,"#FFFFFF99");
        ui.svg(id).position((p.x-24)*z,(p.y-41)*z).size(48*z,60*z).source(fileSvg).build();
        text(id+".kind",p.x-20,p.y+2,40,17,doc.compressed?"ZIP":"TXT",10,muted);
        if (doc.tag>=0) {
            constexpr const char* colors[] = {"#FF6D57","#F1B831","#4ABA81","#5493ED"};
            rect(id+".tag",p.x+13,p.y-41,12,12,6,colors[doc.tag]);
        }
        text(id+".name",p.x-46,p.y+23,92,21,doc.name,13);
    }
}


void Canvas::fileDialog() {
    auto* state=&s;
    const auto& doc=s.docs[s.selected];
    ui.rect("file.dismiss").size(w*z,h*z).color(s.panel==Studio::Menu?clear:"#15151520")
        .onClick([state]{ state->panel=Studio::Closed; }).cursor(eui::CursorShape::Arrow).build();
    if (s.panel == Studio::Menu) {
        const float x=std::min(w-204,s.menuPos.x), y=std::min(h-332,s.menuPos.y);
        ui.rect("menu.bg").position(x*z,y*z).size(188*z,317*z).color(paper).radius(15*z)
            .shadow(16*z,0,5*z,"#15151522").blockPointer().build();
        const char* options[]={"打开","显示简介","重命名","压缩","制作副本","制作替身","移到废纸篓"};
        for (int i=0;i<7;++i) {
            const string id="menu."+to_string(i);
            button(id,x+6,y+7+i*37,176,35,options[i],false,[state,i]{
                switch (i) {
                case 0: state->panel=Studio::Read; break;
                case 1: state->panel=Studio::Info; break;
                case 2:
                    state->draft=state->docs[state->selected].name;
                    state->panel=Studio::Rename;
                    break;
                case 6: state->trash(); break;
                default: state->copyFile(i-3); break;
                }
            },clear);
        }
        constexpr const char* colors[]={"#FF6D57","#F1B831","#4ABA81","#5493ED"};
        for (int i=0;i<4;++i) {
            const float cx=x+20+i*41;
            ui.rect("tag"+to_string(i)).position(cx*z,(y+278)*z).size(24*z,24*z)
                .radius(12*z).color(colors[i]).border(2*z,doc.tag==i?ink:clear)
                .onClick([state,i]{
                    auto& tag=state->docs[state->selected].tag;
                    tag=tag==i ? -1 : i;
                    state->panel=Studio::Closed;
                }).build();
        }
        return;
    }
    const float x=w/2-182, y=h/2-128;
    ui.rect("read.bg").position(x*z,y*z).size(364*z,256*z).radius(19*z)
        .color(paper).shadow(20*z,0,6*z,"#18181822").blockPointer().build();
    button("close",x+12,y+12,32,32,"×",false,[state]{ state->panel=Studio::Closed; },bg);
    const bool rename=s.panel==Studio::Rename;
    text("read.title",x+47,y+12,270,32,rename?"重命名":doc.name,16,ink,700);
    if (rename) {
        components::input(ui,"rename.input").position((x+26)*z,(y+78)*z).size(312*z,44*z)
            .value(s.draft).onChange([state](const string& value){ state->draft=value; }).build();
        button("rename.save",x+240,y+188,96,42,"确定",true,[state]{ state->acceptRename(); });
    } else {
        string body="喵\n喵喵\n喵喵喵\n\n待办事项\n1. 打盹    2. 抓住毛线球    3. 再睡一会儿";
        if (doc.compressed) body="meow.txt\n\n压缩之后，依然是一只小猫。";
        if (s.panel==Studio::Info)
            body=string("类型    ")+(doc.compressed?"ZIP 压缩包":"文本文档")+
                "\n位置    Cat Cursor · 试玩桌面\n\n这是一个虚拟文件，关闭窗口后不会保留。";
        ui.text("read.body").position((x+26)*z,(y+64)*z).size(312*z,177*z).text(body)
            .color(ink).fontSize(15*z).lineHeight(24*z).wrap(true).build();
    }
}

void Canvas::play() {
    auto* state=&s;
    const auto& sc=s.engine.scene;
    const int coat=s.engine.settings.coat;
    auto buttonId=[](PointerButton b){ return b==PointerButton::Right ? 2 : b==PointerButton::Middle ? 1 : 0; };
    const auto pos=[scale=z,w=w,h=h](const components::MouseEvent& e) {
        return Point{std::clamp(e.globalX/scale,16.f,w-16.f), std::clamp(e.globalY/scale,90.f,h-115.f)};
    };
    components::mouseArea(ui,"play.input").position(0,73*z).size(w*z,(h-171)*z)
        .acceptedButtons(PointerButton::Left | PointerButton::Right | PointerButton::Middle)
        .onHover(hidePlayCursor)
        .onPress([state,pos,buttonId](const auto& e) {
            state->press(pos(e),buttonId(e.button),e.modifiers.control);
        })
        .onMove([state,pos](const auto& e) { state->engine.move(pos(e)); })
        .onDrag([state,pos](const auto& e) { state->drag(pos(e)); })
        .onRelease([state,pos,buttonId](const auto& e) {
            state->release(pos(e),buttonId(e.button),e.modifiers.control);
        })
        .onScroll([state](const auto& e){ state->engine.wheel(-100*(e.deltaY?e.deltaY:e.deltaX)); })
        .build();
    documents();
    if (s.docs.empty()) button("restore",w-144,94,120,40,"恢复文件",false,[state]{
        state->docs.push_back({"meow.txt",{state->width-58,130}});
    });
    const bool toy=s.engine.settings.yarn;
    const auto yarn=[&]{ s.yarnImage.draw(ui,"ball",s.renderer.yarn(s.engine),sc.ball,z); };
    if (toy && sc.ballBehind) yarn();
    s.petImage.draw(ui,"play.pet",s.renderer.pet(s.engine),sc.pet,z);
    if (toy && !sc.ballBehind) yarn();

    constexpr const char* actionNames[] = {
        "走动", "左键", "右键", "中键", "拖毛线球", "加载", "滚动", "音量", "轻摇", "猛摇", "休息"
    };
    const float step=(w-20)/11;
    const auto file=string("assets/")+cat::coats[coat]+"/actions.png";
    for (int i=0;i<11;++i) {
        const auto id="action"+to_string(i);
        const float center=10+step*(i+.5f);
        const bool active=sc.clip==actionClips[i] || (i==0 && sc.clip==2) ||
                          (i==10 && sc.clip==5) || (i==4 && sc.dragging);
        button(id,center-step*.5f+3,h-100,step-6,87,"",false,[state,i]{ state->action(i); },clear);
        if (active) rect(id+".selected",center-24,h-51,48,10,5,gold);
        if(s.engine.settings.pack) {
            auto& p=s.actionImages[i];
            if(p.key<0) {
                const int count=s.engine.clipInfo(actionClips[i]).frames;
                s.engine.sample(p.bitmap,actionClips[i],2,int(count*.4f),false,128);
                p.key=i;
            }
            p.image.draw(ui,(id+".pic").c_str(),p.bitmap,{center,h-48},z,.72f);
        } else {
            ui.image(id+".pic").position((center-32)*z,(h-103)*z).size(64*z,64*z)
                .source(file).cover().coverViewport(64*11*z,64*z,64*i*z,0).build();
        }
        text(id+".name",center-step*.5f,h-41,step,24,actionNames[i],14,active?ink:muted,active?700:400);
    }
    if (s.volumeOpen) {
        const float x=10+step*7.5f-139, y=h-142;
        ui.rect("volume.box").position(x*z,(y-24)*z).size(278*z,48*z).radius(24*z)
            .color(paper).shadow(12*z,0,4*z,"#1414141A").blockPointer().build();
        button("volume.mute",x+5,y-19,38,38,"",false,[state]{
            state->volumeMuted=!state->volumeMuted;
            state->engine.volume(state->volumeMuted?-1:state->volume);
        },clear);
        icon("volume.icon",x+24,y,string(speakerSvg)+(s.volumeMuted?muteSvg:volumeSvg));
        slider("volume.slider",x+56,y,153,s.volumeMuted ? 0 : s.volume*.01f,[state](float f){
            const int n=std::lround(f*100);
            if (state->volume!=n || state->volumeMuted) {
                state->volumeMuted=false;
                state->volume=n;
                state->engine.volume(n);
            }
        });
        text("volume.value",x+220,y-14,48,28,s.volumeMuted?"静音":to_string(s.volume)+"%",13);
    }
}

void Canvas::editor(float x,float y) {
    auto* state=&s;
    const auto& model=*s.demo->model;
    auto& action=s.actions[s.demoClip];
    const auto left=eui::HorizontalAlign::Left;
    text("edit.title",x,y,310,40,string("编辑动画  ·  ")+clipNames[s.demoClip],22,ink,700,left);
    text("edit.sourceTitle",x,y+53,310,26,"基础动作",14,muted,500,left);
    const int count=int(model.animations.size());
    const auto name=action.source<0?"静止姿势":model.animations[action.source];
    text("edit.source",x+51,y+84,208,40,name,16,ink,600);
    text("edit.jointTitle",x,y+139,310,26,"骨骼    "+to_string(s.joint+1)+" / "+to_string(model.joints.size()),14,muted,500,left);
    text("edit.joint",x+51,y+170,208,40,model.joints[s.joint],16,ink,600);
    for(int d:{-1,1}) {
        float bx=x+(d<0?0:264);
        string arrow=d<0?"<":">";
        if(count) button("edit.bind"+arrow,bx,y+84,46,40,arrow,false,[state,d,count]{
            auto& source=state->actions[state->demoClip].source;
            source=(source+1+d+count+1)%(count+1)-1;
            state->changed=true;
            state->notice.clear();
        });
        button("edit.joint"+arrow,bx,y+170,46,40,arrow,false,[state,d]{
            int n=int(state->demo->model->joints.size());
            state->joint=(state->joint+d+n)%n;
        });
    }
    const int t=s.timeCode();
    auto a=action.angles(s.joint,t);
    const double values[]={a.x,a.y,a.z};
    for(int i=0;i<3;++i) {
        string axis(1,char('X'+i));
        float top=y+249+43*i;
        text("axis"+axis,x,top-18,30,36,axis,15,ink,700,left);
        slider("rotation"+axis,x+37,top,199,float((values[i]+180)/360),[state,i](float f) {
            state->keyframe(i,std::round(360*f-180));
        });
        button("reset"+axis,x+251,top-16,59,32,to_string(int(std::round(values[i])))+"°",false,
               [state,i]{ state->keyframe(i,0); });
    }
    auto track=action.keys.find(s.joint);
    bool keyed=track!=action.keys.end() && track->second.count(t);
    button("edit.add",x,y+380,149,43,keyed?"更新关键帧":"加关键帧",false,[state]{state->keyframe();});
    button("edit.delete",x+160,y+380,150,43,"删除关键帧",false,[state]{
        auto& keys=state->actions[state->demoClip].keys;
        auto it=keys.find(state->joint);
        if(it!=keys.end() && it->second.erase(state->timeCode())) {
            if(it->second.empty()) keys.erase(it);
            state->changed=true;
            state->playing=false;
        } else state->notice="当前位置没有关键帧";
    },keyed?paper:clear);
    button("edit.cancel",x,y+466,149,46,s.changed?"放弃修改":"返回作品",false,[state]{state->finish(false);});
    button("edit.save",x+160,y+466,150,46,"保存动画",true,[state]{state->finish(true);});

    const float px=x+348;
    button("timeline.play",px,y+466,90,46,s.playing?"暂停":"播放",s.playing,[state]{state->playing=!state->playing;});
    if(track!=action.keys.end()) for(auto& [frame,angles]:track->second)
        rect("timeline.tick"+to_string(frame),px+116+4.27f*frame,y+470,5,10,2,frame==t?ink:gold);
    slider("timeline",px+118,y+489,427,s.demoPhase,[state](float f) {
        state->playing=false;
        state->demoPhase=std::round(f*100)*.01f;
        state->notice.clear();
    });
    text("timeline.time",px+556,y+466,72,46,to_string(t)+"%",16,ink,600);
}

void Canvas::library(float x,float y) {
    auto* state=&s;
    const auto left=eui::HorizontalAlign::Left;
    text("library.title",x,y,180,42,"我的作品  ·  "+to_string(s.ids.size()),22,ink,700,left);
    button("library.refresh",x+222,y,88,40,"刷新",false,[state]{
        state->refreshPacks(state->demo?state->demo->id:"");
    });
    const int total=int(s.ids.size());
    for(int i=s.first;i<std::min(total,s.first+Studio::pageSize);++i) {
        const auto id="pack."+to_string(i);
        const float top=y+62+(i-s.first)*55;
        const bool active=s.engine.settings.pack && s.engine.settings.pack->id==s.ids[i];
        button(id,x,top,310,48,"",s.selectedPack==i,[state,i]{ state->inspect(i); });
        text(id+".id",x+20,top,active?210:270,48,s.ids[i],16,ink,600,left);
        if(active) text(id+".active",x+230,top,66,48,"使用中",13);
    }
    if(!total) {
        text("library.empty",x,y+90,310,36,"还没有本地作品",18,ink,600,left);
        text("library.help1",x,y+139,310,28,"可导入作品文件夹或单个模型",15,muted,400,left);
        text("library.help2",x,y+178,310,28,"模型作品    GLB / glTF",15,ink,600,left);
        text("library.help3",x,y+210,310,28,"模板与帧图    通过清单配置",15,ink,600,left);
        text("library.help4",x,y+272,310,28,"点击下方示例，导出后即可修改。",14,muted,400,left);
    }
    if(s.first>0) button("library.prev",x,y+347,102,38,"上一页",false,[state]{
        state->first-=Studio::pageSize; state->inspect(state->first);
    });
    if(s.first+Studio::pageSize<total)
        button("library.next",x+208,y+347,102,38,"下一页",false,[state]{
            state->first+=Studio::pageSize; state->inspect(state->first);
        });
    button("library.add",x,y+409,150,46,"导入作品",true,[state]{ state->transfer(false); });
    button("library.model",x+160,y+409,150,46,"导入模型",false,[state]{ state->importModel(); });
    button("library.fox",x,y+466,100,46,"模型示例",false,[state]{ state->transfer(false,"ember"); });
    button("library.rig",x+105,y+466,100,46,"骨骼示例",false,[state]{ state->transfer(false,"mint"); });
    button("library.sprite",x+210,y+466,100,46,"帧图示例",false,[state]{ state->transfer(false,"sprout"); });
}

void Canvas::workshop() {
    auto* state=&s;
    const auto left=eui::HorizontalAlign::Left;
    const float x=(w-976)/2, y=(h-560)/2+32;
    if(s.editing) editor(x,y);
    else library(x,y);

    const float px=x+348;
    rect("demo.bg",px,y,628,328,24,paper);
    if(s.demo) {
        text("demo.name",px+26,y+19,382,34,s.demo->name,22,ink,700,left);
        text("demo.author",px+26,y+55,382,24,s.demo->author,14,muted,400,left);
        auto& preview=s.demoPreview;
        const auto& rig=s.demo->rig;
        const auto& model=s.demo->model;
        const auto& frames=s.demo->clips[s.demoClip];
        const string detail=model ? to_string(model->joints.size())+" 根骨骼" : rig ? string(cat::names[rig->base])+"骨骼" :
            frames.empty()?"使用替代动作":to_string(frames.size())+" 帧";
        text("demo.clip",px+380,y+24,222,26,string(clipNames[s.demoClip])+"  ·  "+detail,
             14,muted,400,eui::HorizontalAlign::Right);
        int key=-1;
        if(s.demo->sprite()) {
            const auto& sequence=s.demo->sequence(s.demoClip);
            key=sequence[std::min(sequence.size()-1,size_t(s.demoPhase*sequence.size()))];
        }
        if(model || rig || preview.key!=key) {
            auto& b=preview.bitmap;
            const int side=model?624:312;
            b.width=b.height=side;
            b.x=-side/2; b.y=-side*3/4;
            b.pixels.assign(side*side*4,0);
            if(model) {
                auto& action=(s.editing?s.actions:model->actions)[s.demoClip];
                s.projected=model->draw(b,action,s.demoPhase,(s.demoAngle-.5)*2*pi,s.demoBones,s.editing?s.joint:-1);
            } else if(rig) {
                s.demoCanvas.begin(b);
                s.demoCanvas.preview(rig->base,s.demoClip,(s.demoAngle-.5)*2*pi,s.demoPhase,
                                     s.demoBones,b.width,&*rig);
                s.demoCanvas.end();
            } else s.demo->draw(b,s.demoClip,s.demoPhase,false);
            ++b.revision;
            preview.key=key;
        }
        float foot=y+(model?235:s.demo->sprite()?264:224);
        preview.image.draw(ui,"demo.pet",preview.bitmap,{px+314,foot},z,model?.5f:1.f);
        if(s.editing && s.demoBones) {
            components::mouseArea(ui,"edit.pick").position((px+158)*z,(foot-234)*z).size(312*z,280*z)
                .cursor(eui::CursorShape::Hand).onPress([state,scale=z](const components::MouseEvent& e){
                    float best=17;
                    for(int i=0;i<int(state->projected.size());++i) {
                        Point p=state->projected[i];
                        float dist=std::hypot(e.x/scale-p.x*.5f,e.y/scale-p.y*.5f);
                        if(dist<best) { best=dist; state->joint=i; }
                    }
                }).build();
        }
        if(!s.demo->sprite()) {
            button("demo.turn",px+20,y+275,108,38,"自动转向",s.demoTurn,
                   [state]{ state->demoTurn=!state->demoTurn; },bg);
            slider("demo.angle",px+160,y+294,308,s.demoAngle,[state](float f){
                state->demoTurn=false;
                state->demoAngle=f;
            });
            button("demo.bones",px+500,y+275,108,38,"显示骨骼",s.demoBones,
                   [state]{ state->demoBones=!state->demoBones; },bg);
        }
        for(int i=0;i<16;++i) {
            const float bx=px+(i%8)*79,by=y+348+(i/8)*50;
            const string id="demo.action"+to_string(i);
            button(id,bx,by,74,41,clipNames[i],s.demoClip==i,[state,i]{
                state->demoClip=i; state->demoPhase=0;
            },s.demo->sprite() && s.demo->clips[i].empty()?clear:paper);
        }
        if(!s.editing && !s.ids.empty()) {
            if(model) button("demo.edit",px,y+466,154,46,"编辑动画",false,[state]{ state->edit(); });
            button("demo.export",px+298,y+466,146,46,"导出作品",false,[state]{ state->transfer(true); });
            button("demo.use",px+456,y+466,172,46,"使用作品",true,[state]{ state->applyPack(); });
        } else if(!s.editing) text("demo.example",px,y+466,628,46,"示例预览   ·   点击左侧「骨骼示例」添加到本地",15,muted);
    } else text("demo.failed",px,y+143,628,42,"无法预览作品",18,muted);
    text("library.notice",x,y+526,976,34,s.notice.empty()?
        (s.editing?"点选关节，拖动时间轴定位。调整转角会自动打帧，点击角度数值可归零。":
        "选择顶部任一内置角色即可切回。分享时请发送完整的作品文件夹。"):s.notice,15,muted,400,left);
}

void Canvas::sheet() {
    auto* state=&s;
    const auto spr=s.sprite();
    const int frame=s.current(spr.frames);
    const float col=std::min(470.f,w*.434f);
    const float x=w-30-col, center=x/2, middle=(h-80)/2;
    const float y=middle-220;
    const float radius=std::min(205.f,center*.7f);
    const float ground=middle+99;
    ui.svg("ground").position((center-radius)*z,(ground-radius*.36f)*z)
        .size(radius*2*z,radius*.72f*z)
        .source(R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 200 72"><ellipse cx="100" cy="36" rx="100" ry="36" fill="#DEDEDB"/></svg>)").build();
    for (int i=0; i<8; ++i) {
        const float a=i*pi*.25f;
        const float px=center+radius*.9f*std::sin(a);
        const float py=ground+radius*.32f*std::cos(a);
        rect("floor"+to_string(i),px-6,py-3,12,6,3,i==s.dir?gold:"#BDBDB8");
    }
    preview("sheet.pet",0,frame,{center,ground},std::min(2.7f,(middle+23)/139));
    const float step=col*.25f;
    for (int i=0; i<16; ++i) {
        button("clip"+to_string(i),x+step*(i%4),y+49*(i/4),step-7,42,clipNames[i],s.clip==i,
               [state,i]{ state->clip=i; state->phase=0; });
    }
    for (int i=0; i<3; ++i) {
        const float left=x+53*i;
        button("player"+to_string(i),left,y+213,46,42,"",false,[state,i]{
            if (i==1) state->paused=!state->paused;
            else state->step(i-1);
        });
        icon("player.icon"+to_string(i),left+23,y+234,i==1?(s.paused?playSvg:pauseSvg):nextSvg,
             19,i?0:pi);
    }
    text("frame",x+170,y+213,col-180,42,"第 "+to_string(frame+1)+" 帧  /  共 "+to_string(spr.frames)+" 帧",
         15,muted,400,eui::HorizontalAlign::Left);
    slider("scrub",x+7,y+276,col-22,float(frame)/std::max(1,spr.frames-1),[state,n=spr.frames](float f){
        state->seek(int(std::lround(f*(n-1))));
    });
    constexpr int directions[]={5,4,3,6,-1,2,7,0,1};
    for (int i=0;i<9;++i) {
        const int d=directions[i];
        const float dx=x+48*(i%3), dy=y+308+48*(i/3);
        if (d<0) {
            rect("direction.center",dx+17,dy+17,8,8,4,"#BCBCB8");
            continue;
        }
        button("direction"+to_string(d),dx,dy,42,42,"",s.dir==d,[state,d]{ state->dir=d; });
        icon("arrow"+to_string(d),dx+21,dy+21,arrowSvg,20,-d*pi*.25f);
    }
    const char* rates[]={"0.25×","0.5×","1×"};
    const float rateW=(col-168)/3;
    for (int i=0;i<3;++i)
        button("rate"+to_string(i),x+168+rateW*i,y+331,rateW-7,41,rates[i],s.speed==i,
               [state,i]{ state->speed=i; });
    button("bones",x+168,y+385,138,41,s.page==Bones?"隐藏骨骼":"显示骨骼",s.page==Bones,
           [state]{ state->select(state->page==Bones?Sheet:Bones); });

    // An eight-cell sliding window makes every frame directly selectable even
    // for long clips, and only the current direction's texture is needed.
    rect("film.line",28,h-163,w-56,1,0,"#D4D4D0");
    const int first=frame/8*8, shown=std::min(spr.frames-first,8);
    const float cell=(w-56)/8;
    const auto& settings=s.engine.settings;
    const string title=settings.pack && (!settings.pack->sprite() || s.page!=Bones) ? settings.pack->name : cat::names[settings.coat];
    text("film.action",28,h-151,330,27,title+"   /   "+clipNames[s.clip],
         17,ink,700,eui::HorizontalAlign::Left);
    text("film.hint",w-480,h-151,450,27,"空格键播放或暂停    ·    左右键逐帧查看",13,muted,400,eui::HorizontalAlign::Right);
    for (int i=0;i<shown;++i) {
        const int n=first+i;
        const float left=28+cell*i;
        const string id="film"+to_string(i);
        ui.rect(id).position(left*z,(h-115)*z).size((cell-8)*z,100*z)
            .radius(14*z).border(2*z,n==frame?gold:clear)
            .states(n==frame?paper:clear,"#FFFFFF99","#FFDB75")
            .onClick([state,n]{ state->seek(n); }).build();
        preview(id+".image",i+1,n,{left+cell*.5f-4,h-36},.57f);
        text(id+".index",left+6,h-113,25,24,to_string(n+1),11,muted);
    }
}

DslAppConfig& studioConfig() {
    static DslAppConfig config=DslAppConfig{}
        .title("Cat Cursor Studio").pageId("catcursor-studio")
        .iconPath("assets/cat.png").logicalWindowSize(1100,740).minWindowSize(740,500)
        .clearColor(bg).fps(60)
#ifdef _WIN32
        .textFont("C:/Windows/Fonts/msyh.ttc")
#endif
        .onStart(start)
        .onShutdown([]{
#ifdef __linux__
            channel.stop();
#endif
            studio.reset();
        })
        .onKeyEvent([](const eui::KeyEvent& e){ if (studio) studio->key(e); });
    return config;
}

} // namespace

const DslAppConfig& dslAppConfig() { return studioConfig(); }

void compose(eui::Ui& ui, const eui::Screen& screen) {
    if (!studio || screen.width<1 || screen.height<1) return;
    cat::FrameTimer timer("studio-compose");
#ifdef __linux__
    channel.handle();
#endif
    auto& s=*studio;
    const float scale=std::min({1.25f, screen.width/1050, screen.height/716});
    const float w=screen.width/scale, h=screen.height/scale;
    s.resize(w,h);
    // Pausing the gallery removes onFrame altogether.
    if (s.page==Play) studioConfig().fps(std::clamp(1000.f/s.engine.delay(),20.f,60.f));
    else if(s.page==Workshop) studioConfig().fps(30);
    else {
        const auto sprite=s.sprite();
        studioConfig().fps(std::clamp(speeds[s.speed]*sprite.frames/sprite.duration,12.f,45.f));
    }
    auto backdrop=ui.rect("background");
    backdrop.size(screen.width,screen.height).color(bg);
    if (s.page==Play || s.page==Workshop || !s.paused) backdrop.onFrame([state=&s](float dt){ state->tick(dt); });
    backdrop.build();
    Canvas canvas{ui,s,scale,w,h};
    if (s.page==Play) canvas.play();
    else if (s.page==Workshop) canvas.workshop();
    else canvas.sheet();
    canvas.header();
    if (s.panel!=Studio::Closed && s.selected>=0) canvas.fileDialog();
    timer.finish(s.page==Play ? s.engine.scene.clip : s.clip);
}

} // namespace app

