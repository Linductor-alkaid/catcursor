#pragma once
#include "engine.h"
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <algorithm>
#include <cmath>

namespace cat::tray {
enum { Toggle=1, Exit, Recall, Sound, Yarn, Support, Coat=10, Scale=20, Cursor=30, View=40, Action=50 };
inline constexpr int sizes[] = {50,75,100,125,150,200};

enum class Icon { None, Brand, Rule, Pet, Size, Pointer, Speaker, Ball, Reset, Play, Grid, Pause, Quit };
struct Row {
    std::wstring text;
    int id=0;
    Icon icon=Icon::None;
    std::wstring hint;
    bool checked=false;
    int portrait=-1;
    bool group() const { return icon==Icon::Pet || icon==Icon::Size || icon==Icon::Pointer ||
                                 (id==Action && icon==Icon::Play) || icon==Icon::Grid; }
    bool toggle() const { return id==Sound || id==Yarn; }
};

struct Panel {
    std::vector<Row> rows;
    std::vector<RECT> bounds;
    int width{}, height{}, selected=-1;
    float zoom=1;
    int px(float n) const { return int(std::nearbyint(n*zoom)); }
    int hit(POINT pt) const {
        for (int i=0;i<int(rows.size());++i)
            if (rows[i].id && PtInRect(&bounds[i],pt)) return i;
        return -1;
    }
};

class Menu {
    struct Runtime {
        ULONG_PTR token{};
        Runtime() {
            Gdiplus::GdiplusStartupInput input;
            Gdiplus::GdiplusStartup(&token,&input,nullptr);
        }
        ~Runtime() { if(token) Gdiplus::GdiplusShutdown(token); }
    } runtime;
    std::array<std::unique_ptr<Gdiplus::Bitmap>,std::size(coats)> badges;
    std::array<HFONT,5> fonts{};
    bool dark, paused;
    float scale;
    int workHeight;
    Gdiplus::Color color(unsigned light,unsigned night) const {
        return Gdiplus::Color(0xff000000u | (dark?night:light));
    }
    Gdiplus::Bitmap* badge(int index);
    void paintRow(HDC dc,const Panel& panel,int index);
    void layout(Panel& panel);
public:
    Panel root, child;
    Menu(const Settings& s,bool paused,bool hotkey,bool dark,float scale,int workHeight);
    ~Menu();
    void populate(int id,const Settings& s);
    bool paint(HDC dc,const Panel& panel);
};

// Both windows share the desktop message pump. Destruction and command dispatch
// happen after the window procedure returns, even for focus changes and hotkeys.
class Popup {
    const Settings settings;
    RECT work;
    bool dark;
    Menu menu;
    HWND root{},child{};
    int command=-1;
    bool inChild=false;
    static LRESULT CALLBACK procedure(HWND,UINT,WPARAM,LPARAM);
    HWND create(HWND owner,const Panel& panel,POINT position,bool submenu);
    void select(Panel& panel,int index);
    void hideChild();
    void openChild(bool keyboard);
    void activate(Panel& panel);
    void key(WPARAM key);
    void paint(HWND hwnd,const Panel& panel);
public:
    Popup(const Settings& settings,bool paused,bool hotkey,float scale,RECT work);
    ~Popup();
    Popup(const Popup&)=delete;
    Popup& operator=(const Popup&)=delete;
    bool show(HWND host,POINT position);
    int result() const { return command; }
};
} // namespace cat::tray
