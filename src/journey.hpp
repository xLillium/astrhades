#pragma once
#include "arena.hpp"
#include <cstddef>

namespace vow {

constexpr int realmCount=3, chambersPerRealm=4, lastChamber=realmCount*chambersPerRealm;
constexpr int patronCount=6, maxPillars=4, maxUrns=6;
enum class Arm {Dawnfire,Talons,Meridian};
struct Aspect {
    const char* name;
    const char* title;
    const char* effect;
    uint32_t color;
    float timing[3];
    int damage[3];
    float reach[3];
};
const Aspect& aspect(Arm arm);
enum class Kind { Hound,Seer,Titan,Regent,Harpy,Ward,Reaper,Warden,Oracle };
inline bool isGuardian(Kind k){return k==Kind::Warden||k==Kind::Oracle||k==Kind::Regent;}
const char* foeName(Kind k);
const char* guardianName(int realm);
const char* realmName(int realm);
uint32_t branchSeed(uint32_t seed,int chamber,int stream,int route=0);

// Each domain has four common powers, a rare one and one bond with a second domain.
enum class House { Flame, Rime, Storm, Grove, Dusk, Sun, None };
struct Patron {
    const char* name;
    const char* domain;
    uint32_t color;
    const char* invocation;
    const char* effect;
    int clearToUnlock;
};
const Patron& patron(House h);
enum class Gift {
    Brand, Scorch, Pyre, Starburst, Wildfire,
    ColdEdge, IceStep, Shatter, Frostguard, Winter,
    Conduit, VoltStep, HighWind, Static, Thunderhead,
    Heart, Harvest, Briars, Bramble, Phoenix,
    Echo, ShadeStep, Knives, Execution, Phantom,
    Trident, Return, Tempo, Zeal, Flare,
    Flashfire, Avalanche, TwinStars, BloodRose, Afterdark, Corona,
    TideKnot, Shoal, Toll, Crescent, Meteor, Bellows,
    Sunwheel, Lionheart, Silk, Bloom, Comet, Gravity,
    None
};
constexpr int giftCount=int(Gift::None),poolCount=int(Gift::TideKnot);
enum class GradeOfGift { Common, Rare, Bond, Keepsake, Mastery };
inline Arm masteryArm(Gift g){return Arm((int(g)-int(Gift::Sunwheel))/2);}
struct Blessing {
    const char* name;
    const char* focus;
    const char* description;
    House house;
    House partner=House::None;
};
const Blessing& giftInfo(Gift g);
constexpr int perHouse=8;
std::array<Gift,perHouse> catalog(House house);
GradeOfGift rarity(Gift g);
struct Grimoire {
    uint64_t mask=0;
    std::array<Gift,giftCount> list{};
    int count=0;
    bool has(Gift g)const{return unsigned(g)<giftCount && (mask & (1ull<<unsigned(g)));}
    int affinity(House h)const;
    bool add(Gift g);
};
enum class Source { First, Chamber, Merchant, Haven };
using Draft=std::array<Gift,3>;
Draft deal(uint32_t seed,int depth,int redraw,Source source,const Grimoire& book,int rareSlots,
           Draft avoid={Gift::None,Gift::None,Gift::None});
Draft guardianDraft(uint32_t seed,int depth,int redraw,const Grimoire& book,Arm arm,Draft avoid);

enum class RoomType { Entry, Sanctuary, Hoard, Crucible, Rift, Champion, Spring, Guardian, Haven };
struct Contract {
    const char* name;
    const char* prize;
    uint32_t color;
    int rareSlots;
    const char* feat=nullptr;
    int target=0;
    float deadline=0;
};
const Contract& contract(RoomType t);
struct Floor {
    float x,z,cut;
    V clamp(V p,float r)const;
    std::array<V,8> rim(float out=0)const;
};
struct Column {V pos;float radius;};
struct Chamber {
    int depth=1,route=0,layout=0;
    RoomType type=RoomType::Entry;
    uint32_t seed=1;
    Floor floor{halfWidth,halfDepth,cut};
    std::array<Column,maxPillars> columns{};
    std::array<V,maxUrns> urns{};
    int columnCount=0,urnCount=0;
    int realm()const{return (depth-1)/chambersPerRealm;}
    int step()const{return (depth-1)%chambersPerRealm;}
    bool boss()const{return type==RoomType::Guardian;}
    bool haven()const{return type==RoomType::Haven;}
    V host()const{return {0,2.38f};}
    const char* traveler()const{return realm()==1?"Nema":"Ione";}
    bool market()const{return step()==2;}
    int exits()const{return depth==lastChamber?0:market()?1:2;}
    V arrival()const{return {0,depth==1?-1.62f:-floor.z*.58f};}
    V gate(int i)const{return {exits()==1?0.f:(i?1.f:-1.f)*std::min(4.32f,(floor.x-floor.cut)*.72f),floor.z-.53f};}
    V well()const{return {4.51f,floor.z-1.79f};}
    V goal(int target)const{return target==3?host():target==2?well():gate(target);}
    V resolve(V p,float radius,bool ghost=false)const;
    V steer(V pos,V target,float radius)const;
    bool pool(int i)const{return !haven()&&(layout==2||(layout==5&&i!=2));}
    bool clearLine(V a,V b,float radius=.1f,bool airborne=false)const;
    const char* name()const;
};
const Floor& layoutFloor(int layout);
Chamber chamberFor(uint32_t seed,int depth,int route=0);
struct SpawnSite {Kind kind=Kind::Hound;V pos{};float delay=0;bool elite=false;};
struct Pack {
    std::array<SpawnSite,12> sites{};
    int count=0;
};
Pack packFor(const Chamber& room,int heat=0);
const char* difficultyName(int heat);
constexpr int maxHeat=3;
constexpr int maxCoin=9999;
}
