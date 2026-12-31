#pragma once

#include <memory>

namespace cat {
class Rig;
struct Bitmap;

class Canvas {
public:
    Canvas();
    ~Canvas();
    void draw(const Rig& rig,bool yarn,double x,double y,double flash);
    void begin(Bitmap& bitmap);
    void preview(int coat,int clip,int direction,int frame,bool bones,int side);
    void end();

private:
    struct State;
    std::unique_ptr<State> state;
};
} // namespace cat
