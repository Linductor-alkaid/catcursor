#pragma once

#include <memory>

namespace cat {
namespace workshop { struct RigStyle; }
class Rig;
struct Bitmap;

class Canvas {
public:
    Canvas();
    ~Canvas();
    void draw(const Rig& rig,bool yarn,double x,double y,double flash,const workshop::RigStyle* custom);
    void begin(Bitmap& bitmap);
    void preview(int coat,int clip,double yaw,double phase,bool bones,int side,
                 const workshop::RigStyle* custom);
    void end();

private:
    struct State;
    std::unique_ptr<State> state;
};
} // namespace cat
