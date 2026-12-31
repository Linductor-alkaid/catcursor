#include "model_data.h"
#include "rig_math.h"
#include <limits>
#include <stdexcept>

namespace cat::workshop {
using namespace rigMath;
Vec3 Action::angles(int joint,double time) const {
    auto track=keys.find(joint);
    if(track==keys.end() || track->second.empty()) return {};
    const auto& frames=track->second;
    auto end=frames.upper_bound(int(time));
    if(end==frames.begin()) return end->second;
    auto start=std::prev(end);
    if(end==frames.end()) return start->second;
    return mix(start->second,end->second,(time-start->first)/(end->first-start->first));
}

namespace {
// Column-major affine transforms, as stored by glTF.
Matrix product(const Matrix& a,const Matrix& b) {
    Matrix out{};
    for(int i=0;i<16;i+=4)
        for(int j=0;j<4;++j)
            for(int k=0;k<4;++k) out[i+j]+=a[k*4+j]*b[i+k];
    return out;
}
Vector4 normalize(Vector4 q) {
    double n=0;
    for(auto c:q) n+=c*c;
    if(n<1e-15) return {0,0,0,1};
    for(auto& c:q) c/=std::sqrt(n);
    return q;
}
Matrix rotation(Vector4 q) {
    const auto [x,y,z,w]=normalize(q);
    return {1-2*(y*y+z*z),2*(x*y+w*z),2*(x*z-w*y),0,
            2*(x*y-w*z),1-2*(x*x+z*z),2*(y*z+w*x),0,
            2*(x*z+w*y),2*(y*z-w*x),1-2*(x*x+y*y),0,
            0,0,0,1};
}
Matrix local(const Model::Data::Node& node) {
    auto m=rotation(node.rotation);
    for(int i=0;i<3;++i) {
        m[12+i]=node.translation[i];
        for(int j=0;j<3;++j) m[4*i+j]*=node.scale[i];
    }
    return product(node.matrix,m);
}
Matrix offset(Vec3 degrees) {
    auto a=mul(degrees,3.141592653589793/360);
    return product(rotation({0,0,std::sin(a.z),std::cos(a.z)}),
        product(rotation({0,std::sin(a.y),0,std::cos(a.y)}),
                rotation({std::sin(a.x),0,0,std::cos(a.x)})));
}
Vec3 transform(const Matrix& m,Vec3 p) {
    return {m[0]*p.x+m[4]*p.y+m[8]*p.z+m[12],
            m[1]*p.x+m[5]*p.y+m[9]*p.z+m[13],
            m[2]*p.x+m[6]*p.y+m[10]*p.z+m[14]};
}
}
Vector4 Model::Data::Track::sample(double time) const {
    size_t i=std::upper_bound(times.begin(),times.end(),time)-times.begin();
    if(!i) return values.front();
    auto a=values[i-1];
    if(i==times.size() || step) return a;
    auto b=values[i];
    double t=(time-times[i-1])/(times[i]-times[i-1]),u=1-t;
    if(path==Rotation) {
        a=normalize(a);
        b=normalize(b);
        double cosine=0;
        for(int k=0;k<4;++k) cosine+=a[k]*b[k];
        if(cosine<0) { cosine=-cosine; for(auto& v:b) v=-v; }
        if(cosine<.9995) {
            double angle=std::acos(cosine);
            u=std::sin(u*angle)/std::sin(angle);
            t=std::sin(t*angle)/std::sin(angle);
        }
    }
    for(int k=0;k<4;++k) a[k]=a[k]*u+b[k]*t;
    return a;
}

std::vector<Matrix> Model::Data::pose(const Action& action,double phase) const {
    auto current=nodes;
    if(action.source>=0) {
        const auto& anim=animations.at(action.source);
        for(const auto& track:anim.tracks) {
            auto& node=current[track.node];
            auto value=track.sample(phase*anim.duration);
            switch(track.path) {
                case Track::Translation: node.translation=value; break;
                case Track::Rotation: node.rotation=value; break;
                case Track::Scale: node.scale=value; break;
            }
        }
    }
    std::vector<Matrix> world(nodes.size());
    for(auto i:order) world[i]=local(current[i]);
    for(const auto& [joint,frames]:action.keys) {
        auto& m=world[jointNodes.at(joint)];
        m=product(m,offset(action.angles(joint,phase*100)));
    }
    for(auto i:order) {
        int parent=nodes[i].parent;
        if(parent>=0) world[i]=product(world[parent],world[i]);
    }
    return world;
}
std::vector<Vec3> Model::Data::skin(const std::vector<Matrix>& world) const {
    std::vector<Matrix> palette;
    for(auto& b:bindings) palette.push_back(product(world[b.node],b.inverse));
    std::vector<Vec3> points;
    points.reserve(vertices.size());
    for(const auto& v:vertices) {
        Vec3 p{};
        for(int i=0;i<4;++i) if(v.weights[i]>0)
            p=add(p,transform(palette[v.joints[i]],v.position),v.weights[i]);
        points.push_back(p);
    }
    return points;
}
void Model::Data::fit() {
    auto points=skin(pose({},0));
    Vec3 low=points.front(), high=low;
    for(auto p:points) {
        if(!(std::abs(p.x)<1e12 && std::abs(p.y)<1e12 && std::abs(p.z)<1e12))
            throw std::runtime_error("模型坐标超出范围");
        low={std::min(low.x,p.x),std::min(low.y,p.y),std::min(low.z,p.z)};
        high={std::max(high.x,p.x),std::max(high.y,p.y),std::max(high.z,p.z)};
    }
    origin=mix(low,high,.5);
    origin.y=low.y;
    double size=std::max(high.y-low.y,std::hypot(high.x-low.x,high.z-low.z));
    if(size<1e-8) throw std::runtime_error("模型尺寸无效");
    scale=117/size;
}

std::vector<Point> Model::draw(Bitmap& b,const Action& action,double phase,double yaw,bool bones,int selected) const {
    int n=b.width;
    if(n<12 || n>4096 || b.height!=n || b.pixels.size()!=size_t(n)*n*4 ||
       !std::isfinite(phase) || !std::isfinite(yaw)) throw std::invalid_argument("Invalid model target");
    auto world=data->pose(action,std::clamp(phase,0.,1.));
    auto points=data->skin(world);
    double s=std::sin(yaw),c=std::cos(yaw);
    auto project=[&](Vec3 p) {
        p=mul(sub(p,data->origin),data->scale*n/192.);
        double z=p.z*c-p.x*s;
        Vec3 q{n*.5+p.x*c+p.z*s,n*.75+.375*z-.927*p.y,.927*z+.375*p.y};
        if(!(std::abs(q.x)<1e7 && std::abs(q.y)<1e7 && std::abs(q.z)<1e7)) return Vec3{-1e6,-1e6,-1e6};
        return q;
    };
    for(auto& p:points) p=project(p);
    std::vector<float> depth(n*n,-std::numeric_limits<float>::infinity());
    // Cap fragment work even for degenerate, highly overdrawn imports.
    int64_t budget=std::max<int64_t>(2000000,32LL*n*n);
    for(const auto& tri:data->triangles) {
        auto a=points[tri.a], ab=sub(points[tri.b],a), ac=sub(points[tri.c],a);
        auto normal=cross(ab,ac);
        if(std::abs(normal.z)<1e-6) continue;
        double light=.68+.32*std::abs(dot(unit(normal),{-.28,-.55,.785}));
        int x0=std::max(0,int(a.x+std::min({0.,ab.x,ac.x})));
        int x1=std::min(n-1,int(a.x+std::max({0.,ab.x,ac.x})));
        int y0=std::max(0,int(a.y+std::min({0.,ab.y,ac.y})));
        int y1=std::min(n-1,int(a.y+std::max({0.,ab.y,ac.y})));
        if(x1<x0 || y1<y0) continue;
        budget-=int64_t(x1-x0+1)*(y1-y0+1);
        if(budget<0) break;
        const auto& va=data->vertices[tri.a];
        const auto& vb=data->vertices[tri.b];
        const auto& vc=data->vertices[tri.c];
        for(int y=y0;y<=y1;++y) for(int x=x0;x<=x1;++x) {
            double dx=x+.5-a.x,dy=y+.5-a.y;
            double u=(dx*ac.y-dy*ac.x)/normal.z,v=(dy*ab.x-dx*ab.y)/normal.z,w=1-u-v;
            if(std::min({u,v,w})< -1e-7) continue;
            double z=a.z+u*ab.z+v*ac.z;
            int i=y*n+x;
            if(z<=depth[i]) continue;
            const uint8_t* texel=nullptr;
            if(tri.texture>=0) {
                auto& tex=data->textures[tri.texture];
                auto wrap=[](double f,int size){return std::min(size-1,int((f-std::floor(f))*size));};
                int tx=wrap(w*va.u+u*vb.u+v*vc.u,tex.width);
                int ty=wrap(w*va.v+u*vb.v+v*vc.v,tex.height);
                texel=&tex.pixels[4*(ty*tex.width+tx)];
            }
            auto color=[&](int k){return std::clamp(w*va.color[k]+u*vb.color[k]+v*vc.color[k],0.,1.);};
            double alpha=color(3)*(texel?texel[3]:255);
            if(alpha<1) continue;
            depth[i]=float(z);
            auto* out=&b.pixels[4*i];
            for(int k=0;k<3;++k)
                out[k]=uint8_t(std::sqrt(color(2-k))*light*(texel?texel[k]:255)*alpha/255);
            out[3]=uint8_t(alpha);
        }
    }
    std::vector<Point> joints;
    if(!bones) return joints;
    std::vector<bool> joint(world.size());
    for(int i:data->jointNodes) {
        auto p=project(transform(world[i],{}));
        joints.push_back({float(p.x),float(p.y)});
        joint[i]=true;
    }
    auto dotAt=[&](Point p,int radius,uint32_t color) {
        for(int dy=-radius;dy<=radius;++dy) for(int dx=-radius;dx<=radius;++dx) {
            int x=int(p.x)+dx,y=int(p.y)+dy;
            if(x<0 || y<0 || x>=n || y>=n || dx*dx+dy*dy>radius*radius) continue;
            for(int k=0;k<4;++k) b.pixels[(y*n+x)*4+k]=uint8_t(color>>(k*8));
        }
    };
    for(size_t j=0;j<joints.size();++j) {
        int parent=data->nodes[data->jointNodes[j]].parent;
        while(parent>=0 && !joint[parent]) parent=data->nodes[parent].parent;
        if(parent<0) continue;
        auto q=project(transform(world[parent],{}));
        auto p=joints[j];
        int steps=int(std::hypot(q.x-p.x,q.y-p.y))+1;
        if(steps>n*2) continue;
        for(int step=0;step<steps;++step) {
            float f=float(step)/steps;
            dotAt({float(p.x+f*(q.x-p.x)),float(p.y+f*(q.y-p.y))},n/300,0xff156080);
        }
    }
    int r=std::max(2,n/90);
    for(auto p:joints) { dotAt(p,r+1,0xff154760); dotAt(p,r,0xff5cf6ee); }
    if(selected>=0) { dotAt(joints.at(selected),r+4,0xff281816); dotAt(joints[selected],r+2,0xffffb527); }
    return joints;
}
} // namespace cat::workshop
