#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace cat {
inline constexpr const char* coats[] = {"black","orange","dog","pug","dachshund","hamster","rabbit"};
inline constexpr const char* names[] = {"黑猫","橘色虎斑猫","棕色小狗","巴哥犬","腊肠犬","金丝熊","灰兔"};
inline constexpr const char* labels[] = {"走动","左爪","右爪","双爪","拖毛线球","加载","翻滚","叫一声","轻摇 · 打呼噜","猛摇 · 转晕","趴下休息"};
inline constexpr const char* website = "https://cat-cursor-xi.vercel.app/";

namespace workshop { struct Pack; struct RigStyle; }
struct Settings {
    int coat = 0;
    bool sound = true, yarn = true;
    int scale = 100, cursor = 1;
    std::shared_ptr<const workshop::Pack> pack;
    const workshop::RigStyle* rigStyle() const;
    int baseCoat() const;
    void load();
    bool save() const;
};
struct Point { float x=0, y=0; };
struct Area { float left, top, right, bottom; };
struct ClipInfo { int frames; float duration; };
struct Scene {
    Point pet, ball, pointer;
    std::vector<Point> tail;
    float scale=1, radius=20, flash=0, yaw=0, grip=0, lift=0;
    int clip=0, volume=-2; // -2 hidden, -1 mute
    bool dragging=false, ballBehind=false;
    unsigned hits=0, revision=0, ballRevision=0;
    int sleepFrame=-1;
};
struct Bitmap;
class Engine {
public:
    Settings settings;
    Scene scene;
    Engine();
    ~Engine();
    // The pet can follow the pointer into a taskbar while the ball stays
    // inside the usable work areas. Other hosts use the same bounds for both.
    void bounds(std::vector<Area> areas, float dpi=1, Area screen={});
    void reset(Point cursor);
    void recall(Point center, bool flash=true);
    void move(Point p);
    bool hit(Point p) const;
    void button(Point p, int button, bool down, bool ctrl=false); // 0 left,1 middle,2 right
    void hold(bool grab);
    ClipInfo clipInfo(int clip) const;
    ClipInfo clipInfo(int clip,bool bones) const;
    void sample(Bitmap& bitmap,int clip,int direction,int frame,bool bones,int side);
    void wheel(float delta);
    void volume(int percent);
    void busy(bool on);
    void action(int index); // 0 through 10
    void stopAudio();
    void tick(float elapsedSeconds);
    int delay() const; // recommended milliseconds before next tick
private:
    friend class Renderer;
    void paint(Bitmap& bitmap, bool yarn) const;
    struct State;
    std::unique_ptr<State> state;
};
// Small, premultiplied BGRA images. Offsets are relative to pet/ball center.
struct Bitmap {
    int width=0, height=0, x=0, y=0;
    std::vector<uint8_t> pixels;
    unsigned revision=0;
};
class Renderer {
public:
    Renderer();
    ~Renderer();
    const Bitmap& pet(const Engine& engine);
    const Bitmap& yarn(const Engine& engine);
private:
    struct Cache;
    std::unique_ptr<Cache> cache;
};
} // namespace cat
