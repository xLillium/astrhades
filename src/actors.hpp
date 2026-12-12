#pragma once
#include "combat.hpp"
#include "geometry.hpp"

namespace vow {
struct Kit {
    Id torso{},head{},waist{},upper{},lower{},leg{},shin{},boot{},hand{},pauldron{},weapon{},halo{};
    Id wing[2]{};
};
Id makeTalons();
Id makeMeridian();
void spearGlint(const Frame& world,P heel,P tip,float p);
Kit makeKnight();
Kit makeHound();
Kit makeSeer();
Kit makeTitan(bool boss);
Kit makeWarden(Kit heavy);
Kit makeOracle();
Kit makeHarpy();
Kit makeWard();
Kit makeReaper();

struct Puppet {
    std::vector<Id> parts;
    unsigned cursor=0;
    XMFLOAT4 shade={1,1,1,1},rim={0,0,0,0};
    float rimPower=4;
    Frame base;
    void put(Id mesh,Frame f);
    void segment(Id mesh,P a,P b,P forward=Z);
    void finish();
};
struct Actors {
    Kit knight,hound,seer,titan,regent,bront,thessa,harpy,ward,reaper;
    Puppet avatar,monsters[maxEnemies];
    Id talons{},meridian{},heroLight{},swordLight{},glow[maxEnemies]{};
    P bladeTip{},bladeBase{};
    void build();
    void draw(const Battle& world,float t,bool mild);
    void drawHero(const Hero& h,Arm armament,float t,bool mild,float loss);
    void drawEnemy(Puppet& rig,const Foe& e,float t,bool mild,float death=-1);
};
}
