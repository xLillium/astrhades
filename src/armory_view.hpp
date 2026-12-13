#pragma once
#include "actors.hpp"
#include "interface.hpp"

namespace vow {
// A separate alcove in the same scene. The Armory uses the live skin, lights,
// weapons and attack curves without advancing the current descent.
struct ArmoryView {
    Id dial{},rim{},weaponLight{};
    float yawOffset=0,previousYaw=0,zoom=0,desiredZoom=0,lastX=0,elapsed=0,wide=0,poseTime=0;
    bool active=false,drag=false,playing=false;
    int arm=-1,cut=0;
    void build();
    void show(wi::scene::CameraComponent& camera,Actors& actors,const GameUI& ui,
              const Device& input,float dt);
};
}
