#pragma once
#include "pose.h"

namespace cat {
// Small pets have separate ear resolutions for landmarks, the silhouette
// and the inner-ear paint. Sections are stored from tip to base.
struct SmallPet {
    enum Kind { Other, Hamster, Rabbit } kind=Other;
    Vec3 cheek, radii;
    double flex=0,nose=0;
    using Ear=std::array<EarSection,13>;
    std::array<Ear,2> coarse, fine;
    std::array<Vec3,2> tips;
    void prepare(Kind species,Pose& pose,double& open,double spinner,double phase);
    int count(bool hi) const { return kind==Hamster?3:hi?13:8; }
    const Ear& sections(int ear,bool hi) const { return kind==Rabbit && hi?fine[ear]:coarse[ear]; }
};
} // namespace cat
