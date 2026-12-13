#include "scarf.hpp"

namespace vow {
namespace {
uint32_t dye(Hue color){
    const P c=linear(color);
    return 0xff000000u|uint32_t(255*c.x+.5f)|(uint32_t(255*c.y+.5f)<<8)|(uint32_t(255*c.z+.5f)<<16);
}
}

void Scarf::build(){
    using namespace wi::scene;
    auto& sc=stage();
    const Id satin=sc.Entity_CreateMaterial("Vermilion satin");
    auto& mat=*sc.materials.GetComponent(satin);
    mat.shaderType=MaterialComponent::SHADERTYPE_PBR_CLOTH;
    mat.SetSheenColor({.42f,.041f,.024f});
    mat.SetSheenRoughness(.54f);
    mat.roughness=.72f;
    mat.reflectance=.025f;
    mat.SetDoubleSided();mat.SetUseVertexColors(true);
    mat.SetEmissiveColor({.53f,.007f,.003f,.18f});
    mat.SetCastShadow(true);
    const Id thread=sc.Entity_CreateMaterial("Sun-thread brocade");
    auto& trim=*sc.materials.GetComponent(thread);
    trim.SetUseVertexColors(true);trim.SetDoubleSided();
    trim.metalness=.53f;trim.roughness=.31f;
    trim.SetEmissiveColor({.54f,.218f,.03f,.25f});

    Id id=sc.Entity_CreateMesh("Votive streamers");
    item=instance(id,{},true,"The last oath");
    sc.objects.GetComponent(item)->SetDynamic(true);
    sc.layers.GetComponent(item)->layerMask=2;
    auto& rig=sc.armatures.Create(item);
    auto& mesh=*sc.meshes.GetComponent(id);
    mesh.armatureID=item;
    mesh.SetDoubleSided(true);mesh.SetDoubleSidedShadow(true);
    wi::vector<uint32_t> fabric,threading;
    for(int k=0;k<2;k++){
        // Each row has its own frame. Keep the cross-sectional folds in the
        // bind mesh so they survive even an instantaneous change of direction.
        for(int i=0;i<nodes;++i){
            Id bone=wi::ecs::CreateEntity();
            sc.transforms.Create(bone);
            cloth[k].bone[i]=bone;
            rig.boneCollection.push_back(bone);
            auto& inverse=rig.inverseBindMatrices.emplace_back();
            XMStoreFloat4x4(&inverse,XMMatrixTranslation(0,0,-float(i)/links));
        }
        auto vertex=[&](float f,float u,Hue tint){
            const float edge=1-smooth((f-.72f)/.28f)*.96f;
            const float w=(k?.111f:.144f)*edge*(1+.18f*std::sin(f*pi)-.306f*smooth(1-f*6));
            const float bend=4.63f*u+f*3.1f+.73f*k;
            const float h=.111f*std::sin(bend)-.061f*u*u;
            const float slope=.514f*std::cos(bend)-.122f*u;
            const int row=std::min(links-1,int(f*links));
            const float blend=f*links-row;
            uint32_t b=uint32_t(k*nodes+row);
            mesh.vertex_positions.emplace_back(w*u,w*h,f);
            mesh.vertex_normals.push_back(xyz(P{-slope,1,0}.unit()));
            mesh.vertex_uvset_0.emplace_back(u*.5f+.5f,f);
            mesh.vertex_boneindices.emplace_back(b,b+1,0,0);
            mesh.vertex_boneweights.emplace_back(1-blend,blend,0.f,0.f);
            mesh.vertex_colors.push_back(dye(tint));
        };
        // Narrow woven selvage and a pair of nested V-shaped bands near the tip.
        constexpr float across[]={-1,-.923f,-.882f,-.8f,-.69f,-.55f,-.34f,-.18f,
                                   0,.18f,.34f,.55f,.69f,.8f,.882f,.923f,1};
        constexpr int strands=int(std::size(across));
        uint32_t base=uint32_t(mesh.vertex_positions.size());
        for(int i=0;i<=links*2;i++)for(int j=0;j<strands;j++){
            float u=across[j],f=float(i)/(links*2);
            f+=.055f*smooth((f-.532f)*4.77f)*smooth((1-f)*7.3f)*(1-std::abs(u));
            bool border=(j==1||j==2||j==strands-2||j==strands-3);
            bool badge=i==33||i==34||i==36||i==37;
            Hue c=std::abs(u)>.91f?0x62031a:(k?0xb20825:0xe11826);
            vertex(f,u,(badge||border)?0xffc167:tint(c,.866f+.157f*std::cos(5*u+f*4)));
            if(!i||!j)continue;
            bool stitching=j==2||j==strands-2||((i==34||i==37)&&j>2&&j<strands-2);
            auto& indices=stitching?threading:fabric;
            uint32_t v=base+uint32_t(i*strands+j);
            indices.insert(indices.end(),{v-strands-1,v-strands,v,v-strands-1,v,v-1});
        }
    }
    for(auto* batch:{&fabric,&threading}){
        auto& sub=mesh.subsets.emplace_back();
        sub.indexOffset=uint32_t(mesh.indices.size());
        sub.materialID=batch==&fabric?satin:thread;
        sub.indexCount=uint32_t(batch->size());
        mesh.indices.insert(mesh.indices.end(),batch->begin(),batch->end());
    }
    mesh.CreateRenderData();
}

void Scarf::turn(float radians){
    for(auto& band:cloth)for(float& a:band.angle)a=wrapAngle(a+radians);
}

void Scarf::draw(Frame collar,V wind,float dash,float clock,bool display){
    float dt=clock-last;
    bool reset=last<0||dt<0||dt>.15f||(previous-collar.o).len2()>12;
    if(reset||display)slipstream=lift(wind);
    else if(dt>0){
        const P trail=(previous-collar.o)/dt;
        const float h=std::clamp(trail.y,-2.f,2.f);
        // Let pressure linger after a brake. The collar's movement adds
        // smaller waves from the shoulder roll, landing and recoil.
        V drift=mix(wind,trail.flat(),.29f);
        if(drift.len2()>100)drift=drift.unit()*10;
        slipstream=mix(slipstream,lift(drift,h),approach(17,dt));
    }
    previous=collar.o;last=clock;
    auto& o=*stage().objects.GetComponent(item);
    o.SetForeground(false);
    o.rimHighlightColor={.94f,.027f,.009f,.314f};
    o.rimHighlightFalloff=3.1f;
    place(item,move(collar.o));
    V back=-collar.z.flat().unit();
    const float flow=display?1.f:std::max(dash,sat(slipstream.flat().len()/6.f));
    V localWind=slipstream.flat().unit().rot(-back.angle());
    const float reverse=display?0:smooth(-localWind.z);
    const float bend=display?std::clamp(wrapAngle(wind.angle()-back.angle()),-1.94f,1.94f):
                     std::atan2(localWind.x,std::max(.19f,localWind.z));
    for(int k=0;k<2;k++){
        auto& band=cloth[k];
        const float side=k?-1.f:1.f;
        const float length=(k?1.238f:1.647f)*(1+.12f*dash);
        P p=collar({side*.042f,.028f-.078f*k,-.121f});
        P tangent=lift(back);
        for(int i=0;i<nodes;i++){
            const float f=float(i)/links,phase=clock*(display?3.81f:5.74f)-6.4f*f+1.936f*k;
            const float sweep=smooth(f*3.73f+.12f);
            // A tailwind splits around the two shoulders. Crossing directly
            // backwards can no longer flip both ribbons by a half turn.
            float spread=side*(.22f+reverse*flow*(.83f+.48f*sweep));
            float bearing=back.angle()+sweep*(bend*flow*(1-.66f*reverse)+spread+.302f*std::sin(phase));
            float drop=display?(-.15f-.36f*k):(-.623f+.575f*flow+.209f*dash-.213f*k);
            if(!display)drop+=.157f*slipstream.y-.21f*reverse*flow;
            drop+=.364f*std::sin(phase+.722f)+.131f*std::sin(phase*1.72f);
            float follow=reset?1.f:approach(54.f/(1+5*f),dt);
            float a=band.angle[i]+=wrapAngle(bearing-band.angle[i])*follow;
            band.slope[i]=mix(band.slope[i],drop,follow);
            V local=dir(a);
            // The first links stay outside the back plate. Further out, the
            // loose ends can curl around the shoulders during a spinning cut.
            V away=(p-collar.o).flat().unit(back);
            float limit=1.f-smooth((f-.1f)*2.81f);
            local=(local+away*std::max(0.f,limit-.14f-dot(local,away))).unit(away);
            P d=lift(local,band.slope[i]).unit();
            if(i)p+=(d+tangent).unit()*(length/links);
            tangent=d;
            float bank=.59f+.46f*std::sin(phase+.14f)+.19f*k;
            if(display)bank+=.471f;
            Frame row=forward(d)*roll(bank);
            row.o=p;
            place(band.bone[i],row);
        }
    }
}
}
