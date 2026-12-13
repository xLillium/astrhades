#pragma once
#include "combat.hpp"

namespace vow::motion {
inline constexpr float returnTime=.226f;
// Degrees about anatomical axes. Positive bank opens either elbow, so the same
// timing data can drive a cut on either side without reflecting a joint matrix.
struct ArmKey {
    float azimuth,bank,lift,bend,twist,tilt,cant;
    ArmKey operator+(ArmKey b)const;
    ArmKey operator-(ArmKey b)const;
    ArmKey operator*(float s)const;
};
struct Stance {
    float turn;
    ArmKey right,left;
    Stance operator+(const Stance& b)const;
    Stance operator-(const Stance& b)const;
    Stance operator*(float s)const;
};
struct Pose {
    Stance stance;
    float support=0,open=0;
};
struct Reaction {
    V torso{},gaze{};
    float load=0;
};
Reaction react(const Hero& h,float heading);
struct Facing {
    float angle=0;
    float advance(const Hero& h,float dt,bool reset);
};
struct Playback {
    Pose value{},offset{};
    Stance previous{};
    bool skipReturn=false;
    float elapsed=0,interval=0;
    float targetTurn=0; // authored angle before the transition offset, in degrees
    Act act=Act::Free;
    Arm arm=Arm::Dawnfire;
    int combo=0;
    Pose advance(const Hero& h,Arm weapon,float moving,float run,float cycle,float breath,
                 float loss,float dt,bool reset,V direction={0,1});
};
struct Chain {
    Frame upper,forearm,hand;
    Frame socket;
    Frame grip()const{return hand*socket;}
};
Pose sample(const Hero& h,Arm weapon,float moving,float run,float cycle,float breath,float loss,V direction={0,1});
Chain build(ArmKey key,int side,float heading,P shoulder,float humerus,float radius,Arm weapon);
void connect(Chain& main,Chain& guide,float strength);
}
