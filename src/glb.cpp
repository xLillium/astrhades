// Read the packed Blender rigs with the parser bundled with Wicked Editor.
// The GLBs are self-contained. No external buffers, network reads or image
// sidecars. Keep the rig in game coordinates and send compressed image bytes
// directly to Wicked's texture loader.
#include "ensemble.hpp"
#include "bestiary.hpp"
#include <fstream>
#include <cstring>

#define TINYGLTF_IMPLEMENTATION
#define TINYGLTF_NO_FS
#define TINYGLTF_NO_STB_IMAGE
#define TINYGLTF_NO_STB_IMAGE_WRITE
#define TINYGLTF_NO_EXTERNAL_IMAGE
#define TINYGLTF_NOEXCEPTION
#include "tiny_gltf.h"

namespace vow::cast {
namespace {
using namespace tinygltf;
using MaterialGPU=wi::scene::MaterialComponent;
template<class T> bool inside(int i,const T& a){return i>=0&&size_t(i)<a.size();}
struct Stream {
    const unsigned char* ptr=nullptr;
    unsigned step=0,n=0,bytes=0;
    bool real=false;
    bool open(const Model& src,int id,int type,bool floats=true){
        if(!inside(id,src.accessors))return false;
        auto& a=src.accessors[id];
        if(a.type!=type||!a.count||a.count>1200000||a.sparse.isSparse||!inside(a.bufferView,src.bufferViews))return false;
        auto& view=src.bufferViews[a.bufferView];
        if(!inside(view.buffer,src.buffers))return false;
        auto& buffer=src.buffers[view.buffer].data;
        real=a.componentType==TINYGLTF_COMPONENT_TYPE_FLOAT;
        if(real!=floats)return false;
        if(!real&&a.componentType!=TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT&&
           a.componentType!=TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT&&
           a.componentType!=TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE)return false;
        bytes=GetComponentSizeInBytes(a.componentType);
        n=unsigned(a.count);
        step=unsigned(a.ByteStride(view));
        size_t width=bytes*GetNumComponentsInType(type);
        if(step<width||step>512||view.byteOffset>buffer.size()||view.byteLength>buffer.size()-view.byteOffset||
           a.byteOffset>view.byteLength||size_t(n-1)*step+width>view.byteLength-a.byteOffset)return false;
        ptr=buffer.data()+view.byteOffset+a.byteOffset;
        return true;
    }
    template<class T> T get(unsigned k)const {
        T out;
        std::memcpy(&out,ptr+size_t(k)*step,sizeof out);
        return out;
    }
    unsigned number(unsigned k,int c=0)const{
        unsigned out=0;
        std::memcpy(&out,ptr+size_t(k)*step+bytes*c,bytes);
        return out;
    }
};
bool geometry(const Model& src,wi::scene::MeshComponent& mesh,size_t joints){
    // The export consists of independent parts. Grow by capacity, without
    // copying the entire body once per new part.
    size_t pieces=0;
    for(const auto& node:src.nodes){
        if(node.mesh<0)continue;
        if(!inside(node.mesh,src.meshes)||node.skin!=0)return false;
        for(auto& part:src.meshes[node.mesh].primitives){
            if(part.mode!=TINYGLTF_MODE_TRIANGLES||part.material!=0||++pieces>30)return false;
            auto attr=[&](const char* name){
                auto it=part.attributes.find(name);return it==part.attributes.end()?-1:it->second;
            };
            Stream ids,p,n,uv,j,w;
            if(!ids.open(src,part.indices,TINYGLTF_TYPE_SCALAR,false)||ids.n%3||
               !p.open(src,attr("POSITION"),TINYGLTF_TYPE_VEC3)||
               !n.open(src,attr("NORMAL"),TINYGLTF_TYPE_VEC3)||
               !uv.open(src,attr("TEXCOORD_0"),TINYGLTF_TYPE_VEC2)||
               !j.open(src,attr("JOINTS_0"),TINYGLTF_TYPE_VEC4,false)||
               !w.open(src,attr("WEIGHTS_0"),TINYGLTF_TYPE_VEC4))return false;
            const size_t start=mesh.vertex_positions.size(),end=start+p.n;
            if(n.n!=p.n||uv.n!=p.n||j.n!=p.n||w.n!=p.n||end>400000||mesh.indices.size()+ids.n>600000)return false;
            if(mesh.vertex_positions.capacity()<end){
                const size_t capacity=std::min<size_t>(400000,std::max<size_t>(end,2*mesh.vertex_positions.capacity()));
                mesh.vertex_positions.reserve(capacity);mesh.vertex_normals.reserve(capacity);
                mesh.vertex_uvset_0.reserve(capacity);mesh.vertex_boneindices.reserve(capacity);mesh.vertex_boneweights.reserve(capacity);
            }
            for(unsigned k=0;k<p.n;++k){
                P pos=p.get<P>(k),norm=n.get<P>(k);V st=uv.get<V>(k);
                XMFLOAT4 weight=w.get<XMFLOAT4>(k);
                XMUINT4 index={j.number(k),j.number(k,1),j.number(k,2),j.number(k,3)};
                if(!(pos.len2()<225&&std::abs(norm.len2()-1)<.01f&&st.len2()<4)||
                   std::max({index.x,index.y,index.z,index.w})>=joints||
                   !(weight.x>=0&&weight.y>=0&&weight.z>=0&&weight.w>=0&&
                     std::abs(weight.x+weight.y+weight.z+weight.w-1)<.003f))return false;
                // Reflect X into Wicked's left-handed frame. The reflection
                // also supplies the winding reversal for clockwise faces.
                pos.x=-pos.x;
                norm.x=-norm.x;
                mesh.vertex_positions.push_back(xyz(pos));
                mesh.vertex_normals.push_back(xyz(norm));
                mesh.vertex_uvset_0.push_back({st.x,st.z});
                mesh.vertex_boneindices.push_back(index);
                mesh.vertex_boneweights.push_back(weight);
            }
            if(mesh.indices.capacity()<mesh.indices.size()+ids.n)
                mesh.indices.reserve(std::max(mesh.indices.capacity()*2,mesh.indices.size()+ids.n));
            for(unsigned k=0;k<ids.n;k+=3)for(unsigned c=0;c<3;c++){
                unsigned i=ids.number(k+c);
                if(i>=p.n)return false;
                mesh.indices.push_back(uint32_t(start)+i);
            }
        }
    }
    if(!pieces||mesh.indices.empty())return false;
    auto& sub=mesh.subsets.emplace_back();
    sub.indexCount=uint32_t(mesh.indices.size());
    mesh.SetDoubleSidedShadow(true);
    return true;
}

bool textures(const Model& src,MaterialGPU& result,const std::string& path){
    if(src.materials.size()!=1)return false;
    const auto& input=src.materials.front();
    auto bind=[&](int i,MaterialGPU::TEXTURESLOT slot){
        if(!inside(i,src.textures))return false;
        int k=src.textures[i].source;
        if(!inside(k,src.images))return false;
        auto& img=src.images[k];
        if(img.image.empty())return false;
        auto& tex=result.textures[slot];
        tex.name=path+"_"+std::to_string(k)+(img.mimeType=="image/jpeg"?".jpg":".png");
        tex.resource=wi::resourcemanager::Load(tex.name,result.GetTextureSlotResourceFlags(slot),
                                               img.image.data(),img.image.size());
        return tex.resource.IsValid();
    };
    auto& p=input.pbrMetallicRoughness;
    // Each job owns a different slot. Wait for this material before adding
    // scene components or releasing GLB memory. This limits the number of
    // live decoders even with the whole roster installed.
    const int maps[]={p.baseColorTexture.index,p.metallicRoughnessTexture.index,
                      input.normalTexture.index,input.emissiveTexture.index};
    const MaterialGPU::TEXTURESLOT slots[]={MaterialGPU::BASECOLORMAP,MaterialGPU::SURFACEMAP,
                                            MaterialGPU::NORMALMAP,MaterialGPU::EMISSIVEMAP};
    bool loaded[4]{};
    const unsigned count=maps[3]>=0?4:3;
    wi::jobsystem::context ctx;
    ctx.priority=wi::jobsystem::Priority::Low;
    wi::jobsystem::Dispatch(ctx,count,1,[&](wi::jobsystem::JobArgs job){
        unsigned index=job.jobIndex;
        loaded[index]=bind(maps[index],slots[index]);
    });
    wi::jobsystem::Wait(ctx);
    if(!std::all_of(loaded,loaded+count,[](bool ok){return ok;}))return false;
    result.reflectance=.037f;
    result.SetNormalMapStrength(float(input.normalTexture.scale));
    result.SetCastShadow(true);
    return true;
}

struct SourceRig {
    struct Joint {
        XMFLOAT4 axes{0,0,0,1};
        int parent=-1;
    };
    Joint frame[maxJoints];
    std::vector<int> remap;

    bool read(const Model& src,Rig& rig){
        if(src.skins.size()!=1)return false;
        const auto& skin=src.skins[0];
        Stream rest;
        if(!rest.open(src,skin.inverseBindMatrices,TINYGLTF_TYPE_MAT4)||
           rest.n!=skin.joints.size()||rest.n>maxJoints)return false;
        remap.assign(src.nodes.size(),-1);
        for(unsigned j=0;j<rest.n;j++){
            auto node=skin.joints[j];
            if(!inside(node,src.nodes)||remap[node]>=0)return false;
            remap[node]=j;
        }
        for(unsigned j=0;j<rest.n;j++){
            const auto& node=src.nodes[skin.joints[j]];
            for(int child:node.children){
                if(!inside(child,remap))return false;
                int k=remap[child];
                if(k<0)continue; // socket empties
                if(k<=int(j)||frame[k].parent!=-1)return false;
                frame[k].parent=int(j);
            }
            if(node.name.empty()||(j==0?node.name!="Root":frame[j].parent==-1))return false;
            const auto mat=rest.get<XMFLOAT4X4>(j);
            auto world=XMMatrixInverse(nullptr,XMLoadFloat4x4(&mat));
            XMVECTOR scale,q,loc;
            if(!XMMatrixDecompose(&scale,&q,&loc,world))return false;
            if(XMVectorGetX(XMVector3Length(XMVectorSubtract(scale,XMVectorReplicate(1))))>.0002f)return false;
            XMStoreFloat4(&frame[j].axes,XMQuaternionNormalize(q));
            P pos{XMVectorGetX(loc),XMVectorGetY(loc),XMVectorGetZ(loc)};
            if(!(pos.len2()<225))return false;
            rig.bones.push_back({node.name,frame[j].parent,pos});
            // Authored attachment points are unskinned empties parented to
            // the joint. Carry their true offsets into the neutral bone basis.
            for(int child:node.children){
                const auto& spot=src.nodes[child];
                if(remap[child]>=0||spot.name.compare(0,7,"SOCKET_"))continue;
                const auto& p=spot.translation;
                if((!p.empty()&&p.size()!=3)||!spot.matrix.empty())return false;
                auto offset=p.empty()?XMVectorZero():XMVectorSet(float(p[0]),float(p[1]),float(p[2]),0);
                XMFLOAT3 v;
                XMStoreFloat3(&v,XMVector3Rotate(offset,XMLoadFloat4(&frame[j].axes)));
                if(!(v.x*v.x+v.y*v.y+v.z*v.z<25))return false;
                rig.sockets.push_back({spot.name.substr(7),int(j),{-v.x,v.y,v.z}});
            }
        }
        return true;
    }
    // Convert rotations from arbitrary Blender bone rolls to parent-space
    // deltas in the game's axes. This also handles offsets on animated roots.
    bool take(const Model& src,const tinygltf::Animation& anim,Rig& rig)const{
        float length=0;
        for(const auto& track:anim.samplers){
            Stream time;
            if(!time.open(src,track.input,TINYGLTF_TYPE_SCALAR)||time.n>512||
               !(track.interpolation=="LINEAR"||track.interpolation=="STEP"))return false;
            float last=-1;
            for(unsigned i=0;i<time.n;i++){
                float t=time.get<float>(i);
                if(!(t>=0&&t>last&&t<=12))return false;
                last=t;
            }
            length=std::max(length,last);
        }
        std::string label=anim.name;
        if(label.compare(0,3,"AN_")==0)label.erase(0,3);
        if(length<=0||label.empty()||rig.clip(label))return false;
        auto& clip=rig.clips.emplace_back();
        clip.name=label;
        clip.seconds=length;
        clip.frames=1+unsigned(std::round(length*30));
        if(clip.frames<2)return false;
        clip.stride=unsigned(rig.bones.size());
        clip.data.resize(clip.frames*clip.stride);
        for(const auto& c:anim.channels){
            if(!inside(c.target_node,remap)||!inside(c.sampler,anim.samplers))return false;
            int k=remap[c.target_node];
            if(k<0)continue;
            const auto& track=anim.samplers[c.sampler];
            bool rot=c.target_path=="rotation";
            Stream time,keys;
            if(!time.open(src,track.input,TINYGLTF_TYPE_SCALAR)||
               !keys.open(src,track.output,rot?TINYGLTF_TYPE_VEC4:TINYGLTF_TYPE_VEC3)||keys.n!=time.n)return false;
            if(c.target_path=="scale"){
                for(unsigned i=0;i<keys.n;i++)if(!((keys.get<P>(i)-P{1,1,1}).len2()<.00001f))return false;
                continue;
            }
            if(!rot&&c.target_path!="translation")return false;
            int parent=frame[k].parent;
            auto basis=parent<0?XMQuaternionIdentity():XMLoadFloat4(&frame[parent].axes);
            auto inverse=XMQuaternionConjugate(XMLoadFloat4(&frame[k].axes));
            P offset=rig.bones[k].bind-(parent<0?P{}:rig.bones[parent].bind);
            unsigned a=0;
            for(unsigned j=0;j<clip.frames;j++){
                float t=length*j/(clip.frames-1);
                while(a+1<time.n&&time.get<float>(a+1)<=t)++a;
                unsigned b=std::min(a+1,time.n-1);
                float f=(a==b||track.interpolation=="STEP")?0.f:sat((t-time.get<float>(a))/(time.get<float>(b)-time.get<float>(a)));
                auto& out=clip.data[j*clip.stride+k];
                if(rot){
                    auto l=keys.get<XMFLOAT4>(a),r=keys.get<XMFLOAT4>(b);
                    auto q=XMQuaternionSlerp(XMLoadFloat4(&l),XMLoadFloat4(&r),f);
                    auto local=XMQuaternionMultiply(XMQuaternionMultiply(inverse,q),basis);
                    if(!(std::abs(XMVectorGetX(XMQuaternionLengthSq(local))-1)<.01f))return false;
                    XMStoreFloat4(&out.rotation,XMQuaternionNormalize(local));
                }else{
                    auto v=xyz(mix(keys.get<P>(a),keys.get<P>(b),f));
                    XMStoreFloat3(&v,XMVector3Rotate(XMLoadFloat3(&v),basis));
                    out.delta=P{v.x,v.y,v.z}-offset;
                    if(!(out.delta.len2()<64))return false;
                }
            }
        }
        return true;
    }
};

bool readModel(const std::string& path,Model& src,std::string& error){
    auto fail=[&](const std::string& reason){error=path+" ("+reason+")";return false;};
    std::ifstream file(path,std::ios::binary|std::ios::ate);
    if(!file||file.tellg()<32||file.tellg()>96*1024*1024)return fail("file");
    std::vector<unsigned char> data(size_t(file.tellg()));
    file.seekg(0);
    if(!file.read(reinterpret_cast<char*>(data.data()),data.size()))return fail("read");
    tinygltf::TinyGLTF reader;
    reader.SetImageLoader([](tinygltf::Image* img,int,std::string*,std::string*,int,int,
                             const unsigned char* bytes,int size,void*){
        if(!bytes||size<12||size>32*1024*1024)return false;
        img->image.assign(bytes,bytes+size);
        return true;
    },nullptr);
    std::string err,warn;
    if(!reader.LoadBinaryFromMemory(&src,&err,&warn,data.data(),unsigned(data.size())))return fail(err);
    return true;
}

bool loadGLB(const std::string& path,int role,Rig& rig,wi::scene::MeshComponent& geo,
             MaterialGPU& mat,std::string& error){
    auto fail=[&](const std::string& reason){error=path+" ("+reason+")";return false;};
    wi::Timer clock;
    Model src;
    if(!readModel(path,src,error))return false;
    const int read=int(clock.elapsed());
    SourceRig base;
    if(!base.read(src,rig))return fail("skeleton");
    if(src.animations.empty()||src.animations.size()>24)return fail("animation count");
    for(const auto& c:src.animations)if(!base.take(src,c,rig))return fail("clip "+c.name);
    if(!rig.clip("Idle"))return fail("idle");
    for(auto& bone:rig.bones)bone.bind.x=-bone.bind.x;
    for(auto& take:rig.clips)for(auto& channel:take.data){
        channel.delta.x=-channel.delta.x;
        channel.rotation.y=-channel.rotation.y;
        channel.rotation.z=-channel.rotation.z;
    }
    for(int k=0;k<4;k++){
        auto number=std::to_string(k^1);
        Limb& leg=rig.legs[k];
        leg={rig.index("Thigh"+number),rig.index("Shin"+number),
             rig.index("Hock"+number),rig.index("Foot"+number)};
        if(leg.upper<0)break;
        if(leg.lower<0||leg.foot<0||(role==int(Kind::Hound)&&leg.hock<0))return fail("leg");
        ++rig.legCount;
    }
    // A readable GLB can still be the wrong export. Check the actions
    // and effect sockets used by the combat controller before allocating
    // textures. Never silently substitute idle for a missing attack.
    for(const auto& page:bestiary::pages)if(page.role==role){
        for(int i=0;i<page.count();i++){
            const std::string action=page.moves[i].clip;
            if(!rig.clip(action))return fail("missing "+action);
        }
    }
    if(role<Nema&&(!rig.clip("Arrive")||!rig.clip("Fall")))return fail("entrance or fall");
    if((role==int(Kind::Hound)||role==int(Kind::Warden)||role==int(Kind::Titan)||role==int(Kind::Regent))&&
       (!rig.clip("Move")||rig.legCount!=(role==int(Kind::Hound)?4:2)))return fail("locomotion");
    auto has=[&](const char* name){
        return std::count_if(rig.sockets.begin(),rig.sockets.end(),[&](const Socket& spot){
            return spot.name==name;
        })==1;
    };
    if(!has("Focus")||!has("Breast"))return fail("face or breast socket");
    if(role>=Nema&&!has("Light"))return fail("visitor light socket");
    if(role==Nema&&!has("Flame"))return fail("lantern socket");
    if(role==Ione&&!has("Forge"))return fail("forge socket");
    if(role!=int(Kind::Ward)&&role!=int(Kind::Hound)&&(!has("Hand0")||!has("Hand1")))
        return fail("hand sockets");
    if(role==int(Kind::Warden)&&(!has("Breath0")||!has("Breath1")))return fail("breath sockets");
    if(role==int(Kind::Regent))
        for(auto name:{"Sun","Eye0","Eye1","Wing0","Wing1","Gleam0","Gleam1","Fringe0","Fringe1"})
            if(!has(name))return fail(std::string("missing ")+name);
    if(role==int(Kind::Titan)&&(rig.index("Patella0")<0||rig.index("Patella1")<0))
        return fail("knee plates");
    if(role==int(Kind::Titan))
        for(auto name:{"Coal","Blast","Cinder","Eye0","Eye1"})
            if(!has(name))return fail(std::string("missing ")+name);
    if(role==int(Kind::Harpy))
        for(auto name:{"Throat","Wing0","Wing1","Alula0","Alula1","Claw0","Claw1","Fringe0","Fringe1"})
            if(!has(name))return fail(std::string("missing ")+name);
    if(role==int(Kind::Reaper))
        for(auto name:{"Jewel","Tip","Arc","Eye0","Eye1"})
            if(!has(name))return fail(std::string("missing ")+name);
    if(role==int(Kind::Ward))
        for(auto name:{"Axis","Gem","Pupil","Hand0","Hand1","Shard0","Shard1","Shard2","Shard3","Shard4","Shard5","Shard6","Shard7"})
            if(!has(name))return fail(std::string("missing ")+name);
    if(!geometry(src,geo,rig.bones.size()))return fail("mesh");
    const int setup=int(clock.elapsed())-read;
    if(!textures(src,mat,path))return fail("textures");
    const auto& input=src.materials.front();
    mat.roughness=1.125f*float(input.pbrMetallicRoughness.roughnessFactor);
    mat.metalness=.68f*float(input.pbrMetallicRoughness.metallicFactor);
    if(input.emissiveTexture.index>=0)mat.SetEmissiveColor({1,1,1,3.8f});
    if(wi::arguments::HasArgument("--qa"))
        wi::backlog::post("Read "+std::string(names[role])+" in "+std::to_string(read)+" ms, rig + mesh "+
            std::to_string(setup)+" ms, textures "+std::to_string(int(clock.elapsed())-read-setup)+" ms");
    // Retain the rigid underside of the actual hoof, paw or sandal. The
    // motion solver can pivot it about the lowest point on the curved toe.
    if(role==int(Kind::Titan)){
        rig.propJoint=rig.index("Palm1");
        if(rig.propJoint<0)return fail("kiln attachment");
    }
    for(size_t i=0;i<geo.vertex_positions.size();++i){
        const auto& v=geo.vertex_positions[i];
        rig.height=std::max(rig.height,v.y);
        if(geo.vertex_boneweights[i].x<.999f)continue;
        if(rig.propJoint>=0&&geo.vertex_boneindices[i].x==unsigned(rig.propJoint)){
            const P delta=P{v.x,v.y,v.z}-rig.bones[rig.propJoint].bind;
            rig.propSurface.push_back(delta);
            rig.propRadius=std::max(rig.propRadius,delta.len());
        }
        if(v.y>.102f)continue;
        for(int k=0;k<rig.legCount;k++){
            auto& leg=rig.legs[k];
            if(geo.vertex_boneindices[i].x==unsigned(leg.foot))
                leg.sole.push_back(P{v.x,v.y,v.z}-rig.bones[leg.foot].bind);
        }
    }
    auto focus=std::find_if(rig.sockets.begin(),rig.sockets.end(),[](auto& socket){return socket.name=="Focus";});
    if(focus==rig.sockets.end())return fail("focus attachment");
    rig.crownOffset=rig.height-rig.bones[focus->parent].bind.y-focus->offset.y;
    rig.type=role;
    return true;
}
}

// A weapon is one untransformed mesh in grip space. Decode into temporary
// components so a missing or invalid file can use the procedural fallback.
Id loadWeaponMesh(const char* file){
    const std::string path=std::string("../assets/weapons/")+file;
    tinygltf::Model src;
    std::string error;
    if(!readModel(path,src,error)){
        wi::backlog::post("Using procedural weapon for "+error);
        return wi::ecs::INVALID_ENTITY;
    }
    const auto invalid=[&](){
        wi::backlog::post("Invalid weapon geometry or material in "+path);
        return wi::ecs::INVALID_ENTITY;
    };
    if(src.nodes.size()!=1||src.meshes.size()!=1||src.materials.size()!=1||
       src.meshes[0].primitives.size()!=1)return invalid();
    const auto& node=src.nodes[0];
    const auto& part=src.meshes[0].primitives[0];
    if(node.mesh!=0||node.skin!=-1||!node.matrix.empty()||!node.translation.empty()||
       !node.rotation.empty()||!node.scale.empty()||part.material!=0||
       part.mode!=TINYGLTF_MODE_TRIANGLES)return invalid();
    auto attr=[&](const char* name){
        auto it=part.attributes.find(name);return it==part.attributes.end()?-1:it->second;
    };
    Stream ids,p,n,t,uv;
    if(!ids.open(src,part.indices,TINYGLTF_TYPE_SCALAR,false)||ids.n%3||
       !p.open(src,attr("POSITION"),TINYGLTF_TYPE_VEC3)||
       !n.open(src,attr("NORMAL"),TINYGLTF_TYPE_VEC3)||
       !t.open(src,attr("TANGENT"),TINYGLTF_TYPE_VEC4)||
       !uv.open(src,attr("TEXCOORD_0"),TINYGLTF_TYPE_VEC2)||
       n.n!=p.n||t.n!=p.n||uv.n!=p.n||p.n>150000||ids.n>300000)return invalid();
    wi::scene::MeshComponent geo;
    geo.vertex_positions.reserve(p.n);geo.vertex_normals.reserve(p.n);
    geo.vertex_tangents.reserve(p.n);geo.vertex_uvset_0.reserve(p.n);
    for(unsigned i=0;i<p.n;++i){
        auto pos=p.get<P>(i),norm=n.get<P>(i);
        auto tangent=t.get<XMFLOAT4>(i);
        auto st=uv.get<V>(i);
        if(!(pos.len2()<36&&std::abs(norm.len2()-1)<.01f&&st.len2()<3&&
             std::abs(P{tangent.x,tangent.y,tangent.z}.len2()-1)<.01f&&
             std::abs(tangent.w)==1))return invalid();
        // glTF (width, length, face) -> socket (width, face, length).
        // Swapping Y/Z reflects winding once. Keep -X on the cutting lip.
        // Wicked forms B from cross(T,N), so glTF tangent.w stays unchanged.
        geo.vertex_positions.emplace_back(pos.x,pos.z,pos.y);
        geo.vertex_normals.emplace_back(norm.x,norm.z,norm.y);
        geo.vertex_tangents.emplace_back(tangent.x,tangent.z,tangent.y,tangent.w);
        geo.vertex_uvset_0.emplace_back(st.x,st.z);
    }
    geo.indices.reserve(ids.n);
    for(unsigned i=0;i<ids.n;++i){
        const unsigned v=ids.number(i);
        if(v>=p.n)return invalid();
        geo.indices.push_back(v);
    }

    MaterialGPU mat;
    const auto& input=src.materials[0];
    const auto& pbr=input.pbrMetallicRoughness;
    if(input.emissiveTexture.index<0||input.occlusionTexture.index!=pbr.metallicRoughnessTexture.index||
       !textures(src,mat,path))return invalid();
    const auto& base=pbr.baseColorFactor;
    const auto& glow=input.emissiveFactor;
    float strength=1;
    auto ext=input.extensions.find("KHR_materials_emissive_strength");
    if(ext!=input.extensions.end()&&ext->second.Has("emissiveStrength"))
        strength=float(ext->second.Get("emissiveStrength").GetNumberAsDouble());
    mat.SetBaseColor({float(base[0]),float(base[1]),float(base[2]),float(base[3])});
    mat.SetMetalness(float(pbr.metallicFactor));
    mat.SetRoughness(1.34f*float(pbr.roughnessFactor));
    mat.SetEmissiveColor({float(glow[0]),float(glow[1]),float(glow[2]),strength});
    mat.SetOcclusionEnabled_Primary(true);

    auto& sc=stage();
    const Id material=sc.Entity_CreateMaterial(file);
    *sc.materials.GetComponent(material)=std::move(mat);
    auto& sub=geo.subsets.emplace_back();
    sub.indexCount=ids.n;sub.materialID=material;
    geo.SetDoubleSidedShadow(true);
    geo.CreateRenderData();
    const Id mesh=sc.Entity_CreateMesh(file);
    *sc.meshes.GetComponent(mesh)=std::move(geo);
    if(wi::arguments::HasArgument("--qa"))
        wi::backlog::post("Loaded "+path+" ("+std::to_string(ids.n/3)+" triangles)");
    return mesh;
}

// Two low-priority workers share a queue. Continue decoding while the
// title and temple are being built, even if the main thread has not yet
// had a chance to attach the previous meshes to the scene.
struct Company::Incoming {
    struct Result {
        wi::scene::MeshComponent mesh;
        wi::scene::MaterialComponent material;
        Rig rig;
        std::string message;
        bool ok=false;
        std::atomic<bool> ready=false;
    };
    wi::jobsystem::context task;
    std::array<Result,count> entries;
    std::atomic<int> cursor=0;
    std::atomic<bool> cancelled=false;
};

void Company::start(){
    loadTimer.record();
    incoming=std::make_shared<Incoming>();
    incoming->task.priority=wi::jobsystem::Priority::Low;
    wi::jobsystem::Dispatch(incoming->task,2,1,[batch=incoming.get()](wi::jobsystem::JobArgs){
        while(!batch->cancelled){
            const int i=batch->cursor++;
            if(i>=count)break;
            auto& item=batch->entries[i];
            const std::string path=std::string("../assets/characters/")+names[i]+".glb";
            item.ok=loadGLB(path,i,item.rig,item.mesh,item.material,item.message);
            item.ready.store(true,std::memory_order_release);
        }
    });
}

bool Company::collect(){
    if(assembled>=count)return true;
    const int role=assembled;
    auto* data=&incoming->entries[role];
    if(!data->ready.load(std::memory_order_acquire))return true;
    if(data->ok){
        wi::Timer watch;
        auto& world=stage();
        const auto mat=world.Entity_CreateMaterial(names[role]);
        const auto mesh=world.Entity_CreateMesh(names[role]);
        *world.materials.GetComponent(mat)=std::move(data->material);
        data->mesh.subsets.front().materialID=mat;
        *world.meshes.GetComponent(mesh)=std::move(data->mesh);
        roles[role].rig=std::move(data->rig);
        add(role,mesh);
        if(wi::arguments::HasArgument("--qa"))
            wi::backlog::post("Stage "+std::string(names[role])+" in "+std::to_string(int(watch.elapsed()))+
                " ms at "+std::to_string(int(loadTimer.elapsed()))+" ms");
    }else{
        error=data->message.empty()?names[role]:std::move(data->message);
        return false;
    }
    if(++assembled==count&&wi::arguments::HasArgument("--qa"))
        wi::backlog::post("Cast load "+std::to_string(int(loadTimer.elapsed()))+" ms");
    return true;
}

void Company::drain(){
    // The title window can be closed while a texture is being decoded.
    if(incoming){
        incoming->cancelled=true;
        wi::jobsystem::Wait(incoming->task);
        incoming.reset();
    }
}
}
