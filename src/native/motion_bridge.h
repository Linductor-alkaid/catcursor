#pragma once
#include "motion.h"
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
    static motion::Frame readPose(JSContext* ctx,JSValueConst pose);
private:
    struct State;
    std::unique_ptr<State> state;
};
} // namespace cat
