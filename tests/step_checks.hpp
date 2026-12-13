#pragma once
#include "../src/locomotion.hpp"

static void directionalMovement(){
    using namespace steps;
    // Continuous around both +/-pi and the zero slice. All 16 source clips
    // have the same contact order, including a direct about-face.
    for(int i=-512;i<=512;i++){
        const V v=dir(tau*i/512);
        const auto b=neighbors(v);
        CHECK(b.from>=0&&b.from<8&&b.to==(b.from+1)%8);
        CHECK(b.fraction>=0&&b.fraction<=1);
        CHECK(dot(v,mix(dir(b.from*pi/4),dir(b.to*pi/4),b.fraction).unit())>.9999f);
        CHECK(std::abs(length(.614f,v)-length(.614f,{-v.x,v.z}))<.00001f);
        for(float speed:{1.23f,1.96f,4.2f,6.75f})
            CHECK(std::abs(strideAngle(length(runBlend(speed),v),speed,v)-tau)<.00001f);
    }
    for(int slice=0;slice<8;slice++){
        Battle b=exercise();
        const V v=dir(slice*pi/4);
        const bool leftSupport=slice<=3;
        Input in;in.aim={0,1};in.move=v;
        int contacts=0;
        for(int i=0;i<96;i++){
            const int previous=int(b.hero.walk/pi);
            b.events.clear();
            b.advance(in);
            const auto& h=b.hero;
            CHECK(dot(h.facing,in.aim)>.999f);
            CHECK(h.leftLead==leftSupport&&!h.braking);
            const int current=int(h.walk/pi);
            bool heard=false;
            for(const auto& e:b.events)if(e.type==Cue::Foot){
                CHECK(!heard);
                heard=true;
                ++contacts;
            }
            CHECK(heard==(current!=previous));
            if(i>=30)CHECK(dot(h.groundSpeed,v)>6.74f);
        }
        CHECK(contacts>=2&&contacts<=4);
        float held=b.hero.walk;
        b.freeze=tick*4;
        step(b,3,in);
        CHECK(b.hero.walk==held);
        in.move=-v;
        step(b,11,in);
        CHECK(dot(b.hero.groundSpeed,v)<-5);
        CHECK(b.hero.walk>held&&b.hero.walk-held<pi);
        in.move={};step(b,1,in);
        CHECK(b.hero.braking&&b.hero.groundSpeed.len()>1);
        step(b,54,in);
        CHECK(b.hero.groundSpeed.len()<.001f&&b.hero.stationary>.16f);
        in.move=-v;step(b,2,in);
        const float initial=entryPhase(-v,6.75f,1,b.hero.leftLead);
        const float change=b.hero.walk/tau-initial;
        CHECK(change>0&&change<.055f);
        CHECK(b.hero.leftLead!=leftSupport&&!b.hero.braking);
    }
    // The impact originates in world space. A player turning throughout
    // recovery must not also turn the source of the impulse.
    for(int i=0;i<32;++i){
        Battle b=exercise();
        const V v=dir(i*tau/32);
        CHECK(b.hurt(12,v,10));
        auto& h=b.hero;
        const float heading=(i-14)*.31f;
        const auto start=motion::react(h,heading);
        CHECK(!start.torso.len2()&&!start.gaze.len2());
        step(b,3);
        CHECK(!motion::react(h,heading).torso.len2());
        h.hit=Hero::impactTime-.057f;
        auto hit=motion::react(h,heading);
        CHECK(dot(hit.torso.rot(heading),v)>.999f&&hit.load>0);
        CHECK(hit.gaze.len()<hit.torso.len());
        h.hit=Hero::impactTime-.189f;
        CHECK(dot(motion::react(h,heading).torso.rot(heading),v)<0);
        h.hit=.0001f;
        auto done=motion::react(h,heading);
        CHECK(!done.torso.len2()&&!done.gaze.len2()&&!done.load);
        h.hit=Hero::impactTime-.071f;
        h.act=Act::Dash;h.time=.5f;
        CHECK(!motion::react(h,heading).torso.len2());
    }
    for(float hz:{30.f,60.f,90.f,120.f,144.f,240.f}){
        Mixer m;
        Hero h;
        const float dt=1/hz;
        const V v={0,-1};
        h.groundSpeed=v*6.75f;
        for(int i=0;i<2*hz;++i){
            const float yaw=wrapAngle(tau*i/hz);
            h.pos+=h.groundSpeed*dt;
            h.walk+=strideAngle(6.75f*dt,6.75f,v.rot(-yaw));
            m.advance(h,yaw,dt,i==0,false);
            float sum=0;
            for(float w:m.weight){CHECK(w>=0&&w<=1);sum+=w;}
            CHECK(std::abs(sum-1)<.00001f);
            CHECK(std::abs(m.lag)<.83f);
            const auto frozen=m;
            m.advance(h,yaw,0,false,false);
            CHECK(m.cycle==frozen.cycle&&m.lag==frozen.lag&&m.move==frozen.move);
            for(int j=0;j<8;j++)CHECK(m.weight[j]==frozen.weight[j]);
        }
        h.groundSpeed={};
        for(int i=0;i<hz*2;++i){
            m.advance(h,i<hz*.19f?.59f:pi,dt,false,false);
            CHECK(std::min(m.rise[0],m.rise[1])<.0001f);
        }
        CHECK(!m.move&&m.stepping==-1);
        for(int k=0;k<2;k++)CHECK(std::abs(wrapAngle(m.pivot[k]-pi))<.25f);
    }
}
