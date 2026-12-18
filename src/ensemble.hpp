#pragma once
#include "geometry.hpp"
#include "combat.hpp"
#include <string_view>
#include <memory>

namespace vow::cast {
Id loadWeaponMesh(const char* file);

constexpr int Nema=9,Ione=10,count=11,maxJoints=128;
constexpr const char* names[count]={"hound","seer","titan","avar","harpy","ward",
                                   "reaper","bront","thessa","nema","ione"};
constexpr const char* moves[]={"Bite","Hammer","Fan","Dash","Quake","Nova",
                               "Judgment","Dive","Sweep","Hex","Surge","Orbit","Whirlpool"};
inline bool travelling(Move move){
    return move==Move::Bite||move==Move::Dash||move==Move::Dive;
}

struct Channel {
    P delta{};
    XMFLOAT4 rotation{0,0,0,1};
};
using StatePose=std::array<Channel,maxJoints>;
struct Take {
    std::string name;
    float seconds=1;
    unsigned stride=0,frames=0;
    std::vector<Channel> data;
    void blend(StatePose& pose,float phase,float weight)const;
};
struct Bone {
    std::string name;
    int parent=-1;
    P bind;
};
struct Socket {
    std::string name;
    int parent;
    P offset;
};
struct Limb {
    int upper=-1,lower=-1,hock=-1,foot=-1;
    std::vector<P> sole;
};
// Current rendered locations for effects and UI. These have no collision
// or AI role, and are refreshed after the contact and recoil solves.
struct Marks {
    P crown{},chest{},hands{};
    bool visible=false;
};
using MarksByActor=std::array<Marks,maxEnemies>;

struct Pose {
    std::array<Frame,maxJoints> world;
    float attack=0;
};
// Display-only history. Neither interrupted attacks nor dissolving figures
// need to hold a combat slot open or interfere with the next reinforcement.
struct Motion {
    StatePose last{},source{};
    Foe previous{};
    float start=0,span=0;
    float authored=0,fromAuthored=0;
    bool valid=false;
    void blend(StatePose& pose,const Foe& actor,size_t joints);
};
struct Rig {
    std::vector<Bone> bones;
    std::vector<Socket> sockets;
    std::vector<Take> clips;
    std::array<Limb,4> legs{};
    int legCount=0,type=-1;
    // The Titan plants his kiln as a third contact during the slam.
    int propJoint=-1;
    float propRadius=0;
    std::vector<P> propSurface;
    float crownOffset=0,height=0;
    int index(std::string_view name)const;
    const Take* clip(std::string_view name)const;
    Frame socket(const Pose& pose,std::string_view name)const;
    Marks marks(const Pose& pose,const Frame& base)const;
    void keyed(Pose& result,const Take& take,float phase)const;
    void preview(Pose& result,const Take* take,float t,float phase,V gaze={})const;
    void sample(Pose& result,const Foe& actor,Motion& motion,float death=-1)const;
};


// Short world-space ribbons follow contact points after the pose solve.
// Sample the animation clock so hit stop, frost and pause hold the tail.
struct Wake {
    struct Tap {P tip[2];float stamp;};
    std::array<Tap,28> path;
    int count=0;
    Kind kind{};
    Move move{};
    void draw(const Rig& rig,const Pose& pose,const Frame& base,const Foe& actor,bool gentle);
};

// Each role shares a single static mesh buffer and material. Duplicates
// need independent skinning outputs because they can be on different beats.
struct Company {
    struct Actor {
        Id mesh{},object{};
        std::vector<Id> joints;
        bool used=false,visible=true;
        int owner=-1;
        wi::graphics::GPUBuffer dormant;
        wi::scene::MeshComponent::BufferView pos,previous,normal,tangent;
        void enable(bool value);
    };
    struct Part {
        Rig rig;
        std::vector<Actor> pool;
    };
    struct Remnant {
        Motion motion;
        V origin{},offset{};
        float age=1,span=0;
    };
    std::array<Part,count> roles;
    std::array<Motion,maxEnemies> motions;
    std::array<Wake,maxEnemies> wakes{};
    std::array<Remnant,maxEnemies> remnants;
    void reset();
    void vanish(const Signal& cue,const Chamber& room);
    void advance(float dt);
    void drawFalls(bool mild);
    std::string error;
    int assembled=0;
    void start();
    bool collect();
    void drain();
    void draw(int role,int owner,const Pose& pose,const Frame& base,
              XMFLOAT4 shade={1,1,1,1},XMFLOAT4 rim={},float power=4);
    void finish();
    bool visible()const;
    bool available(int role)const{return roles[role].rig.type>=0;}
private:
    struct Incoming;
    std::shared_ptr<Incoming> incoming;
    wi::Timer loadTimer;
    Actor& add(int role,Id firstMesh=0);
    Actor& acquire(int role,int owner);
};

void accents(const Rig& rig,const Pose& pose,const Frame& base,float time,float wind,bool studio,bool gentle);
}
