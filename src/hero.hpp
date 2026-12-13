#pragma once
#include "combat.hpp"
#include "geometry.hpp"
#include "motion.hpp"

namespace vow {

// The combat clock owns the pose. World space attachments are evaluated from the
// very same local transforms that Wicked consumes in the skinning pass.
struct HeroPose {
    Frame base{},primary{},secondary{};
    P collar{};
    Frame head{};
    float turn=0;
    P soles[2]{};
};
struct RigMetrics {
    float alignment=1,clearance=100,supportGap=0,soleHeight=100;
    int samples=0;
};
class HeroRig {
    static constexpr int count=66;
    struct Joint {
        P position{};
        XMFLOAT4 rotation{0,0,0,1};
    };
    using Pose=std::array<Joint,count>;
    struct Clip {
        std::vector<Pose> keys;
        void sample(Pose& dst,float phase,float weight)const;
    };
    struct ArmChain {int upper,lower,wrist;};
    struct SoleVertex {
        P local[4];
        float weight[4];
        unsigned bone[4];
    };
    std::vector<SoleVertex> soles[2];
    float floorHeight[2]{};
    Id root{},model{};
    std::array<Id,count> bones{};
    std::array<int,count> parents{};
    std::array<Frame,count> rest{},world{};
    Pose bind;
    Clip idle,walk,run,attack;
    std::array<XMFLOAT4,count> talonCurl{};
    int hip=0,spine=0,chest=0,neck=0,head=0;
    int thigh[2]{},shin[2]{},ankle[2]{},toe[2]{};
    ArmChain arm[2]{};
    motion::Playback playback;
    motion::Facing orientation;
    bool reverse=false;
    float footYaw=0,lastTime=-1;
    float stride=0,previousWalk=0,locomotion=0;
    P previousPosition{};
    void forwardPose(const Pose& pose);
    void turnBranch(int bone,Frame delta);
    void plant(Pose& pose,float weight,float rotation,float pivot,float step,float phase);
    void supportFeet(Pose& pose);
public:
    bool load();
    Id object()const{return model;}
    void measure(RigMetrics& metrics)const;
    HeroPose animate(const Hero& h,Arm weapon,float clock,float loss,bool display);
};
}
