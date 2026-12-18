#include "scarf.hpp"

namespace vow {
namespace {
uint32_t dye(P c){
    return 0xff000000u|uint32_t(255*c.x+.5f)|(uint32_t(255*c.y+.5f)<<8)|(uint32_t(255*c.z+.5f)<<16);
}

// A single strip of unevenly dyed twill in cloth coordinates. Both the wool
// and the gilt thread use this weave, which stays fixed to the skinned mesh.
wi::Resource twill(){
    constexpr int width=192,height=1024;
    std::vector<wi::Color> texels(width*height);
    uint32_t seed=0x9e3779b9;
    for(int y=0;y<height;y++)for(int x=0;x<width;x++){
        seed=1664525u*seed+1013904223u;
        const float grain=float(seed>>24)/255-.5f;
        const float warp=std::sin(.56f*x+.07f*y+.28f*std::sin(.13f*y));
        const float weft=std::cos(.48f*y-.11f*x);
        const float nap=std::sin(.19f*x+.036f*y)*std::cos(.068f*y-.051f*x);
        const float yarn=((x+2*y)%5<2)?.051f:-.034f;
        // A running stitch just inside each selvage. The short shadow gaps
        // live in UV space so the thread flexes with the rest of the cloth.
        const int hem=std::min(x,width-1-x);
        const float stitch=(hem>=15&&hem<=18)?((y+hem/2)%9<6?1.15f:.36f):1.f;
        const float value=stitch*(.85f+.093f*warp*weft+.106f*nap+yarn+.192f*grain);
        const uint8_t c=uint8_t(255*sat(value));
        texels[y*width+x]=wi::Color(c,c,c,255);
    }
    wi::Resource cloth;
    wi::graphics::Texture map;
    if(wi::texturehelper::CreateTexture(map,texels.data(),width,height))
        cloth.SetTexture(map);
    return cloth;
}
}

void Scarf::build(){
    using namespace wi::scene;
    auto& sc=stage();
    const auto weave=twill();
    const Id wool=sc.Entity_CreateMaterial("Oxblood twill");
    auto& mat=*sc.materials.GetComponent(wool);
    mat.shaderType=MaterialComponent::SHADERTYPE_PBR_CLOTH;
    mat.SetSheenColor({.177f,.029f,.022f});
    mat.SetSheenRoughness(.68f);
    mat.roughness=.674f;
    mat.reflectance=.025f;
    mat.SetDoubleSided();mat.SetUseVertexColors(true);
    mat.textures[MaterialComponent::BASECOLORMAP].resource=weave;
    mat.SetCastShadow(true);
    const Id thread=sc.Entity_CreateMaterial("Sun-thread brocade");
    auto& trim=*sc.materials.GetComponent(thread);
    trim.SetUseVertexColors(true);trim.SetDoubleSided();
    trim.metalness=.68f;trim.roughness=.414f;
    trim.textures[MaterialComponent::BASECOLORMAP].resource=weave;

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
        auto vertex=[&](float f,float u,bool gold){
            const float edge=1-smooth((f-.72f)/.28f)*.96f;
            const float w=(k?.111f:.144f)*edge*(1+.18f*std::sin(f*pi)-.306f*smooth(1-f*6));
            // Keep the fold shadows and glints aligned to the actual pleats.
            const float bend=5.1f*u+3.1f*f+.73f*k+.38f*std::sin(12*f+k);
            const float crease=12.8f*u-5.2f*f+.82f*std::sin(15*f+.9f*k);
            const float fold=std::sin(bend),pleat=std::sin(crease);
            const float ripple=19*u+2.8f*std::sin(12*f+k);
            const float h=.128f*fold+.033f*pleat-.061f*u*u+.009f*std::sin(ripple);
            const float slope=.6528f*std::cos(bend)+.4224f*std::cos(crease)-.122f*u+.171f*std::cos(ripple);
            const float seam=smooth((std::abs(u)-.79f)*5);
            const float recess=smooth(.46f-.51f*fold-.24f*pleat+.55f*seam-.11f*std::sin(ripple));
            const float fade=.951f+.091f*std::sin(18*u+39*f)*std::cos(21*f-3*u);
            const Hue crimson=k?0xb02224:0xc52c29;
            const P ground=mix(linear(crimson),linear(0x5a1014),recess);
            const P gilt=mix(linear(0xe4b367),linear(0x895127),.485f*recess);
            const float stitch=sat(1-std::abs(std::abs(u)-.82f)*44);
            const P pigment=mix(ground,gilt,gold?1.f:.39f*stitch)*fade;
            const int row=std::min(links-1,int(f*links));
            const float blend=f*links-row;
            uint32_t b=uint32_t(k*nodes+row);
            mesh.vertex_positions.emplace_back(w*u,w*h,f);
            mesh.vertex_normals.push_back(xyz(P{-slope,1,0}.unit()));
            mesh.vertex_uvset_0.emplace_back(u*.5f+.5f,f);
            mesh.vertex_boneindices.emplace_back(b,b+1,0,0);
            mesh.vertex_boneweights.emplace_back(1-blend,blend,0.f,0.f);
            mesh.vertex_colors.push_back(dye(pigment));
        };
        // Narrow woven selvage and a pair of nested V-shaped bands near the tip.
        constexpr float across[]={-1,-.955f,-.932f,-.887f,-.87f,-.847f,-.82f,-.794f,-.73f,-.64f,-.55f,
                                  -.46f,-.37f,-.28f,-.19f,-.10f,0,.10f,.19f,.28f,.37f,.46f,
                                   .55f,.64f,.73f,.794f,.82f,.847f,.87f,.887f,.932f,.955f,1};
        constexpr int strands=int(std::size(across));
        constexpr int rows=links*4;
        constexpr int outer=rows*3/4,inner=outer+6;
        uint32_t base=uint32_t(mesh.vertex_positions.size());
        for(int i=0;i<=rows;i++)for(int j=0;j<strands;j++){
            float u=across[j],f=float(i)/rows;
            f+=.055f*smooth((f-.532f)*4.77f)*smooth((1-f)*7.3f)*(1-std::abs(u));
            const bool border=j==2||j==3||j==strands-3||j==strands-4;
            const bool badge=i==outer||i==outer+1||i==inner||i==inner+1;
            vertex(f,u,border||(badge&&j>2&&j<strands-3));
            if(!i||!j)continue;
            const bool stitching=j==3||j==strands-3||
                ((i==outer+1||i==inner+1)&&j>3&&j<strands-3);
            auto& indices=stitching?threading:fabric;
            uint32_t v=base+uint32_t(i*strands+j);
            indices.insert(indices.end(),{v-strands-1,v-strands,v,v-strands-1,v,v-1});
        }
    }
    for(auto* batch:{&fabric,&threading}){
        auto& sub=mesh.subsets.emplace_back();
        sub.indexOffset=uint32_t(mesh.indices.size());
        sub.materialID=batch==&fabric?wool:thread;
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
    o.rimHighlightColor={.64f,.043f,.025f,.137f};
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
