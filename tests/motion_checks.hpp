#pragma once

// Inspect actual rigid frames across every weapon and transition. No renderer
// dependency. The rig dimensions here are the measured lengths in the GLB.
static void armsInMotion(){
    using namespace motion;
    int samples=0;
    float worst=1,miss=0,closest=1;
    constexpr float scale=talon::size/1.285f;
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
            if(weapon==Arm::Talons){
                // In the crossed pose each rosebud passes the opposite glove.
                // Check both, including when a cast or a dash starts mid-pose.
                const P r=a(talon::bud*scale),l=b(talon::bud*scale);
                const float gap=std::min((r-b.o).len(),(l-a.o).len());
                CHECK((a.o-b.o).len()>.20f);
                CHECK((r-l).len()>.13f);
                CHECK(gap>.14f);
                closest=std::min(closest,gap);
            }
            if(weapon==Arm::Meridian){
                CHECK(p.support==1);
                const P segment=b.o-a.o;
                float error=cross(segment,a.z).len();
                CHECK(error<.003f&&dot(segment,a.z)>.16f&&dot(a.z,b.z)>.999f);
                miss=std::max(miss,error);
            }
            ++samples;
            return std::array<Frame,2>{a,b};
        };
        // The combat carry varies with direction even as the legs share a
        // phase. Check continuous blends, including directly over the back.
        for(int slice=0;slice<32;slice++)for(float speed:{.41f,1.96f,4.2f,6.75f}){
            const V travel=dir(slice*tau/32);
            const float run=runBlend(speed);
            for(int i=0;i<36;i++){
                const float t=i/36.f;
                validate(sample({},weapon,steps::reach(speed),run,t,std::sin(t*tau),0,travel));
            }
        }
        // All the way around the hero the look direction is independent
        // from the burst, including a retreat through the +/-pi seam.
        for(int slice=0;slice<32;slice++)for(float heading:{.14f,pi-.01f}){
            Hero h;
            h.facing=h.seek=dir(heading);
            Facing look;
            look.advance(h,0,true);
            h.dashDir=h.facing=h.seek.rot(tau*slice/32);
            h.act=Act::Dash;
            for(int key=0;key<=48;key++){
                h.time=key/48.f;
                const auto angle=look.advance(h,dashTime/48,false);
                CHECK(dot(dir(angle),h.seek)>.999f);
                validate(sample(h,weapon,.36f,.81f,h.time,1,0));
            }
        }
        auto neutral=sample({},weapon,0,0,0,0,0);
        auto [guard,second]=validate(neutral);
        if(weapon==Arm::Dawnfire)CHECK(guard.z.x<-.5f&&guard.z.y>.38f&&guard.z.z>.36f);
        if(weapon==Arm::Talons){
            CHECK(guard.z.y<-.57f&&second.z.y<-.39f&&guard.z.x>.36f&&second.z.x<-.36f);
            CHECK(guard.o.y>second.o.y+.14f);
            CHECK((talon::lip(1)-talon::tip).len()<.00001f);
            // These are character-space tests. Turning the camera must never
            // trade the forward luminous rim for a broad, flat face.
            for(int i=0;i<120;i++){
                const float cycle=i/120.f,breath=std::sin(cycle*tau);
                auto [a,b]=validate(sample({},weapon,0,0,cycle,breath,0));
                P r=a(talon::tip*scale),l=b(talon::tip*scale);
                CHECK(-a.x.z>.88f&&-b.x.z>.88f);
                CHECK(r.z>a.o.z+.14f&&l.z>b.o.z+.14f);
                CHECK(l.z-r.z>.19f);
                auto run=validate(sample({},weapon,1,1,cycle,breath,0));
                for(auto& side:run)CHECK(-side.x.z>.8f);
            }
            // The finish crosses the arms with clearance between the gloves.
            Hero end;
            end.act=Act::Swing;end.combo=3;end.time=.93f;
            auto pose=sample(end,weapon,0,0,0,0,0);
            const auto [upper,lower]=validate(pose);
            CHECK(upper.o.x<lower.o.x&&upper.o.y>lower.o.y+.2f);
            CHECK(upper.z.x>.6f&&lower.z.x<-.6f);
            CHECK((upper.o-lower.o).len()>.238f);
            CHECK(-upper.x.z>.83f&&-lower.x.z>.83f);
            // Exercise the transition that only occurs with a moving lower
            // body. At rest both arms return to their original heights.
            for(int i=0;i<12;i++)for(auto action:{Act::Free,Act::Cast,Act::Dash,Act::Swing}){
                Playback blend;
                const float phase=i/12.f;
                end.time=.87f;
                blend.advance(end,weapon,1,1,phase,0,0,tick,true);
                Hero h;
                h.act=action;h.combo=action==Act::Swing?1:3;
                h.duration=action==Act::Dash?dashTime:action==Act::Swing?.19f:.26f;
                for(int j=0;j<=60;j++){
                    h.time=j/240.f;
                    if(action!=Act::Free&&h.time>=h.duration)break;
                    h.comboTime=Hero::comboWindow-h.time;
                    validate(blend.advance(h,weapon,1,1,phase+h.time,0,0,1.f/240,false));
                }
                if(action==Act::Dash||action==Act::Cast){
                    h.act=Act::Free;h.comboTime=Hero::comboWindow;
                    for(int j=0;j<=16;j++)validate(blend.advance(h,weapon,0,0,0,0,0,tick,false));
                    const auto ready=validate(blend.value);
                    CHECK((ready[0].o-guard.o).len()<.0001f&&(ready[1].o-second.o).len()<.0001f);
                }
            }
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
                    auto old=validate(motion.advance(h,weapon,0,0,0,0,0,tick,true));
                    Hero interrupt;
                    interrupt.act=next;
                    interrupt.duration=next==Act::Dash?dashTime:.26f;
                    for(int j=0;j<=13;j++){
                        interrupt.time=j*tick;
                        auto evaluate=[&](float dt){
                            return validate(motion.advance(interrupt,weapon,0,0,0,0,0,dt,false));
                        };
                        auto now=evaluate(tick),hold=evaluate(0);
                        for(int k=0;k<2;k++){
                            auto same=[](Frame a,Frame b){
                                return (a.o-b.o).len()<.0001f&&dot(a.z,b.z)>.9999f&&dot(a.x,b.x)>.9999f;
                            };
                            if(j==0)CHECK(same(old[k],now[k]));
                            CHECK(same(now[k],hold[k]));
                        }
                    }
                }
            }
        }
    }
    std::printf("Animation: %d samples, max wrist deflection %.2f degrees, max support error %.3f mm\n",
                samples,std::acos(worst)*180/pi,miss*1000);
    std::printf("Rose Talons: closest opposite glove and jewel centres %.1f mm\n",closest*1000);
}
