#include "../src/readability.hpp"

static void fightReadability(){
    using namespace clarity;
    CHECK(Silhouette{}.opacity({},.1f)==1); // photo and solo views
    for(float angle:{.34f,.78f,1.05f})for(float distance:{12.f,29.12f,46.f}){
        const auto axes=pitch(angle);
        const P legs={3,.38f,1},head={3.23f,2.1f,1.21f};
        const P eye=Y-axes.z*distance;
        const Silhouette sight{eye,axes.z,axes.y,legs,head};
        for(int i=0;i<=10;i++){
            P p=mix(legs,head,i*.1f);
            // The same screen pixel can belong to a shield in front of the
            // hero or a streak several metres behind the hero.
            for(float ratio:{.76f,1.f,1.23f}){
                const P onRay=eye+(p-eye)*ratio;
                CHECK(sight.cover(onRay)>.999f);
                CHECK(std::abs(sight.opacity(onRay,.21f)-.21f)<1.e-5f);
                CHECK(sight.cover(onRay+X*2.7f)==0.f);
            }
        }
        float weight=1;
        for(int i=0;i<90;i++){
            float next=sight.cover(head+X*(i*.024f));
            CHECK(next<=weight+.0001f&&next>=0&&weight-next<.13f);
            weight=next;
        }
        CHECK(weight==0);
    }
    // Number stacks, including SLAM and EVADE, must clear the full player
    // and stay on screen. Exercise centre, both edges and zoom extremes.
    for(float width:{1200.f,1600.f,2100.f})for(float x:{22.f,width*.5f,width-22.f})
    for(float radius:{42.f,91.f}){
        Labels stack(width,129,{x,390},{x,535},radius);
        for(int i=0;i<7;i++){
            V at{x,507};
            CHECK(stack.place(at,i%2?124.f:54.f,34,170,i%2?-1.f:1.f));
            const auto& box=stack.used[i];
            CHECK(at.x==box.x&&at.z==box.y);
            CHECK(box.x>=box.halfWidth&&box.x+box.halfWidth<=width);
            CHECK(!Labels::overlap(box,stack.player));
            for(int j=0;j<i;j++)CHECK(!Labels::overlap(box,stack.used[j]));
        }
        V off{x,135};
        CHECK(!stack.place(off,42,32,115,1));
    }
    Battle b=exercise();
    b.foes={};
    auto& boss=b.foes[0];
    boss.kind=Kind::Regent;boss.enter(State::Recover);
    b.hero.pos={.2f,-1.2f};
    CHECK(!b.obscured());
    boss.bound=true;CHECK(b.obscured());
    b.hero.pos={-.2f,-2.14f};CHECK(!b.obscured());
}
