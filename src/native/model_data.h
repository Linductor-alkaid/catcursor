#pragma once
#include "model.h"

namespace cat::workshop {
using Vector4=std::array<double,4>;
using Matrix=std::array<double,16>;
inline constexpr Matrix identity={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
struct Model::Data {
    struct Node {
        int parent=-1;
        Matrix matrix=identity;
        Vector4 translation{}, rotation{0,0,0,1}, scale{1,1,1,0};
    };
    struct Binding { int node; Matrix inverse; };
    struct Vertex {
        Vec3 position;
        std::array<int,4> joints{};
        Vector4 weights{};
        double u=0,v=0;
        Vector4 color{1,1,1,1};
    };
    struct Triangle { int a,b,c,texture; };
    struct Track {
        enum Path { Translation,Rotation,Scale } path;
        int node;
        bool step;
        std::vector<double> times;
        std::vector<Vector4> values;
        Vector4 sample(double time) const;
    };
    struct Animation { double duration=0; std::vector<Track> tracks; };
    std::vector<Node> nodes;
    std::vector<int> order, jointNodes;
    std::vector<Binding> bindings;
    std::vector<Vertex> vertices;
    std::vector<Triangle> triangles;
    std::vector<Bitmap> textures;
    std::vector<Animation> animations;
    Vec3 origin;
    double scale=1;
    std::vector<Matrix> pose(const Action&,double phase) const;
    std::vector<Vec3> skin(const std::vector<Matrix>& world) const;
    void fit();
};
} // namespace cat::workshop
