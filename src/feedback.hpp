#pragma once
#include "combat.hpp"

namespace vow {
// Response follows real time, including the few frames where impact freezes
// the pose. A crowd hit chooses the strongest pulse on each motor.
struct Feedback {
    struct Motor {
        float power=0,remaining=0,duration=1;
        float value()const{return power*smooth(remaining/duration);}
        void pulse(float strength,float time){
            if(strength>value())*this={strength,time,time};
        }
        void decay(float dt){remaining=std::max(0.f,remaining-dt);}
    };
    Motor low,high;
    V direction{};
    float age=1;
    void reset(){*this=Feedback{};}
    void advance(float dt){
        low.decay(dt);high.decay(dt);
        age=std::min(1.f,age+dt);
    }
    V motors(float intensity)const{return V{low.value(),high.value()}*sat(intensity);}
    V recoil()const{
        if(age>=.17f)return {};
        return direction*(std::cos(age*38)*std::exp(-21*age)*(1-smooth(age/.17f)));
    }
    void emit(const Signal& e){
        auto pulse=[&](float bass,float treble,float seconds,float distance=0.f){
            low.pulse(bass,seconds);
            high.pulse(treble,seconds*.64f);
            if(distance!=0&&e.dir.len2()>.01f&&std::abs(distance)>recoil().len()){
                direction=e.dir.unit()*distance;
                age=0;
            }
        };
        switch(e.type){
        case Cue::Impact:
            if(e.size>1)pulse(.75f,.63f,.143f,.125f);
            else pulse(.29f,.58f,.096f,.056f);
            break;
        case Cue::Wall:pulse(.76f,.58f,.173f,-.104f);break;
        case Cue::WardBreak:pulse(.63f,.88f,.164f,.105f);break;
        case Cue::Dash:pulse(.16f,.34f,.092f);break;
        case Cue::Foot:if(e.size>1)pulse(.23f,.09f,.074f);break;
        case Cue::Lance:pulse(.17f,.31f,.09f,-.045f);break;
        case Cue::LanceHit:pulse(.37f,.55f,.108f,.085f);break;
        case Cue::Evade:case Cue::Parry:pulse(.27f,.84f,.137f);break;
        case Cue::Hurt:pulse(.94f,.38f,.206f,.149f);break;
        case Cue::Invoke:pulse(.87f,.52f,.262f);break;
        case Cue::Revive:pulse(.67f,.64f,.274f);break;
        default:break;
        }
    }
};
}
