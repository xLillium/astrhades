#pragma once
#include "combat.hpp"

namespace vow::steps {
struct Goal {
    V at{};                 // flat ankle centre in the actor's rest space
    float yaw=0,tilt=0,lift=0,knee=0;
};
constexpr Goal ready(int k){
    return {{k?-.233f:.274f,k?.245f:-.176f},k?.112f:.244f,0,0,k?-.361f:.666f};
}
struct Contact {
    V ground{};
    float yaw=0;
    bool planted=false;
    V offset{};
    float twist=0;
    bool released=false;
    Goal last{},from{},local{},takeoff{};
    P velocity{},carry{};
    Goal entry{};
    V entryLocal{};
    V contact{};
    float contactYaw=0;
    bool caught=false;
};
struct Mixer {
    float weight[8]{},speed=0,move=0,run=0,cycle=0;
    V travel{},brake{};
    float facing=0,lag=0,turn=0;
    // The leg that opens a pivot moves first. The other catches up on the
    // next beat, even if the pointer has already stopped.
    float pivot[2]{},rise[2]{},replant=0;
    float startYaw=0,arc=0,orbit=0;
    int stepping=-1;
    enum class Transition { Steady,Launch,Brake,Recoil };
    Transition transition=Transition::Steady;
    bool travelling=false,dashing=false;
    float elapsed=0,lastHit=0,touchdown=1,compression=0,frameTime=0;
    int first=0;
    int attackSerial=-1,brace=1;
    V landingShift{};
    float earlyRelease=0;
    Contact feet[2]{};
    float pivotOffset()const{
        return wrapAngle(pivot[0]+.5f*wrapAngle(pivot[1]-pivot[0])-facing);
    }
    void advance(const Hero& h,float heading,float dt,bool reset,bool display);
    Goal target(const Hero& h,int side,Goal guard,V sample,float height,float tilt,
                float warp,float size,bool lock);
    Goal drive(const Hero& h,int k,Goal stride,float rotation,float size,V hip);
};
}
