#pragma once

#include <windows.h>
#include <algorithm>
#include <string>
#include <vector>

namespace cat::pointer {

inline bool reloadScheme() {
    return SystemParametersInfoW(SPI_SETCURSORS,0,nullptr,0)!=FALSE;
}

// The pet always lives in the layered window. Only the optional hidden
// arrow and locator dot need a helper to restore the user's cursor on exit.
struct Mailbox {
    volatile LONG mode, heartbeat, replaced;
};

struct Channel {
    HANDLE mapping{}, wake{}, process{};
    Mailbox* data{};
    Channel() = default;
    Channel(const Channel&) = delete;
    ~Channel() {
        if (data) UnmapViewOfFile(data);
        if (mapping) CloseHandle(mapping);
        if (wake) CloseHandle(wake);
        if (process) CloseHandle(process);
    }
    bool open(DWORD owner, bool create) {
        auto key = L"Local\\CatCursorXi.Native." + std::to_wstring(owner);
        mapping = create
            ? CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(Mailbox), key.c_str())
            : OpenFileMappingW(FILE_MAP_ALL_ACCESS, FALSE, key.c_str());
        if (!mapping || (create && GetLastError() == ERROR_ALREADY_EXISTS)) return false;
        data = static_cast<Mailbox*>(MapViewOfFile(mapping, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(Mailbox)));
        key += L".wake";
        wake = create ? CreateEventW(nullptr, FALSE, FALSE, key.c_str())
                      : OpenEventW(SYNCHRONIZE, FALSE, key.c_str());
        return data && wake;
    }
};

class Sender {
    Channel channel;
    void checkGuard() {
        if (!channel.process || WaitForSingleObject(channel.process,0)!=WAIT_OBJECT_0) return;
        // The guard may have been killed independently of the desktop. Its
        // saved handles died with it. Reapply the user's current scheme once.
        if (channel.data->replaced && !reloadScheme()) return;
        CloseHandle(channel.process);
        channel.process=nullptr;
    }
public:
    void start(const std::wstring& executable) {
        const DWORD pid = GetCurrentProcessId();
        if (!channel.open(pid, true)) return;
        auto command = L"\"" + executable + L"\" --pointer " + std::to_wstring(pid);
        PROCESS_INFORMATION child{};
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        if (CreateProcessW(executable.c_str(), command.data(), nullptr, nullptr, FALSE,
                           CREATE_NO_WINDOW, nullptr, nullptr, &startup, &child)) {
            CloseHandle(child.hThread);
            channel.process = child.hProcess;
        }
    }
    ~Sender() {
        if (!channel.process) return;
        set(-1);
        if (!channel.process) return;
        // A hung guard cannot acknowledge shutdown. Do not leave its hidden
        // arrow installed while the desktop exits.
        WaitForSingleObject(channel.process,1000);
        if (channel.data->replaced) reloadScheme();
    }
    void set(int mode) {
        checkGuard();
        if (!channel.process) return;
        auto& m = *channel.data;
        InterlockedExchange(&m.heartbeat, GetTickCount());
        if (InterlockedExchange(&m.mode, mode) != mode) SetEvent(channel.wake);
    }
};

inline int cursorSize() { return std::clamp(GetSystemMetrics(SM_CXCURSOR),16,640); }

inline void paintCursor(DWORD* bits,int side,int style) {
    const int center=side/2;
    std::fill_n(bits,side*side,0u);
    if (style==2) for (int j=-4;j<=4;++j) for (int i=-4;i<=4;++i) {
        int d=i*i+j*j;
        if (d<=16) bits[(center+j)*side+center+i]=d<=9 ? 0xff191919u : 0xffffffffu;
    }
}

inline HCURSOR makeCursor(int style) {
    if (style!=1 && style!=2) return nullptr;
    const int side=cursorSize(),center=side/2;
    BITMAPINFO spec{};
    spec.bmiHeader={sizeof(BITMAPINFOHEADER),side,-side,1,32,BI_RGB};
    void* data{};
    HBITMAP color=CreateDIBSection(nullptr,&spec,DIB_RGB_COLORS,&data,nullptr,0);
    if (!color) return nullptr;
    paintCursor(static_cast<DWORD*>(data),side,style);
    ICONINFO icon{};
    icon.hbmColor=color;
    icon.xHotspot=icon.yHotspot=center;
    std::vector<BYTE> mask(((side+15)/16)*2*side,0xff);
    icon.hbmMask=CreateBitmap(side,side,1,1,mask.data());
    HCURSOR result=icon.hbmMask ? CreateIconIndirect(&icon) : nullptr;
    if (icon.hbmMask) DeleteObject(icon.hbmMask);
    DeleteObject(color);
    return result;
}

// If both processes were killed, IDC_ARROW itself may still be our blank
// cursor or dot. Never use the hotspot alone to identify a custom cursor.
inline bool matchesReplacement(const ICONINFO& icon) {
    BITMAP color{},mask{};
    if (!icon.hbmColor || !GetObjectW(icon.hbmColor,sizeof(color),&color) ||
        !GetObjectW(icon.hbmMask,sizeof(mask),&mask)) return false;
    const int side=color.bmWidth;
    if (side<16 || side>640 || color.bmHeight!=side || color.bmBitsPixel!=32 ||
        icon.xHotspot!=DWORD(side/2) || icon.yHotspot!=DWORD(side/2) ||
        mask.bmWidth!=side || mask.bmHeight!=side || mask.bmBitsPixel!=1) return false;
    std::vector<BYTE> bytes(mask.bmWidthBytes*side);
    if (GetBitmapBits(icon.hbmMask,LONG(bytes.size()),bytes.data())!=LONG(bytes.size())) return false;
    for (int y=0;y<side;++y) for (int x=0;x<side;++x)
        if (!(bytes[y*mask.bmWidthBytes+x/8] & (0x80>>(x%8)))) return false;
    std::vector<DWORD> pixels(side*side),expected(side*side);
    const LONG size=LONG(pixels.size()*sizeof(DWORD));
    if (GetBitmapBits(icon.hbmColor,size,pixels.data())!=size) return false;
    if (pixels==expected) return true;
    paintCursor(expected.data(),side,2);
    return pixels==expected;
}

// Only call while holding the desktop's single-instance gate.
inline bool recoverOrphan() {
    ICONINFO icon{};
    if (!GetIconInfo(LoadCursorW(nullptr,IDC_ARROW),&icon)) return false;
    const bool ours=matchesReplacement(icon);
    if (icon.hbmColor) DeleteObject(icon.hbmColor);
    DeleteObject(icon.hbmMask);
    return ours && reloadScheme();
}

struct SavedCursor {
    HCURSOR saved{};
    bool apply(int style) {
        if (!saved) {
            HCURSOR current=LoadCursorW(nullptr,IDC_ARROW);
            if (!current) return false;
            saved=static_cast<HCURSOR>(CopyImage(current,IMAGE_CURSOR,0,0,0));
            if (!saved) return false;
        }
        HCURSOR cursor=makeCursor(style);
        return cursor && SetSystemCursor(cursor,32512); // OCR_NORMAL
    }
    bool restore() {
        if (!saved) return true;
        auto cursor=saved;
        saved=nullptr;
        return SetSystemCursor(cursor,32512) || reloadScheme();
    }
    ~SavedCursor() { restore(); }
};

inline int watch(DWORD owner) {
    Channel channel;
    channel.process=OpenProcess(SYNCHRONIZE,FALSE,owner);
    if (!channel.process || !channel.open(owner,false)) return 1;
    HANDLE waits[]={channel.process,channel.wake};
    SavedCursor saved;
    Mailbox& m=*channel.data;
    DWORD timeout=INFINITE;
    LONG applied=0;
    for (;;) {
        DWORD result=WaitForMultipleObjects(2,waits,FALSE,timeout);
        if (result==WAIT_OBJECT_0 || result==WAIT_FAILED) break;
        const LONG mode=m.mode;
        if (mode<0 || mode>2) break;
        const DWORD age=GetTickCount()-DWORD(m.heartbeat);
        const bool stale=age>=1800;
        timeout=!mode ? INFINITE : stale ? 175 : 1800-age;
        if (!mode || stale) {
            if (!saved.restore()) return 1; // Keep replaced set for the parent to retry.
            InterlockedExchange(&m.replaced,0);
            applied=0;
        } else if (mode!=applied) {
            InterlockedExchange(&m.replaced,1);
            if (!saved.apply(mode)) break;
            applied=mode;
        }
    }
    if (!saved.restore()) return 1;
    InterlockedExchange(&m.replaced,0);
    return 0;
}

} // namespace cat::pointer
