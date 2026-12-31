#pragma once
#include <chrono>
#include <string>

namespace cat {

// gapMs is start-to-start time, including event loop delays. Measure it
// before clamping the simulation step and reset it after deliberate pauses.
class FrameTimer {
    using Clock=std::chrono::steady_clock;
    const char* source;
    double gapMs;
    Clock::time_point start=Clock::now(), updated{};
public:
    explicit FrameTimer(const char* label,double gap=0):source(label),gapMs(gap) {}
    void afterUpdate() { updated=Clock::now(); }
    void finish(int clip) const noexcept;
};

void reportAudioDelay(const std::string& sound,std::chrono::steady_clock::time_point start);
} // namespace cat
