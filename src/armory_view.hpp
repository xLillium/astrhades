#pragma once
#include "actors.hpp"
#include "interface.hpp"

namespace vow {
// A separate alcove in the same scene. The Armory uses the live skin, lights,
// weapons and attack curves without advancing the current descent.
struct ArmoryView {
    Id dial{},rim{},weaponLight{},bowl[2]{},seals[5]{};
    int illuminated=-1;
    float yawOffset=0,previousYaw=0,zoom=0,desiredZoom=0,lastX=0,elapsed=0,wide=0,poseTime=0;
    bool active=false,drag=false,playing=false;
    int arm=-1,cut=0;
    void build();
    void lighting(Hue color,float t,bool still);
    int page=-1;
    unsigned request=0;
    void exhibit(wi::scene::CameraComponent& camera,Actors& actors,GameUI& ui,
                 const Device& input,float dt);
    void show(wi::scene::CameraComponent& camera,Actors& actors,const GameUI& ui,
              const Device& input,float dt);
};
}
