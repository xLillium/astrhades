#pragma once
#include "journey.hpp"
#include "steps.hpp"
#include "pursuit.hpp"
#include <vector>

namespace vow {
// Combat runs independently from rendering. Times are seconds, positions are metres in XZ.
constexpr int waves=lastChamber;
constexpr float tickRate=120, tick=1.f/tickRate, movementResponse=33.f;
constexpr float dashTime=.16667f, dashRefill=1.08f, lanceRefill=2.85f;
constexpr float heroRadius=.39f;
constexpr int maxHealth=100;
constexpr int maxEnemies=12;
constexpr int maxBullets=152;
constexpr float crossingTime=.73f, clearTime=.91f, introductionTime=2.63f;
constexpr float breakTime=.258f, guardianClear=1.19f, finalClear=1.47f;

// Both the rendered gait and the foley advance by resolved ground distance.
inline float runBlend(float speed){return smooth((speed-2.25f)/3.95f);}
inline float strideAngle(float distance,float speed,V local={0,1}){
    return tau*distance/(steps::length(runBlend(speed),local)*steps::reach(speed));
}
inline float cutProgress(int combo,float phase){
    return sat((phase-.085f)/(combo==3?.414f:.369f));
}
inline float cutAngle(int combo,float progress){
    return (combo==2?-1.f:1.f)*(.5f-smooth(progress))*(combo==3?tau:2.99f);
}
enum class Result{Active,Victory,Defeat};
enum class Phase{Fight,Clear,Gift,Exits,Crossing,Shop,Intro,Visit,Practice};
enum class State{Arrival,Track,Windup,Rush,Recover,Flinch,Dead};
enum class Move{Bite,Hammer,Fan,Dash,Quake,Nova,Judgment,Dive,Sweep,Hex,Surge,Orbit,Whirlpool};
enum class Act{Free,Swing,Cast,Dash};
enum class Shot{Enemy,Lance,Knife,Splinter,Counter,Dart,Crescent,Wheel,Guard,Comet};
enum class Cause{Blade,Lance,Power,Burn,Volt,Shadow,Orbit,Wall};
enum class Cue{
    Spawn,Wave,Clear,Foot,Swipe,Impact,Vanquish,Dash,Evade,Lance,LanceHit,Warn,
    Pounce,Smash,Cast,Spark,Parry,Hurt,Fury,Win,Lose,
    Arc,Blaze,Frost,Burst,Revive,Heal,Protect,WardBreak,Charge,Invoke,Flourish,
    Shard,Slice,Collect,Crush,Offer,Accept,Unseal,Travel,Chime,Apparition,Knives,Trade,
    Blink,Drop,Strike,FireTick,Shower,Awaken,Sliver,Portent,Breaker,Reprisal,Vortex,Blossom,Wall
};
struct Signal {
    Cue type;
    V pos;
    V dir={0,1};
    int value=0;
    float size=1;
    Kind kind=Kind::Hound;
};
struct Input {
    V move{},aim{};
    bool attack=false,attackPressed=false,dash=false,special=false,invoke=false;
};
struct Hero {
    static constexpr float comboWindow=.53f,impactTime=.34f;
    V pos={0,-1.62f},velocity={},knock={},facing={0,1},dashDir={},seek={0,1};
    int hp=maxHealth;
    Act act=Act::Free;
    float time=0,duration=1,invuln=0,stagger=0;
    float dodge=2,dashLock=0,special=0;
    float comboTime=0,walk=0,hit=0;
    V groundSpeed{},impact{};
    float stationary=1;
    bool leftLead=false,braking=false;
    float gaitCycle()const{return frac(walk/tau+(leftLead?.5f:0.f));}
    int combo=0,serial=0;
    bool struck=false,evaded=false;
    float attackBuffer=0,dashBuffer=0,specialBuffer=0,invocationBuffer=0;
    float dashStrike=0,phantom=0,precision=0;
    bool riposte=false,flourish=false,counter=false;
    V dashFrom{},dashTo{},dashExit{};
    float progress()const{return sat(time/duration);}
};
struct Foe {
    Kind kind=Kind::Hound;
    State state=State::Dead;
    Move move=Move::Bite;
    V pos{}, facing={0,-1},dest{},origin{},vel{},knock{};
    float radius=.47f,time=0,duration=1,delay=0,walk=0,flash=0;
    float animClock=0;
    pursuit::Pivot pivot;
    pursuit::Inertia inertia;
    pursuit::Reaction reaction;
    pursuit::Contacts feet;
    int hp=0,maxHp=0,id=0,lastHit=-1,cycles=0;
    float size=1;
    bool angry=false,connected=false,elite=false,bound=false;
    float burn=0,scorchTimer=0,chill=0,frozen=0,orbitLock=0,pyreLock=0,flight=0;
    int armor=0,armorMax=0,brands=0;
    float progress()const{return sat(time/duration);}
    bool alive()const{return state!=State::Dead;}
    bool targetable()const{return alive() && !bound && (state!=State::Arrival||progress()>.57f);}
    bool boss()const{return isGuardian(kind);}
    V heading()const{return pivot.started?dir(pivot.angle):facing;}
    float turnLimit()const{return boss()?10.43f:kind==Kind::Titan?11.2f:15.68f;}
    void enter(State s,float t=1){state=s;duration=t;time=0;}
};
struct Bolt {
    V pos{},vel{};
    float life=0,age=0,radius=.18f;
    bool ally=false,solar=false,returning=false,fractured=false,star=false;
    int power=0;
    uint32_t hits=0;
    Shot shot=Shot::Enemy;
    Kind owner=Kind::Seer;
};
struct Mark {
    V pos{};
    float time=0,delay=1,radius=1;
    bool active=false;
    Kind owner=Kind::Ward;
    int damage=16;
};
struct Trail { V a{},b{};float life=0; };
struct Shade { V pos{},aim{};int combo=0;float delay=0;int damage=0; };
struct Meteor {V pos{};float delay=0;};
struct WaveRing { V pos{};float t=0;bool live=false,connected=false;Kind kind=Kind::Oracle; };
struct Pot {V pos{};bool whole=false;int coins=0;};
float areaRadius(const Foe& e);
float laneWidth(const Foe& e);
float nearestOn(V p,V a,V b);
inline float ringRadius(const WaveRing& r){return .91f+r.t*5.48f;}
constexpr int shopPrice[]={22,36,55};

// The same clipped segment drives damage, telegraphs and the test player's response.
struct Span {
    V a{},b{};
    float radius=0;
    float distance(V point)const{return nearestOn(point,a,b)-radius;}
};
enum class Hazard {None,Fault,Surge,Eclipse};
struct Omen {
    Hazard type=Hazard::None;
    V pivot{},axis{1,0};
    float age=0,tell=0,duration=0;
    int lanes=1;
    std::array<bool,3> touching{};
    // The second tide enters from the side shortly after the front wave.
    float localAge(int lane)const{return age-(type==Hazard::Surge&&lane==1?.88f:0.f);}
    float phase(float prediction=0,int lane=0)const{return sat((localAge(lane)+prediction-tell)/duration);}
    bool live()const{return type!=Hazard::None;}
};

struct Battle {
    Hero hero;
    std::array<Foe,maxEnemies> foes{};
    std::array<Bolt,maxBullets> bolts{};
    std::array<Mark,20> marks{};
    std::array<Trail,6> fires{};
    std::array<Shade,4> shadows{};
    std::array<WaveRing,5> rings{};
    std::array<Meteor,5> meteors{};
    std::array<Pot,maxUrns> pots{};
    std::vector<Signal> events;
    Result result=Result::Active;
    Phase phase=Phase::Fight;
    int wave=1,kills=0,waveKills=0,waveCount=0,perfect=0,hits=0,damageTaken=0;
    float time=0,clock=0,rest=0,waveAge=0,freeze=0,ending=0,heal=0;
    float rage=0,trauma=0;
    bool enraged=false;
    Dice dice{16378};
    uint32_t seed=1;
    Chamber room;
    std::array<Chamber,2> routes{};
    Grimoire book;
    House invocation=House::Sun;
    Arm arm=Arm::Dawnfire;
    Draft offers{};
    Source source=Source::First;
    int heat=0,gold=0,bonusLife=0,forges=0,coinsEarned=0,bladeHits=0;
    int bonusDraw=1,redraws=0,rareSlots=0,shopMask=0,journeyMask=0;
    int crossing=-1,walkingTo=-1,serial=0,phaseSerial=0;
    Kind cause=Kind::Hound;
    bool reborn=false,guarded=false,flung=false;
    float phaseTime=0,charge=0,orbit=0,knifeClock=0,winterClock=0,nextBolt=0;
    int boltsLeft=0;
    float shoalClock=0,starfire=0;
    int damageDealt=0,invocations=0,urnsBroken=0;
    int feats=0,featProgress=0;
    bool featLost=false;
    bool featMet()const{
        auto& job=contract(room.type);
        return job.feat&&!featLost&&featProgress>=job.target;
    }
    Omen omen;
    float nextOmen=0,wardTimer=0;
    int omens=0,spawnsLeft=0;
    bool rematch()const{return room.boss()&&heat>room.realm();}
    Span danger(float prediction=0,int lane=0)const;
    void conjure(Hazard type,V origin,V along);
    int reserves=0;
    float hazard=4.2f;
    int remaining()const{return waveCount-waveKills+reserves;}
    // Guardians always spawn in the first slot. Keep the death pose and its clock
    // separate from the living enemy list, so no attacks can fire during the finish.
    float finale()const{
        if(!room.boss()||foes[0].alive()||!foes[0].boss())return -1;
        return phase==Phase::Clear?phaseTime:result==Result::Victory?ending:-1.f;
    }
    float clearDelay()const{return room.boss()?guardianClear:clearTime;}
    int sentinels()const;
    void reinforce();
    void seal(Foe& e);
    V travelStart{};
    void start(uint32_t key=37031,House call=House::Sun,int difficulty=0,bool offer=false,Arm equipped=Arm::Dawnfire);
    void practice(Arm equipped);
    void advance(const Input& input);
    Foe* boss();
    bool obscured()const;
    const Foe* nearest(V p)const;
    void startWave(int number,int side=0);
    void spawn(Kind kind,V pos,float delay,bool elite=false);
    void impact(Foe& e,int damage,V d,float force,bool heavy,bool bolt=false);
    bool hurt(int damage,V d,float force,Kind culprit=Kind::Hound);
    void play(Cue type,V pos,V direction={0,1},int n=0,float size=1,Kind kind=Kind::Hound){
        events.push_back({type,pos,direction,n,size,kind});
    }
    bool has(Gift g)const{return book.has(g);}
    int capacity()const{return maxHealth+bonusLife+(has(Gift::Heart)?40:0);}
    float reach(int combo)const{return aspect(arm).reach[std::clamp(combo,1,3)-1];}
    int passiveDamage()const{return forges*12+(has(Gift::Toll)?4*std::min(10,gold/20):0);}
    V fish(int i)const{return hero.pos+dir(orbit*.59f+pi*i)*1.24f;}
    int dashes()const{return has(Gift::HighWind)?3:2;}
    float dashCooldown()const{return has(Gift::HighWind)?dashRefill*.8f:dashRefill;}
    float castCooldown()const{return has(Gift::Flare)?1.7f:lanceRefill;}
    int satellites()const{return (has(Gift::Bramble)?2:0)+(has(Gift::Afterdark)?3:0);}
    V thorn(int i)const{return hero.pos+dir(orbit+tau*i/std::max(1,satellites()))*1.83f;}
    bool offerOpen()const{return phase==Phase::Gift||phase==Phase::Shop;}
    int redrawPrice()const{return bonusDraw>0?0:16;}
    bool canBuy(int i)const;
    int nearbyTarget()const;
    std::array<Gift,2> previews()const;
    int wardsLeft()const;
    bool reroll();
    bool take(int slot);
    bool buy(int slot);
    void leaveShop();
    bool request(int target);
    void skipIntro();
    void change(Phase next);
    void openDraft(Source type);
    void grant(Gift g);
    void addCharge(float amount);
    void restore(int amount,bool announce=true);
    void powers(float dt);
    void call();
    void inflict(Foe& e,int damage,V d,float force,Cause origin,bool heavy=false);
    void shoot(V from,V velocity,int damage,bool ally=false,bool solar=false,
               Shot type=Shot::Lance,Kind owner=Kind::Seer);
private:
    void act(const Input& input,float dt);
    void choose(Foe& e);
    void stepFoe(Foe& e,float dt);
    bool push(Foe& e,float dt);
    void release(Foe& e);
    void projectiles(float dt);
    void separate();
    void mark(V p,float delay,float radius,Kind owner=Kind::Ward,int damage=16);
    void complete();
    void cross();
    Draft draw(Draft avoid)const;
    void hazards(float dt);
    void collect(V p,int amount);
    void shatterUrns(V p,float radius);
    void frost(Foe& e,float time,bool lock);
    void chain(V pos,int from,int jumps,int damage,float reach);
    void blast(V pos,float range,int damage,House theme);
    void dashStart();
    void dashEnd();
    void onSword(Foe& e,bool first,bool heavy);
    void mastery(bool heavy);
    void brand(Foe& e,int count);
    void lanceHit(Bolt& b,Foe& e);
    void clearBolts(V center,float radius);
    void scatter(V center,V dir,int n,float spread,int damage,Shot type);
};
}
