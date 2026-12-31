#pragma once

#include <memory>
#include <quickjs.h>

namespace cat {
class Yarn;
struct Bitmap;

// The JS context owns the runtime and must outlive the drawing context.
class Canvas {
public:
    Canvas(JSContext* ctx,Yarn& yarn);
    ~Canvas();
    JSValue object() const; // Borrowed, reused across frames.
    void begin(Bitmap& bitmap);
    void preview(int coat,int clip,int direction,int frame,bool bones,int side);
    void end();

private:
    struct State;
    std::unique_ptr<State> state;
};
} // namespace cat
