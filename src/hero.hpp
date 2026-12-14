#pragma once
#include "combat.hpp"
#include "geometry.hpp"
#include "motion.hpp"
#include "locomotion.hpp"
#include "posture.hpp"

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
struct Footprint {
    P hip,knee,ankle,heel,ball;
    float clearance=0;
};
namespace studio { struct Snapshot; }
class HeroRig {
    friend struct studio::Snapshot; // reversible playback of secondary motion
    friend struct PoseProbe; // read-only measurements in the renderer tests
    static constexpr int count=66;
    struct Joint {
        P position{};
        XMFLOAT4 rotation{0,0,0,1};
    };
    using Pose=std::array<Joint,count>;
    struct Clip {
        std::vector<Pose> keys;
        V midline{};
        void sample(Pose& dst,float phase,float weight)const;
    };
    struct ArmChain {int upper,lower,wrist;};
    struct SoleVertex {
        P local[4];
        float weight[4];
        unsigned bone[4];
        float restZ;
    };
    std::vector<SoleVertex> soles[2],greave;
    float floorHeight[2]{};
    Id root{},model{};
    std::array<Id,count> bones{};
    std::array<int,count> parents{};
    std::array<Frame,count> rest{},world{};
    Pose bind;
    Clip idle,attack,alternates[3];
    const Clip& raw(int i)const;
    Clip gait[2][8];
    steps::Mixer movement;
    V pivotPoint[2][2]{};
    float sampleGait(Pose& pose)const;
    std::array<XMFLOAT4,count> talonCurl{};
    int hip=0,spine=0,ribs=0,chest=0,neck=0,head=0;
    int clavicle[2]{};
    int thigh[2]{},shin[2]{},ankle[2]{},toe[2]{};
    ArmChain arm[2]{};
    motion::Playback playback;
    motion::Facing orientation;
    motion::UpperBody body;
    float lastTime=-1;
    motion::SpinExit exitTurn;
    std::array<Joint,6> spinPose{};
    float spinWind=0;
    steps::Goal sweep[2]{};
    P previousPosition{};
    void forwardPose(const Pose& pose);
    void turnBranch(int bone,Frame delta);
    void plant(Pose& pose,const Hero& h,float loss,float rotation,float pivot,float step,float warp,bool display);
    void sole(int k,P& heel,P& ball,float& low)const;
    void supportFeet(Pose& pose);
public:
    bool load();
    static constexpr int sourceCount=21;
    static const char* sourceName(int i);
    int sourceKeys(int i)const{return int(raw(i).keys.size());}
    Frame review(int i,float phase);
    Id object()const{return model;}
    void measure(RigMetrics& metrics)const;
    float kneeHeight()const;
    Footprint footprint(Frame base,int side)const;
    HeroPose animate(const Hero& h,Arm weapon,float clock,float loss,bool display);
};
}
