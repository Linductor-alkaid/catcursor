#include "desktop.h"
#include <windows.h>
#include <objbase.h>
#include <shellapi.h>
#include <filesystem>
#include <stdexcept>

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    const auto com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    int result=1;
    try {
        std::wstring path(32768,L'\0');
        path.resize(GetModuleFileNameW(nullptr,path.data(),DWORD(path.size())));
        std::filesystem::current_path(std::filesystem::path(path).parent_path());
        int n=0;
        auto argv=CommandLineToArgvW(GetCommandLineW(),&n);
        if(!argv) throw std::runtime_error("Cannot read command line");
        std::vector<std::string> args;
        for(int i=1;i<n;++i) args.push_back(std::filesystem::path(argv[i]).u8string());
        LocalFree(argv);
        result=cat::desktop(args);
    } catch(const std::exception& ex) {
        MessageBoxA(nullptr,ex.what(),"Cat Cursor",MB_ICONERROR);
    }
    if(SUCCEEDED(com)) CoUninitialize();
    return result;
}

