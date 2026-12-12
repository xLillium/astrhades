#pragma once
#include "arena.hpp"
#include <vector>

namespace vow {
// Combat runs independently from rendering. Times are seconds, positions are metres in XZ.
constexpr int waves=4;
constexpr float tickRate=120, tick=1.f/tickRate;
constexpr float dashTime=.16667f, dashRefill=1.08f, lanceRefill=2.85f;
constexpr float heroRadius=.39f;
constexpr int maxHealth=100;
constexpr int maxEnemies=12;
constexpr int maxBullets=96;

// Animation, trail and swept hit test share the same eased blade angle.
inline float cutProgress(int combo,float phase){
    return sat((phase-.085f)/(combo==3?.414f:.369f));
}
inline float cutAngle(int combo,float progress){
    return (combo==2?-1.f:1.f)*(.5f-smooth(progress))*(combo==3?tau:2.99f);
}

enum class Result{Active,Victory,Defeat};
enum class Kind{Hound,Seer,Titan,Regent};
enum class State{Arrival,Track,Windup,Rush,Recover,Flinch,Dead};
enum class Move{Bite,Hammer,Fan,Dash,Quake,Nova,Judgment};
enum class Act{Free,Swing,Cast,Dash};
enum class Cue{
    Spawn,Wave,Clear,Foot,Swipe,Impact,Vanquish,Dash,Evade,Lance,LanceHit,Warn,
    Pounce,Smash,Cast,Spark,Parry,Hurt,Fury,Win,Lose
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
    bool attack=false,attackPressed=false,dash=false,special=false;
};
struct Hero {
    V pos={0,-1.62f},velocity={},knock={},facing={0,1},dashDir={},seek={0,1};
    int hp=maxHealth;
    Act act=Act::Free;
    float time=0,duration=1, invuln=0,stagger=0;
    float dodge=2,dashLock=0,special=0;
    float comboTime=0,walk=0,hit=0;
    int combo=0,serial=0;
    bool struck=false,evaded=false;
    float attackBuffer=0,dashBuffer=0,specialBuffer=0;
    float progress()const{return sat(time/duration);}
};
struct Foe {
    Kind kind=Kind::Hound;
    State state=State::Dead;
    Move move=Move::Bite;
    V pos{}, facing={0,-1},dest{},origin{},vel{},knock{};
    float radius=.47f,time=0,duration=1,delay=0,walk=0,hit=0,flash=0;
    int hp=0,maxHp=0,id=0,lastHit=-1,cycles=0;
    float size=1;
    bool angry=false,connected=false;
    float progress()const{return sat(time/duration);}
    bool alive()const{return state!=State::Dead;}
    bool targetable()const{return alive() && (state!=State::Arrival||progress()>.57f);}
    bool boss()const{return kind==Kind::Regent;}
    void enter(State s,float t=1){state=s;duration=t;time=0;}
};
struct Bolt {
    V pos{},vel{};
    float life=0,age=0,radius=.18f;
    bool ally=false,solar=false;
    int power=0;
    uint32_t hits=0;
};
struct Mark {
    V pos{};
    float time=0,delay=1,radius=1;
    bool active=false;
};
float areaRadius(const Foe& e);
float laneWidth(const Foe& e);
const char* waveName(int wave);

struct Battle {
    Hero hero;
    std::array<Foe,maxEnemies> foes{};
    std::array<Bolt,maxBullets> bolts{};
    std::array<Mark,12> marks{};
    std::vector<Signal> events;
    Result result=Result::Active;
    int wave=1,kills=0,waveKills=0,waveCount=0,perfect=0,hits=0,damageTaken=0;
    float time=0,clock=0,rest=0,waveAge=0,freeze=0,ending=0,heal=0;
    float rage=0,trauma=0;
    bool enraged=false;
    Dice dice{16378};
    void start();
    void advance(const Input& input);
    Foe* boss();
    const Foe* nearest(V p)const;
    void startWave(int number);
    void spawn(Kind kind,V pos,float delay);
    void impact(Foe& e,int damage,V d,float force,bool heavy,bool bolt=false);
    bool hurt(int damage,V d,float force);
    void play(Cue type,V pos,V direction={0,1},int n=0,float size=1,Kind kind=Kind::Hound){
        events.push_back({type,pos,direction,n,size,kind});
    }
private:
    void act(const Input& input,float dt);
    void choose(Foe& e);
    void stepFoe(Foe& e,float dt);
    void release(Foe& e);
    void projectiles(float dt);
    void separate();
    void shoot(V from,V velocity,int damage,bool ally=false,bool solar=false);
    void mark(V p,float delay,float radius);
    void complete();
};
}
