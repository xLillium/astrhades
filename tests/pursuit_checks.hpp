static void groundedPursuit(){
    using namespace pursuit;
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
