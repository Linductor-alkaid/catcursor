#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include "desktop.h"
#include "win_pointer.h"
#include <windowsx.h>
#include <shellapi.h>
#include <shellscalingapi.h>
#include <wtsapi32.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <dwmapi.h>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <optional>
#include <stdexcept>

namespace cat {
namespace {

using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;
constexpr wchar_t windowClass[] = L"CatCursorXi.Native";
constexpr UINT trayEvent = WM_APP + 1;
constexpr UINT volumeEvent = WM_APP + 2;
constexpr int sizes[] = {50,75,100,125,150,200};
constexpr const wchar_t* views[] = {L"--play", L"--sheet", L"--bones"};
constexpr const char* commands[] = {"exit", "toggle", "recall", "show", "sheet", "bones", "active"};

// Windows 8 起桌面 z 序按 band（ZBID_*）分层，band 之间不能交错：开始菜单、搜索、
// 通知中心、控制中心等系统浮层位于比普通置顶窗口更高的 band，普通进程用
// SetWindowPos(HWND_TOPMOST) 只能在自己 band 内重新排队，永远压不过它们。
// 只有带 uiAccess="true" 清单、经 Authenticode 签名并安装在 Program Files 等安全
// 目录的进程才能拿到 UIAccess 令牌，被允许把窗口直接建进最高的 ZBID_UIACCESS(2)；
// 普通进程调用返回 ERROR_ACCESS_DENIED，这里静默回退到桌面 band。
constexpr DWORD uiAccessBand = 2;
using CreateWindowInBandExFn = HWND(WINAPI*)(DWORD,LPCWSTR,LPCWSTR,DWORD,int,int,int,int,
                                             HWND,HMENU,HINSTANCE,LPVOID,DWORD,DWORD);

CreateWindowInBandExFn createInBandApi() {
    static const auto api = [] {
        HMODULE user32 = GetModuleHandleW(L"user32.dll");
        return user32 ? reinterpret_cast<CreateWindowInBandExFn>(
            GetProcAddress(user32, "CreateWindowInBandEx")) : nullptr;
    }();
    return api;
}

// 返回窗口是否成功进入 ZBID_UIACCESS band。普通构建或未签名运行时回退到
// CreateWindowExW，行为与以前完全一致（只是普通桌面 band 的置顶窗口）。
HWND createOverlay(DWORD exStyle, LPCWSTR cls, LPCWSTR title, bool& uiBand) {
    uiBand = false;
    if (auto create = createInBandApi()) {
        if (HWND hwnd = create(exStyle, cls, title, WS_POPUP, 0, 0, 1, 1,
                               nullptr, nullptr, GetModuleHandleW(nullptr), nullptr,
                               uiAccessBand, 0)) {
            uiBand = true;
            return hwnd;
        }
    }
    return CreateWindowExW(exStyle, cls, title, WS_POPUP, 0, 0, 1, 1,
                           nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
}


std::wstring wide(const std::string& text) {
    std::wstring result(MultiByteToWideChar(CP_UTF8,0,text.c_str(),int(text.size()),nullptr,0),0);
    MultiByteToWideChar(CP_UTF8,0,text.c_str(),int(text.size()),result.data(),int(result.size()));
    return result;
}

std::wstring executable() {
    std::wstring path(32768,0);
    path.resize(GetModuleFileNameW(nullptr,path.data(),DWORD(path.size())));
    if (path.empty()) throw std::runtime_error("Executable path unavailable");
    return path;
}

Point mouse() {
    POINT p{};
    GetCursorPos(&p);
    return {float(p.x),float(p.y)};
}
POINT pixel(Point p) { return {LONG(std::round(p.x)),LONG(std::round(p.y))}; }
bool ctrl() { return GetAsyncKeyState(VK_CONTROL) < 0; }

struct KernelHandle {
    HANDLE h{};
    ~KernelHandle() { if (h) CloseHandle(h); }
};
const std::wstring& sessionName() {
    // Give the smoke harness a private control channel even when a regular
    // desktop is running. Test control requests can never fall back to it.
    static const auto name=[] {
        std::wstring key=L"Local\\CatCursorXi";
        wchar_t value[33]{};
        if(GetEnvironmentVariableW(L"CATCURSOR_TEST_SESSION",value,33)==32 &&
           wcsspn(value,L"0123456789abcdef")==32) key+=std::wstring(L".Test.")+value;
        return key;
    }();
    return name;
}
std::wstring eventName(int index) {
    return sessionName()+L".Controls."+wide(commands[index]);
}
int signal(int index) {
    const bool query = index == 6;
    KernelHandle event{OpenEventW(query ? SYNCHRONIZE : EVENT_MODIFY_STATE,FALSE,eventName(index).c_str())};
    if (!event.h) return 1;
    if (query) return WaitForSingleObject(event.h,0)==WAIT_OBJECT_0 ? 0 : 2;
    return SetEvent(event.h) ? 0 : 1;
}

// Out-of-context WinEvents arrive on the message thread. A popup can
// appear between frames (especially during sleep). Repair the stack once
// after draining the queue, never from the potentially reentrant callback.
class OrderEvents {
    inline static thread_local bool pending=false;
    static constexpr DWORD types[]={EVENT_SYSTEM_FOREGROUND,EVENT_SYSTEM_MENUPOPUPSTART,
                                    EVENT_OBJECT_SHOW,EVENT_OBJECT_UNCLOAKED,EVENT_OBJECT_REORDER};
    HWINEVENTHOOK hooks[std::size(types)]{};
    static void CALLBACK changed(HWINEVENTHOOK,DWORD event,HWND w,LONG object,LONG child,DWORD,DWORD) {
        if (pending) return;
        if (event==EVENT_OBJECT_SHOW || event==EVENT_OBJECT_UNCLOAKED) {
            if (object!=OBJID_WINDOW || child!=CHILDID_SELF || !w || GetAncestor(w,GA_ROOT)!=w) return;
        } else if (event==EVENT_OBJECT_REORDER && w!=GetDesktopWindow() && object!=OBJID_WINDOW) return;
        pending=true;
    }
public:
    bool start(DWORD pid=0) {
        bool ok=true;
        for (size_t i=0;i<std::size(types);++i) {
            hooks[i]=SetWinEventHook(types[i],types[i],nullptr,changed,pid,0,
                WINEVENT_OUTOFCONTEXT | (pid ? 0 : WINEVENT_SKIPOWNPROCESS));
            if (!hooks[i]) ok=false;
        }
        return ok;
    }
    bool take() {
        const bool result=pending;
        pending=false;
        return result;
    }
    ~OrderEvents() {
        for (auto hook:hooks) if (hook) UnhookWinEvent(hook);
    }
};

// Each actor has its own small layered window. Don't upload another bitmap
// when a frame is merely moving. No allocation depends on monitor resolution.
class Layer {
    HDC dc = CreateCompatibleDC(nullptr);
    HGDIOBJ original{};
    HBITMAP bitmap{};
    void* bits{};
    int w=0, h=0;
    unsigned revision=0;
    POINT last{};
    bool transparent = true;
    struct Retry { HWND window{}; DWORD time{}; };
    std::array<Retry,8> blocked{};
    unsigned nextRetry=0;
public:
    HWND hwnd{};
    bool uiBand = false; // 窗口位于 ZBID_UIACCESS，能盖住 shell 浮层
    ~Layer() {
        if (hwnd) DestroyWindow(hwnd);
        if (original) SelectObject(dc,original);
        if (bitmap) DeleteObject(bitmap);
        if (dc) DeleteDC(dc);
    }
    void create(const wchar_t* title, const wchar_t* cls=windowClass) {
        hwnd = createOverlay(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE |
                             WS_EX_TRANSPARENT | WS_EX_TOPMOST,cls,title,uiBand);
        if (!dc || !hwnd) throw std::runtime_error("Cannot create desktop layer");
        // Keep the overlay out of the group DWM fades during desktop Peek.
        const BOOL excluded=TRUE;
        DwmSetWindowAttribute(hwnd,DWMWA_EXCLUDED_FROM_PEEK,&excluded,sizeof(excluded));
    }
    void passThrough(bool pass) {
        if (pass == transparent) return;
        LONG_PTR ex = GetWindowLongPtrW(hwnd,GWL_EXSTYLE);
        SetWindowLongPtrW(hwnd,GWL_EXSTYLE,pass ? ex | WS_EX_TRANSPARENT : ex & ~WS_EX_TRANSPARENT);
        transparent = pass;
    }
    void hide() { if (IsWindowVisible(hwnd)) ShowWindow(hwnd,SW_HIDE); }
    bool below(HWND panel) const {
        if (!panel) return false;
        HWND next=hwnd;
        for (int i=0;i<128;++i) {
            next=GetWindow(next,GW_HWNDPREV);
            if (!next) return false;
            if (next==panel) return true;
        }
        return false;
    }
    void raise() {
        SetWindowPos(hwnd,HWND_TOPMOST,0,0,0,0,
                     SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOOWNERZORDER);
    }
    bool keepOnTop(HWND sibling) {
        // TOPMOST is a group. Another popup can be above this window without
        // clearing WS_EX_TOPMOST. Correct only the z-order, never the pose.
        if (!(GetWindowLongPtrW(hwnd,GWL_EXSTYLE)&WS_EX_TOPMOST)) {
            raise();
            return true;
        }
        const RECT image{last.x,last.y,last.x+w,last.y+h};
        HWND above=hwnd;
        const DWORD now=GetTickCount();
        for (int i=0;i<128;++i) {
            above=GetWindow(above,GW_HWNDPREV);
            if (!above) break;
            if (above==sibling || !IsWindowVisible(above) || IsIconic(above)) continue;
            RECT other{},overlap{};
            if (!GetWindowRect(above,&other) || !IntersectRect(&overlap,&other,&image)) continue;
            // A higher shell band may stay above normal topmost windows.
            // Avoid reordering every animation frame in that case.
            // Skip only this blocker. A regular popup can still be between
            // an unraisable shell window and the pet during the cooldown.
            if (std::any_of(blocked.begin(),blocked.end(),[&](const Retry& item) {
                    return item.window==above && now-item.time<500;
                })) continue;
            DWORD cloaked{};
            if (SUCCEEDED(DwmGetWindowAttribute(above,DWMWA_CLOAKED,&cloaked,sizeof(cloaked))) && cloaked)
                continue;
            raise();
            if (below(above)) blocked[nextRetry++%blocked.size()]={above,now};
            return true;
        }
        return false;
    }
    void draw(const Bitmap& b, Point center) {
        if (b.width<=0 || b.height<=0) { hide(); return; }
        POINT dst = pixel(center);
        dst.x += b.x;
        dst.y += b.y;
        const bool changedSize = w!=b.width || h!=b.height;
        if (changedSize) {
            BITMAPINFO info{};
            info.bmiHeader = {sizeof(BITMAPINFOHEADER), b.width, -b.height, 1, 32, BI_RGB};
            HBITMAP replacement = CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);
            if (!replacement) throw std::runtime_error("Cannot allocate desktop bitmap");
            HGDIOBJ old = SelectObject(dc,replacement);
            if (!original) original = old;
            if (bitmap) DeleteObject(bitmap);
            bitmap = replacement;
            w = b.width;
            h = b.height;
        }
        if (changedSize || revision != b.revision) {
            if (size_t(w)*h*4 != b.pixels.size()) throw std::runtime_error("Invalid desktop bitmap");
            memcpy(bits,b.pixels.data(),b.pixels.size());
            SIZE size{w,h};
            POINT origin{};
            BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
            if (!UpdateLayeredWindow(hwnd,nullptr,&dst,&size,dc,&origin,0,&blend,ULW_ALPHA))
                throw std::runtime_error("Cannot update desktop layer");
            revision = b.revision;
        } else if (dst.x != last.x || dst.y != last.y) {
            SetWindowPos(hwnd,nullptr,dst.x,dst.y,0,0,SWP_NOZORDER|SWP_NOACTIVATE|SWP_NOSIZE);
        }
        last = dst;
        if (!IsWindowVisible(hwnd)) ShowWindow(hwnd,SW_SHOWNOACTIVATE);
    }
};

// 光标下方属于其他进程的顶层窗口根。UIAccess band 下毛线球窗口本身可能位于
// 开始菜单等系统面板之上，WindowFromPoint 会先命中本进程窗口；此时沿 z 序向下
// 找到下一个可见、可用且包含该点的顶层窗口再判断。
HWND foreignRootAt(POINT p) {
    const DWORD self = GetCurrentProcessId();
    HWND hit = WindowFromPoint(p);
    for (int step = 0; hit && step < 128; ++step) {
        DWORD owner{};
        GetWindowThreadProcessId(hit, &owner);
        if (owner != self) return GetAncestor(hit, GA_ROOT);
        HWND next{};
        for (HWND w = GetWindow(hit, GW_HWNDNEXT); w; w = GetWindow(w, GW_HWNDNEXT)) {
            if (!IsWindowVisible(w) || !IsWindowEnabled(w) || IsIconic(w)) continue;
            RECT r{};
            if (!GetWindowRect(w, &r) || !PtInRect(&r, p)) continue;
            next = w;
            break;
        }
        hit = next;
    }
    return nullptr;
}

// Preserve clicks on system controls if a flyout opens under the interactive
// yarn. This affects hit testing only, never the pet or its coordinates.
bool shellControlAt(POINT p) {
    const HWND root=foreignRootAt(p);
    DWORD pid{};
    if (!root || !GetWindowThreadProcessId(root,&pid) || pid==GetCurrentProcessId()) return false;
    static HWND previous{};
    static DWORD owner{};
    static bool result{};
    if (previous==root && owner==pid) return result;
    previous=root;
    owner=pid;
    wchar_t cls[128]{};
    GetClassNameW(root,cls,128);
    for (auto name : {L"Shell_TrayWnd",L"Shell_SecondaryTrayWnd",L"#32768",L"NotifyIconOverflowWindow",
                      L"TaskListThumbnailWnd",L"TaskListOverlayWnd",L"XamlExplorerHostIslandWindow",
                      L"ControlCenterWindow",L"ControlCenterWindowClass",L"TopLevelWindowForOverflowXamlIsland"})
        if (!wcscmp(name,cls)) return result=true;
    KernelHandle process{OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid)};
    wchar_t path[MAX_PATH];
    DWORD size=MAX_PATH;
    if (process.h && QueryFullProcessImageNameW(process.h,0,path,&size)) {
        const auto slash=wcsrchr(path,L'\\');
        const auto app=slash ? slash+1 : path;
        for (auto host : {L"ShellExperienceHost.exe",L"ShellHost.exe",L"StartMenuExperienceHost.exe",
                          L"SearchHost.exe",L"SearchApp.exe",L"SearchUI.exe",L"TextInputHost.exe",
                          L"ShellExperienceHostBroker.exe",L"Widgets.exe",L"WidgetService.exe"})
            if (!_wcsicmp(app,host)) return result=true;
        if (!_wcsicmp(app,L"explorer.exe") && !wcscmp(cls,L"Windows.UI.Core.CoreWindow"))
            return result=true;
    }
    return result=false;
}

// The callback never touches the UI or animation engine from the audio thread.
class VolumeCallback final : public IAudioEndpointVolumeCallback {
    LONG refs = 1;
    HWND target;
public:
    explicit VolumeCallback(HWND window) : target(window) {}
    ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&refs); }
    ULONG STDMETHODCALLTYPE Release() override {
        const LONG count = InterlockedDecrement(&refs);
        if (!count) delete this;
        return count;
    }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void** out) override {
        if (!out) return E_POINTER;
        *out = nullptr;
        if (id != __uuidof(IUnknown) && id != __uuidof(IAudioEndpointVolumeCallback))
            return E_NOINTERFACE;
        *out = static_cast<IAudioEndpointVolumeCallback*>(this);
        AddRef();
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnNotify(PAUDIO_VOLUME_NOTIFICATION_DATA change) override {
        if (change) PostMessageW(target,volumeEvent,0,
            change->bMuted ? -1 : int(std::lround(100*change->fMasterVolume)));
        return S_OK;
    }
};
struct Volume {
    IMMDeviceEnumerator* devices{};
    IAudioEndpointVolume* endpoint{};
    VolumeCallback* notify{};
    std::wstring id;
    void detach() {
        if (endpoint) {
            endpoint->UnregisterControlChangeNotify(notify);
            endpoint->Release();
            endpoint = nullptr;
        }
        id.clear();
    }
    ~Volume() {
        detach();
        if (notify) notify->Release();
        if (devices) devices->Release();
    }
    void refresh(HWND window) {
        if (!devices && FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,
                                                IID_PPV_ARGS(&devices)))) return;
        IMMDevice* device{};
        if (FAILED(devices->GetDefaultAudioEndpoint(eRender,eConsole,&device))) { detach(); return; }
        LPWSTR key{};
        if (SUCCEEDED(device->GetId(&key))) {
            if (id != key) {
                detach();
                if (!notify) notify = new VolumeCallback(window);
                if (SUCCEEDED(device->Activate(__uuidof(IAudioEndpointVolume),CLSCTX_ALL,nullptr,
                                                reinterpret_cast<void**>(&endpoint)))) {
                    if (SUCCEEDED(endpoint->RegisterControlChangeNotify(notify))) id = key;
                    else detach();
                }
            }
            CoTaskMemFree(key);
        }
        device->Release();
    }
};

BOOL CALLBACK collectArea(HMONITOR monitor,HDC,LPRECT,LPARAM output) {
    MONITORINFO info{sizeof(info)};
    if (GetMonitorInfoW(monitor,&info)) {
        const RECT& r = info.rcWork;
        reinterpret_cast<std::vector<Area>*>(output)->push_back(
            {float(r.left),float(r.top),float(r.right),float(r.bottom)});
    }
    return TRUE;
}

float scaleFor(HMONITOR monitor) {
    UINT x=96,y=96;
    if (SUCCEEDED(GetDpiForMonitor(monitor,MDT_EFFECTIVE_DPI,&x,&y))) return x/96.f;
    return 1;
}

const std::filesystem::path& studioPath() {
    static const auto app = std::filesystem::path(executable()).parent_path() / L"CatCursorStudio.exe";
    return app;
}

HWND studioWindow() {
    if (HWND existing=FindWindowW(nullptr,L"Cat Cursor Studio")) {
        DWORD owner{};
        GetWindowThreadProcessId(existing,&owner);
        KernelHandle process{OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,owner)};
        wchar_t path[32768];
        DWORD length=32768;
        if (process.h && QueryFullProcessImageNameW(process.h,0,path,&length) &&
            !_wcsicmp(studioPath().c_str(),path)) return existing;
    }
    return nullptr;
}

bool closeStudio() {
    HWND window=studioWindow();
    return window && PostMessageW(window,WM_CLOSE,0,0);
}

bool launchStudio(int tab) {
    if (HWND existing=studioWindow()) {
        PostMessageW(existing,WM_APP+120,WPARAM(tab),0);
        if (IsIconic(existing)) ShowWindowAsync(existing,SW_RESTORE);
        SetForegroundWindow(existing);
        return true;
    }
    return INT_PTR(ShellExecuteW(nullptr,L"open",studioPath().c_str(),views[tab],nullptr,SW_SHOWNORMAL))>32;
}

bool studioActive() {
    static HWND previous{};
    static DWORD parent{};
    static bool result{};
    const HWND window = GetForegroundWindow();
    DWORD pid{};
    GetWindowThreadProcessId(window,&pid);
    if (window==previous && pid==parent) return result;
    previous = window;
    parent = pid;
    KernelHandle process{OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid)};
    wchar_t path[32768];
    DWORD length = 32768;
    result = process.h && QueryFullProcessImageNameW(process.h,0,path,&length) &&
        !_wcsicmp(studioPath().c_str(),path);
    return result;
}

enum { Toggle=1, Exit, Recall, Sound, Yarn, Support, Coat=10, Scale=20, Cursor=30, View=40, Action=50 };
int contextMenu(HWND host, const Settings& settings, bool paused, bool hotkey) {
    HMENU root = CreatePopupMenu();
    auto submenu = [root](const wchar_t* title) {
        HMENU menu = CreatePopupMenu();
        AppendMenuW(root,MF_POPUP,UINT_PTR(menu),title);
        return menu;
    };
    auto item = [](HMENU menu, int id, const wchar_t* title, bool checked=false){
        AppendMenuW(menu,MF_STRING | (checked ? MF_CHECKED : 0),id,title);
    };
    auto divide = [&]{ AppendMenuW(root,MF_SEPARATOR,0,nullptr); };
    AppendMenuW(root,MF_DISABLED|MF_GRAYED,0,L"Cat Cursor  ·  EUI-NEO");
    divide();
    auto coatsMenu = submenu(L"切换角色");
    for (int i=0; i<int(std::size(names)); ++i) item(coatsMenu,Coat+i,wide(names[i]).c_str(),i==settings.coat);
    auto sizeMenu = submenu(L"宠物大小");
    for (int i=0; i<int(std::size(sizes)); ++i)
        item(sizeMenu,Scale+i,(std::to_wstring(sizes[i])+L"%").c_str(),sizes[i]==settings.scale);
    auto cursorMenu = submenu(L"指针样式");
    item(cursorMenu,Cursor,L"系统箭头",settings.cursor==0);
    item(cursorMenu,Cursor+1,L"仅显示宠物",settings.cursor==1);
    item(cursorMenu,Cursor+2,L"定位圆点",settings.cursor==2);
    divide();
    item(root,Sound,L"音效",settings.sound);
    item(root,Yarn,L"毛线球",settings.yarn);
    item(root,Recall,L"找回毛线球");
    divide();
    auto actionsMenu = submenu(L"演示动作");
    for (int i=0; i<int(std::size(labels)); ++i) item(actionsMenu,Action+i,wide(labels[i]).c_str());
    auto gallery = submenu(L"试玩与图鉴");
    item(gallery,View,L"离线试玩");
    item(gallery,View+1,L"动作图鉴");
    item(gallery,View+2,L"方形视图与骨骼");
    item(gallery,Support,L"支持原版 · Bitan Paul");
    divide();
    std::wstring label = paused ? L"恢复跟随" : L"暂停跟随";
    if (hotkey) label += L"\tCtrl + Alt + F8";
    item(root,Toggle,label.c_str());
    item(root,Exit,L"退出并恢复箭头");
    const auto p = pixel(mouse());
    SetForegroundWindow(host);
    int choice = TrackPopupMenu(root,TPM_RIGHTBUTTON|TPM_RETURNCMD|TPM_NONOTIFY,p.x,p.y,0,host,nullptr);
    PostMessageW(host,WM_NULL,0,0);
    DestroyMenu(root);
    return choice;
}

struct Desktop {
    Engine engine;
    Renderer renderer;
    std::optional<pointer::Sender> cursor;
    Volume volume;
    Layer pet, yarn;
    HWND host{};
    HANDLE events[7]{};
    NOTIFYICONDATAW tray{};
    UINT taskbar = RegisterWindowMessageW(L"TaskbarCreated");
    HMONITOR monitor{};
    bool paused=false, active=false, menu=false, hotkey=false, locked=false, quiet=false, smoke=false;
    bool busy=false, benchmark=false;
    HWND frontLayer{};
    bool invalid=true, redraw=true, close=false, menuRequested=false;
    DWORD orderChecked=0; // 上次 z 序巡检时间，避免正常绘制时每帧扫描
    int choice=0;
    std::optional<int> level;

    ~Desktop() {
        cursor.reset();
        if (host && !smoke) {
            if (hotkey) UnregisterHotKey(host,1);
            RAWINPUTDEVICE raw{1,2,RIDEV_REMOVE,nullptr};
            RegisterRawInputDevices(&raw,1,sizeof(raw));
            WTSUnRegisterSessionNotification(host);
            Shell_NotifyIconW(NIM_DELETE,&tray);
            volume.detach();
        }
        if (host) DestroyWindow(host);
        for (HANDLE h : events) if (h) CloseHandle(h);
    }
    void input(HRAWINPUT packet) {
        if (!active || menu || smoke) return;
        RAWINPUT raw{};
        UINT n=sizeof(raw);
        if (GetRawInputData(packet,RID_INPUT,&raw,&n,sizeof(RAWINPUTHEADER))==UINT(-1) ||
            raw.header.dwType!=RIM_TYPEMOUSE) return;
        redraw=true;
        const auto bits=raw.data.mouse.usButtonFlags;
        if (!bits) return;
        const Point p=mouse();
        bool pass=ctrl();
        for (int i=0; i<3; ++i) {
            constexpr int order[] = {0,2,1}; // raw left, right, middle
            if (bits & (1<<(i*2))) engine.button(p,order[i],true,pass);
            if (bits & (2<<(i*2))) engine.button(p,order[i],false,pass);
        }
        const float delta=short(raw.data.mouse.usButtonData)*100.f/WHEEL_DELTA;
        if (!pass && (bits & (RI_MOUSE_WHEEL|RI_MOUSE_HWHEEL)))
            engine.wheel((bits & RI_MOUSE_WHEEL) ? -delta : delta);
    }
    static LRESULT CALLBACK procedure(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
        auto* self = reinterpret_cast<Desktop*>(GetWindowLongPtrW(w,GWLP_USERDATA));
        if (msg==WM_MOUSEACTIVATE) return MA_NOACTIVATE;
        if (msg==WM_NCHITTEST && (GetWindowLongPtrW(w,GWL_EXSTYLE)&WS_EX_TRANSPARENT))
            return HTTRANSPARENT;
        if (self) {
            if (msg==self->taskbar && !self->smoke) Shell_NotifyIconW(NIM_ADD,&self->tray);
            switch (msg) {
            case WM_INPUT: self->input(reinterpret_cast<HRAWINPUT>(lp)); break;
            case WM_DISPLAYCHANGE: case WM_SETTINGCHANGE: case WM_POWERBROADCAST:
                self->invalid=true; self->redraw=true; break;
            case WM_WTSSESSION_CHANGE:
                if (wp==WTS_SESSION_LOCK || wp==WTS_SESSION_UNLOCK) {
                    self->locked=wp==WTS_SESSION_LOCK;
                    self->invalid=true; self->redraw=true;
                }
                break;
            case WM_HOTKEY: self->choice=Toggle; break;
            case WM_CLOSE: case WM_ENDSESSION: self->close=true; return 0;
            case trayEvent:
                if (lp==WM_RBUTTONUP) self->menuRequested=true;
                if (lp==WM_LBUTTONDBLCLK) self->choice=View;
                break;
            case volumeEvent:
                if (self->active && !self->menu) {
                    self->level=int(lp);
                    self->redraw=true;
                }
                break;
            }
        }
        return DefWindowProcW(w,msg,wp,lp);
    }
    void setup() {
        for (int i=0; i<7; ++i) {
            events[i]=CreateEventW(nullptr,i==6,FALSE,eventName(i).c_str());
            if (!events[i]) throw std::runtime_error("Cannot create control event");
        }
        host=CreateWindowExW(WS_EX_TOOLWINDOW,windowClass,L"Cat Cursor",WS_POPUP,
                             0,0,0,0,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
        if (!host) throw std::runtime_error("Cannot create desktop controller");
        SetWindowLongPtrW(host,GWLP_USERDATA,LONG_PTR(this));
        pet.create(L"Cat Cursor · Desktop");
        yarn.create(L"Cat Cursor · Yarn");
        EnableWindow(pet.hwnd,FALSE);
        if (smoke) { engine.settings.sound=false; engine.settings.cursor=0; }
        else {
            installTray();
            engine.settings.load();
        }
        Point p=mouse();
        layout(p);
        engine.reset(p);
        recall(false);
    }
    void installTray() {
        RAWINPUTDEVICE raw{1,2,RIDEV_INPUTSINK,host};
        if (!RegisterRawInputDevices(&raw,1,sizeof(raw))) throw std::runtime_error("Cannot register mouse input");
        hotkey=RegisterHotKey(host,1,MOD_NOREPEAT|MOD_ALT|MOD_CONTROL,VK_F8)!=0;
        WTSRegisterSessionNotification(host,NOTIFY_FOR_THIS_SESSION);
        tray.cbSize=sizeof(tray);
        tray.hWnd=host;
        tray.uID=1;
        tray.uFlags=NIF_ICON | NIF_MESSAGE | NIF_TIP;
        tray.uCallbackMessage=trayEvent;
        tray.hIcon=LoadIconW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(101));
        wcscpy_s(tray.szTip,L"Cat Cursor · 右键设置，双击试玩");
        Shell_NotifyIconW(NIM_ADD,&tray);
    }
    void layout(Point p) {
        auto target=MonitorFromPoint(pixel(p),MONITOR_DEFAULTTONEAREST);
        if (!invalid && monitor==target) return;
        monitor=target;
        invalid=false;
        std::vector<Area> areas;
        EnumDisplayMonitors(nullptr,nullptr,collectArea,LPARAM(&areas));
        const auto x=float(GetSystemMetrics(SM_XVIRTUALSCREEN));
        const auto y=float(GetSystemMetrics(SM_YVIRTUALSCREEN));
        if (!areas.empty()) engine.bounds(std::move(areas),scaleFor(monitor),
            {x,y,x+GetSystemMetrics(SM_CXVIRTUALSCREEN),y+GetSystemMetrics(SM_CYVIRTUALSCREEN)});
    }
    void recall(bool highlight=true) {
        MONITORINFO info{sizeof(info)};
        if (!GetMonitorInfoW(MonitorFromPoint(pixel(mouse()),MONITOR_DEFAULTTONEAREST),&info)) return;
        const RECT r=info.rcWork;
        engine.recall({r.left+(r.right-r.left)*(highlight?.5f:.7f),
                       r.top+(r.bottom-r.top)*(highlight?.5f:.72f)},highlight);
    }
    void command(int id) {
        redraw=true;
        auto& s=engine.settings;
        if (id==Exit) {
            if (!smoke) closeStudio();
            close=true;
        }
        else if (id==Toggle) paused=!paused;
        else if (id==Support) ShellExecuteW(nullptr,L"open",wide(website).c_str(),nullptr,nullptr,SW_SHOWNORMAL);
        else if (id>=View && id<View+3) {
            if (!launchStudio(id-View))
                MessageBoxW(host,L"无法启动 CatCursorStudio.exe，请检查安装文件。",L"Cat Cursor",MB_ICONWARNING);
        } else {
            if (id==Recall) {
                if (!smoke) {
                    HWND window=studioWindow();
                    if (window && window==GetForegroundWindow()) ShowWindowAsync(window,SW_MINIMIZE);
                }
                paused=false; s.yarn=true; recall();
            }
            else if (id==Sound) s.sound=!s.sound;
            else if (id==Yarn) { s.yarn=!s.yarn; if (s.yarn) recall(false); }
            else if (id>=Coat && id<Coat+int(std::size(names))) s.coat=id-Coat;
            else if (id>=Scale && id<Scale+int(std::size(sizes))) s.scale=sizes[id-Scale];
            else if (id>=Cursor && id<Cursor+3) s.cursor=id-Cursor;
            else if (id>=Action && id<Action+int(std::size(labels))) {
                paused=false;
                if (id==Action+4 && !s.yarn) { s.yarn=true; recall(false); }
                engine.action(id-Action);
            } else return;
            if (!smoke) s.save();
        }
    }
    void suspend() {
        if (engine.scene.dragging) engine.button(mouse(),0,false);
        active=false;
        ResetEvent(events[6]);
        if (cursor) cursor->set(0);
        pet.hide();
        yarn.hide();
        frontLayer=nullptr;
    }
    void maintainOrder(bool force=false) {
        if (!IsWindowVisible(pet.hwnd)) return;
        // WinEvent 触发的修正与测试走即时路径；正常绘制每帧调用时限制为 250 ms
        // 一次，省掉每帧遍历 z 序和读取各窗口矩形的系统调用。UIAccess band 下
        // 宠物本来就在 shell 浮层之上，扫描通常在第一个窗口处结束，也不会反复
        // SetWindowPos。
        if (!force && !smoke) {
            const DWORD now=GetTickCount();
            if (orderChecked && now-orderChecked<250) return;
            orderChecked=now;
        }
        if (engine.settings.yarn && IsWindowVisible(yarn.hwnd)) {
            Layer& front=engine.scene.ballBehind ? pet : yarn;
            Layer& back=engine.scene.ballBehind ? yarn : pet;
            if (back.keepOnTop(front.hwnd) || frontLayer!=front.hwnd) front.raise();
            else front.keepOnTop(back.hwnd);
            frontLayer=front.hwnd;
        } else {
            frontLayer=nullptr;
            pet.keepOnTop(nullptr);
        }
    }
    void draw(Point p) {
        // Always use the same click-through window and simulation coordinates,
        // including while crossing the taskbar, previews and shell flyouts.
        pet.draw(renderer.pet(engine),engine.scene.pet);
        if (engine.settings.yarn) {
            yarn.passThrough(smoke || ctrl() || shellControlAt(pixel(p)) ||
                             (engine.scene.flash>0 && !engine.hit(p)));
            yarn.draw(renderer.yarn(engine),engine.scene.ball);
        } else yarn.hide();
        maintainOrder();

        // Only explicit cursor preferences affect the arrow. System arrow
        // mode needs neither an OS cursor change nor a helper process.
        if (!quiet && !smoke && engine.settings.cursor!=0) {
            if (!cursor) cursor.emplace().start(executable());
            cursor->set(engine.settings.cursor);
        } else if (cursor) cursor.reset();
    }
    int run() {
        setup();
        OrderEvents order;
        if (!smoke || benchmark) order.start();
        // Use a private waitable timer for animation. A normal wait can round
        // a 16 ms deadline up to the next Windows scheduling tick. Never
        // raise the system timer resolution on behalf of a desktop pet.
        KernelHandle animation{CreateWaitableTimerExW(nullptr,nullptr,0x2,
                                      TIMER_MODIFY_STATE|SYNCHRONIZE)};
        HANDLE waits[]={events[0],events[1],events[2],events[3],events[4],events[5],animation.h};
        int motionFrames=0, sleepFrames=0;
        auto previousTick=Clock::now()-16ms, next=Clock::now();
        auto check=next, audio=next, sync=next+1s;
        auto start=next, end=next+(benchmark ? 23s : 8s);
        while (!close) {
            MSG msg{};
            // Bound the batch so high-polling-rate mice cannot starve animation.
            for (int i=0;i<128 && PeekMessageW(&msg,nullptr,0,0,PM_REMOVE);++i) {
                if (msg.message==WM_QUIT) return 0;
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
            if (menuRequested && !menu) {
                menuRequested=false;
                menu=true;
                suspend();
                choice=contextMenu(host,engine.settings,paused,hotkey);
                menu=false;
                redraw=true;
            }
            if (choice) { command(choice); choice=0; }
            if (close) break;
            if (order.take() && active && !locked && !paused) maintainOrder(true);
            auto now=Clock::now();
            if (smoke && now>=end) break;
            if (!smoke && now>=audio) {
                volume.refresh(host);
                audio=now+4s;
            }
            if (now>=check || (redraw && (!active || paused || locked))) {
                const bool show=!paused && !locked && (smoke || !studioActive());
                if (!show && active) suspend();
                if (!smoke && (now>=sync || (show && !active))) {
                    if ((show && !active) || FindWindowW(nullptr,L"Cat Cursor Studio")) {
                        bool hadYarn=engine.settings.yarn;
                        engine.settings.load();
                        if (!hadYarn && engine.settings.yarn) recall(false);
                    }
                    sync=now+1s;
                }
                if (show && !active) {
                    active=true;
                    redraw=true;
                    orderChecked=0; // 恢复显示后立即做一次完整的 z 序检查
                    next=now;
                    previousTick=now-16ms;
                    SetEvent(events[6]);
                }
                check=now+125ms;
            }
            if (redraw) next=std::min(next,previousTick+16ms);
            if (!active) redraw=false;
            if (active && now>=next) {
                redraw=false;
                Point p=mouse();
                if (benchmark) {
                    // Drive only the model. Never inject input or change the real cursor.
                    float t=std::min(6.f,std::chrono::duration<float>(now-start).count());
                    p={GetSystemMetrics(SM_CXSCREEN)*.42f + 220*std::sin(3.14159265f*t),
                       GetSystemMetrics(SM_CYSCREEN)*.46f + 110*std::cos(3.14159265f*t)};
                }
                layout(p);
                engine.move(p);
                CURSORINFO info{sizeof(info)};
                if (!benchmark && GetCursorInfo(&info)) {
                    bool loading=info.hCursor==LoadCursorW(nullptr,IDC_WAIT) ||
                                 info.hCursor==LoadCursorW(nullptr,IDC_APPSTARTING);
                    if (busy!=loading) engine.busy(busy=loading);
                }
                if (level.has_value()) { engine.volume(*level); level.reset(); }
                engine.tick(std::chrono::duration<float>(now-previousTick).count());
                draw(p);
                if(benchmark) {
                    if(now>=start+1s && now<start+6s) ++motionFrames;
                    if(now>=start+17s && now<start+22s && engine.scene.clip==6) ++sleepFrames;
                }
                previousTick=now;
                next=now+std::chrono::milliseconds(std::clamp(engine.delay(),12,
                                        engine.settings.yarn && engine.hit(p) ? 16 : 150));
            }
            auto deadline = active ? std::min(check,next) : check;
            auto remaining=deadline-Clock::now();
            DWORD wait=DWORD(std::max<int64_t>(0,std::chrono::ceil<std::chrono::milliseconds>(remaining).count()));
            DWORD count=6;
            if(animation.h && active && wait>0 && wait<=20) {
                LARGE_INTEGER due{};
                due.QuadPart=-std::max<int64_t>(1,std::chrono::duration_cast<std::chrono::nanoseconds>(remaining).count()/100);
                if(SetWaitableTimer(animation.h,&due,0,nullptr,nullptr,FALSE)) { count=7; wait=INFINITE; }
            }
            DWORD event=MsgWaitForMultipleObjectsEx(count,waits,wait,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
            if (event==WAIT_FAILED) throw std::runtime_error("Desktop event loop failed");
            constexpr int ids[]={Exit,Toggle,Recall,View,View+1,View+2};
            if (event<6) choice=ids[event];
        }
        suspend();
        if(benchmark) {
            std::string report="Motion frames in 5 s: "+std::to_string(motionFrames)+
                               "\nSleeping frames in 5 s: "+std::to_string(sleepFrames)+"\n";
            DWORD bytes{};
            WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),report.data(),DWORD(report.size()),&bytes,nullptr);
        }
        return 0;
    }
};

int testDesktop() {
    // Test cursor creation and hotspot placement without replacing any system
    // cursor. Only the helper process is allowed to install cursor images.
    for (int mode : {1,2}) {
        HCURSOR cursor=pointer::makeCursor(mode);
        if (!cursor) return 6;
        ICONINFO info{};
        bool ok=GetIconInfo(cursor,&info)!=0;
        DestroyCursor(cursor);
        if (!ok) return 7;
        DeleteObject(info.hbmColor);
        DeleteObject(info.hbmMask);
        const auto center = DWORD(pointer::cursorSize()/2);
        if (info.xHotspot!=center || info.yHotspot!=center) return 8;
    }
    Layer pet, yarn;
    pet.create(L"Cat Cursor · Desktop test");
    yarn.create(L"Cat Cursor · Yarn test");
    Bitmap image{32,32,-16,-16,std::vector<uint8_t>(32*32*4,255),1};
    POINT p{64,64};
    const HWND before=WindowFromPoint(p);
    pet.draw(image,{64,64});
    if (WindowFromPoint(p)!=before) return 2;
    yarn.passThrough(false);
    yarn.draw(image,{64,64});
    if (WindowFromPoint(p)!=yarn.hwnd) return 3;
    yarn.passThrough(true);
    if (WindowFromPoint(p)!=before) return 4;
    pet.draw(image,{128,64});
    RECT rect{};
    if(!GetWindowRect(pet.hwnd,&rect) || rect.left!=112 || rect.right!=144) return 5;
    pet.hide();
    yarn.hide();
    Desktop probe;
    probe.smoke=true;
    probe.pet.create(L"Cat Cursor · Panel test");
    probe.yarn.create(L"Cat Cursor · Layer order test");
    EnableWindow(probe.pet.hwnd,FALSE);
    const HWND original=probe.pet.hwnd;
    auto& engine=probe.engine;
    engine.settings.sound=engine.settings.yarn=false;
    engine.settings.cursor=0;
    // Repeatedly put a topmost popup over a moving pet. A shell-like class
    // must use exactly the same window, bitmap and coordinates as the desktop.
    for (auto cls : {L"TaskListThumbnailWnd",L"ControlCenterWindowClass",L"XamlExplorerHostIslandWindow"}) {
        WNDCLASSW wc{};
        wc.hInstance=GetModuleHandleW(nullptr);
        wc.lpszClassName=cls;
        wc.lpfnWndProc=Desktop::procedure;
        if (!RegisterClassW(&wc)) return 19;
        Layer popup;
        popup.create(L"Cat Cursor · Popup test",cls);
        for (float dpi : {1.f,1.5f,2.f}) {
            engine.bounds({{-8000,0,-6080,1040}},dpi,{-8000,0,-6080,1080});
            engine.settings.coat=dpi==1.5f ? 3 : 0;
            engine.settings.scale=dpi==1.5f ? 50 : 100;
            engine.settings.yarn=dpi==1.5f;
            engine.reset({-7400,990});
            if (engine.settings.yarn) engine.recall({-6900,850},false);
            const int width=probe.renderer.pet(engine).width;
            if (dpi==2 && width<=256) return 9;
            for (int i=0;i<48;++i) {
                Point target{-7400.f+i,1030.f+49.f*std::sin(i*.32f)};
                engine.move(target);
                engine.tick(1.f/60);
                if (i%4==1) {
                    popup.draw(image,engine.scene.pet);
                    popup.raise();
                    if (!probe.pet.below(popup.hwnd)) return 11;
                } else if (i%4==3) popup.hide();
                probe.draw(target);
                if (IsWindowVisible(popup.hwnd) && probe.pet.below(popup.hwnd)) return 12;
                if (engine.settings.yarn && (engine.scene.ballBehind ?
                    probe.pet.below(probe.yarn.hwnd) : probe.yarn.below(probe.pet.hwnd))) return 20;
                const auto& bitmap=probe.renderer.pet(engine);
                const auto pos=pixel(engine.scene.pet);
                const auto flags=GetWindowLongPtrW(original,GWL_EXSTYLE);
                const auto expected=WS_EX_TOPMOST|WS_EX_NOACTIVATE|WS_EX_TRANSPARENT|WS_EX_LAYERED;
                if (probe.cursor || probe.pet.hwnd!=original || !IsWindowVisible(original) ||
                    (flags&expected)!=expected || !GetWindowRect(original,&rect) ||
                    rect.left!=pos.x+bitmap.x || rect.top!=pos.y+bitmap.y ||
                    rect.right-rect.left!=width || rect.bottom-rect.top!=width) return 10;
            }
        }
    }
    // Keep the animation stopped. A new topmost popup should trigger a
    // correction through the event loop alone, even while the pet sleeps.
    OrderEvents changes;
    if (!changes.start(GetCurrentProcessId())) return 21;
    Layer cover;
    cover.create(L"Cat Cursor · Order event test");
    const RECT beforePopup=rect;
    cover.draw(image,engine.scene.pet);
    cover.raise();
    if (!probe.pet.below(cover.hwnd)) return 22;
    auto deadline=Clock::now()+500ms;
    while (probe.pet.below(cover.hwnd) && Clock::now()<deadline) {
        MsgWaitForMultipleObjectsEx(0,nullptr,20,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
        MSG msg{};
        while (PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)) DispatchMessageW(&msg);
        if (changes.take()) probe.maintainOrder();
    }
    if (probe.pet.below(cover.hwnd) || !GetWindowRect(original,&rect) ||
        !EqualRect(&beforePopup,&rect) || !IsWindowVisible(original)) return 23;
    return 0;
}

// 诊断：报告浮层窗口实际进入了哪个 z 序 band。普通构建或未签名/不在安全
// 目录运行时输出 uiAccess=0 band=0（Windows 的 ZBID_DESKTOP）；签名并安装到
// Program Files 的 UIAccess 构建输出 uiAccess=1 band=2（ZBID_UIACCESS）。
int testBand() {
    using GetWindowBandFn = BOOL(WINAPI*)(HWND,DWORD*);
    auto getBand = reinterpret_cast<GetWindowBandFn>(
        GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetWindowBand"));
    Layer probe;
    probe.create(L"Cat Cursor · Band probe");
    DWORD band = DWORD(-1);
    if (getBand) {
        DWORD value{};
        if (getBand(probe.hwnd,&value)) band=value;
    }
    std::string report = std::string("uiAccess=") + (probe.uiBand ? "1" : "0") +
                         " band=" + std::to_string(int(band)) + "\n";
    DWORD written{};
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), report.data(), DWORD(report.size()), &written, nullptr);
    return 0;
}

// 开始菜单宿主进程（Win10/11 为 StartMenuExperienceHost.exe）的窗口。
// 注意：Win11 上 EnumWindows 枚举不到开始菜单窗口，只能从窗口点查或前台窗口取得。
bool isStartWindow(HWND w, RECT* bounds=nullptr) {
    if (!w || !IsWindowVisible(w) || IsIconic(w)) return false;
    RECT r{};
    if (!GetWindowRect(w,&r) || r.right-r.left<200 || r.bottom-r.top<200) return false;
    DWORD pid{};
    GetWindowThreadProcessId(w,&pid);
    KernelHandle process{OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid)};
    wchar_t path[MAX_PATH];
    DWORD size=MAX_PATH;
    if (!process.h || !QueryFullProcessImageNameW(process.h,0,path,&size)) return false;
    const auto slash=wcsrchr(path,L'\\');
    if (_wcsicmp(slash ? slash+1 : path,L"StartMenuExperienceHost.exe")) return false;
    if (bounds) *bounds=r;
    return true;
}
HWND findStartWindow() {
    if (isStartWindow(GetForegroundWindow())) return GetForegroundWindow();
    const int width=GetSystemMetrics(SM_CXSCREEN), height=GetSystemMetrics(SM_CYSCREEN);
    for (int y=80;y<height;y+=160) {
        for (int x=80;x<width;x+=160) {
            const HWND root=GetAncestor(WindowFromPoint(POINT{x,y}),GA_ROOT);
            if (isStartWindow(root)) return root;
        }
    }
    return nullptr;
}

void sendKey(WORD vk) {
    // 仅用于 --test-start 打开/关闭开始菜单：实测 SendInput 注入的 Win 键
    // 在这台机器上会被资源管理器忽略，keybd_event 则有效，按下/抬起间留间隔。
    keybd_event(vk,0,0,0);
    Sleep(50);
    keybd_event(vk,0,KEYEVENTF_KEYUP,0);
}

void report(const char* line) {
    DWORD written{};
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),line,DWORD(strlen(line)),&written,nullptr);
}

// Opt-in: 验证 UIAccess 构建的宠物确实显示在真实开始菜单之上。打开开始菜单，
// 在它的中心画一块不透明色块，再读取合成后的桌面像素。没有进入 ZBID_UIACCESS
// 或无法打开开始菜单时输出 skipped 并返回 0，避免在无交互桌面的环境里误报。
int testStart() {
    HDESK input=OpenInputDesktop(0,FALSE,DESKTOP_READOBJECTS);
    if (!input) return 29;
    CloseDesktop(input);
    Desktop probe;
    probe.smoke=probe.quiet=true;
    probe.engine.settings.sound=probe.engine.settings.yarn=false;
    probe.pet.create(L"Cat Cursor · Start test");
    EnableWindow(probe.pet.hwnd,FALSE);
    if (!probe.pet.uiBand) {
        report("start menu overlay: skipped (overlay is in the desktop band)\n");
        return 0;
    }
    sendKey(VK_LWIN);
    HWND start{};
    const DWORD until=GetTickCount()+2000;
    while (!start && GetTickCount()<until) {
        start=findStartWindow();
        if (!start) Sleep(50);
    }
    if (!start) {
        sendKey(VK_ESCAPE);
        report("start menu overlay: skipped (Start menu did not open)\n");
        return 0;
    }
    // 等开始菜单的淡入/滑入动画结束，否则采到的可能是半透明过渡帧。
    Sleep(500);
    // 取一个真正落在开始菜单可见面板上的点（Win11 的宿主窗口铺满全屏，
    // 矩形中心可能是透明区域，不能直接用窗口中心）。
    RECT rect{};
    POINT target{};
    bool foundPoint=false;
    if (isStartWindow(start,&rect) && rect.right-rect.left<GetSystemMetrics(SM_CXSCREEN)-200) {
        target={(rect.left+rect.right)/2,(rect.top+rect.bottom)/2};
        foundPoint=true;
    } else {
        for (int y=80;y<rect.bottom && !foundPoint;y+=80)
            for (int x=80;x<rect.right && !foundPoint;x+=80) {
                const HWND root=GetAncestor(WindowFromPoint(POINT{x,y}),GA_ROOT);
                if (root==start) { target={x,y}; foundPoint=true; }
            }
    }
    if (!foundPoint) {
        sendKey(VK_ESCAPE);
        report("start menu overlay: skipped (no visible Start menu area)\n");
        return 0;
    }
    std::vector<uint8_t> pixels(64*64*4);
    for (size_t i=0;i<pixels.size();i+=4) {
        pixels[i]=0x12; pixels[i+1]=0xE0; pixels[i+2]=0xF5; pixels[i+3]=0xFF;
    }
    Bitmap marker{64,64,-32,-32,std::move(pixels),1};
    probe.pet.draw(marker,{float(target.x),float(target.y)});
    DwmFlush();
    Sleep(150);
    HDC screen=GetDC(nullptr);
    HDC dc=CreateCompatibleDC(screen);
    HBITMAP bmp=CreateCompatibleBitmap(screen,1,1);
    auto old=SelectObject(dc,bmp);
    const bool copied=BitBlt(dc,0,0,1,1,screen,target.x,target.y,SRCCOPY|CAPTUREBLT)!=0;
    const COLORREF seen=GetPixel(dc,0,0);
    SelectObject(dc,old);
    DeleteObject(bmp);
    DeleteDC(dc);
    ReleaseDC(nullptr,screen);
    sendKey(VK_ESCAPE);
    // 只看合成后的桌面像素：标记色出现在开始菜单表面说明宠物确实在它上面。
    // 不再额外要求开始菜单窗口是前台窗口（Win11 上并不总是成立）。
    const bool passed=copied && seen==RGB(0xF5,0xE0,0x12);
    if (passed) {
        report("start menu overlay: visible above the Start menu\n");
    } else {
        char line[160];
        snprintf(line,sizeof(line),
                 "start menu overlay: covered by the Start menu (copied=%d seen=%06X at %ld,%ld)\n",
                 copied ? 1 : 0,unsigned(seen),long(target.x),long(target.y));
        report(line);
    }
    return passed ? 0 : 24;
}

// Opt-in only: draw a virtual target over the real Explorer taskbar. Sample
// a single opaque pixel of our own image in the composited desktop, not just
// the HWND flags. Never move the mouse, replace a cursor or activate a window.
int testTaskbar() {
    HDESK input=OpenInputDesktop(0,FALSE,DESKTOP_READOBJECTS);
    if (!input) return 29;
    CloseDesktop(input);
    HWND bar=FindWindowW(L"Shell_TrayWnd",nullptr);
    RECT rect{};
    if (!bar || !IsWindowVisible(bar) || !GetWindowRect(bar,&rect)) return 13;
    Desktop probe;
    probe.smoke=probe.quiet=true;
    probe.engine.settings.sound=probe.engine.settings.yarn=false;
    probe.pet.create(L"Cat Cursor · Taskbar test");
    EnableWindow(probe.pet.hwnd,FALSE);
    const Point target{(rect.left+rect.right)*.5f,rect.top+.8f*(rect.bottom-rect.top)};
    if (GetAncestor(WindowFromPoint(pixel(target)),GA_ROOT)!=bar) return 14;
    probe.layout(target);
    probe.engine.reset(target);
    probe.draw(target);
    const auto& image=probe.renderer.pet(probe.engine);
    RECT window{};
    if (!GetWindowRect(probe.pet.hwnd,&window) || probe.pet.below(bar)) return 15;
    if (GetAncestor(WindowFromPoint(pixel(target)),GA_ROOT)!=bar) return 16;
    DwmFlush();
    Sleep(50);
    HDC screen=GetDC(nullptr);
    HDC dc=CreateCompatibleDC(screen);
    HBITMAP bmp=CreateCompatibleBitmap(screen,1,1);
    auto old=SelectObject(dc,bmp);
    int result=17;
    for (int y=image.height-1;y>=0 && result==17;--y) for (int x=0;x<image.width;++x) {
        const auto* bgra=image.pixels.data()+4*(y*image.width+x);
        const POINT point{window.left+x,window.top+y};
        if (bgra[3]!=255 || !PtInRect(&rect,point)) continue;
        result=BitBlt(dc,0,0,1,1,screen,point.x,point.y,SRCCOPY|CAPTUREBLT) &&
            GetPixel(dc,0,0)==RGB(bgra[2],bgra[1],bgra[0]) ? 0 : 18;
        break;
    }
    SelectObject(dc,old);
    DeleteObject(bmp);
    DeleteDC(dc);
    ReleaseDC(nullptr,screen);
    return result;
}
} // namespace

int desktop(const std::vector<std::string>& args) {
    const std::string arg=args.empty() ? "" : args.front();
    if (arg=="--pointer" && args.size()==2) return pointer::watch(DWORD(std::stoul(args[1])));
    if (arg=="--exit") return (signal(0)==0 || (sessionName()==L"Local\\CatCursorXi" && closeStudio())) ? 0 : 1;
    if (arg=="--toggle") return signal(1);
    if (arg=="--recall") return signal(2);
    if (arg=="--active") return signal(6);
    if (arg=="--play" || arg=="--sheet" || arg=="--bones") {
        int view=arg=="--play" ? 0 : arg=="--sheet" ? 1 : 2;
        if (signal(3+view)==0) return 0;
        return launchStudio(view) ? 0 : 1;
    }
    const bool test=arg=="--test-desktop" || arg=="--test-taskbar" || arg=="--test-start" ||
                    arg=="--test" || arg=="--band";
    const bool smoke=arg=="--smoke" || arg=="--benchmark";
    if (!test && !args.empty() && arg!="--no-cursor" && !smoke) return 1;
    KernelHandle gate{CreateMutexW(nullptr,FALSE,test ? nullptr : sessionName().c_str())};
    if (!gate.h) return 1;
    if (!test && GetLastError()==ERROR_ALREADY_EXISTS) return smoke ? 2 : signal(3);
    WNDCLASSW wc{};
    wc.hInstance=GetModuleHandleW(nullptr);
    wc.lpszClassName=windowClass;
    wc.lpfnWndProc=Desktop::procedure;
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    if (!RegisterClassW(&wc)) return 1;
    if (test) return arg=="--test-taskbar" ? testTaskbar() : arg=="--test-start" ? testStart() :
                    arg=="--band" ? testBand() : testDesktop();
    Desktop app;
    app.smoke=smoke;
    app.benchmark=arg=="--benchmark";
    app.quiet=app.smoke || arg=="--no-cursor";
    return app.run();
}
} // namespace cat
