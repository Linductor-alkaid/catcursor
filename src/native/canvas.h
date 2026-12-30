#pragma once

#include <memory>
#include <quickjs.h>

namespace cat {
struct Bitmap;

// The JS context owns the runtime and must outlive the drawing context.
class Canvas {
public:
    explicit Canvas(JSContext* ctx);
    ~Canvas();
    JSValue object() const; // Borrowed, reused across frames.
    void begin(Bitmap& bitmap);
    void end();

private:
    struct State;
    std::unique_ptr<State> state;
};
} // namespace cat
