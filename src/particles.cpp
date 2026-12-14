#include "particles.hpp"

namespace vow {
namespace {
constexpr int grid=4,rows=2,side=64;
// An eight-frame atlas. Keep a transparent gutter at every scale. The
// point of a hot flake cools first, a puff curls and dilates as it rises.
bool brush(wi::Resource& slot,bool haze){
    std::vector<wi::Color> atlas(grid*rows*side*side);
    for(int k=0;k<grid*rows;k++){
        const float u=k/float(grid*rows-1);
        for(int y=0;y<side;y++)for(int x=0;x<side;x++){
            const float dx=(x+.5f)*2/side-1,dy=(y+.5f)*2/side-1;
            const float r=std::sqrt(sq(dx)+sq(dy));
            float opacity;
            if(haze){
                const float a=std::atan2(dy,dx)+u*1.17f+r*2.7f;
                const float scallop=.72f+.087f*std::sin(a*3+u)+.061f*std::cos(a*7-u*3);
                const float w=std::sin(dx*17+dy*3+u*5+2*std::cos(dy*9-u*8));
                const float wisps=.76f+.21f*w+.16f*std::cos(a*10+u*7)*r;
                opacity=wisps*smooth((scallop-r)/.55f)*(.92f-.41f*u);
            }else{
                const float point=std::abs(dx)/(.41f-.18f*u)+std::abs(dy)/(.82f-.47f*u);
                opacity=smooth((1-point)*1.75f)+.28f*sq(1-smooth(r/.92f));
            }
            const int index=(side*(k/grid)+y)*(grid*side)+side*(k%grid)+x;
            atlas[index]=wi::Color(255,255,255,uint8_t(sat(opacity)*255));
        }
    }
    wi::graphics::Texture map;
    if(!wi::texturehelper::CreateTexture(map,atlas.data(),grid*side,rows*side))return false;
    slot.SetTexture(map);
    return slot.IsValid();
}

Id pool(bool haze){
    using namespace wi::scene;
    using namespace wi::enums;
    auto& scene=stage();
    const Id id=scene.Entity_CreateEmitter(haze?"Basalt powder":"Starlit cinders",{});
    scene.layers.Create(id).layerMask=2;
    auto& e=*scene.emitters.GetComponent(id);
    e.count=0;
    auto& m=*scene.materials.GetComponent(id);
    m.userBlendMode=haze?BLENDMODE_ALPHA:BLENDMODE_ADDITIVE;
    m.SetUseVertexColors(true);
    m.SetCastShadow(false);
    if(!haze)m.SetEmissiveColor({1,1,1,4.35f});
    if(!brush(m.textures[MaterialComponent::BASECOLORMAP].resource,haze))return {};
    m.SetDirty();
    e.SetMaxParticleCount(haze?192:768);
    e.shaderType=haze?wi::EmittedParticleSystem::SOFT_LIGHTING:wi::EmittedParticleSystem::SOFT;
    e.SetCollidersDisabled(true);
    e.SetFrameBlendingEnabled(true);
    e.framesX=grid;e.framesY=rows;e.frameCount=grid*rows;e.frameRate=0;
    e.life=haze?.46f:.47f;
    e.random_life=haze?.39f:.81f;
    e.size=haze?.184f:.069f;
    e.scaleX=haze?2.16f:.45f;
    e.rotation=haze?.41f:2.1f;
    e.random_factor=haze?.92f:1.28f;
    e.normal_factor=haze?2.4f:5.72f;
    e.motionBlurAmount=haze?0.f:.051f;
    e.velocity={0,haze?.76f:1.96f,0};
    e.gravity={0,haze?-.61f:-8.14f,0};
    e.opacityCurveControlPeakStart=haze?.185f:.019f;
    e.opacityCurveControlPeakEnd=haze?.395f:.39f;
    return id;
}
constexpr wi::Color aqua(32,255,211,198),honey(255,134,29,203);
}
bool ImpactParticles::build(){
    sparks=pool(false);
    mist=pool(true);
    return sparks&&mist;
}
void ImpactParticles::reset(){
    pending=0;elapsed=0;wake=false;
    for(auto& list:replay)list.clear();
    seeds.state=0xd1127da5u;
    for(auto id:{sparks,mist})if(id)stage().emitters.GetComponent(id)->Restart();
}
void ImpactParticles::burst(P at,wi::Color color,int flakes,int haze){
    if(pending<int(queued.size()))queued[pending++]={at,color,flakes,haze};
}
void ImpactParticles::contact(P sole,int realm,bool landing){
    const auto dust=realm==1?wi::Color(74,211,243,156):realm==2?wi::Color(216,135,255,158):honey;
    burst(sole+Y*.077f,landing?aqua:dust,landing?16:2,landing?9:2);
}
void ImpactParticles::emit(const Signal& e,float height){
    const auto center=lift(e.pos,height);
    switch(e.type){
    case Cue::Dash:
        wake=true;last=e.pos;
        burst(lift(last,.18f),aqua,11,5);
        break;
    case Cue::Impact:burst(center,honey,e.size>1?30:14);break;
    case Cue::Parry:case Cue::LanceHit:burst(center,aqua,23);break;
    case Cue::WardBreak:burst(center,{255,191,92,217},39,3);break;
    case Cue::Crush:burst(center,honey,8,7);break;
    case Cue::Wall:burst(center,honey,29,12);break;
    case Cue::Hurt:burst(center,{255,29,82,182},17);break;
    case Cue::Smash:burst(lift(e.pos,.1f),honey,16,11);break;
    case Cue::Vanquish:
        burst(center,e.kind==Kind::Oracle?aqua:honey,int(21*e.size),5);
        break;
    default:break;
    }
}
void ImpactParticles::trail(const Hero& h){
    if(wake&&elapsed>0){
        const V delta=h.pos-last;
        const float distance=delta.len();
        // Spatial spacing keeps the wake at the same density across
        // different frame rates, even if a fixed step ends on the rim.
        const V d=delta.unit();
        for(int i=1;i<=12&&i*.324f<distance;i++){
            last+=d*.324f;
            burst(lift(last,.314f),aqua,4,1);
        }
        if(h.act!=Act::Dash)wake=false;
    }
}
void ImpactParticles::submit(const Hero& h,bool reduced,bool visible){
    if(!sparks||!mist){pending=0;elapsed=0;return;}
    auto& scene=stage();
    auto& hot=*scene.emitters.GetComponent(sparks);
    auto& soft=*scene.emitters.GetComponent(mist);
    // Pause hidden pools so Wicked won't exchange their two live lists.
    // The zero-step visible case still rebuilds billboards for a photo orbit.
    for(Id id:{sparks,mist}){
        auto& e=*scene.emitters.GetComponent(id);
        scene.layers.GetComponent(id)->layerMask=visible?2u:0u;
        e.SetPaused(!visible);
        e.FIXED_TIMESTEP=elapsed;
        e.drag=std::exp(-elapsed*(id==sparks?1.86f:3.26f));
    }
    trail(h);
    if(visible)for(int i=0;i<pending;i++){
        const auto& b=queued[i];
        const int n=reduced?b.flakes/3:b.flakes;
        const int amount=reduced?b.haze/2:b.haze;
        if(n)hot.Burst(n,xyz(b.at),b.color);
        if(amount)soft.Burst(amount,xyz(b.at),wi::Color(166,154,148,77));
    }
    // The first frames can precede valid readback from the GPU.
    auto sample=[](wi::EmittedParticleSystem& pool,uint32_t& peak){
        const uint32_t live=pool.GetStatistics().aliveCount_afterSimulation;
        if(live<=pool.GetMaxParticleCount())peak=std::max(peak,live);
    };
    sample(hot,peak.lit);
    sample(soft,peak.soft);
    pending=0;elapsed=0;
}
bool ImpactParticles::hidden()const{
    if(!sparks||!mist)return true;
    for(Id id:{sparks,mist})if(stage().layers.GetComponent(id)->layerMask)return false;
    return true;
}
bool ImpactParticles::frozen()const{
    if(!sparks||!mist)return true;
    for(Id id:{sparks,mist})if(stage().emitters.GetComponent(id)->FIXED_TIMESTEP>0)return false;
    return true;
}
}
