#pragma once
#include "combat.hpp"
#include "geometry.hpp"
#include "controls.hpp"

namespace vow {
struct View {
    P eye{},front={0,-.738f,.675f},up={0,.675f,.738f};
    V focus{},velocity{},jitter{};
    float aspect=1,scale=.24f,zoom=1,desired=1,exitZoom=0,margin=0;
    void reset(){focus=velocity=jitter={};desired=zoom=1;exitZoom=margin=0;}
    void update(wi::scene::CameraComponent& camera,const Battle& b,float aspectRatio,
                float dt,float shake,float wheel,bool reduced,bool overview,V response={});
    V project(P world)const;
    V aim(V cursor,V hero)const;
};
struct PhotoView {
    bool active=false;
    float angle=0,elevation=0,distance=0,desired=0;
    V shift{},last{};
    void show(wi::scene::CameraComponent& camera,const Battle& b,const Device& input,
              float aspect,float dt,int lens);
};
}
