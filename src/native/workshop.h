#pragma once
#include "engine.h"
#include "clips.h"
#include "model.h"
#include <filesystem>
#include <optional>

namespace cat::workshop {
using Path = std::filesystem::path;
// Rig packs use the native skeleton. Angles are additive, stored in radians.
struct RigStyle {
    int base=0, fur=-1, rim=-1, accent=-1, eyes=-1;
    double head=1, body=1, paws=1, tailLength=1, tailWidth=1;
    struct Track { motion::Channel channel; std::vector<double> angles; };
    std::array<std::vector<Track>,std::size(motion::catalog)> animations;
    void animate(motion::Frame& pose,int clip,double phase) const;
};

struct Pack {
    std::string id, name, author;
    uint32_t revision=0;
    std::optional<RigStyle> rig;
    std::shared_ptr<const Model> model;
    bool sprite() const { return !rig && !model; }
    int cell=0, size=96;
    bool mirror=true;
    Bitmap sheet;
    std::array<std::vector<int>,std::size(motion::catalog)> clips;

    const std::vector<int>& sequence(int clip) const;
    // Draw onto a cleared square pet layer, with the feet at (1/2, 3/4).
    void draw(Bitmap& target,int clip,double phase,bool left) const;
};
using Pet = std::shared_ptr<const Pack>;

Path library();
std::vector<std::string> list();
// Report invalid packages and I/O errors as std::runtime_error.
Pet importModel(const Path& file);
Pet saveActions(const Pack& original,const Actions& edits);
Pet load(const std::string& id);
Pet read(const Path& folder);
// Import or export only the validated files, never replacing a package.
Pet copyPack(const Path& folder,const Path& destination);
} // namespace cat::workshop
