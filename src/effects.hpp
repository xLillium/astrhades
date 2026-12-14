#pragma once
#include "combat.hpp"
#include "fx.hpp"
#include "ensemble.hpp"
#include "particles.hpp"
#include "fragments.hpp"
#include "readability.hpp"

namespace vow {
struct Mote {
    P pos, velocity;
    float age,ttl,width,drag,gravity;
    fx::Ink tint;
    bool shard,smoke=false;
};
struct Pulse {
    Signal signal;
    float age,duration;
    float progress()const{return sat(age/duration);}
};
struct Effects {
    Dice dice,footDust{0x9acf98f1u};
    ImpactParticles particles;
    Fragments fragments;
    Signal pendingStep{};
    bool footfall=false;
    std::vector<Mote> motes;
    std::vector<Pulse> pulses;
    std::array<Id,9> lamps{};
    cast::MarksByActor marks{};
    clarity::Silhouette sight;
    int active=0;
    void build();
    void reset();
    void emit(const Signal& signal,bool reduced=false);
    void update(float dt,const Chamber& room);
    void groundContact(const P (&boots)[2],int realm,bool mild);
    void draw(const Battle& world,bool mild,bool photo,bool solo,bool floorSeals=true);
    void magic(const Battle& world,bool mild);
    void finishGuardian(const Battle& world,bool mild);
    void light(P pos,Hue h,float power,float radius);
};
}
