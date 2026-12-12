#pragma once
#include "combat.hpp"
#include "geometry.hpp"

namespace vow {
struct View {
    P eye{},front={0,-.738f,.675f},up={0,.675f,.738f};
    V focus{},stable{};
    float aspect=1,scale=.24f,zoom=1,desired=1,exitZoom=0;
    void reset(){focus={};desired=zoom=1;exitZoom=0;}
    void update(wi::scene::CameraComponent& camera,const Battle& b,float aspectRatio,
                float dt,float shake,float wheel,bool reduced,bool overview);
    V project(P world)const;
    V aim(V cursor,V hero)const;
};
}
