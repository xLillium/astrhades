#include "../src/combat.hpp"
#include "../src/motion.hpp"
#include "../src/feedback.hpp"
#include "../src/talons.hpp"
#include "pilot.hpp"
#include <cstdio>
#include <cstdlib>

using namespace vow;
static int checks=0;
#define CHECK(test) do{ checks++; if(!(test)){ std::printf("FAIL at %d: %s\n",__LINE__,#test);std::exit(1);} }while(0)

static Battle exercise(){
    Battle b;
    b.start();
    b.foes={};b.waveCount=0;b.hero.pos={};
    b.spawn(Kind::Titan,{9,1},40);
    b.events.clear();
    return b;
}
static void step(Battle& b,int n,Input in={}){
    for(int i=0;i<n;++i){
        b.advance(in);
        in.attackPressed=in.dash=in.special=false;
    }
}
static void gait(){
    CHECK(std::abs(strideAngle(1.84f,1.8f)-tau)<.0001f);
    CHECK(std::abs(strideAngle(3.94f,6.75f)-tau)<.0001f);
    Battle b=exercise();
    auto steps=[&](){
        return std::count_if(b.events.begin(),b.events.end(),[](const Signal& e){return e.type==Cue::Foot;});
    };
    Input i;i.move={1,0};
    step(b,120,i);
    CHECK(steps()==3);
    CHECK(b.hero.walk>=3*pi&&b.hero.walk<4*pi);
    // Holding run at a closed edge and dashing both move the feet off the
    // normal gait. Neither should add a running step to the sound mix.
    step(b,140,i);
    float stopped=b.hero.walk;
    b.events.clear();
    step(b,32,i);
    CHECK(steps()==0&&b.hero.walk==stopped);
    b=exercise();i.dash=true;
    step(b,16,i);
    CHECK(b.hero.act==Act::Dash&&b.hero.pos.x>2);
    CHECK(steps()==0&&b.hero.walk==0);
}
static void tactileFeedback(){
    Feedback f;
    f.emit({Cue::Foot,{}});
    CHECK(!f.motors(1).len2()&&!f.recoil().len2());
    Signal sweep{Cue::Impact,{},{3,4},0,1.3f};
    f.emit(sweep);
    V peak=f.motors(1);
    CHECK(peak.x>peak.z&&peak.x<=1&&peak.z>0);
    CHECK((f.motors(.7f)-peak*.7f).len()<.00001f);
    CHECK((f.motors(2)-peak).len()<.00001f&&!f.motors(-1).len2());
    CHECK(dot(f.recoil().unit(),sweep.dir.unit())>.9999f);
    // A flurry cannot saturate either motor or kick the camera repeatedly.
    V kick=f.recoil();
    for(int i=0;i<32;++i){
        f.emit(sweep);
        f.emit({Cue::Impact,{},{-1,0}});
    }
    CHECK((peak-f.motors(1)).len2()==0&&(kick-f.recoil()).len2()==0);
    f.advance(.068f);
    CHECK(f.motors(1).x<peak.x&&f.motors(1).x>0&&f.motors(1).z<.14f);
    CHECK(dot(f.recoil(),kick)<0);
    f.emit({Cue::Hurt,{},{0,-1}});
    CHECK(f.motors(1).x>peak.x&&f.recoil().z<0);
    f.advance(.179f);
    CHECK(!f.recoil().len2()&&!f.motors(1).z&&f.motors(1).x>0);
    f.advance(.05f);
    CHECK(!f.motors(1).len2());
    for(Cue cue:{Cue::Impact,Cue::WardBreak,Cue::Dash,Cue::Invoke,Cue::Hurt,Cue::Parry,Cue::Lance}){
        f.reset();
        f.emit({cue,{}});
        CHECK(f.motors(1).len2()>0);
        Feedback coarse=f;
        coarse.advance(.05f);
        for(int i=0;i<6;i++)f.advance(tick);
        CHECK((coarse.motors(1)-f.motors(1)).len()<.00001f);
        CHECK((coarse.recoil()-f.recoil()).len()<.00001f);
        f.reset();
        CHECK(!f.recoil().len2()&&!f.motors(1).len2());
    }
    // Consume a buffered edge exactly once when hit-stop ends.
    for(int action=0;action<3;++action){
        Battle b=exercise();
        b.freeze=tick*5;
        Input input;
        input.dash=action==0; input.special=action==1; input.attackPressed=action==2;
        step(b,4,input);
        CHECK(b.hero.act==Act::Free);
        step(b,6);
        CHECK(b.hero.act==(action==0?Act::Dash:action==1?Act::Cast:Act::Swing));
        CHECK(b.hero.specialBuffer==0&&b.hero.dashBuffer==0&&b.hero.attackBuffer==0);
        auto count=std::count_if(b.events.begin(),b.events.end(),[&](const Signal& e){
            return e.type==(action==0?Cue::Dash:action==1?Cue::Lance:Cue::Swipe);
        });
        CHECK(count==1);
    }
}
static void mechanics(){
    // A held attack should sequence three distinct strikes and never hit twice per swing.
    Battle b=exercise();
    b.spawn(Kind::Titan,{0,3},0);
    Foe& e=b.foes[1];
    e.enter(State::Track);e.delay=100;
    Input i;i.aim={0,1};i.attack=true;
    step(b,105,i);
    CHECK(e.hp==175-24-29-44);
    CHECK(b.hits==3);
    CHECK(b.hero.combo==3);
    step(b,130);
    CHECK(b.hero.comboTime==0);
    CHECK(b.freeze==0&&b.trauma==0);
    i={};i.dash=true;i.move={1,0};
    b=exercise();b.freeze=.042f;
    step(b,8,i);
    CHECK(b.hero.act==Act::Dash);
    CHECK(!b.hurt(10,{0,1},2));
    CHECK(b.perfect==1&&b.hero.hp==maxHealth);
    step(b,36);
    CHECK(b.hero.pos.x>3.98f && b.hero.pos.x<4.24f);
    CHECK(b.hurt(18,{0,1},4));
    CHECK(!b.hurt(10,{0,1},1));
    CHECK(b.hero.hp==82);
    step(b,150);
    CHECK(b.hero.dodge==2);
    b=exercise();
    b.spawn(Kind::Hound,{0,3},0);b.spawn(Kind::Hound,{0,6},0);
    b.foes[1].enter(State::Track);b.foes[2].enter(State::Track);
    i={};i.aim={0,1};i.special=true;
    step(b,52,i);
    CHECK(b.kills==2&&b.hits==2);
    CHECK(b.hero.special>2);
    step(b,24,i);
    CHECK(b.hero.act==Act::Free);
    b=exercise();
    b.hero.combo=2;b.hero.comboTime=.4f;
    b.bolts[0].life=3;b.bolts[0].pos={1.3f,1.2f};
    i={};i.attack=true;i.aim={0,1};
    step(b,19,i);
    CHECK(b.bolts[0].life==0);
    CHECK(b.bolts[1].life>0&&b.bolts[1].ally&&b.bolts[1].shot==Shot::Counter);
    CHECK(b.hero.combo==3);
    b.start();
    CHECK(b.hero.hp==maxHealth&&b.hits==0&&b.wave==1&&b.waveKills==0&&b.bolts[0].life==0);
}
static void timing(){
    // Two targets on opposite sides should be hit in blade order, on separate ticks.
    for(int combo=1;combo<=2;combo++){
        Battle b=exercise();
        b.hero.combo=combo-1;b.hero.comboTime=.2f;
        b.spawn(Kind::Titan,{1.9f,2.4f},0);
        b.spawn(Kind::Titan,{-1.9f,2.4f},0);
        b.foes[1].enter(State::Recover,5);b.foes[2].enter(State::Recover,5);
        Input in;in.aim={0,1};in.attackPressed=true;
        int first=0,second=0;
        for(int i=1;i<=38;i++){
            b.advance(in);in.attackPressed=false;
            if(!first&&b.foes[combo].hp<175)first=i;
            if(!second&&b.foes[3-combo].hp<175)second=i;
        }
        CHECK(first>0&&first<second&&second<28);
        CHECK(b.hits==2);
    }
    // A dodge can cancel a committed attack immediately. Blocked impact freezes still
    // accept a buffered cast, and evasion only refunds the cooldown once per dash.
    Battle b=exercise();
    b.hero.special=2.8f;
    Input cmd;cmd.attackPressed=true;cmd.aim={0,1};
    step(b,3,cmd);cmd.attackPressed=false;cmd.dash=true;
    step(b,1,cmd);CHECK(b.hero.act==Act::Dash);
    CHECK(!b.hurt(20,{0,-1},3));
    float after=b.hero.special;
    CHECK(after>1.3f&&after<1.42f&&b.perfect==1);
    CHECK(!b.hurt(16,{0,1},2)&&b.hero.special==after&&b.perfect==1);
    step(b,43);CHECK(b.hero.invuln==0);
    b.hero.special=0;b.freeze=.09f;
    cmd={};cmd.special=true;cmd.aim={0,1};
    step(b,3,cmd);CHECK(b.hero.special==0&&b.hero.specialBuffer>0);
    step(b,13);CHECK(b.hero.act==Act::Cast&&b.hero.special>2.65f);

    // A bruiser cannot track the player after its warning has appeared.
    b=exercise();
    auto& titan=b.foes[0];
    titan.pos={0,2.78f};titan.enter(State::Track);titan.delay=0;
    step(b,1);
    CHECK(titan.state==State::Windup&&titan.move==Move::Hammer);
    V target=titan.dest;
    Battle still=b;
    cmd={};cmd.move={1,0};
    step(b,110,cmd);CHECK((titan.dest-target).len()<.0001f);
    step(b,24);CHECK(b.hero.hp==maxHealth);
    step(still,114);CHECK(still.hero.hp==maxHealth);
    step(still,22);CHECK(still.hero.hp==82);
}
static void stress(){
    Dice random{709811};
    for(int i=0;i<42;i++){
        Battle b;b.start();b.startWave(i%waves+1);b.skipIntro();
        Input in;
        for(int n=0;n<3600 && b.result==Result::Active;n++){
            if(n%7==0){
                in.move=dir(tau*random.unit());
                in.aim=dir(tau*random.unit());
                in.attack=random.index(4)!=0;
                in.dash=random.index(9)==0;
                in.special=random.index(5)==0;
            }
            b.advance(in);
            in.dash=in.special=false;
            CHECK(b.phase==Phase::Crossing||(b.hero.pos-b.room.floor.clamp(b.hero.pos,heroRadius)).len()<.0003f);
            CHECK(b.waveKills>=0&&b.waveKills<=b.waveCount);
            CHECK(b.hero.hp>=0&&b.hero.hp<=b.capacity());
            for(auto& shot:b.bolts)if(shot.life>0){
                CHECK(shot.pos.len()<16 && shot.vel.len()<28);
            }
            b.events.clear();
        }
    }
}
static void play(int style,Arm arm=Arm::Dawnfire){
    Battle b;b.start(37031,House::Sun,0,true);b.arm=arm;
    qa::Pilot pilot;
    pilot.style=style;
    int wave=0;
    std::printf("Pilot %d / %s",style,aspect(arm).name);
    for(int n=0;n<120*440 && b.result==Result::Active;n++){
        if(b.wave!=wave){
            std::printf(" | %d @ %.1fs (%d hp)",b.wave,b.time,b.hero.hp);
            wave=b.wave;
        }
        pilot.visit(b);
        Input in=pilot.decide(b);
        b.advance(in);
        CHECK(std::isfinite(b.hero.pos.x)&&std::isfinite(b.hero.pos.z));
        CHECK(b.phase==Phase::Crossing||(b.hero.pos-b.room.floor.clamp(b.hero.pos,heroRadius)).len()<.0003f);
        CHECK(b.hero.hp>=0&&b.hero.hp<=b.capacity());
        CHECK(b.hero.dodge>=0&&b.hero.dodge<=b.dashes());
        for(auto& e:b.foes)if(e.alive()){
            CHECK(e.pos.len()<16 && std::isfinite(e.pos.len()));
            CHECK(e.hp>0);
        }
        b.events.clear();
    }
    std::printf(" | %s at %.1fs, hp %d, kills %d, perfect dodges %d, dmg taken %d\n",
        b.result==Result::Victory?"victory":b.result==Result::Defeat?"defeat":"timeout",b.time,b.hero.hp,b.kills,b.perfect,b.damageTaken);
    CHECK(b.result!=Result::Active);
    if(style==3)CHECK(b.result==Result::Defeat);
    if(style==0){
        CHECK(b.result==Result::Victory);
        CHECK(b.wave==waves&&b.kills>=60&&b.enraged);
    }
    b.start();
    CHECK(b.hero.hp==100 && b.result==Result::Active && b.wave==1&&b.kills==0);
}
#include "descent_checks.hpp"
#include "oath_checks.hpp"
#include "balance.hpp"
#include "motion_checks.hpp"
#include "step_checks.hpp"
#include "posture_checks.hpp"
#include "pursuit_checks.hpp"
#include "clarity_checks.hpp"
int studioTests();
int main(int argc,char** argv){
    if(argc==2&&std::string(argv[1])=="--studio")return studioTests();
    if(argc==2&&std::string(argv[1])=="--balance")return balanceReport();
    gait();
    directionalMovement();
    upperBodyMotion();
    groundedPursuit();
    fightReadability();
    tactileFeedback();
    armsInMotion();
    mechanics();
    timing();
    routes();
    powersAndProgress();
    wallImpacts();
    armory();
    masteries();
    keepsakes();
    guardianHazards();
    oaths();
    interruptedRun();
    earlierSaves();
    persistence();
    stress();
    for(int i=0;i<=3;i++)play(i);
    play(0,Arm::Talons);
    play(0,Arm::Meridian);
    std::printf("Passed %d checks\n",checks);
}
