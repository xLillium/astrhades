#include "geometry.hpp"

namespace vow {
namespace {
Id mats[S_Count]{};
struct RealmMaps {
    wi::Resource stone,normal,sea,foam,flare;
};
RealmMaps palettes[3];
using Material=wi::scene::MaterialComponent;
Material& make(Surface key,const char* name,float rough,float metal=0) {
    auto& sc=stage();
    Id id=mats[key]=sc.Entity_CreateMaterial(name);
    Material& m=*sc.materials.GetComponent(id);
    m.SetUseVertexColors(true);
    m.SetCastShadow(true);
    m.roughness=rough;
    m.metalness=metal;
    m.reflectance=metal>.1f?.04f:.018f;
    return m;
}
void map(Material& m,Material::TEXTURESLOT slot,const char* file){
    auto& tex=m.textures[slot];
    tex.name=std::string("../assets/surface/")+file;
    tex.resource=wi::resourcemanager::Load(tex.name,m.GetTextureSlotResourceFlags(slot));
}
void glow(Surface key,Hue hue,float light) {
    auto& m=make(key,"Luminance",.5f);
    m.SetEmissiveColor(color(hue,light));
    m.SetCastShadow(false);
}
}
Id material(Surface m){return mats[m];}
void materials(){
    make(Rock,"Obsidian",.72f);
    make(Ingot,"Antique gold",.38f,.52f);
    make(Cloth,"Silk",.84f);
    make(Armor,"Enamel",.38f,.19f);
    auto& stone=make(Stone,"Volcanic marble",.74f);
    map(stone,Material::BASECOLORMAP,"marble.png");
    map(stone,Material::NORMALMAP,"relief.png");
    stone.normalMapStrength=.48f;
    auto& floor=make(Pavement,"Eclipse mosaic",.446f,.143f);
    map(floor,Material::BASECOLORMAP,"court.png");
    map(floor,Material::NORMALMAP,"court_n.png");
    floor.normalMapStrength=.76f;
    auto& lava=make(Magma,"Lava",.63f);
    map(lava,Material::EMISSIVEMAP,"current.png");
    lava.SetEmissiveColor({1,.94f,.87f,2.4f});
    lava.SetCastShadow(false);
    auto& foam=make(Foam,"Liquid fire",.68f);
    map(foam,Material::BASECOLORMAP,"scoria.png");
    map(foam,Material::EMISSIVEMAP,"scoria.png");
    foam.SetEmissiveColor({1,.92f,.82f,2.6f});
    foam.userBlendMode=wi::enums::BLENDMODE_ADDITIVE;
    foam.SetCastShadow(false);
    auto& mist=make(Mist,"Ash haze",1);
    map(mist,Material::BASECOLORMAP,"veil.png");
    // Wicked's alpha pass writes depth, even along the soft inner edge of
    // the haze. Additive haze can test against the floor without erasing
    // attack warnings, ground shadows and glints drawn later in the frame.
    mist.userBlendMode=wi::enums::BLENDMODE_ADDITIVE;
    mist.SetBaseColor({.82f,.86f,.91f,.64f});
    mist.SetDoubleSided();
    mist.SetCastShadow(false);
    mist.SetEmissiveColor({.166f,.061f,.156f,.32f});
    auto& banner=make(Drapery,"Oath banner",.86f);
    map(banner,Material::BASECOLORMAP,"votive.png");
    banner.SetDoubleSided();
    auto& gate=make(Door,"Gate of the eclipse",.43f,.27f);
    map(gate,Material::BASECOLORMAP,"portal.png");
    glow(Fire,0xff6409,6.7f);
    glow(Cinder,0xff3106,2.5f);
    glow(Cyan,0x16e9bd,1.34f);
    glow(Purple,0xb446ff,3.8f);
    glow(Scarlet,0xff1837,3.6f);
    glow(LightGold,0xffba39,1.3f);
    glow(Lunar,0x82ffea,3.1f);
    glow(Rose,0xff327b,2.1f);
    glow(Azure,0x258ee9,2.1f);
    // Keep the twelve textures resident. Crossing a threshold swaps only
    // material handles and never rebuilds geometry or reads from disk.
    const char* names[][4]={{"court","court_n","current","scoria"},
        {"lotus","lotus_n","tide","caustic"},{"astral","astral_n","heavens","stardust"}};
    for(int i=0;i<3;i++){
        auto texture=[&](int k,Material::TEXTURESLOT slot){
            auto& m=*stage().materials.GetComponent(mats[Pavement]);
            return wi::resourcemanager::Load(std::string("../assets/surface/")+names[i][k]+".png",
                m.GetTextureSlotResourceFlags(slot));
        };
        palettes[i]={texture(0,Material::BASECOLORMAP),texture(1,Material::NORMALMAP),
            texture(2,Material::EMISSIVEMAP),texture(3,Material::BASECOLORMAP),texture(3,Material::EMISSIVEMAP)};
    }
}
void realmMaterials(int biome){
    const auto& p=palettes[biome];
    auto& ground=*stage().materials.GetComponent(mats[Pavement]);
    auto& sea=*stage().materials.GetComponent(mats[Magma]);
    auto& foam=*stage().materials.GetComponent(mats[Foam]);
    auto& mist=*stage().materials.GetComponent(mats[Mist]);
    ground.textures[Material::BASECOLORMAP].resource=p.stone;
    ground.textures[Material::NORMALMAP].resource=p.normal;
    ground.roughness=biome==1?.368f:.446f;
    ground.SetDirty();
    sea.textures[Material::EMISSIVEMAP].resource=p.sea;
    sea.SetEmissiveColor(biome==1?XMFLOAT4{.92f,1,1,1.92f}:biome==2?
        XMFLOAT4{1,.96f,1,1.77f}:XMFLOAT4{1,.94f,.87f,2.4f});
    sea.SetDirty();
    foam.textures[Material::BASECOLORMAP].resource=p.foam;
    foam.textures[Material::EMISSIVEMAP].resource=p.flare;
    foam.SetEmissiveColor(biome==1?XMFLOAT4{.9f,1,1,1.72f}:biome==2?
        XMFLOAT4{1,.8f,1,2.12f}:XMFLOAT4{1,.92f,.82f,2.6f});
    foam.SetDirty();
    mist.SetEmissiveColor(biome==1?XMFLOAT4{.035f,.24f,.315f,.37f}:biome==2?
        XMFLOAT4{.23f,.04f,.42f,.38f}:XMFLOAT4{.166f,.061f,.156f,.32f});
    mist.SetDirty();
}

void place(Id id,const Frame& f){
    auto& t=*stage().transforms.GetComponent(id);
    float sx=f.x.len(),sy=f.y.len(),sz=f.z.len();
    P x=f.x/sx,y=f.y/sy,z=f.z/sz;
    XMMATRIX m(x.x,x.y,x.z,0, y.x,y.y,y.z,0, z.x,z.y,z.z,0, 0,0,0,1);
    XMStoreFloat4(&t.rotation_local,XMQuaternionNormalize(XMQuaternionRotationMatrix(m)));
    t.scale_local={sx,sy,sz};
    t.translation_local=xyz(f.o);
    t.SetDirty();
}
void show(Id object,bool visible){
    auto& o=*stage().objects.GetComponent(object);
    o.SetRenderable(visible);
    o.SetCastShadow(visible);
}
void radiance(Id object,float value){
    auto& o=*stage().objects.GetComponent(object);
    o.color={value,value,value,1};
}
Id instance(Id mesh,const Frame& f,bool shadow,const char* name){
    auto& sc=stage();
    Id id=sc.Entity_CreateObject(name);
    auto& object=*sc.objects.GetComponent(id);
    object.meshID=mesh;
    object.SetCastShadow(shadow);
    place(id,f);
    return id;
}
Id lamp(P position,Hue hue,float intensity,float range,float radius){
    auto& sc=stage();
    Id id=sc.Entity_CreateLight("Brazier",xyz(position),xyz(linear(hue)),intensity,range);
    auto& l=*sc.lights.GetComponent(id);
    l.radius=radius;
    return id;
}

Id Shape::bake(const char* label){
    auto& sc=stage();
    Id id=sc.Entity_CreateMesh(label);
    auto& mesh=*sc.meshes.GetComponent(id);
    mesh.vertex_positions.reserve(vertices.size());
    mesh.vertex_normals.reserve(vertices.size());
    mesh.vertex_colors.reserve(vertices.size());
    mesh.vertex_uvset_0.reserve(vertices.size());
    for(const auto& v:vertices){
        mesh.vertex_positions.push_back(xyz(v.p));
        mesh.vertex_normals.push_back(xyz(v.n));
        mesh.vertex_uvset_0.push_back({v.uv.x,v.uv.z});
        mesh.vertex_colors.push_back(v.rgba);
    }
    for(int s=0;s<S_Count;++s) if(!indices[s].empty()){
        auto& sub=mesh.subsets.emplace_back();
        sub.indexOffset=uint32_t(mesh.indices.size());
        sub.materialID=mats[s];
        sub.indexCount=uint32_t(indices[s].size());
        mesh.indices.insert(mesh.indices.end(),indices[s].begin(),indices[s].end());
        indices[s].clear();
    }
    mesh.SetDoubleSidedShadow(true);
    mesh.CreateRenderData();
    vertices.clear();
    local={};
    return id;
}

void Shape::polygon(const P* p,int count,Paint t,P outside,const V* uv){
    P a=local(p[0]),b=local(p[1]),c=local(p[2]);
    P n=cross(b-a,c-a);
    if(n.len2()<1e-16f) return;
    bool reverse=dot(n,local.vec(outside))<0;
    n=(reverse?-n:n).unit();
    P rgb=linear(t.c);
    const auto pack=[](float v){return uint32_t(255*sat(v)+.5f);};
    uint32_t col=pack(rgb.x)|(pack(rgb.y)<<8)|(pack(rgb.z)<<16)|0xff000000u;
    uint32_t base=uint32_t(vertices.size());
    for(int i=0;i<count;++i){
        P v=local(p[i]);
        V st;
        if(uv) st=uv[i];
        else if(t.m==Pavement) st={.5f+v.x/24,.5f-v.z/24};
        else if(t.m==Magma || t.m==Foam) st=v.flat()*.07f;
        else if(std::abs(n.y)>.6f) st=v.flat()*.31f;
        else if(std::abs(n.x)>.6f) st={v.z*.31f,-v.y*.31f};
        else st={v.x*.31f,-v.y*.31f};
        vertices.push_back({v,n,st,col});
    }
    // Wicked's front face winding is clockwise in the engine's left-handed space.
    for(int i=1;i<count-1;i++){
        auto& dst=indices[t.m];
        dst.push_back(base);
        dst.push_back(base+i+(reverse?0:1));
        dst.push_back(base+i+(reverse?1:0));
    }
}

void Shape::box(P p,P size,Paint t,float bevel){
    P a=X*(size.x*.5f),b=Y*(size.y*.5f),c=Z*(size.z*.5f);
    if(bevel>0){
        float cut=std::min({bevel,a.x*.68f,c.z*.68f});
        P u=a-X*cut,v=c-Z*cut;
        slab({p-u+c-b,p+u+c-b,p+a+v-b,p+a-v-b,p+u-c-b,p-u-c-b,p-a-v-b,p-a+v-b},b*2,t,std::min(cut*.6f,b.y*.8f));
        return;
    }
    for(float s:{-1.f,1.f}){
        quad(p+a*s-b-c,p+a*s+b-c,p+a*s+b+c,p+a*s-b+c,t,X*s);
        quad(p+b*s-a-c,p+b*s+a-c,p+b*s+a+c,p+b*s-a+c,t,Y*s);
        quad(p+c*s-a-b,p+c*s+a-b,p+c*s+a+b,p+c*s-a+b,t,Z*s);
    }
}

void Shape::slab(std::initializer_list<P> contour,P extrude,Paint t,float bevel){
    P center{};
    for(auto p:contour)center+=p;
    center=center/float(contour.size());
    auto top=[&](P p){
        P d=center-p;
        return p+extrude+d.unit()*std::min(bevel,d.len()*.33f);
    };
    P inset=extrude-extrude.unit()*bevel;
    for(size_t i=0;i<contour.size();i++){
        P a=contour.begin()[i],b=contour.begin()[(i+1)%contour.size()];
        P outward=(a+b)*.5f-center;
        quad(a,b,b+inset,a+inset,t,outward);
        if(bevel>0)quad(a+inset,b+inset,top(b),top(a),t.shaded(1.09f),outward+extrude);
        face(center,a,b,t,-extrude);
        face(center+extrude,top(a),top(b),t,extrude);
    }
}
void Shape::lathe(P center,std::initializer_list<Grade> profile,int n,Paint t,float phase,bool caps){
    auto point=[&](const Grade& g,int i){
        V d=dir(phase+tau*i/n);
        return center+P{d.x*g.rx,g.y,d.z*g.rz+g.shift};
    };
    for(int i=0;i<n;++i){
        auto a=profile.begin();
        if(caps && a->rx>0)face(center+P{0,a->y,a->shift},point(*a,i+1),point(*a,i),t,-Y);
        for(auto b=a+1;b!=profile.end();a=b++){
            P p=point(*a,i),q=point(*a,i+1),r=point(*b,i+1),s=point(*b,i);
            if(a->rx<.00001f)face(p,r,s,t);
            else if(b->rx<.00001f)face(p,q,r,t);
            else quad(p,q,r,s,t);
        }
        if(caps&&a->rx>0)face(center+P{0,a->y,a->shift},point(*a,i),point(*a,i+1),t,Y);
    }
}
void Shape::cylinder(P base,float foot,float crown,float h,int n,Paint t,float phase){
    lathe(base,{{0,foot,foot},{h,crown,crown}},n,t,phase);
}
void Shape::oval(P center,P radii,Paint t,int sides,int rings,float phase){
    auto at=[&](int i,int j){
        V d=dir(phase+tau*i/sides);
        float a=pi*(float(j)/rings-.5f),c=std::cos(a);
        return center+P{d.x*radii.x*c,radii.y*std::sin(a),d.z*radii.z*c};
    };
    for(int i=0;i<sides;i++)for(int j=0;j<rings;j++){
        P a=at(i,j),b=at(i+1,j),c=at(i+1,j+1),d=at(i,j+1);
        if(j==0)face(a,c,d,t,d-center);
        else if(j==rings-1)face(a,b,c,t,a-center);
        else quad(a,b,c,d,t,a-center);
    }
}
void Shape::rod(P a,P b,float ra,float rb,Paint t,int n,float phase){
    Frame hold=local;
    if((b-a).len2()<.0000001f)return;
    local=hold*move(a)*upAxis(b-a);
    cylinder({},ra,rb,(b-a).len(),n,t,phase);
    local=hold;
}
void Shape::ring(P center,float r0,float r1,float h,int sides,Paint t,float phase,float arc){
    for(int i=0;i<sides;i++){
        P a=lift(dir(phase+i*arc/sides)),b=lift(dir(phase+(i+1)*arc/sides));
        P p=center+a*r0,q=center+b*r0,r=center+b*r1,s=center+a*r1,d=Y*h;
        quad(p+d,q+d,r+d,s+d,t,Y);
        if(h<=0)continue;
        quad(p,q,r,s,t,-Y);
        quad(s,r,r+d,s+d,t,a);
        quad(p,q,q+d,p+d,t,-a);
        if(arc<tau){
            if(i==0)quad(p,s,s+d,p+d,t,cross(a,Y));
            if(i==sides-1)quad(q,r,r+d,q+d,t,cross(Y,b));
        }
    }
}
void Shape::gem(P a,P b,P wide,P thick,Paint t,float mid){
    P c=mix(a,b,mid);
    for(float i:{-1.f,1.f})for(float j:{-1.f,1.f}){
        P p=c+wide*i,q=c+thick*j;
        face(a,p,q,t,wide*i+thick*j);
        face(b,q,p,t.shaded(1.07f),wide*i+thick*j);
    }
}
}
