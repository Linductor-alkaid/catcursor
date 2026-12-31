#pragma once
#include <memory>
#include <quickjs.h>

namespace cat {
class Yarn;
// One animation context per embedded scene. Does not require a drawing surface.
class MotionBridge {
public:
    MotionBridge(JSContext* ctx,Yarn& yarn);
    ~MotionBridge();
    JSValue object() const;
private:
    struct State;
    std::unique_ptr<State> state;
};
} // namespace cat
