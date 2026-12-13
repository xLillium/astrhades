#pragma once
#include "../src/posture.hpp"

static void upperBodyMotion(){
    using namespace motion;
    // Splitting a time step cannot change the path to a held target.
    for(float rate:{23.f,28.f,33.f,39.f,51.f}){
        UpperBody::Response a,b;
        const P goal{.91f,-.5f,.39f};
        for(int i=0;i<5;i++){
            const P target=goal*std::cos(i*1.52f);
            a.follow(target,rate,1.f/30,false);
            for(int q=0;q<8;q++)b.follow(target,rate,1.f/240,false);
            CHECK((a.position-b.position).len()<.00001f);
            CHECK((a.velocity-b.velocity).len()<.0001f);
        }
        auto held=b.position;
        CHECK(!(b.follow(-goal,rate,0,false)-held).len2());
        CHECK(!(b.follow(-goal,rate,tick,true)+goal).len2());
    }

    for(Arm weapon:{Arm::Dawnfire,Arm::Talons,Arm::Meridian}){
        for(int i=0;i<16;++i)for(int hz:{30,60,120}){
            const int stride=120/hz;
            const float dt=1.f/hz;
            auto b=exercise();
            b.practice(weapon);
            Hero& h=b.hero;
            const V aim=dir(-.26f),direction=aim.rot(i*pi/4);
            h.pos=-direction*2.7f;
            h.facing=h.seek=aim;
            steps::Mixer movement;
            UpperBody body;
            Facing facing;
            float early=0,late=0;
            int events=0;
            for(int frame=0;frame<2*hz;++frame){
                Input in;
                const float t=frame*dt;
                in.aim=aim;
                if(t>.12f&&t<1.46f)in.move=direction*(i<8?.29f:1.f);
                if(frame==hz)in.dash=true;
                b.events.clear();
                step(b,stride,in);
                for(const auto& e:b.events)if(e.type==Cue::Foot&&e.size>1.5f){
                    CHECK(e.value==int(h.leftLead));
                    CHECK((e.pos-h.dashTo).len()<.0001f);
                    ++events;
                }
                const float heading=facing.advance(h,dt,frame==0);
                movement.advance(h,heading,dt,frame==0,false);
                auto pose=body.advance(h,weapon,movement,heading,t,0,dt,frame==0,false);
                auto paused=body.advance(h,weapon,movement,heading,t,0,0,false,false);
                CHECK(pose.ribs==paused.ribs&&pose.look==paused.look);
                CHECK(pose.arms.left.lift==paused.arms.left.lift);
                CHECK(pose.arms.right.bend==paused.arms.right.bend);
                CHECK(std::abs(pose.pelvis)<.19f&&std::abs(pose.ribs)<.17f);
                CHECK(pose.shift.len()<.04f&&std::abs(pose.lean)<.25f);
                if(t>.22f&&t<1.f){
                    early=std::max(early,std::abs(pose.pelvis));
                    late=std::max(late,std::abs(pose.ribs));
                }
            }
            CHECK(events==1&&early>.035f&&late>.011f);
            const auto still=body.advance(h,weapon,movement,aim.angle(),2,1,tick,false,false);
            CHECK(!still.shift.len2()&&!still.armLag&&!still.lean&&!still.ribs);
        }
    }
}
