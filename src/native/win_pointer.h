#pragma once

#include <windows.h>
#include <algorithm>
#include <string>
#include <vector>

namespace cat::pointer {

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
        if (channel.data->replaced && !SystemParametersInfoW(SPI_SETCURSORS,0,nullptr,0)) return;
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
        if(channel.process) WaitForSingleObject(channel.process, 1000);
        checkGuard();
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

inline HCURSOR makeCursor(int style) {
    if (style!=1 && style!=2) return nullptr;
    const int side=cursorSize(),center=side/2;
    BITMAPINFO spec{};
    spec.bmiHeader={sizeof(BITMAPINFOHEADER),side,-side,1,32,BI_RGB};
    void* data{};
    HBITMAP color=CreateDIBSection(nullptr,&spec,DIB_RGB_COLORS,&data,nullptr,0);
    if (!color) return nullptr;
    auto bits=static_cast<DWORD*>(data);
    std::fill_n(bits,side*side,0u);
    if (style==2) for (int j=-4;j<=4;++j) for (int i=-4;i<=4;++i) {
        int d=i*i+j*j;
        if (d<=16) bits[(center+j)*side+center+i]=d<=9 ? 0xff191919u : 0xffffffffu;
    }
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
    void restore() {
        if (saved && !SetSystemCursor(saved,32512))
            SystemParametersInfoW(SPI_SETCURSORS,0,nullptr,0);
        saved=nullptr;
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
            saved.restore();
            InterlockedExchange(&m.replaced,0);
            applied=0;
        } else if (mode!=applied) {
            InterlockedExchange(&m.replaced,1);
            if (!saved.apply(mode)) break;
            applied=mode;
        }
    }
    saved.restore();
    InterlockedExchange(&m.replaced,0);
    return 0;
}

} // namespace cat::pointer
