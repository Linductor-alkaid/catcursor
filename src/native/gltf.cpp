#include "model_data.h"
#include "eui/json.h"
#include <png.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <sstream>
#include <stdexcept>
#include <string_view>

namespace cat::workshop {
namespace {
using namespace eui::json;
using std::string;
using std::to_string;
using Data=Model::Data;
void require(bool ok,const char* reason) {
    if(!ok) throw std::runtime_error(reason);
}
int integer(Value v,int limit) {
    uint64_t n;
    require(limit>=0 && v.unsignedInteger(n) && n<=uint64_t(limit),"模型索引或计数无效");
    return int(n);
}
int optional(Value v,int fallback,int limit) { return v.valid()?integer(v,limit):fallback; }
int count(Value list,int limit) {
    if(!list.valid()) return 0;
    require(list.type()==Type::Array && list.size()<=size_t(limit),"模型数组无效或超出容量");
    return int(list.size());
}
Value item(Value a,Value index) {
    require(a.type()==Type::Array && a.size()>0 && a.size()<=65536,"模型引用的数组不存在或过大");
    return a.at(integer(index,int(a.size())-1));
}
string label(Value v,string fallback={}) {
    if(!v.valid()) return fallback;
    string name;
    require(v.string(name) && name.size()<=256 && name.find_first_of("\n\r\t")==string::npos,"模型文本无效");
    return name.empty()?fallback:name;
}
double number(Value v,double max=1e7) {
    double f;
    require(v.number(f) && std::abs(f)<=max,"模型数值无效");
    return f;
}
template<size_t N> void readVector(Value v,std::array<double,N>& out,int size) {
    if(!v.valid()) return;
    require(count(v,size)==size,"模型向量维数错误");
    for(int i=0;i<size;++i) out[i]=number(v.at(i));
}
template<class T> T read(const char* p) {
    T value;
    std::memcpy(&value,p,sizeof(value));
    return value;
}
string dataUri(Value v,const string& mime) {
    string uri, prefix="data:"+mime+";base64,";
    require(v.string(uri) && uri.compare(0,prefix.size(),prefix)==0,"请使用 GLB 或内嵌数据的 glTF，不能引用外部资源");
    std::array<int,256> digits;
    digits.fill(-1);
    string alphabet="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    for(int i=0;i<64;++i) digits[alphabet[i]]=i;
    string result;
    unsigned value=0;
    int bits=0;
    for(size_t i=prefix.size();i<uri.size();++i) {
        if(uri[i]=='=') { require(i+2>=uri.size(),"Base64 填充无效"); break; }
        int digit=digits[static_cast<unsigned char>(uri[i])];
        require(digit>=0,"Base64 数据无效");
        value=(value<<6)|unsigned(digit);
        bits+=6;
        if(bits>=8) { bits-=8; result.push_back(char(value>>bits)); }
    }
    return result;
}

// All offsets are checked against a bounded view before any component reads.
struct Accessor {
    const char* base;
    int n,components,format,width,stride;
    bool normalized;
    double at(int i,int k=0) const {
        const char* p=base+i*stride+k*width;
        if(format==5126) {
            double f=read<float>(p);
            require(std::abs(f)<=1e7,"模型浮点值无效");
            return f;
        }
        auto u=width==1?read<uint8_t>(p):width==2?read<uint16_t>(p):read<uint32_t>(p);
        return normalized?u/(width==1?255.:65535.):double(u);
    }
    Vector4 vector(int i) const {
        Vector4 v{};
        for(int k=0;k<components;++k) v[k]=at(i,k);
        return v;
    }
};
struct Loader {
    Model model;
    Data data;
    Document doc;
    Value root;
    string embedded;
    std::string_view buffer;
    int pixelBudget=4194304;
    std::map<int,int> textureIndex;

    void parse(const string& bytes) {
        string json;
        bool glb=bytes.compare(0,4,"glTF")==0;
        if(glb) {
            auto word=[&](size_t i){return read<uint32_t>(bytes.data()+i);};
            require(bytes.size()>=28 && word(4)==2 && word(8)==bytes.size() &&
                    word(16)==0x4e4f534a && word(12)<=bytes.size()-28,"GLB 头部无效");
            size_t pos=20+word(12);
            require(word(pos+4)==0x004e4942 && word(pos)==bytes.size()-pos-8,"GLB 缺少内嵌 BIN");
            json=bytes.substr(20,pos-20);
            buffer=std::string_view(bytes).substr(pos+8);
        } else json=bytes;
        require(doc.parse(json),"无法解析 glTF JSON");
        root=doc.root();
        require(label(root.get("asset").get("version"))=="2.0" && !root.get("extensionsRequired").size(),
                "仅支持无需扩展的 glTF 2.0");
        require(count(root.get("buffers"),1)==1,"需要一个内嵌缓冲区");
        auto buf=root.get("buffers").at(0);
        if(glb) require(!buf.get("uri").valid(),"GLB 不能引用外部缓冲区");
        else {
            embedded=dataUri(buf.get("uri"),"application/octet-stream");
            buffer=embedded;
        }
        size_t length=integer(buf.get("byteLength"),16<<20);
        require(length<=buffer.size() && buffer.size()-length<=3,"缓冲区长度无效");
        buffer=buffer.substr(0,length);
        nodes();
        meshes();
        animations();
        data.fit();
    }
    std::string_view view(Value v) const {
        integer(v.get("buffer"),0);
        int offset=optional(v.get("byteOffset"),0,int(buffer.size()));
        int length=integer(v.get("byteLength"),int(buffer.size())-offset);
        return buffer.substr(offset,length);
    }
    Accessor accessor(Value index,int dim,bool floats=true) const {
        auto a=item(root.get("accessors"),index);
        auto bv=item(root.get("bufferViews"),a.get("bufferView"));
        auto bytes=view(bv);
        auto type=label(a.get("type"));
        int size=type=="VEC2"?2:type=="VEC3"?3:type=="VEC4"?4:type=="MAT4"?16:type=="SCALAR"?1:0;
        require((size==dim || (!dim && (size==3 || size==4))) && !a.get("sparse").valid(),
                "不支持稀疏或维度不匹配的访问器");
        int format=integer(a.get("componentType"),5126);
        require(format==5126 || (!floats && (format==5121 || format==5123 || format==5125)),
                "不支持的模型分量类型");
        bool norm=false;
        if(auto v=a.get("normalized");v.valid())
            require(v.boolean(norm) && (!norm || format==5121 || format==5123),"归一化标志无效");
        int width=format==5121?1:format==5123?2:4;
        int stride=optional(bv.get("byteStride"),size*width,252);
        int offset=optional(a.get("byteOffset"),0,int(bytes.size()));
        int n=integer(a.get("count"),262144);
        require(n && stride>=size*width && offset+(n-1)*stride+size*width<=int(bytes.size()),"模型数据越界");
        return {bytes.data()+offset,n,size,format,width,stride,norm};
    }
    void nodes() {
        auto list=root.get("nodes");
        int n=count(list,512);
        require(n>0,"模型缺少节点");
        data.nodes.resize(n);
        for(int i=0;i<n;++i) {
            auto v=list.at(i);
            auto& node=data.nodes[i];
            readVector(v.get("matrix"),node.matrix,16);
            readVector(v.get("translation"),node.translation,3);
            readVector(v.get("rotation"),node.rotation,4);
            readVector(v.get("scale"),node.scale,3);
            auto children=v.get("children");
            for(int j=0;j<count(children,n);++j) {
                auto& child=data.nodes[integer(children.at(j),n-1)];
                require(child.parent<0,"模型节点有多个父级");
                child.parent=i;
            }
        }
        for(int i=0;i<n;++i) if(data.nodes[i].parent<0) data.order.push_back(i);
        for(size_t i=0;i<data.order.size();++i) {
            auto children=list.at(data.order[i]).get("children");
            for(size_t j=0;j<children.size();++j) data.order.push_back(integer(children.at(j),n-1));
        }
        require(data.order.size()==list.size(),"模型节点形成循环");
    }
    int texture(Value info) {
        if(!info.valid()) return -1;
        optional(info.get("texCoord"),0,0);
        auto source=item(root.get("textures"),info.get("index")).get("source");
        int id=integer(source,255);
        if(textureIndex.count(id)) return textureIndex.at(id);
        auto image=item(root.get("images"),source);
        string uri;
        std::string_view bytes;
        if(image.get("uri").valid()) {
            require(!image.get("bufferView").valid(),"贴图引用无效");
            uri=dataUri(image.get("uri"),"image/png");
            bytes=uri;
        } else bytes=view(item(root.get("bufferViews"),image.get("bufferView")));
        png_image png{};
        png.version=PNG_IMAGE_VERSION;
        struct Free { png_image* p; ~Free(){png_image_free(p);} } cleanup{&png};
        require(png_image_begin_read_from_memory(&png,bytes.data(),bytes.size())!=0,"基础色贴图需要内嵌 PNG");
        require(png.width<=2048 && png.height<=2048 && int(png.width*png.height)<=pixelBudget,"模型贴图过大");
        pixelBudget-=int(png.width*png.height);
        png.format=PNG_FORMAT_BGRA;
        Bitmap b;
        b.width=int(png.width); b.height=int(png.height);
        b.pixels.resize(PNG_IMAGE_SIZE(png));
        require(png_image_finish_read(&png,nullptr,b.pixels.data(),0,nullptr)!=0,"无法解码模型贴图");
        data.textures.push_back(std::move(b));
        return textureIndex[id]=int(data.textures.size())-1;
    }
    void primitive(Value p,int first,int joints) {
        require(optional(p.get("mode"),4,6)==4 && !p.get("targets").size(),"请导出无形态键的三角网格");
        auto attr=p.get("attributes");
        auto pos=accessor(attr.get("POSITION"),3);
        require(pos.n+data.vertices.size()<=65536,"顶点总数超过 65536");
        auto field=[&](const char* key,int dim) {
            auto a=accessor(attr.get(key),dim,false);
            require(a.n==pos.n,"顶点属性长度不一致");
            return a;
        };
        Value mat;
        if(p.get("material").valid()) mat=item(root.get("materials"),p.get("material"));
        auto pbr=mat.get("pbrMetallicRoughness");
        Vector4 base{1,1,1,1};
        readVector(pbr.get("baseColorFactor"),base,4);
        int tex=texture(pbr.get("baseColorTexture"));
        Accessor ids{},weights{},uv{},color{};
        if(joints) {
            ids=field("JOINTS_0",4);
            weights=field("WEIGHTS_0",4);
            require((ids.format==5121 || ids.format==5123) && !ids.normalized && !attr.get("JOINTS_1").valid(),
                    "每个顶点最多绑定四根骨骼");
        }
        if(tex>=0) uv=field("TEXCOORD_0",2);
        if(attr.get("COLOR_0").valid()) color=field("COLOR_0",0);
        int start=int(data.vertices.size());
        for(int i=0;i<pos.n;++i) {
            Data::Vertex v;
            v.position={pos.at(i),pos.at(i,1),pos.at(i,2)};
            v.color=base;
            for(int k=0;k<color.components;++k) v.color[k]*=color.at(i,k);
            if(tex>=0) { v.u=uv.at(i); v.v=uv.at(i,1); }
            if(joints) {
                double sum=0;
                for(int k=0;k<4;++k) {
                    int j=int(ids.at(i,k));
                    double w=weights.at(i,k);
                    require(j<joints && w>=0 && w<=1,"骨骼编号或权重无效");
                    v.joints[k]=first+j;
                    v.weights[k]=w;
                    sum+=w;
                }
                require(sum>0,"存在没有骨骼权重的顶点");
                for(auto& w:v.weights) w/=sum;
            } else { v.joints[0]=first; v.weights[0]=1; }
            data.vertices.push_back(v);
        }
        Accessor indices{};
        if(p.get("indices").valid()) {
            indices=accessor(p.get("indices"),1,false);
            require(indices.format!=5126 && !indices.normalized,"网格索引类型无效");
        }
        int n=indices.n?indices.n:pos.n;
        require(n%3==0 && n/3+data.triangles.size()<=65536,"需要最多 65536 个三角形");
        auto index=[&](int i) {
            double vertex=indices.n?indices.at(i):i;
            require(vertex<pos.n,"三角形索引越界");
            return start+int(vertex);
        };
        for(int i=0;i<n;i+=3) data.triangles.push_back({index(i),index(i+1),index(i+2),tex});
    }
    void meshes() {
        auto list=root.get("nodes");
        for(int i:data.order) {
            auto node=list.at(i);
            if(!node.get("mesh").valid()) continue;
            int first=int(data.bindings.size()), n=0;
            if(node.get("skin").valid()) {
                auto skin=item(root.get("skins"),node.get("skin"));
                auto joints=skin.get("joints");
                n=count(joints,256);
                require(n>0 && first+n<=8192,"蒙皮骨骼数量无效");
                Accessor matrices{};
                if(skin.get("inverseBindMatrices").valid()) {
                    matrices=accessor(skin.get("inverseBindMatrices"),16);
                    require(matrices.n==n,"逆绑定矩阵数量错误");
                }
                for(int j=0;j<n;++j) {
                    int id=integer(joints.at(j),int(list.size())-1);
                    Matrix inverse=identity;
                    if(matrices.n) for(int k=0;k<16;++k) inverse[k]=matrices.at(j,k);
                    data.bindings.push_back({id,inverse});
                    if(std::find(data.jointNodes.begin(),data.jointNodes.end(),id)==data.jointNodes.end()) {
                        data.jointNodes.push_back(id);
                        model.joints.push_back(label(list.at(id).get("name"),"Joint "+to_string(id)));
                    }
                }
            } else data.bindings.push_back({i,identity});
            auto primitives=item(root.get("meshes"),node.get("mesh")).get("primitives");
            require(count(primitives,256)>0,"缺少三角网格");
            for(size_t j=0;j<primitives.size();++j) primitive(primitives.at(j),first,n);
        }
        require(!model.joints.empty() && !data.triangles.empty(),"需要带蒙皮和骨骼的模型");
    }
    void animations() {
        auto list=root.get("animations");
        int remaining=262144;
        for(int i=0;i<count(list,128);++i) {
            auto anim=list.at(i);
            model.animations.push_back(label(anim.get("name"),"Animation "+to_string(i)));
            Data::Animation out;
            auto channels=anim.get("channels");
            require(count(channels,1536)>0,"动画缺少通道");
            for(size_t j=0;j<channels.size();++j) {
                auto ch=channels.at(j);
                auto sampler=item(anim.get("samplers"),ch.get("sampler"));
                auto target=ch.get("target");
                auto path=label(target.get("path"));
                auto interpolation=label(sampler.get("interpolation"),"LINEAR");
                require(interpolation=="LINEAR" || interpolation=="STEP","请将动画烘焙为 LINEAR 或 STEP");
                Data::Track track;
                track.step=interpolation=="STEP";
                track.node=integer(target.get("node"),int(data.nodes.size())-1);
                if(path=="translation") track.path=Data::Track::Translation;
                else if(path=="rotation") track.path=Data::Track::Rotation;
                else if(path=="scale") track.path=Data::Track::Scale;
                else throw std::runtime_error("仅支持位移、旋转、缩放动画");
                auto input=accessor(sampler.get("input"),1);
                auto output=accessor(sampler.get("output"),path=="rotation"?4:3);
                require(input.n==output.n && input.n<=remaining,"动画采样数量不匹配或过多");
                remaining-=input.n;
                for(int k=0;k<input.n;++k) {
                    double t=input.at(k);
                    require(t>=0 && (!k || t>track.times.back()),"动画时间须严格递增");
                    track.times.push_back(t);
                    track.values.push_back(output.vector(k));
                }
                out.duration=std::max(out.duration,track.times.back());
                out.tracks.push_back(std::move(track));
            }
            data.animations.push_back(std::move(out));
        }
        for(size_t i=0;i<model.actions.size();++i) {
            auto key=string(motion::catalog[i].name);
            auto lower=[](string s) {
                for(auto& c:s) if(c>='A' && c<='Z') c+=32;
                return s;
            };
            for(size_t j=0;j<model.animations.size();++j)
                if(lower(model.animations[j])==lower(key)) model.actions[i].source=int(j);
        }
    }
    void edits(const string& json) {
        if(json.empty()) return;
        Document motion;
        require(json.size()<=524288 && motion.parse(json) && motion.root().type()==Type::Object,"motion.json 无效或过大");
        int remaining=4096;
        size_t known=0;
        for(size_t i=0;i<model.actions.size();++i) {
            auto entry=motion.root().get(cat::motion::catalog[i].name);
            if(!entry.valid()) continue;
            ++known;
            auto& action=model.actions[i];
            auto source=entry.get("source"), keys=entry.get("keys");
            require(entry.type()==Type::Object && entry.size()==size_t(source.valid()+keys.valid()),"动作字段无效");
            if(source.valid()) action.source=source.isNull()?-1:integer(source,int(model.animations.size())-1);
            int n=count(keys,remaining);
            remaining-=n;
            for(int j=0;j<n;++j) {
                auto frame=keys.at(j);
                require(count(frame,5)==5,"关键帧需要关节、时间和三个转角");
                auto& track=action.keys[integer(frame.at(0),int(model.joints.size())-1)];
                Vec3 angles{number(frame.at(2),180),number(frame.at(3),180),number(frame.at(4),180)};
                require(track.emplace(integer(frame.at(1),100),angles).second,"同一关节存在重复关键帧");
            }
        }
        require(known==motion.root().size(),"motion.json 含未知动作");
    }
};
} // namespace

std::shared_ptr<const Model> loadModel(const string& bytes,const string& edits) {
    require(bytes.size()<=16*1024*1024,"模型超过 16 MiB");
    Loader loader;
    loader.parse(bytes);
    loader.edits(edits);
    loader.model.data=std::make_shared<Data>(std::move(loader.data));
    return std::make_shared<Model>(std::move(loader.model));
}

string serialize(const Actions& actions) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out.precision(12);
    out<<"{\n";
    for(size_t i=0;i<actions.size();++i) {
        const auto& action=actions[i];
        if(i) out<<",\n";
        out<<"  \""<<motion::catalog[i].name<<"\": {\"source\": "
           <<(action.source<0?"null":to_string(action.source))<<", \"keys\": [";
        bool comma=false;
        for(auto& [joint,track]:action.keys) for(auto& [time,a]:track) {
            if(comma) out<<", ";
            out<<"["<<joint<<","<<time<<","<<a.x<<","<<a.y<<","<<a.z<<"]";
            comma=true;
        }
        out<<"]}";
    }
    return out.str()+"\n}\n";
}
} // namespace cat::workshop
