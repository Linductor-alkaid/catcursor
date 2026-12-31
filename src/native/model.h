#pragma once
#include "engine.h"
#include "clips.h"
#include "pose.h"
#include <map>

namespace cat::workshop {
// Times are hundredths of the host action. Rotations are local XYZ degrees.
struct Action {
    int source=-1;
    std::map<int,std::map<int,Vec3>> keys;
    Vec3 angles(int joint,double time) const;
};
using Actions=std::array<Action,std::size(motion::catalog)>;

struct Model {
    struct Data;
    std::shared_ptr<const Data> data;
    std::vector<std::string> joints, animations;
    Actions actions;
    // Returns projected joint positions in bitmap pixels for Studio picking.
    std::vector<Point> draw(Bitmap& out,const Action& action,double phase,double yaw,
                            bool bones=false,int selected=-1) const;
};
std::shared_ptr<const Model> loadModel(const std::string& bytes,const std::string& edits);
std::string serialize(const Actions& actions);
} // namespace cat::workshop
