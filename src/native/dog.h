#pragma once
#include "pose.h"

namespace cat {
// Head-local cross sections are shared by the field and the coat painter.
struct Dog {
    enum Breed { Other, Brown, Pug, Dachshund } breed=Other;
    struct Ear {
        std::array<Vec3,21> curve;
        std::array<EarSection,17> sections;
    } ears[2];
    int count=0;
    EarSection upper[3],nose,jaw[2],lip[4],tongue[3];
    bool open=false,pant=false;
    void prepare(Breed kind,Pose& pose,const Anatomy& body,double mouth,double meow);
    void sampleEars(bool hi);
};
struct DogColors { int fur,tan,ear,mouth,tongue,nose,rim; };
} // namespace cat
