#pragma once
#include "combat.hpp"
#include "geometry.hpp"
#include "hero.hpp"
#include "scarf.hpp"

namespace vow {
struct Kit {
    Id torso{},head{},waist{},upper{},lower{},leg{},shin{},boot{},hand{},pauldron{},weapon{},halo{};
    Id wing[2]{};
};
Id makeTalons();
Id makeMeridian();
void spearGlint(const Frame& world,P heel,P tip,float p,bool soft);
Id makeDawnfire();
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
struct BladeTrail {
    struct Sample {P tip;P center;float phase;};
    std::array<Sample,72> path{};
    wi::TrailRenderer veil,thread;
    int count=0,lastCut=0;
    Arm style=Arm::Dawnfire;
    void build();
    void sweep(const Hero& hero,Arm weapon,P center,P tip,bool mild);
};
struct Actors {
    HeroRig hero;
    Scarf scarf;
    BladeTrail trail,secondTrail;
    Kit hound,seer,titan,regent,bront,thessa,harpy,ward,reaper;
    Puppet avatar,monsters[maxEnemies];
    Id dawnfire{},talons{},meridian{},visor{},heroLight{},swordLight{},glow[maxEnemies]{};
    P bladeTip{},bladeBase{},otherTip{},boots[2]{};
    float supportGap=0;
    bool build();
    void draw(const Battle& world,float t,bool mild,bool photo,bool solo,bool guide=true);
    static float attachmentScale(Arm arm);
    static float collapse(const Battle& world){
        return world.result==Result::Defeat?smooth((world.ending-.045f)/.38f):0;
    }
    void drawHero(const Hero& h,Arm armament,float t,bool mild,float loss,bool display=false,bool photo=false,bool guide=true);
    void drawEnemy(Puppet& rig,const Foe& e,float t,bool mild,float death=-1);
};
}
