#include "diagnostics.h"
#include <kairo/serial_execution_context.hpp>
#include <atomic>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>

namespace cat {
namespace {
namespace fs=std::filesystem;
using namespace std::chrono;
constexpr double thresholdMs=100;
double ms(steady_clock::duration d) { return duration<double,std::milli>(d).count(); }

fs::path directory() {
#ifdef _WIN32
    if(auto p=_wgetenv(L"LOCALAPPDATA"); p && *p) return fs::path(p)/"CatCursorXi";
#else
    if(auto p=std::getenv("XDG_STATE_HOME"); p && *p) return fs::path(p)/"catcursor";
    if(auto p=std::getenv("HOME"); p && *p) return fs::path(p)/".local/state/catcursor";
#endif
    return {};
}

// File access only happens on background threads. Never write diagnostics
// to stdout: GNOME reserves it for the cursor heartbeat.
std::ofstream openLog(const char* file,system_clock::time_point when) {
    auto dir=directory();
    if(dir.empty()) return {};
    std::error_code ec;
    fs::create_directories(dir,ec);
    if(ec) return {};
    const auto path=dir/file;
    auto size=fs::file_size(path,ec);
    std::ofstream out(path,!ec && size>=1024*1024 ? std::ios::trunc : std::ios::app);
    auto stamp=system_clock::to_time_t(when);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local,&stamp);
#else
    localtime_r(&stamp,&local);
#endif
    out<<std::put_time(&local,"%Y-%m-%d %H:%M:%S")<<'.'
       <<std::setfill('0')<<std::setw(3)<<duration_cast<milliseconds>(when.time_since_epoch()).count()%1000
       <<std::fixed<<std::setprecision(2);
    return out;
}
} // namespace

void FrameTimer::finish(int clip) const noexcept {
    const auto end=Clock::now();
    const double work=ms(end-start);
    if(gapMs<thresholdMs && work<thresholdMs) return;
    const auto when=system_clock::now();
    const auto split=updated==Clock::time_point{} ? start : updated;
    const auto update=ms(split-start),draw=ms(end-split);
    // Keep the backlog bounded even when the log directory itself is slow.
    static std::atomic<unsigned> pending{0};
    if(pending.fetch_add(1)>=16) { --pending; return; }
    try {
        static kairo::SerialExecutionContext writer;
        if(writer.post([label=source,gap=gapMs,clip,when,work,update,draw]{
            --pending;
            auto out=openLog("slow-frames.log",when);
            out<<" source="<<label<<" clip="<<clip<<" gap_ms="<<gap
               <<" work_ms="<<work<<" update_ms="<<update<<" draw_ms="<<draw<<'\n';
        })) return;
    } catch(...) {}
    --pending;
}

void reportAudioDelay(const std::string& sound,steady_clock::time_point start) {
    const auto elapsed=ms(steady_clock::now()-start);
    if(elapsed<thresholdMs) return;
    auto out=openLog("slow-audio.log",system_clock::now());
    out<<" sound="<<(sound.empty()?"release":sound)<<" work_ms="<<elapsed<<'\n';
}
} // namespace cat
