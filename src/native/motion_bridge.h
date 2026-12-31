#pragma once
#include <memory>
#include <quickjs.h>

namespace cat {
// One animation context per embedded scene. Does not require a drawing surface.
class MotionBridge {
public:
    explicit MotionBridge(JSContext* ctx);
    ~MotionBridge();
    JSValue object() const;
private:
    struct State;
    std::unique_ptr<State> state;
};
} // namespace cat
