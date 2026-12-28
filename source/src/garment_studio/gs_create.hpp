// SPDX-License-Identifier: GPL-3.0-or-later
// Original surfaces in metres, glTF Y up. No model, donor mesh or reference
// file participates in construction. Fitting and packing happen downstream.
#pragma once
#include "gs_design.hpp"
#include "gs_preview.hpp"
namespace mgs::create {
using Bytes=std::vector<uint8_t>;
using std::to_string;
enum Slot { Shell, SleeveL, SleeveR, Collar, Belt, LegL, LegR, Hip, Neck, Head, Visor,
            GloveL, GloveR, BootL, BootR, Pack, EarL, EarR, Badge, Hood, Count };
inline constexpr const char* names[]={"Torso","Left sleeve","Right sleeve","Collar","Belt","Left leg","Right leg","Hip panel",
    "Neck","Helmet","Visor","Left glove","Right glove","Left boot","Right boot","Backpack","Left earpiece","Right earpiece","Badge","Hood"};
inline constexpr const char* cuts[]={"Blank top","Tee","Jacket","Vest","Trousers","Shorts","Blank trousers","Blank rig","Courier","Sentinel","Pilot"};
inline constexpr int firstRig=7;
inline constexpr const char* prints[]={"Solid","Stripes","Diagonal","Checks","Dots","Diamonds","Piping"};
enum Field { Enabled, Width, Depth, Length, Taper, Waist, Edge, X, Y, Z, Roll, Twist, Room, Lining, Pattern, Repeat,
             Red, Green, Blue, Red2, Green2, Blue2, Fields };
struct FieldInfo {const char* label;int lo,hi,def;const char* suffix;};
inline constexpr FieldInfo info[]={
    {"Include part",0,1,0,""},{"Width",50,160,100,"%"},{"Depth",50,160,100,"%"},{"Length",25,155,100,"%"},
    {"Flare", -40,50,0,"%"},{"Midsection",-30,40,0,"%"},{"Open front",0,105,0," deg"},
    {"Move X",-180,180,0," mm"},{"Move up",-180,180,0," mm"},{"Move forward",-180,180,0," mm"},
    {"Tilt",-60,60,0," deg"},{"Twist",-90,90,0," deg"},{"Local ease",0,30,0," mm"},{"Lining",0,8,0," mm"},
    {"Pattern",0,6,0,""},{"Repeats",1,12,4,""},{"Red",0,255,36,""},{"Green",0,255,78,""},{"Blue",0,255,131,""},
    {"Accent red",0,255,238,""},{"Accent green",0,255,168,""},{"Accent blue",0,255,52,""}
};
static_assert(std::size(names)==Count && std::size(info)==Fields);
struct Panel {
    std::array<int,Fields> v{};
    Panel(){for(int i=0;i<Fields;++i)v[i]=info[i].def;}
    int& operator[](int i){return v.at(i);}
    int operator[](int i)const{return v.at(i);}
    void colour(int rgb){for(int i=0;i<3;++i)v[Red+i]=(rgb>>(16-8*i))&255;}
};
inline constexpr char letters[]=" ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-";
struct Project {
    int cut=1;
    std::string name;
    std::array<Panel,Count> parts;
    bool rig()const{return cut>=firstRig;}
    bool bottom()const{return cut>=4&&cut<firstRig;}
    Kind kind()const{return bottom()?Kind::Bottom:cut==3?Kind::Vest:Kind::Top;}
    bool available(int i)const{
        if(i<0||i>=Count)return false;
        if(rig())return i!=Hood;
        if(bottom())return i==Hip||i==Belt||i==LegL||i==LegR;
        return i<=Belt||i==Badge||i==Hood;
    }
    bool required(int i)const{
        return rig()&&(i==Shell||i==SleeveL||i==SleeveR||i==Hip||i==LegL||i==LegR||i==Neck||i==Head||(i>=GloveL&&i<=BootR));
    }
    bool ready()const{
        if(rig()){for(int i=0;i<Count;++i)if(required(i)&&!parts[i][Enabled])return false;return true;}
        for(auto& p:parts)if(p[Enabled])return true;
        return false;
    }
    std::string text()const{
        std::string s="F5-1 "+to_string(cut)+"\n"+name+"\n";
        for(auto& p:parts){
            for(int x:p.v)s+=to_string(x)+" ";
            s+="\n";
        }
        return s;
    }
};
inline Project preset(int cut){
    if(cut<0||size_t(cut)>=std::size(cuts))fail("Unknown starting shape.");
    Project p;
    p.cut=cut;p.name=cuts[cut];
    auto& a=p.parts;
    for(int i=0;i<Count;++i){
        if(p.required(i)&&cut!=firstRig)a[i][Enabled]=1;
        if(i==Collar||i==Belt||i==GloveL||i==GloveR||i==BootL||i==BootR||i==Pack||i==Neck)a[i].colour(0x202b41);
        if(i==Visor||i==Badge||i==EarL||i==EarR)a[i].colour(0x52e3dc);
        if(!p.rig()&&(i==SleeveL||i==SleeveR))a[i][Length]=cut==1?38:95;
        if(i==LegL||i==LegR)a[i][Length]=cut==5?39:100;
        if(cut==2&&i<=Collar)a[i][Room]=9;
    }
    auto on=[&](std::initializer_list<int> parts){for(int i:parts)a[i][Enabled]=1;};
    switch(cut){
    case 1:on({Shell,SleeveL,SleeveR,Collar});a[Shell][Pattern]=1;break;
    case 2:on({Shell,SleeveL,SleeveR,Collar,Badge});a[Shell][Edge]=22;a[Shell][Lining]=3;a[Shell][Pattern]=6;break;
    case 3:on({Shell,Collar});a[Shell][Length]=87;a[Shell][Pattern]=4;break;
    case 4:case 5:on({Hip,LegL,LegR,Belt});break;
    case 8:on({Visor,Pack,Belt,EarL,EarR,Badge});a[Shell][Pattern]=2;break;
    case 9:on({Visor,Collar,Belt});a[Shell][Width]=121;a[Head][Width]=112;a[Shell].colour(0xae4424);a[Head].colour(0xc16031);break;
    case 10:on({Visor,EarL,EarR,Collar,Badge});a[Shell].colour(0xd4dbd8);a[Head].colour(0xe8e4db);a[Visor].colour(0x23223c);break;
    }
    return p;
}
inline Project parse(const std::string& s){
    auto lines=split(s,'\n');
    if(lines.size()<Count+2||lines[0].rfind("F5-1 ",0)!=0||lines[1].size()>28||lines[1].find_first_not_of(letters)!=std::string::npos)
        fail("Invalid creation.");
    auto p=preset(piece::integer(lines[0].substr(5),0,int(std::size(cuts))-1));
    p.name=lines[1];
    for(int i=0;i<Count;++i){
        auto w=words(lines[i+2]);
        if(w.size()!=Fields)fail("Incomplete creation.");
        for(int j=0;j<Fields;++j)p.parts[i][j]=piece::integer(w[j],info[j].lo,info[j].hi);
        if(!p.available(i)&&p.parts[i][Enabled])fail("Wrong part for shape.");
    }
    if(s!=p.text())fail("Check the creation format.");
    return p;
}
inline image::Picture fabric(const Panel& p){
    image::Picture pic;
    constexpr int n=128;
    pic.w=n;pic.h=n;pic.px.reserve(n*n);
    for(int y=0;y<n;++y)for(int x=0;x<n;++x){
        const int u=x*p[Repeat]%n,v=y*p[Repeat]%n;
        bool accent=false;
        switch(p[Pattern]){
        case 1:accent=v<30;break;
        case 2:accent=(u+v)%n<35;break;
        case 3:accent=(u<64)!=(v<64);break;
        case 4:accent=(u-64)*(u-64)+(v-64)*(v-64)<820;break;
        case 5:accent=std::abs(u-64)+std::abs(v-64)<48;break;
        case 6:accent=x<4||x>=124||y<4||y>=124||v<4;break;
        }
        const int at=accent?Red2:Red;
        pic.px.push_back({uint8_t(p[at]),uint8_t(p[at+1]),uint8_t(p[at+2]),255});
    }
    return pic;
}
struct Bone {const char* name;int parent;V3 at;};
inline constexpr Bone bones[]={
    {"Hips",-1,{0,1,0}},{"Spine",0,{0,1.12f,0}},{"Spine2",1,{0,1.34f,0}},{"Neck",2,{0,1.50f,0}},{"Head",3,{0,1.60f,0}},
    {"LeftArm",2,{.18f,1.44f,0}},{"LeftForeArm",5,{.46f,1.44f,0}},{"LeftHand",6,{.72f,1.44f,0}},
    {"RightArm",2,{-.18f,1.44f,0}},{"RightForeArm",8,{-.46f,1.44f,0}},{"RightHand",9,{-.72f,1.44f,0}},
    {"LeftUpLeg",0,{.09f,.95f,0}},{"LeftLeg",11,{.09f,.52f,0}},{"LeftFoot",12,{.09f,.08f,0}},
    {"RightUpLeg",0,{-.09f,.95f,0}},{"RightLeg",14,{-.09f,.52f,0}},{"RightFoot",15,{-.09f,.08f,0}}
};
struct Form {float x,y,z,rx,rz,span;int joint;bool arm=false,round=false;};
// Longitudinal axis points from the anchor to the free edge.
// Radii and span in millimetres. A pair shares dimensions, not state.
inline Form form(int i,bool robot){
    float side=(i==SleeveR||i==LegR||i==EarR||i==GloveR||i==BootR)?-1.f:1.f;
    switch(i){
    case Shell:return {0,1510,0,robot?174.f:195.f,robot?110.f:133.f,robot?505.f:525.f,2};
    case SleeveL:case SleeveR:return {side*154,1440,0,robot?63.f:81.f,robot?62.f:81.f,573,side>0?5:8,true};
    case Collar:return {0,1540,0,99,98,52,3};
    case Belt:return {0,1037,0,194,142,55,0};
    case Hip:return {0,1020,0,184,134,164,0};
    case LegL:case LegR:return {side*90,925,0,88,114,845,side>0?11:14};
    case Neck:return {0,1600,0,70,68,115,3};
    case Head:return {0,1810,0,127,123,259,4,false,true};
    case Visor:return {0,1745,99,107,50,104,4,false,true};
    case GloveL:case GloveR:return {side*792,1505,0,88,57,130,side>0?7:10,false,true};
    case BootL:case BootR:return {side*90,142,49,81,145,141,side>0?13:16,false,true};
    case Pack:return {0,1460,-130,128,75,312,2,false,true};
    case EarL:case EarR:return {side*121,1745,0,38,48,102,4,false,true};
    case Badge:return {85,1407,robot?104.f:128.f,34,13,68,2,false,true};
    default:return {0,1630,-81,146,113,186,3,false,true};
    }
}
inline void skin(src::Part& part,int slot,Form f,V3 v){
    int a=f.joint,b=a;
    float t=0;
    if(slot==Shell){
        a=v[1]>1.16f?1:0;b=a+1;
        t=(v[1]-(a?1.16f:1.02f))/(a?.19f:.14f);
    }else if(f.arm){
        float x=std::fabs(v[0]);
        if(x<.21f){a=2;b=f.joint;t=(x-.13f)/.08f;}
        else if(x<.61f){b=a+1;t=(x-.386f)/.14f;}
        else{++a;b=a+1;t=(x-.66f)/.09f;}
    }else if(slot==LegL||slot==LegR){
        if(v[1]>.76f){b=0;t=(v[1]-.83f)/.14f;}
        else if(v[1]>.22f){b=a+1;t=(.59f-v[1])/.14f;}
        else{++a;b=a+1;t=(.15f-v[1])/.10f;}
    }
    t=std::clamp(t,0.f,1.f);
    part.joints.push_back({uint16_t(a),uint16_t(b)});
    part.weights.push_back({1-t,t});
}
inline src::Source generate(const Project& design){
    src::Source s;
    constexpr float pi=3.14159265359f;
    for(int i=0;i<Count;++i){
        const auto& p=design.parts[i];
        if(!p[Enabled])continue;
        Form f=form(i,design.rig());
        auto& m=s.parts.emplace_back();
        m.name=names[i];
        m.picture=int(s.pictures.size());m.colour={255,255,255};
        s.pictures.push_back(fabric(p));
        int n=design.cut==9?12:24,rows=f.span>450?18:10;
        const float tilt=p[Roll]*pi/180,side=f.x<0?-1.f:1.f;
        const float gap=p[Edge]*pi/180;
        const bool flip=!f.arm||side>0;
        const uint32_t stride=uint32_t(n+1),layer=stride*uint32_t(rows+1);
        auto tri=[&](uint32_t a,uint32_t b,uint32_t c,bool inside=false){
            if(flip!=inside)std::swap(b,c);
            m.idx.insert(m.idx.end(),{a,b,c});
        };
        auto quad=[&](uint32_t a,uint32_t b,uint32_t c,uint32_t d,bool inner=false){
            tri(a,b,c,inner);tri(a,c,d,inner);
        };
        for(int lining=0;lining<=(p[Lining]>0?1:0);++lining){
            for(int j=0;j<=rows;++j){
                float t=float(j)/float(rows);
                float scale=1+p[Taper]*.01f*t+p[Waist]*.01f*std::sin(pi*t);
                if(f.round)scale*=.10f+.90f*std::pow(std::max(0.f,4*t*(1-t)),.36f);
                else if(i==Shell)scale*=t<.15f?.46f+3.6f*t:1-.16f*std::sin((t-.15f)*pi/.85f);
                else if(f.arm||i==LegL||i==LegR)scale*=1-.29f*t+.05f*std::sin(2*pi*t);
                auto radius=[&](float r,int field){
                    float outer=r*scale*float(p[field])*.01f+float(p[Room]);
                    return outer-std::min(outer*.75f,float(lining*p[Lining]));
                };
                const float rx=radius(f.rx,Width),rz=radius(f.rz,Depth);
                for(int k=0;k<=n;++k){
                    float u=float(k)/float(n);
                    float angle=gap*.5f+(2*pi-gap)*(k==n&&!p[Edge]?0.f:u)+t*p[Twist]*pi/180;
                    float radial=rx*std::sin(angle),along=f.span*p[Length]*.01f*t;
                    float x=f.arm?side*along:radial,y=f.arm?radial:-along;
                    V3 v={(f.x+x*std::cos(tilt)-y*std::sin(tilt)+p[X])*.001f,
                          (f.y+x*std::sin(tilt)+y*std::cos(tilt)+p[Y])*.001f,
                          (f.z+rz*std::cos(angle)+p[Z])*.001f};
                    m.pos.push_back(v);m.uv.push_back({u,t});skin(m,i,f,v);
                    uint32_t q=uint32_t(m.pos.size()-1);
                    if(j&&k)quad(q-stride-1,q-stride,q,q-1,lining!=0);
                }
            }
        }
        if(p[Lining]){
            auto rim=[&](uint32_t a,uint32_t b){quad(b,a,a+layer,b+layer);};
            for(uint32_t k=0;k<uint32_t(n);++k){rim(k,k+1);rim(layer-stride+k+1,layer-stride+k);}
            if(p[Edge])for(uint32_t k=0;k<layer-stride;k+=stride){rim(k+stride,k);rim(k+stride-1,k+2*stride-1);}
        }else if((design.rig()||f.round)&&!p[Edge]){
            for(uint32_t k=1;k+1<uint32_t(n);++k){tri(0,k+1,k);tri(layer-stride,layer-stride+k,layer-stride+k+1);}
        }
        m.nrm.resize(m.pos.size());
        for(size_t j=0;j<m.idx.size();j+=3){
            auto a=m.idx[j],b=m.idx[j+1],c=m.idx[j+2];
            auto normal=cross(sub(m.pos[b],m.pos[a]),sub(m.pos[c],m.pos[a]));
            for(auto q:{a,b,c})m.nrm[q]=add(m.nrm[q],normal);
        }
        for(auto& normal:m.nrm)normal=unit(normal);
    }
    return s;
}

// The same mesh is sampled by the lightweight F5 camera and the GLB writer.
// Each surface has its own texture and primitive, even for solid colours.
inline void camera(const Project& p,float yaw,float pitch,preview::Image& im){
    auto s=generate(p);
    Fitted f;
    for(const auto& m:s.parts){
        uint32_t base=uint32_t(f.pos.size());
        for(auto v:m.pos)f.pos.push_back({v[0],-v[2],v[1]});
        for(auto j:m.idx)f.idx.push_back(base+j);
        f.region.insert(f.region.end(),m.pos.size(),uint8_t(f.colours.size()));
        f.colours.push_back(m.colour);
    }
    preview::render(f,f.pos,{yaw,pitch,false,-1},im,300,360,&s);
}
inline std::string vec(V3 v){
    // Round-trip every float, including the accessor bounds.
    std::string result="[";
    for(float f:v){
        char digits[48];
        auto end=std::to_chars(digits,digits+sizeof digits,f);
        if(end.ec!=std::errc{})fail("Invalid coordinate.");
        if(result.size()>1)result+=',';
        result.append(digits,end.ptr);
    }
    return result+"]";
}
inline void comma(std::string& s,const std::string& item){if(!s.empty())s+=',';s+=item;}
struct Buffer {
    Bytes data;
    std::string views,access;
    size_t viewAt=0,accAt=0;
    std::string view(const void* ptr,size_t length){
        while(data.size()%4)data.push_back(0);
        comma(views,"{\"buffer\":0,\"byteOffset\":"+to_string(data.size())+",\"byteLength\":"+to_string(length)+"}");
        auto b=static_cast<const uint8_t*>(ptr);
        data.insert(data.end(),b,b+length);
        return to_string(viewAt++);
    }
    template<class T> std::string acc(const std::vector<T>& v,const char* type,int component=5126,const std::string& bounds={}){
        comma(access,"{\"bufferView\":"+view(v.data(),v.size()*sizeof(T))+",\"type\":\""+type+"\",\"componentType\":"+to_string(component)+
            ",\"count\":"+to_string(v.size())+bounds+"}");
        return to_string(accAt++);
    }
};
inline Bytes glb(const Project& p){
    if(!p.ready())fail("Complete the shape before fitting.");
    auto s=generate(p);
    Buffer b;
    std::string nodes,meshes,materials,images,textures,joints,roots="0";
    std::vector<std::array<float,16>> inverse;
    for(int i=0;i<int(std::size(bones));++i){
        const auto& bone=bones[i];
        auto at=bone.at;
        auto local=bone.parent<0?at:sub(at,bones[bone.parent].at);
        std::string children;
        for(int j=i+1;j<int(std::size(bones));++j)if(bones[j].parent==i)comma(children,to_string(j));
        comma(nodes,std::string("{\"name\":\"mixamorig:")+bone.name+"\",\"translation\":"+vec(local)+
            (children.empty()?"":",\"children\":["+children+"]")+"}");
        comma(joints,to_string(i));
        inverse.push_back({1,0,0,0,0,1,0,0,0,0,1,0,-at[0],-at[1],-at[2],1});
    }
    auto bind=b.acc(inverse,"MAT4");
    for(size_t i=0;i<s.parts.size();++i){
        auto& part=s.parts[i];
        auto id=to_string(i);
        comma(roots,to_string(std::size(bones)+i));
        comma(nodes,"{\"name\":\""+part.name+"\",\"mesh\":"+id+",\"skin\":0}");
        auto& pic=s.pictures[i];
        auto png=image::png_write(pic.w,pic.h,pic.px.front().data());
        comma(images,"{\"mimeType\":\"image/png\",\"bufferView\":"+b.view(png.data(),png.size())+"}");
        comma(textures,"{\"source\":"+id+"}");
        comma(materials,"{\"name\":\"Fabric"+id+"\",\"doubleSided\":true,\"pbrMetallicRoughness\":{\"baseColorTexture\":{\"index\":"+id+"},\"metallicFactor\":0,\"roughnessFactor\":0.72}}");
        std::vector<std::array<uint16_t,4>> j;
        std::vector<std::array<float,4>> w;
        Box bounds;
        for(size_t k=0;k<part.pos.size();++k){
            bounds.add(part.pos[k]);
            j.push_back({part.joints[k][0],part.joints[k][1],0,0});
            w.push_back({part.weights[k][0],part.weights[k][1],0,0});
        }
        auto pos=b.acc(part.pos,"VEC3",5126,",\"min\":"+vec(bounds.lo)+",\"max\":"+vec(bounds.hi));
        auto normals=b.acc(part.nrm,"VEC3");
        auto uv=b.acc(part.uv,"VEC2");
        auto js=b.acc(j,"VEC4",5123);
        auto ws=b.acc(w,"VEC4");
        auto indices=b.acc(part.idx,"SCALAR",5125);
        comma(meshes,"{\"name\":\""+part.name+"\",\"primitives\":[{\"attributes\":{\"POSITION\":"+pos+",\"NORMAL\":"+normals+
            ",\"TEXCOORD_0\":"+uv+",\"JOINTS_0\":"+js+",\"WEIGHTS_0\":"+ws+"},\"indices\":"+indices+",\"material\":"+id+"}]}");
    }
    std::string doc="{\"asset\":{\"version\":\"2.0\",\"generator\":\"Modmee F5\"},\"scene\":0,\"scenes\":[{\"nodes\":["+roots+
        "]}],\"nodes\":["+nodes+"],\"skins\":[{\"joints\":["+joints+"],\"inverseBindMatrices\":"+bind+",\"skeleton\":0}],\"meshes\":["+meshes+
        "],\"materials\":["+materials+"],\"textures\":["+textures+"],\"images\":["+images+"],\"accessors\":["+b.access+"],\"bufferViews\":["+b.views+
        "],\"buffers\":[{\"byteLength\":"+to_string(b.data.size())+"}]}";
    while(doc.size()%4)doc+=' ';
    Bytes out{'g','l','T','F'};
    for(uint32_t x:{2u,uint32_t(doc.size()+b.data.size()+28),uint32_t(doc.size()),0x4e4f534au})push(out,x);
    out.insert(out.end(),doc.begin(),doc.end());
    push(out,uint32_t(b.data.size()));push(out,0x004e4942u);
    out.insert(out.end(),b.data.begin(),b.data.end());
    return out;
}
inline fs::path root(const fs::path& plugins,int lead){return lib::root(plugins)/"creations"/lib::lead_key(lead);}
inline bool local(const fs::path& plugins,int lead,const fs::path& path){
    return path.filename()=="original.glb"&&path.parent_path().parent_path()==root(plugins,lead)&&lib::valid_id(u8(path.parent_path().filename()));
}
struct Record {std::string id;Project project;std::string digest;};
inline Record load(const fs::path& plugins,int lead,const std::string& id){
    auto dir=design::folder(plugins,"creations",lead)/id;
    if(!lib::valid_id(id)||is_link(dir)||is_link(dir/"shape.txt")||is_link(dir/"original.glb"))fail("Unsafe creation path.");
    auto data=read_text(dir/"shape.txt",8192);
    if(data.size()<65||data[64]!='\n'||sha256_hex(data.substr(65))!=data.substr(0,64))fail("Damaged creation.");
    auto digest=data.substr(65,64);
    if(data.size()<130||data[129]!='\n'||(!lib::hex64s(digest)&&digest!=std::string(64,'-')))fail("Invalid source digest.");
    return {id,parse(data.substr(130)),digest};
}
// All saves are append-only. A partially written directory has no valid
// shape.txt and is never offered. Drafts do not require a complete rig.
inline Record save(const fs::path& plugins,int sex,const Project& p,bool build){
    auto checked=parse(p.text());
    if(trim(checked.name).empty())fail("Name your creation first.");
    std::string id=lib::stamp(),digest(64,'-');
    auto dir=design::folder(plugins,"creations",sex)/id;
    design::fresh(dir);
    if(build){
        auto data=glb(checked);
        digest=sha256_hex(data);
        write_file_atomic(dir/"original.glb",data);
    }
    auto body=digest+"\n"+checked.text();
    write_text_atomic(dir/"shape.txt",sha256_hex(body)+"\n"+body);
    return load(plugins,sex,id);
}
inline std::vector<Record> library(const fs::path& plugins,int sex,bool rig){
    auto dir=design::folder(plugins,"creations",sex);
    std::vector<Record> result;
    if(!fs::exists(dir))return result;
    std::vector<std::pair<fs::file_time_type,std::string>> index;
    for(auto& file:fs::directory_iterator(dir)){
        auto id=u8(file.path().filename());
        if(!lib::valid_id(id)||is_link(file.path())||!file.is_directory())continue;
        index.emplace_back(file.last_write_time(),id);
    }
    std::sort(index.rbegin(),index.rend());
    for(auto& entry:index){
        try{
            auto record=load(plugins,sex,entry.second);
            if(record.project.rig()==rig)result.push_back(std::move(record));
        }catch(const Error&){continue;}
    }
    return result;
}
} // namespace mgs::create
