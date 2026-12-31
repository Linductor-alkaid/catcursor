#pragma once
#include <array>

struct plutovg_canvas;
namespace cat {
// One world-space ball per scene. Rendering and hit testing share the same
// rotation and string, even on ticks that never acquire a drawing surface.
class Yarn {
public:
    static constexpr int segments=15;
    struct Snapshot {
        struct Pixel { double x,y; };
        double x,y,radius,floorY,lift;
        bool behind,moving;
        std::array<Pixel,segments> tail;
    };
    struct Pet { double x,y,scale,yaw; };
    struct Grip { bool active; double x,y,amount; };
    double centerX() const { return x; }
    double centerY() const;
    double size() const { return radius; }
    void layout(double width,double height,double scale,bool fresh);
    void translate(double dx,double dy,bool bounce);
    bool nearPointer(double px,double py,bool aim) const;
    void hit(double px,double py,double scale,double yaw,int side);
    void release(bool stop);
    void drop() { contact=foreground=false; }
    void step(double dt,Pet pet,Grip grip,double held,double hotX,double hotY,bool aiming);
    Snapshot snapshot(double dpi,bool enabled,bool demo,double petY) const;
    void draw(plutovg_canvas* canvas) const;
private:
    struct Point { double x,z; };
    double x=0,y=0,z=0,radius=20,vx=0,vy=0,vz=0;
    double left=0,right=0,top=0,bottom=0;
    bool contact=false,foreground=false;
    Point previous{};
    std::array<double,9> m{.8,.36,.48,-.6,.48,.64,0,-.8,.6};
    std::array<Point,segments> thread{};
    void roll(double dx,double dz);
    void push(double dx,double dz,double lift);
    void collide(double dt,Pet pet);
    void carry(double dt,Pet pet,Grip grip,double held,double hotX,double hotY);
};
} // namespace cat
