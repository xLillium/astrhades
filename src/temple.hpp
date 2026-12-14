#pragma once
#include "geometry.hpp"
#include "combat.hpp"

namespace vow {
namespace cast {struct Company;}
struct Hearth{P p;float scale;Id light;float energy;};
struct Temple{
    std::vector<Hearth> fires;
    std::vector<Id> lavaLights;
    Id gateLight{},sun{},reflection{};
    Id courts[7]{},haze[7]{},props[3]{},forge{},throne{};
    Id gate[2]{},doors[2]{},archLights[2]{},store{},shopLight{};
    Id urns[maxUrns]{},cover[maxPillars]{};
    Id dais[2]{},visitorLight{},visitorKey{};
    Id basin[2]{},crystal[3]{},plinth{},belfry{},cairns[2]{},tracery[7]{};
    Id siteLight[2]{};
    float coverHeight[maxPillars]={1,1,1,1};
    float obstacleClock=0,offerStart=-1;
    Id armillary[3]{},crown{},lotuses[24]{};
    Id firebowl[8]{},bronzeDecor{},falls{};
    int realm=-1,layout=-1;
    uint32_t roomKey=0;
    void build();
    void update(const Battle& world,float clock,cast::Company& company,bool solo,bool mild);
    void brazier(Shape& shape,P p,float scale);
    void interiors();
    void landmarks();
    void detail(const Battle& world,float t);
    void travelers();
    void haven(const Battle& world,float t,cast::Company& company,bool solo,bool mild);
    void scenery();
    void change(const Chamber& room);
    void accents(const Battle& world,float clock);
    void gateFX(const Battle& world,float clock);
};
}
