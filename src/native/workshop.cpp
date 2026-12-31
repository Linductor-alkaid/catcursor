#include "workshop.h"
#include "eui/json.h"
#include <png.h>
#include <zlib.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <random>
#include <stdexcept>

namespace cat::workshop {
namespace fs = std::filesystem;
namespace {
using std::string;
using std::runtime_error;
using eui::json::Value;
using eui::json::Type;

bool validId(const string& id) {
    if(id.empty() || id.size()>48 || id[0]<'a' || id[0]>'z' ||
       id.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_-")!=string::npos) return false;
    // Windows device names are reserved even without an extension.
    return id!="con" && id!="prn" && id!="aux" && id!="nul" &&
        !(id.size()==4 && (id.substr(0,3)=="com" || id.substr(0,3)=="lpt") &&
          id[3]>='0' && id[3]<='9');
}

string bytes(const Path& file,size_t limit) {
    std::error_code ec;
    const auto label=file.filename().u8string();
    if(!fs::is_regular_file(fs::symlink_status(file,ec)))
        throw runtime_error("需要普通文件 "+label);
    auto n=fs::file_size(file,ec);
    if(ec || !n || n>limit) throw runtime_error(label+" 为空、不可读或过大");
    string data(size_t(n),'\0');
    std::ifstream in(file,std::ios::binary);
    if(!in.read(data.data(),data.size())) throw runtime_error("读取失败 "+label);
    return data;
}

Bitmap decode(const string& data,int cell) {
    png_image image{};
    image.version=PNG_IMAGE_VERSION;
    struct Cleanup { png_image* p; ~Cleanup(){ png_image_free(p); } } cleanup{&image};
    if(!png_image_begin_read_from_memory(&image,data.data(),data.size()))
        throw runtime_error("无法读取 pet.png");
    if(image.width>2048 || image.height>2048 || image.width%cell || image.height%cell)
        throw runtime_error("图像宽高须为 cell 的整数倍，且不超过 2048");
    image.format=PNG_FORMAT_BGRA;
    Bitmap b;
    b.width=int(image.width);
    b.height=int(image.height);
    b.pixels.resize(PNG_IMAGE_SIZE(image));
    if(!png_image_finish_read(&image,nullptr,b.pixels.data(),0,nullptr))
        throw runtime_error("pet.png 解码失败");
    for(size_t i=0;i<b.pixels.size();i+=4)
        for(int c=0;c<3;++c) b.pixels[i+c]=uint8_t((b.pixels[i+c]*b.pixels[i+3]+127)/255);
    return b;
}

int integer(Value field,int low,int high,const string& key) {
    uint64_t n;
    if(!field.unsignedInteger(n) || n<uint64_t(low) || n>uint64_t(high))
        throw runtime_error(key+" 须为 "+std::to_string(low)+" 至 "+std::to_string(high)+" 的整数");
    return int(n);
}
string label(Value field,const string& key) {
    string value;
    if(!field.string(value) || value.empty() || value.size()>128 ||
       std::any_of(value.begin(),value.end(),[](unsigned char c){ return c<32; }))
        throw runtime_error(key+" 需要 1 至 128 字节的单行文本");
    return value;
}

double number(Value field,double low,double high,const string& key) {
    double value;
    if(!field.number(value) || !std::isfinite(value) || value<low || value>high)
        throw runtime_error(key+" 数值无效或超出范围");
    return value;
}

int color(Value field,const string& key) {
    string hex;
    if(!field.string(hex) || hex.size()!=7 || hex[0]!='#' ||
       hex.find_first_not_of("0123456789abcdefABCDEF",1)!=string::npos)
        throw runtime_error(key+" 需要 #RRGGBB 颜色");
    return std::stoi(hex.substr(1),nullptr,16);
}

void parseAnimations(RigStyle& style,Value animations) {
    using namespace motion;
    static constexpr struct { const char* name; Channel channel; } joints[]={
        {"headYaw",HeadYaw},{"headPitch",HeadPitch},{"headRoll",HeadRoll},
        {"leftEar",LeftPitch},{"rightEar",RightPitch},
        {"tailLift",Lift},{"tailSide",Side},{"tailCurl",CurlUp}
    };
    if(animations.type()!=Type::Object) throw runtime_error("animations 需要动作对象");
    size_t known=0;
    for(size_t i=0;i<style.animations.size();++i) {
        const string action=catalog[i].name;
        auto tracks=animations.get(action);
        if(!tracks.valid()) continue;
        ++known;
        if(tracks.type()!=Type::Object || !tracks.size()) throw runtime_error(action+" 需要关节轨道");
        for(auto joint:joints) {
            auto keys=tracks.get(joint.name);
            if(!keys.valid()) continue;
            const string key=action+"."+joint.name;
            if(keys.type()!=Type::Array || keys.size()<3 || keys.size()>64)
                throw runtime_error(key+" 需要 3 至 64 个角度值");
            RigStyle::Track track{joint.channel,{}};
            for(size_t j=0;j<keys.size();++j)
                track.angles.push_back(number(keys.at(j),-30,30,key)*3.141592653589793/180);
            if(track.angles.front()!=0 || track.angles.back()!=0)
                throw runtime_error(key+" 首尾角度须为 0");
            style.animations[i].push_back(std::move(track));
        }
        if(tracks.size()!=style.animations[i].size()) throw runtime_error(action+" 含未知或重复关节");
    }
    if(known!=animations.size()) throw runtime_error("animations 含未知或重复动作");
}

void parseRig(RigStyle& style,Value rig) {
    const string base=label(rig.get("base"),"rig.base");
    auto it=std::find(std::begin(coats),std::end(coats),base);
    if(it==std::end(coats)) throw runtime_error("未知骨骼模板 "+base);
    style.base=int(it-std::begin(coats));
    size_t known=1;
    auto tint=[&](const char* key,int& out) {
        if(auto v=rig.get(key);v.valid()) { out=color(v,key); ++known; }
    };
    tint("fur",style.fur); tint("rim",style.rim);
    tint("accent",style.accent); tint("eyes",style.eyes);
    auto scale=[&](const char* key,double& out,double low,double high) {
        if(auto v=rig.get(key);v.valid()) { out=number(v,low,high,key); ++known; }
    };
    scale("head",style.head,.85,1.15);
    scale("body",style.body,.85,1.15);
    scale("paws",style.paws,.8,1.25);
    scale("tailLength",style.tailLength,.5,1.15);
    scale("tailWidth",style.tailWidth,.6,1.6);
    if(auto a=rig.get("animations");a.valid()) {
        parseAnimations(style,a);
        ++known;
    }
    if(known!=rig.size()) throw runtime_error("rig 含未知或重复字段");
}

// A direct Blender import may pair fox.gltf with fox.bin. Resolve the
// sibling from the user-selected path only. Package loads never follow URIs.
void embedBuffer(string& json,Path path) {
    eui::json::Document doc;
    if(!doc.parse(json)) return;
    auto buffers=doc.root().get("buffers");
    string uri;
    if(buffers.size()!=1 || !buffers.at(0).get("uri").string(uri) || uri.compare(0,5,"data:")==0) return;
    path.replace_extension(".bin");
    if(uri!=path.filename().u8string() || uri.find_first_of("/\\\"")!=string::npos)
        throw runtime_error("请将同名 .bin 放在 glTF 旁，或导出单文件 GLB");
    string token="\""+uri+"\"";
    auto start=json.find(token);
    if(start==string::npos || json.find(token,start+token.size())!=string::npos)
        throw runtime_error("无法定位唯一的 .bin 引用，请导出 GLB");
    string data=bytes(path,12*1024*1024);
    if(data.size()!=size_t(integer(buffers.at(0).get("byteLength"),1,12*1024*1024,"byteLength")))
        throw runtime_error(".bin 文件长度与 glTF 不符");
    const char* chars="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    string encoded="data:application/octet-stream;base64,";
    encoded.reserve(encoded.size()+4*((data.size()+2)/3));
    for(size_t i=0;i<data.size();i+=3) {
        unsigned a=uint8_t(data[i]);
        unsigned b=i+1<data.size()?uint8_t(data[i+1]):0;
        unsigned c=i+2<data.size()?uint8_t(data[i+2]):0;
        encoded+=chars[a>>2];
        encoded+=chars[((a&3)<<4)|(b>>4)];
        encoded+=i+1<data.size()?chars[((b&15)<<2)|(c>>6)]:'=';
        encoded+=i+2<data.size()?chars[c&63]:'=';
    }
    json.replace(start+1,uri.size(),encoded);
}

struct Source {
    string manifest, asset, filename, edits;
    Pet parse(const Path& folder) {
        std::error_code ec;
        if(manifest.empty()) {
            if(!fs::is_directory(fs::symlink_status(folder,ec))) throw runtime_error("作品目录不可用");
            manifest=bytes(folder/"manifest.json",65536);
        }
        eui::json::Document doc;
        if(!doc.parse(manifest)) throw runtime_error("manifest.json 格式错误，字节 "+std::to_string(doc.error().offset));
        auto root=doc.root();
        integer(root.get("version"),1,1,"version");
        string type;
        if(!root.get("type").string(type) || (type!="rig" && type!="sprite" && type!="model"))
            throw runtime_error("type 需要 model、rig 或 sprite");
        auto p=std::make_shared<Pack>();
        if(!root.get("id").string(p->id) || !validId(p->id)) throw runtime_error("作品 id 无效");
        p->name=label(root.get("name"),"name");
        if(auto a=root.get("author");a.valid()) p->author=label(a,"author");
        auto checksum=crc32(0,reinterpret_cast<const Bytef*>(manifest.data()),uInt(manifest.size()));
        if(type=="model") {
            for(auto key:{"cell","size","mirror","clips","rig"})
                if(root.get(key).valid()) throw runtime_error("模型作品不能包含 "+string(key));
            filename="model.glb";
            if(auto file=root.get("file");file.valid()) filename=label(file,"file");
            if(filename!="model.glb" && filename!="model.gltf") throw runtime_error("需要 model.glb 或 model.gltf");
            if(asset.empty()) {
                asset=bytes(folder/filename,16*1024*1024);
                auto sidecar=folder/"motion.json";
                if(fs::symlink_status(sidecar,ec).type()!=fs::file_type::not_found)
                    edits=bytes(sidecar,524288);
            }
            p->model=loadModel(asset,edits);
            for(auto data:{&asset,&edits})
                checksum=crc32(checksum,reinterpret_cast<const Bytef*>(data->data()),uInt(data->size()));
            p->revision=uint32_t(checksum);
            return p;
        }
        if(root.get("file").valid()) throw runtime_error("仅模型作品可包含 file");
        if(type=="rig") {
            for(auto key:{"cell","size","mirror","clips"})
                if(root.get(key).valid()) throw runtime_error("骨骼作品不能包含帧图字段 "+string(key));
            parseRig(p->rig.emplace(),root.get("rig"));
            p->revision=uint32_t(checksum);
            return p;
        }
        if(root.get("rig").valid()) throw runtime_error("帧图作品不能包含 rig 字段");
        p->cell=integer(root.get("cell"),8,512,"cell");
        if(auto s=root.get("size");s.valid()) p->size=integer(s,32,144,"size");
        if(auto m=root.get("mirror");m.valid() && !m.boolean(p->mirror)) throw runtime_error("mirror 需要布尔值");
        auto clips=root.get("clips");
        if(clips.type()!=Type::Object || !clips.get("idle").valid()) throw runtime_error("缺少 clips.idle");
        filename="pet.png";
        asset=bytes(folder/filename,8*1024*1024);
        p->revision=uint32_t(crc32(checksum,reinterpret_cast<const Bytef*>(asset.data()),uInt(asset.size())));
        p->sheet=decode(asset,p->cell);
        const int count=(p->sheet.width/p->cell)*(p->sheet.height/p->cell);
        size_t known=0;
        for(size_t i=0;i<p->clips.size();++i) {
            const string key=motion::catalog[i].name;
            auto frames=clips.get(key);
            if(!frames.valid()) continue;
            ++known;
            if(frames.type()!=Type::Array || !frames.size() || frames.size()>128)
                throw runtime_error(key+" 需要 1 至 128 个帧编号");
            for(size_t j=0;j<frames.size();++j)
                p->clips[i].push_back(integer(frames.at(j),0,count-1,key));
        }
        if(known!=clips.size()) throw runtime_error("clips 包含未知或重复的动作名");
        return p;
    }
};
} // namespace

std::vector<string> list() {
    std::vector<string> ids;
    auto dir=library();
    if(dir.empty()) return ids;
    std::error_code ec;
    for(fs::directory_iterator it(dir,ec),end; !ec && it!=end; it.increment(ec)) {
        auto id=it->path().filename().u8string();
        std::error_code error;
        if(validId(id) && fs::is_directory(it->symlink_status(error))) ids.push_back(id);
    }
    std::sort(ids.begin(),ids.end());
    return ids;
}
Pet read(const Path& folder) { return Source{}.parse(folder); }
Pet load(const string& id) {
    if(!validId(id) || library().empty()) throw runtime_error("作品 id 或配置目录无效");
    auto pet=read(library()/id);
    if(pet->id!=id) throw runtime_error("作品目录名须与 id 一致");
    return pet;
}
static Pet install(Source files,const Path& folder,const Path& destination) {
    auto pet=files.parse(folder);
    if(destination.empty()) throw runtime_error("无法确定保存位置");
    std::error_code ec;
    fs::create_directories(destination,ec);
    const Path target=destination/pet->id;
    if(ec || !fs::create_directory(target,ec))
        throw runtime_error(ec?"无法创建作品目录":"已有同名作品，请更改 id 或选择其他目录");
    // Write the exact bytes we decoded, with the manifest last.
    auto write=[&](const char* name,const string& data) {
        std::ofstream out(target/name,std::ios::binary);
        out.write(data.data(),data.size());
        out.close();
        return bool(out);
    };
    if((!files.asset.empty() && !write(files.filename.c_str(),files.asset)) ||
       (!files.edits.empty() && !write("motion.json",files.edits)) || !write("manifest.json",files.manifest)) {
        fs::remove(target/"manifest.json",ec);
        fs::remove(target/"motion.json",ec);
        if(!files.filename.empty()) fs::remove(target/files.filename,ec);
        fs::remove(target,ec);
        throw runtime_error("无法写入作品文件");
    }
    return pet;
}

Pet copyPack(const Path& folder,const Path& destination) {
    return install({},folder,destination);
}
Pet importModel(const Path& path) {
    Source files;
    files.asset=bytes(path,16*1024*1024);
    if(files.asset.compare(0,4,"glTF")!=0) embedBuffer(files.asset,path);
    auto hash=crc32(0,reinterpret_cast<const Bytef*>(files.asset.data()),uInt(files.asset.size()));
    string id="model-"+std::to_string(hash);
    auto name=path.stem().u8string();
    if(name.empty() || name.size()>128) name=id;
    string file=files.asset.compare(0,4,"glTF")==0?"model.glb":"model.gltf";
    std::ostringstream json;
    json<<R"({"version":1,"type":"model","id":")"<<id<<R"(","name":)"<<std::quoted(name)
        <<R"(,"file":")"<<file<<"\"}\n";
    files.manifest=json.str();
    return install(std::move(files),{},library());
}

Pet saveActions(const Pack& original,const Actions& edits) {
    if(!original.model || !validId(original.id) || library().empty()) throw runtime_error("请选择模型作品");
    const auto folder=library()/original.id;
    Source files;
    if(files.parse(folder)->revision!=original.revision) throw runtime_error("作品已被其他程序修改，请刷新");
    files.edits=serialize(edits);
    auto updated=files.parse(folder);
    // A fresh, private staging directory keeps writes away from existing links.
    auto stage=folder/(".save-"+std::to_string(std::random_device{}()));
    std::error_code ec;
    if(!fs::create_directory(stage,ec)) throw runtime_error("无法创建临时目录");
    auto temp=stage/"motion.json";
    std::ofstream out(temp,std::ios::binary);
    out<<files.edits;
    out.close();
    if(out) fs::rename(temp,folder/"motion.json",ec);
    bool saved=out && !ec;
    fs::remove(temp,ec);
    fs::remove(stage,ec);
    if(!saved) throw runtime_error("无法保存 motion.json");
    return updated;
}

void RigStyle::animate(motion::Frame& pose,int clip,double phase) const {
    for(const auto& track:animations.at(clip)) {
        const auto& values=track.angles;
        const double t=std::clamp(phase,0.,1.)*(values.size()-1);
        const auto i=std::min(size_t(t),values.size()-2);
        const double u=t-i;
        pose[track.channel]+=values[i]+(values[i+1]-values[i])*u*u*(3-2*u);
    }
}

const std::vector<int>& Pack::sequence(int clip) const {
    if(!sprite()) throw std::logic_error("No sprite sequence");
    if(clip==int(motion::Clip::Run) && clips[clip].empty()) clip=int(motion::Clip::Walk);
    return clips.at(clip).empty()?clips[0]:clips[clip];
}

void Pack::draw(Bitmap& b,int clip,double phase,bool left) const {
    const auto& frames=sequence(clip);
    if(frames.empty() || !std::isfinite(phase) || b.width!=b.height || b.width<12 ||
       b.width>4096 || b.pixels.size()!=size_t(b.width)*b.height*4)
        throw std::invalid_argument("Invalid sprite target");
    const int frame=frames[std::min(frames.size()-1,size_t(std::clamp(phase,0.,1.)*frames.size()))];
    const int columns=sheet.width/cell;
    const int sx=frame%columns*cell, sy=frame/columns*cell;
    const int side=std::max(1,(b.width*size+96)/192);
    const int x0=(b.width-side)/2,y0=b.height*3/4-side*7/8;
    for(int y=0;y<side;++y) {
        const auto* row=sheet.pixels.data()+4*((sy+(2*y+1)*cell/(2*side))*sheet.width+sx);
        auto* dest=b.pixels.data()+4*((y0+y)*b.width+x0);
        for(int x=0;x<side;++x) {
            const int u=(2*x+1)*cell/(2*side);
            std::copy_n(row+4*(mirror && left?cell-1-u:u),4,dest+4*x);
        }
    }
}
} // namespace cat::workshop
