#pragma once

// Inspect actual rigid frames across every weapon and transition. No renderer
// dependency. The rig dimensions here are the measured lengths in the GLB.
static void armsInMotion(){
    using namespace motion;
    int samples=0;
    float worst=1,miss=0;
    for(Arm weapon:{Arm::Dawnfire,Arm::Talons,Arm::Meridian}){
        auto validate=[&](const Pose& p){
            float turn=p.stance.turn*pi/180;
            auto basis=yaw(turn);
            auto main=build(p.stance.right,0,turn,basis({.204f,1.3f,0}),.228831f,.248348f,weapon);
            auto other=build(p.stance.left,1,turn,basis({-.204f,1.3f,0}),.212649f,.253385f,weapon);
            connect(main,other,p.support);
            for(auto& c:{main,other}){
                const auto prop=c.grip();
                CHECK(std::abs(dot(prop.x,cross(prop.y,prop.z))-1)<.0001f);
                CHECK(std::abs(dot(c.hand.x,cross(c.hand.y,c.hand.z))-1)<.0001f);
                CHECK(dot(prop.z,c.hand.z)*(weapon==Arm::Talons?1:-1)>.85f);
                CHECK(dot(c.forearm.y,c.hand.y)>.866f);
                CHECK((prop.o-c.hand.o).len()<.104f);
                worst=std::min(worst,dot(c.forearm.y,c.hand.y));
            }
            auto a=main.grip(),b=other.grip();
            if(weapon==Arm::Meridian){
                CHECK(p.support==1);
                const P segment=b.o-a.o;
                float error=cross(segment,a.z).len();
                CHECK(error<.003f&&dot(segment,a.z)>.16f&&dot(a.z,b.z)>.999f);
                miss=std::max(miss,error);
            }
            ++samples;
            return a;
        };
        auto neutral=sample({},weapon,0,0,0,0,0);
        auto guard=validate(neutral);
        if(weapon==Arm::Dawnfire)CHECK(guard.z.x<-.5f&&guard.z.y>.38f&&guard.z.z>.36f);
        if(weapon==Arm::Talons){
            float t=neutral.stance.turn*pi/180;
            auto second=build(neutral.stance.left,1,t,yaw(t)({-.204f,1.3f,0}),.212649f,.253385f,weapon).grip();
            CHECK(guard.z.y<-.57f&&second.z.y<-.39f&&guard.z.x>.36f&&second.z.x<-.36f);
            CHECK(guard.o.y>second.o.y+.14f);
            // The finish crosses the arms with clearance between the gloves.
            Hero end;
            end.act=Act::Swing;end.combo=3;end.time=.93f;
            auto pose=sample(end,weapon,0,0,0,0,0);
            const auto upper=validate(pose);
            t=pose.stance.turn*pi/180;
            const auto lower=build(pose.stance.left,1,t,yaw(t)({-.204f,1.3f,0}),.212649f,.253385f,weapon).grip();
            CHECK(upper.o.x<lower.o.x&&upper.o.y>lower.o.y+.2f);
            CHECK(upper.z.x>.6f&&lower.z.x<-.6f);
            CHECK((upper.o-lower.o).len()>.238f);
        }
        // Aiming back through the model should turn it progressively. Exercise
        // both sides of the wrap, a frozen frame and the fastest combo variant.
        for(float hz:{30.f,60.f,90.f,120.f,144.f,240.f}){
            float dt=1/hz;
            for(float angle:{pi,-pi+.022f,-1.47f,.817f}){
                for(int act=0;act<6;act++){
                    Facing display;
                    Hero h;
                    if(act==1)h.act=Act::Cast;
                    if(act==2)h.act=Act::Dash;
                    if(act>=3){
                        h.act=Act::Swing;h.combo=act-2;
                        h.duration=aspect(weapon).timing[act-3]*.8f*.84f;
                    }
                    display.advance(h,dt,true);
                    h.facing=h.seek=dir(angle);
                    float deadline=h.act==Act::Swing?.194f*h.duration:h.act==Act::Cast?.064f:.164f;
                    float remain=std::abs(angle);
                    for(int i=0;i<2+int(deadline*hz);++i){
                        h.time=i*dt;
                        const float now=display.advance(h,dt,false);
                        const float next=std::abs(wrapAngle(now-angle));
                        CHECK(next<=remain+.0001f);
                        CHECK(display.advance(h,0,false)==now);
                        if(i==0&&act==0&&remain>1.31f)CHECK(next>.5f);
                        remain=next;
                    }
                    CHECK(remain<.0001f);
                }
            }
        }
        for(int action=0;action<6;action++){
            Hero h;
            if(action==1)h.act=Act::Dash;
            if(action==2)h.act=Act::Cast;
            if(action>=3){h.act=Act::Swing;h.combo=action-2;}
            for(int i=0;i<=120;++i){
                h.time=i/120.f;
                validate(sample(h,weapon,0,0,0,0,0));
                validate(sample(h,weapon,1,1,h.time,1,0));
                if(action<3||i%4)continue;
                // Cancel on different ticks throughout a cut. A frozen frame
                // immediately after the transition must preserve the pose.
                for(Act next:{Act::Dash,Act::Cast,Act::Free}){
                    Playback motion;
                    Frame old=validate(motion.advance(h,weapon,0,0,0,0,0,tick,true));
                    Hero interrupt;
                    interrupt.act=next;
                    interrupt.duration=next==Act::Dash?dashTime:.26f;
                    for(int j=0;j<=13;j++){
                        interrupt.time=j*tick;
                        auto evaluate=[&](float dt){
                            return validate(motion.advance(interrupt,weapon,0,0,0,0,0,dt,false));
                        };
                        Frame now=evaluate(tick),hold=evaluate(0);
                        if(j==0)CHECK((old.o-now.o).len()<.0001f&&dot(old.z,now.z)>.9999f);
                        CHECK((now.o-hold.o).len()<.0001f&&dot(now.z,hold.z)>.9999f);
                    }
                }
            }
        }
    }
    std::printf("Animation: %d samples, max wrist deflection %.2f degrees, max support error %.3f mm\n",
                samples,std::acos(worst)*180/pi,miss*1000);
}
