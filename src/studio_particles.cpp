#include "particles.hpp"
#include <numeric>

namespace vow {
// Gameplay lets the emit shader use real frame entropy. In Studio a request
// for tick 145 must look the same on the way back and after opening a note.
// Seed each particle once with the parameters of its real emitter and store
// the result in Wicked's Particle format. The timeline owns time integration.
// Visibility, atlas interpolation, lighting and soft intersections stay on GPU.
void ImpactParticles::recordTick(const Hero& hero,bool reduced){
    if(!sparks||!mist)return;
    trail(hero);
    for(int k=0;k<2;k++){
        auto& stream=replay[k];
        const auto& e=*stage().emitters.GetComponent(k?mist:sparks);
        const uint32_t limit=e.GetMaxParticleCount();
        for(int i=0;i<pending;i++){
            const Batch& burst=queued[i];
            const int count=k?burst.haze/(reduced?2:1):burst.flakes/(reduced?3:1);
            for(int j=0;j<count&&stream.size()+1<limit;j++){
                Particle p{};
                p.position=xyz(burst.at);
                p.mass=e.mass;
                float r=e.random_factor;
                float size=e.size*(1+seeds.sym()*.5f*r);
                float v=e.normal_factor*.5f*r;
                p.velocity={e.velocity.x+seeds.sym()*v,e.velocity.y+seeds.sym()*v,e.velocity.z+seeds.sym()*v};
                float angle=seeds.sym()*pi*r,omega=seeds.sym()*.5f*e.rotation*pi*(1+r);
                p.rotation_rotationVelocity=wi::math::pack_half2(angle,omega);
                p.life=p.maxLife=e.life*(1+seeds.sym()*.5f*e.random_life);
                p.sizeBeginEnd={size,size*e.scaleX};
                p.color=k?wi::Color(166,154,148,77).rgba:burst.color.rgba;
                stream.push_back(p);
            }
        }
        float drag=std::exp(-elapsed*(k?3.26f:1.86f));
        for(auto& p:stream){
            p.life-=elapsed;
            auto& v=p.velocity;
            auto& x=p.position;
            auto step=[&](float& a,float& b,float force){
                b+=force*elapsed;a+=b*elapsed;b*=drag;
            };
            step(x.x,v.x,e.gravity.x);
            step(x.y,v.y,e.gravity.y);
            step(x.z,v.z,e.gravity.z);
            const auto rot=wi::math::unpack_half2(p.rotation_rotationVelocity);
            p.rotation_rotationVelocity=wi::math::pack_half2(rot.x+rot.y*elapsed,rot.y);
        }
        stream.erase(std::remove_if(stream.begin(),stream.end(),[](auto& p){return p.life<=0;}),stream.end());
    }
    elapsed=0;
    pending=0;
}

void ImpactParticles::presentTick(bool visible){
    if(!sparks||!mist)return;
    auto& sc=stage();
    for(int k=0;k<2;++k){
        Id id=k?mist:sparks;
        auto& pool=*sc.emitters.GetComponent(id);
        const auto n=uint32_t(replay[k].size());
        bool on=visible&&n;
        sc.layers.GetComponent(id)->layerMask=on?2u:0u;
        pool.SetPaused(!on);
        pool.FIXED_TIMESTEP=0;
        pool.drag=1;
        if(!on)continue;
        // A newly visible system needs one activation to dispatch its GPU
        // pass. Leave an unused slot for it, transparent and outside the set.
        if(pool.IsInactive())pool.Burst(1,XMFLOAT3{0,-100,0},wi::Color(0,0,0,0));
        auto& high=k?peak.soft:peak.lit;
        auto readback=pool.GetStatistics().aliveCount_afterSimulation;
        if(readback<=pool.GetMaxParticleCount())high=std::max(high,readback);
    }
}

void ImpactParticles::uploadTick()const{
    using namespace wi::graphics;
    if(!sparks||!mist)return;
    auto* device=GetDevice();
    auto& sc=stage();
    CommandList cmd;
    for(int k=0;k<2;++k){
        Id id=k?mist:sparks;
        const auto& stream=replay[k];
        auto& pool=*sc.emitters.GetComponent(id);
        if(stream.empty()||pool.IsPaused()||!pool.particleBuffer.IsValid()||!pool.counterBuffer.IsValid())continue;
        if(!cmd.IsValid()){
            // This graphics list precedes RenderPath3D's frame preparation.
            // Wicked waits for that list before its async emission pass.
            cmd=device->BeginCommandList();
            device->EventBegin("Studio / restore particles",cmd);
        }
        // The dead list starts at slot zero in ascending order. The uploaded
        // live particles occupy the high slots. A zero timestep never frees a
        // particle, so the two ranges stay disjoint through arbitrary seeks.
        ParticleCounters counters{};
        counters.aliveCount_afterSimulation=uint32_t(stream.size());
        counters.deadCount=pool.GetMaxParticleCount()-counters.aliveCount_afterSimulation;
        thread_local std::vector<uint32_t> indices;
        indices.resize(stream.size());
        std::iota(indices.begin(),indices.end(),counters.deadCount);
        auto& current=pool.aliveList[0];
        device->UpdateBuffer(&pool.particleBuffer,stream.data(),cmd,stream.size()*sizeof(Particle),counters.deadCount*sizeof(Particle));
        device->UpdateBuffer(&current,indices.data(),cmd,indices.size()*sizeof(uint32_t));
        device->UpdateBuffer(&pool.counterBuffer,&counters,cmd,sizeof(counters));
        GPUBarrier out[]={
            GPUBarrier::Buffer(&pool.particleBuffer,ResourceState::COPY_DST,ResourceState::UNORDERED_ACCESS),
            GPUBarrier::Buffer(&current,ResourceState::COPY_DST,ResourceState::UNORDERED_ACCESS),
            GPUBarrier::Buffer(&pool.counterBuffer,ResourceState::COPY_DST,ResourceState::UNORDERED_ACCESS)
        };
        device->Barrier(out,3,cmd);
    }
    if(cmd.IsValid())device->EventEnd(cmd);
}
}
