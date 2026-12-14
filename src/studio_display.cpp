#include "studio_render.hpp"

namespace vow::studio {
void Desk::meshInfo(const Presentation& g){
    auto& sc=stage();
    if(scene().playsHero()){
        const auto id=sc.objects.GetComponent(g.actors.hero.object())->meshID;
        triangles=int(sc.meshes.GetComponent(id)->indices.size()/3);
        joints=66;
        clips=HeroRig::sourceCount;
        return;
    }
    const auto& part=g.actors.company.roles[role()];
    triangles=int(sc.meshes.GetComponent(part.pool.front().mesh)->indices.size()/3);
    joints=int(part.rig.bones.size());
    clips=int(part.rig.clips.size());
}

void Desk::changePass(Pass next){
    if(pass==next||(next==Pass::Effects&&rawHero()))return;
    if(pass==Pass::Shaded)shadedFX=fx;
    pass=next;
    // Clear the surface for inspection, with the option to turn effects back on.
    fx=pass==Pass::Shaded?shadedFX:effectsOnly();
}

Id Display::material(Id original,Pass pass){
    using M=wi::scene::MaterialComponent;
    auto& sc=stage();
    if(pass==Pass::Clay){
        if(!clay){
            clay=sc.Entity_CreateMaterial("Studio / plaster");
            auto& m=*sc.materials.GetComponent(clay);
            m.SetBaseColor({.55f,.505f,.482f,1});
            m.roughness=.685f;
            m.metalness=0;
            m.reflectance=.02f;
            m.SetCastShadow(true);
            m.SetDoubleSided();
        }
        return clay;
    }
    for(auto& variant:variants)if(variant.original==original)return variant.unlit;
    if(!sc.materials.Contains(original))return original;
    auto id=sc.Entity_CreateMaterial("Studio / base colour");
    auto& m=*sc.materials.GetComponent(id);
    m=*sc.materials.GetComponent(original);
    m.shaderType=M::SHADERTYPE_UNLIT;
    m.SetEmissiveStrength(0);
    m.SetDirty();
    variants.push_back({original,id});
    return id;
}
void Display::restore(const Desk& d){
    auto& sc=stage();
    // Restore before animation, including before a render pool member is
    // duplicated. Never let a diagnostic material become an actor's default.
    for(const auto& item:subsets)
        sc.meshes.GetComponent(item.mesh)->subsets[item.index].materialID=item.material;
    for(const auto& item:objects){
        auto& o=*sc.objects.GetComponent(item.id);
        o.SetRenderable(true);
        o.SetCastShadow(item.shadow);
        o.color=item.color;o.rimHighlightColor=item.rim;o.emissiveColor=item.glow;
    }
    objects.clear();
    subsets.clear();
    using namespace wi::renderer;
    const auto mode=!d.grid&&d.pass==Pass::Wire?WIREFRAME_OVERLAY:WIREFRAME_DISABLED;
    if(GetWireframeMode()!=mode)SetWireframeMode(mode);
}
void Display::apply(Presentation& g,const Desk& d){
    if(d.pass==Pass::Shaded||d.pass==Pass::Wire)return;
    auto& sc=stage();
    auto exhibit=[&](Id id){
        auto& o=*sc.objects.GetComponent(id);
        if(!o.IsRenderable())return;
        objects.push_back({id,o.color,o.rimHighlightColor,o.emissiveColor,o.IsCastingShadow()});
        if(d.effectsOnly()){
            show(id,false);
            return;
        }
        o.color={1,1,1,o.color.w};o.rimHighlightColor={};o.emissiveColor={};
        // Both Rose Talons use the same mesh. Swap a given subset only once.
        for(const auto& prior:subsets)if(prior.mesh==o.meshID)return;
        auto& mesh=*sc.meshes.GetComponent(o.meshID);
        for(size_t i=0;i<mesh.subsets.size();++i){
            auto& sub=mesh.subsets[i];
            subsets.push_back({o.meshID,i,sub.materialID});
            sub.materialID=material(sub.materialID,d.pass);
        }
    };
    auto& a=g.actors;
    exhibit(a.hero.object());
    exhibit(a.scarf.object());
    for(Id id:a.avatar.parts)exhibit(id);
    for(const auto& role:a.company.roles)for(const auto& skin:role.pool)if(skin.visible)exhibit(skin.object);
}
}
