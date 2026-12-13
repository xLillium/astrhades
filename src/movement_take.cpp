#include "presentation.hpp"

namespace vow {
namespace {
constexpr int length=240;
struct Scene {
    Arm kit;
    int room;
    V start;
    float azimuth,orbit,elevation,rise,extent,pull;
};
// Continuous takes. The only cuts are between rooms. The first three
// shots are movement studies, the last two are live encounters.
constexpr Scene clips[]={
    {Arm::Dawnfire,1,{-1.42f,-4.41f},.23f,.98f,.124f,.152f,1.51f,.366f},
    {Arm::Talons,8,{3.32f,-3.96f},-.73f,.98f,.278f,-.161f,1.79f,-.14f},
    {Arm::Meridian,12,{-3.77f,-3.51f},1.26f,-1.47f,.215f,.139f,2.01f,.256f},
    {Arm::Talons,8,{-1.97f,.81f},.15f,-1.73f,.411f,.169f,2.94f,-.26f},
    {Arm::Dawnfire,1,{-1.64f,.76f},1.12f,1.52f,.658f,-.441f,3.81f,-1.63f}
};
}
void Presentation::movementTake(){
    const int n=std::max(0,frame-firstVideoFrame);
    const int shot=std::min(n/length,int(std::size(clips))-1);
    const int f=n-shot*length;
    const auto& clip=clips[shot];
    auto& h=battle.hero;
    const bool live=shot>=3;
    if(frame==1||(f==0&&shot>0)){
        effects.reset();clock=0;pilot={};
        battle.practice(clip.kit);
        battle.wave=clip.room;
        battle.room=chamberFor(battle.seed,clip.room,0);
        h.pos=clip.start;
        if(live){
            battle.phase=Phase::Fight;
            if(shot==3)battle.spawn(Kind::Titan,{1.44f,-.55f},0);
            else{
                battle.spawn(Kind::Hound,{1.51f,-.22f},0);
                battle.spawn(Kind::Hound,{2.75f,1.12f},0);
                battle.spawn(Kind::Titan,{3.30f,-2.46f},0);
            }
            for(auto& e:battle.foes)if(e.alive())e.enter(State::Track);
            h.seek=h.facing=(battle.foes[0].pos-h.pos).unit();
        }
    }
    const V front={0,-1};
    Input action;
    action.aim=front;
    if(shot==0){
        if(f>=6&&f<83)action.move=V{.44f,.898f}*.29f;
        else if(f>=83&&f<146)action.move={0,1};
        else if(f>=146&&f<187)action.move={-.86f,-.51f};
        action.aim=front.rot(.37f-.83f*smooth((f-126)/42.f)+1.85f*smooth((f-194)/24.f));
    }else if(shot==1){
        if(f<66)action.move={-.76f,.65f};
        else if(f<124)action.move={.78f,.625f};
        else if(f<179)action.move={-1,0};
        else if(f<219)action.move={.68f,-.73f};
        action.aim=front.rot(-.16f+.53f*smooth((f-49)/42.f)-.44f*smooth((f-152)/58.f));
        action.dash=f==145;
    }else if(shot==2){
        if(f>=8&&f<74)action.move={1,0};
        else if(f>=74&&f<142)action.move={-.64f,.768f};
        else if(f>=187&&f<219)action.move={.93f,-.36f};
        action.aim=front.rot(-.22f-2.57f*smooth((f-148)/15.f)+2.115f*smooth((f-170)/17.f));
        action.special=f==198;
    }
    // A brief half-speed section on the lateral dodge and the first
    // exchange exposes the same 120 Hz animation samples seen in play.
    const bool half=(shot==1&&f>=138&&f<178)||(shot==3&&f>=30&&f<177)||(shot==4&&f>=115&&f<187);
    for(int k=0;k<(half?1:2);k++){
        if(live)action=pilot.decide(battle);
        battle.advance(action);
        action.dash=action.special=false;
        if(battle.freeze<=0)clock+=tick;
        effects.update(tick*(battle.freeze>0?.29f:1),battle.room);
        for(auto& e:battle.events){audio.emit(e,h.pos);effects.emit(e);}
        battle.events.clear();
    }
    const float u=sat(f/float(length-1)),arc=.76f*u+.24f*smooth(u);
    const float finish=shot==4?smooth((f-152)/87.f):0.f;
    const float angle=pi+clip.azimuth+clip.orbit*(shot==3?smooth((f-81)/95.f):arc)-1.51f*finish;
    const float elevation=clip.elevation+clip.rise*arc-.065f*finish;
    const P towards=lift(dir(angle)*std::cos(elevation),std::sin(elevation));
    V target=h.pos;
    if(live)target=mix(target,V{.36f,0},shot==3?.287f:.314f*(1-smooth(u)));
    const float dist=live?10.7f:7.91f;
    const P center=lift(target,1.198f);
    camera->Eye=xyz(center+towards*dist);camera->At=xyz(-towards);camera->Up={0,1,0};
    camera->fov=2*std::atan((clip.extent+clip.pull*arc-.652f*finish)*std::max(1.f,1.73f/GetAspect())/dist);
    camera->aperture_size=live?.14f:.29f;
    camera->focal_length=dist-.071f;
    camera->zNearP=.1f;camera->zFarP=90;
    camera->UpdateCamera();
    photo.active=true;ui.photoSolo=false;
}

void Presentation::measureTake(){
    const int n=frame-firstVideoFrame;
    if(n<0)return;
    const int shot=n/length,f=n%length;
    if(shot>=int(std::size(clips))){done=true;return;}
    if(dress&&(f%32==3||f==144||f==155||f==239))
        snap="take-"+std::to_string(shot)+"-"+std::to_string(f);
    const auto& h=battle.hero;
    if(shot==0&&f==60)check(h.groundSpeed.z>1.5f&&h.facing.z<-.9f,"walking retreat");
    if(shot==0&&f==119)check(h.groundSpeed.z>6.4f&&h.facing.z<-.9f,"running retreat");
    if(shot==1&&f==152)check(h.act==Act::Dash,"lateral dodge in the Halls");
    if(shot==2&&f==206)check(h.act==Act::Cast,"invocation of Sunlance");
    auto visible=[&](P p){
        XMFLOAT3 v;
        const auto point=xyz(p);
        XMStoreFloat3(&v,XMVector3TransformCoord(XMLoadFloat3(&point),camera->GetViewProjection()));
        return std::abs(v.x)<.98f&&std::abs(v.y)<.98f&&v.z>0&&v.z<=1;
    };
    check(visible(actors.boots[0])&&visible(actors.boots[1])&&visible(lift(h.pos,2.43f)),"full figure within cinema frame");
    if(f==length-1&&shot>=3){
        check(battle.damageDealt>0&&battle.result!=Result::Defeat,"live exchange");
        report+="Shot "+std::to_string(shot)+" damage "+std::to_string(battle.damageDealt)+
                " / kills "+std::to_string(battle.kills)+"\n";
    }
}
}
