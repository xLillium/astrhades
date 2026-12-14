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

    // Enter just either side of the wrap, cancel, and check that all
    // parts leave on the same arc. Freeze mid-cancel, then resume.
    for(Act next:{Act::Dash,Act::Cast})for(float sign:{-1.f,1.f})
    for(float rate:{30.f,60.f,120.f,240.f})for(float offset:{-.08f,.08f}){
        SpinExit exit;
        const float dt=1/rate;
        const float first=sign*(pi+offset);
        const float start=.74f;
        auto frame=[&](float a){
            return SpinExit::Angles{a,a+.47f*sign,a+.61f*sign,a+.4f*sign};
        };
        auto previous=frame(first-sign*28.f*dt);
        auto at=frame(first);
        exit.apply(previous,Act::Swing,start,dt,true,true);
        exit.apply(at,Act::Swing,start,dt,true,false);
        CHECK(exit.cancel(next));
        auto old=at;
        for(int t=0;t<int(rate*.24f);++t){
            SpinExit::Angles a{0,.17f,0,.03f};
            exit.apply(a,next,start,dt,false,false);
            SpinExit::Angles paused{0,.17f,0,.03f};
            exit.apply(paused,next,start,0,false,false);
            CHECK(std::abs(a.turn-paused.turn)<.00001f);
            CHECK(std::abs(a.feet-paused.feet)<.00001f);
            CHECK(std::abs(a.gaze-paused.gaze)<.00001f);
            if(t==0)CHECK(sign*wrapAngle(a.turn-old.turn)>0);
            CHECK(std::abs(wrapAngle(a.turn-old.turn))<41*dt);
            CHECK(std::abs(wrapAngle(a.hips-old.hips))<45*dt);
            CHECK(std::abs(wrapAngle(a.gaze-old.gaze))<45*dt);
            CHECK(std::abs(a.hips-a.turn)<.48f&&std::abs(a.gaze-a.turn)<.41f);
            old=a;
        }
        CHECK(old.turn==0&&old.feet==0&&!exit.cancel(next));
        exit.apply(old,Act::Swing,0,dt,true,false);
        exit.apply(old,next,0,dt,false,true);
        CHECK(!exit.cancel(next));
    }

    for(Arm weapon:{Arm::Dawnfire,Arm::Talons,Arm::Meridian}){
        // An interrupted reach transfers into the landing. Pausing mid-cut
        // and mid-recovery must not silently advance the shoulder response.
        for(int side:{0,1}){
            UpperBody body;
            steps::Mixer feet;
            Hero h;
            h.combo=side+1;h.act=Act::Swing;h.duration=.36f;h.time=.085f;
            auto start=body.advance(h,weapon,feet,0,0,0,tick,true,false);
            h.act=Act::Dash;h.time=0;
            auto hold=body.advance(h,weapon,feet,0,0,0,0,false,false);
            CHECK(hold.shoulder[side]==start.shoulder[side]);
            auto next=body.advance(h,weapon,feet,0,tick,0,tick,false,false);
            CHECK(next.shoulder[side]>0&&next.shoulder[side]<start.shoulder[side]);
            for(int i=0;i<70;++i){
                feet.compression=i==4?1.f:0.f;
                body.advance(h,weapon,feet,0,i*tick,0,tick,false,false);
                if(i==5)CHECK(body.clavicles.position.z>body.landing.position.x);
                if(i==11)CHECK(body.clavicles.position.z<body.landing.position.x);
            }
            CHECK(body.clavicles.position.len()<.0001f&&body.landing.position.len()<.0001f);
        }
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
