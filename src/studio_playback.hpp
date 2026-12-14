#pragma once
#include "bestiary.hpp"
#include <string>
#include <string_view>

// The review timeline is independent of the window, renderer and player profile.
// One frame is one fixed combat tick, including the ticks spent in hit stop.
namespace vow::studio {
constexpr int heroRole=-1, firstVisitor=9;
enum class Shelf { Motion, Actions, Skills, Source };
enum class ShotType {
    Clip,Idle,Walk,Run,Brake,Turn,Orbit,
    Swing,Combo,Dash,Dodge,DashStrike,Cast,Counter,Break,Hit,Fall,
    Call,Gift,
    Attack,Seal,Omen,Arrival,Chase,React,Slain,Freeze,Burn,Marks,Reinforce,Offer
};
struct SourceClip {std::string name;float seconds;int keys;};
struct Scene {
    Shelf shelf;
    std::string id,label,detail;
    ShotType type;
    int index=0;
    float seconds=2;
    bool alternate=false;
    int role=heroRole;
    bool hero()const{return role==heroRole;}
    bool visitor()const{return role>=firstVisitor;}
    bool source()const{return type==ShotType::Clip;}
    bool single()const{return source()||type==ShotType::Offer;}
    bool playsHero()const{return hero()||type==ShotType::Gift;}
    Gift gift()const{return type==ShotType::Gift?Gift(index):Gift::None;}
    Arm weapon(Arm selected)const{return rarity(gift())==GradeOfGift::Mastery?masteryArm(gift()):selected;}
    std::string group()const;
};
std::vector<Scene> library(int role,Arm arm,const std::vector<SourceClip>& clips={});

enum class Beat { Start, Motion, Release, Contact, Recovery, Power, Finish };
struct Marker {int frame;Beat beat;const char* text;};
// Per-performer travel for framing the whole take. This is measured once
// from real positions, so recoil and subsequent dashes cannot outrun the camera.
struct Travel {
    V lo{},hi{};
    float top=0;
    void include(V p,float radius,float height){
        auto x0=p.x-radius,x1=p.x+radius,z0=p.z-radius,z1=p.z+radius;
        lo={top?std::min(lo.x,x0):x0,top?std::min(lo.z,z0):z0};
        hi={top?std::max(hi.x,x1):x1,top?std::max(hi.z,z1):z1};
        top=std::max(top,height);
    }
};
struct Tape {
    Scene scene{};
    std::array<Travel,maxEnemies+1> travel{};
    Travel ensemble{};
    std::vector<Battle> frames;
    std::vector<Marker> marks;
    int last=1;
    float span()const{return tick*last;}
    const Battle& at(int n)const{return frames.empty()?empty:frames[std::clamp(n,0,last)];}
    int adjacent(int frame,int sign)const;
    void record(const Scene& choice,Arm arm);
    void mark(int n,Beat what,const char* text);
private:
    Battle empty;
    void annotate(int frame,const Battle& current,const Battle& prev);
};
struct Transport {
    // Loop endpoints are inclusive. Sub-frame time is kept between display refreshes.
    int frame=0,first=0,last=0;
    double remainder=0;
    bool running=true,loop=true;
    float speed=1;
    int direction=1;
    void reset(int end);
    bool update(double dt);
    void seek(int n);
    void play(int dir=1);
    void toggle();
};
}
