static void groundedPursuit(){
    using namespace pursuit;
    for(float a:{-2.78f,-.41f,0.f,.44f,2.95f}){
        Inertia flow;
        V p{.4f,1.3f},heading=dir(a);
        flow.advance(p,1,0,tick);
        for(int i=0;i<120;++i){
            p+=heading*(4.6f*tick);
            flow.advance(p,1,9.7f,tick);
            auto lean=flow.load(heading);
            CHECK(std::abs(lean.x)<.0001f&&lean.len()<=.82001f);
            if(i==6)CHECK(lean.z>.35f&&flow.turn>flow.trail);
        }
        CHECK(flow.load(heading).len()<.001f);
        auto held=flow;
        flow.advance(p+V{2,2},1,0,0);
        CHECK((flow.drive-held.drive).len2()==0&&(flow.previous-p).len2()==0);
        for(int i=0;i<163;i++){
            flow.advance(p,1,0,tick);
            if(i==6)CHECK(flow.load(heading).z<-.35f&&flow.turn<flow.trail);
        }
        CHECK(flow.drift.len()<.0001f&&flow.trail<.0001f);
        flow.advance(p+V{0,.06f},1,13,tick);
        flow.advance(p+V{6,1},1,0,tick);
        CHECK(flow.load(heading).len2()==0&&flow.turn==0&&flow.trail==0);
    }
    // A dash through the body can flip aim nearly 180 degrees in one tick.
    // The pose turns at a bounded speed and re-aligns before the release.
    for(Kind kind:{Kind::Hound,Kind::Titan,Kind::Warden,Kind::Oracle,Kind::Harpy}){
        Foe foe;
        foe.kind=kind;
        for(float start:{-3.13f,-.89f,1.51f,3.01f})for(float sign:{-1.f,1.f}){
            foe.pivot={};
            foe.facing=dir(start);
            foe.pivot.advance(foe.facing,foe.turnLimit(),tick);
            float travel=0;
            foe.facing=dir(start+sign*(pi-.057f));
            int frames=foe.boss()?65:kind==Kind::Titan?82:48;
            for(int i=0;i<frames;++i){
                float old=foe.heading().angle();
                foe.pivot.advance(foe.facing,foe.turnLimit(),tick);
                float da=wrapAngle(foe.heading().angle()-old);
                CHECK(da*sign>=-.00001f&&std::abs(da)<=foe.turnLimit()*tick+.00001f);
                CHECK(std::abs(foe.pivot.look)<.78f);
                travel+=std::abs(da);
            }
            CHECK(std::abs(travel-(pi-.057f))<.002f);
            CHECK(dot(foe.facing,foe.heading())>.99999f);
        }
    }
    for(bool hound:{false,true})for(float scale:{1.f,1.17f,1.36f}){
        Contacts stride;
        V pos={-4,2};
        float speed=hound?3.89f:scale>1.3f?4.25f:1.96f;
        int contacts[4]{};
        for(int frame=0;frame<760;frame++){
            float angle=frame<246?0:frame<485?1.49f*(frame-246)*tick:3.56f;
            V facing=dir(angle);
            if(frame<605)pos+=facing.rot(frame<485?0:1.4f)*(speed*tick);
            const Contacts prev=stride;
            stride.advance(pos,facing,scale,hound,false,tick);
            int supported=0;
            for(int i=0;i<(hound?4:2);i++){
                auto boot=stride.local(i,scale,hound);
                auto& leg=stride.feet[i];
                auto& prior=prev.feet[i];
                CHECK(boot.o.y>0&&boot.o.y<=.31f&&(i&1?1:-1)*boot.o.x>.15f);
                CHECK((boot.o.flat()-Contacts::socket(i,hound)).len()<.50f);
                CHECK((pos+boot.o.flat().rot(angle)*scale-leg.anchor).len()<.0001f);
                if(leg.lift<1.e-6f){
                    supported++;
                    if(frame>58&&frame<241&&prior.lift<1.e-6f){
                        if((leg.anchor-prior.anchor).len()>.0001f)
                            std::printf("support drift %d %f frame %d leg %d u %f q %f lift %f last %f dz %f\n",hound,scale,frame,i,stride.u,stride.duration,leg.lift,prior.lift,(leg.anchor-prior.anchor).len());
                        CHECK((leg.anchor-prior.anchor).len()<.0001f);
                        ++contacts[i];
                    }
                }
            }
            CHECK(supported>=(hound?2:1));
        }
        for(int i=0;i<(hound?4:2);i++)CHECK(contacts[i]>=50);
        CHECK(stride.rise()<1.e-6f&&stride.weight<.001f);
        stride.advance({-7,1},{0,1},scale,hound,true,tick);
        CHECK(stride.rise()==0);
    }
    // Launch from different phases of the gait. A transition starts at
    // the outgoing pose, gathers the limbs, and lands without a stale step.
    for(bool hound:{true,false})for(int frame:{71,74,78,83,90,94}){
        Contacts stride;
        V pos{};
        for(int i=0;i<frame;i++){
            pos+=V{0,hound?3.89f:3.26f}*tick;
            stride.advance(pos,{0,1},1,hound,false,tick);
        }
        const int count=hound?4:2;
        float lift=stride.rise();
        for(int i=0;i<26;i++){
            const Contacts before=stride;
            pos+=V{.096f,-.044f};
            stride.advance(pos,dir(.013f*i),1,hound,true,tick);
            for(int j=0;j<count;j++){
                const auto a=before.local(j,1,hound),b=stride.local(j,1,hound);
                CHECK((a.o-b.o).len()<(i==0?.009f:.065f));
            }
            if(!i)CHECK(stride.rise()>=lift*.972f);
            CHECK(stride.rise()<=lift+.000001f);
            lift=stride.rise();
        }
        stride.advance(pos,dir(.351f),1,hound,false,tick);
        CHECK(stride.rise()==0&&stride.weight==0&&stride.release==0);
    }
    for(int i=0;i<16;++i){
        V d=dir(i*pi/8);
        Reaction spring;
        spring.strike(d,1,true);
        float highest=0,compress=0,bend=0;
        for(int frame=0;frame<120;frame++){
            spring.advance(tick);
            highest=std::max(highest,spring.lift);
            compress=std::max(compress,spring.compression);
            bend=std::max(bend,spring.bend.len());
            CHECK(spring.lift>=0&&spring.compression>=0);
            if(frame==3){
                V facing=dir(i*.97f);
                V lean=(yaw(facing.angle())*spring.body(facing)).y.flat();
                CHECK(dot(lean.unit(),d)>.99f&&spring.lag.len()<spring.bend.len());
            }
        }
        CHECK(highest>.18f&&highest<.21f&&compress>.05f&&compress<.11f);
        CHECK(bend>.14f&&bend<.34f&&spring.bend.len()<.0001f);
        CHECK(spring.lift==0&&spring.compression<.001f);
    }
    Battle b=exercise();
    b.spawn(Kind::Hound,{1,2},0);
    auto& hound=b.foes[1];
    hound.enter(State::Track);
    b.impact(hound,1,{1,0},5,true);
    CHECK(hound.reaction.vertical>0);
    step(b,1);
    CHECK(hound.reaction.lift==0); // frozen on the hit-stop frame
    step(b,15);
    CHECK(hound.reaction.lift>.03f&&hound.feet.rise()==0);
    float y=hound.reaction.lift;
    hound.frozen=.2f;
    step(b,15);
    CHECK(hound.reaction.lift==y);
    step(b,70);
    CHECK(hound.reaction.lift==0);
}
