#pragma once
#include "locomotion.hpp"
#include "motion.hpp"

namespace vow::motion {
// Additive layer in character space. Angles are radians except for the
// authored arm channels, which are kept in the same units as ArmKey.
struct Posture {
    P shift{};
    V direction{0,1};
    float carry=0,run=0,alignment=0;
    float pelvis=0,ribs=0,lean=0,bank=0;
    float look=0,nod=0,tilt=0;
    float shoulder[2]{},reach[2]{};
    float armLag=0;
    Stance arms{};
    float open=0;
};

struct UpperBody {
    // The heavier trunk, loose elbow and gaze each filter their own
    // target. No render time or camera position enters these filters.
    struct Response {
        P position{},velocity{};
        P follow(P target,float rate,float dt,bool reset);
    };
    Response ribs,elbows,load,gaze,travel,stance,balance,settle;
    V velocity{};
    float recovery=0,still=0;
    float freeTime=0,amount=1,entry=1;
    Act action=Act::Free;
    Arm previous=Arm::Dawnfire;

    Posture advance(const Hero& h,Arm arm,const steps::Mixer& feet,float heading,
                    float time,float loss,float dt,bool reset,bool display,float midline=0);
};
}
