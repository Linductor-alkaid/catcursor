#pragma once
#include <array>

namespace cat {
struct Vec3 { double x=0, y=0, z=0; };
struct Angles { double yaw, pitch, roll; };
struct PawTarget { Vec3 position; double curl; };
struct TailPose { double lift, side, curlUp, curlSide, wave, phase, ground; };
struct EarPose { double pitch, splay; };
struct Pose {
    Vec3 root, pelvis, chest, head;
    Angles rotation, look;
    double squash, pivot, pelvisRoll, chestRoll;
    std::array<PawTarget,4> paws;
    TailPose tail;
    std::array<EarPose,2> ears;
};
struct Range {
    double a,b;
    double at(double t) const { return a+(b-a)*t; }
};
struct Anatomy {
    Vec3 skull, foot;
    double head, headPull, upper, fore, thigh, shin, tailLength;
    Range tailRadius, pelvis, mid, chest, neck, front, backUpper, backLower;
    double paw, earMelt;
    bool customEars, looseEars;
};
struct Rotation {
    double cy,sy,cp,sp,cr,sr;
    explicit Rotation(Angles a);
    Vec3 apply(Vec3 v) const;
};
struct Axes {
    Vec3 x,y,z;
    Vec3 transform(Vec3 p, Vec3 origin={}) const;
};
struct Leg { Vec3 hip, knee, paw, foot, toe, dir; };
struct EarSection { Vec3 center, radii; double pitch, roll; };
struct Skeleton {
    static constexpr int segments=12;
    Rotation rotation{{}};
    double stretch, squash, up, length;
    Vec3 pelvis, mid, chest, spine, neckControl, neck, head, back;
    Axes headAxes;
    std::array<Leg,4> legs;
    std::array<Vec3,segments+1> tail;
    Vec3 vector(Vec3 v) const;
    void solve(const Pose& pose, const Anatomy& anatomy);
};
EarSection catEar(int side, EarPose ear, double distance);
} // namespace cat
