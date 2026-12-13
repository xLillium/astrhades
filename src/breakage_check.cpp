#include "presentation.hpp"

namespace vow {
// A real pot, its reduced-motion counterpart and a pursuing enemy. Take one
// 120 Hz tick per frame for a close look at the contacts and the landing.
void Presentation::studyBreakage(){
    const int shot=(frame-1)/160,n=(frame-1)%160;
    const bool jar=shot<2;
    const V direction=V{1,.209f}.unit();
    auto& h=battle.hero;
    if(n==0){
        effects.reset();clock=0;
        battle.practice(Arm::Dawnfire);
        ui.options.gentle=shot==1;
        if(jar){
            auto& target=battle.pots[3];
            target={battle.room.urns[3],true,2};
            h.pos=target.pos-direction*1.98f;
        }else{
            battle.phase=Phase::Fight;
            h.pos={-2.53f,0};
            battle.spawn(Kind::Hound,{2.57f,0},0);
            auto& target=battle.foes[0];
            target.enter(State::Track);target.delay=6;
            target.hp=target.maxHp=240;
        }
        h.seek=h.facing=jar?direction:V{1,0};
    }
    const bool pause=jar&&n>=47&&n<56;
    if(!pause){
        Input input;
        input.aim=jar?direction:(battle.foes[0].pos-h.pos).unit();
        input.attack=input.attackPressed=jar&&n==13;
        input.special=!jar&&n==36;
        battle.advance(input);
        if(battle.freeze<=0)clock+=tick;
        effects.update(tick*(battle.freeze>0?.29f:1),battle.room);
        for(auto& e:battle.events){
            effects.emit(e,ui.options.gentle);
            audio.emit(e,h.pos);
        }
        battle.events.clear();
    }
    photo.active=true;ui.photoSolo=jar&&n>=50&&n<54;
    float height=jar?.31f:.217f;
    const P from=lift(dir(jar?-2.91f:2.965f)*std::cos(height),std::sin(height));
    const P at=jar?lift(battle.pots[3].pos-direction*.615f,1.044f):
                  lift(mix(h.pos,battle.foes[0].pos,.509f),1.09f);
    camera->Eye=xyz(at+from*7.5f);camera->At=xyz(-from);camera->Up=xyz(Y);
    camera->aperture_size=.11f;camera->focal_length=7.5f;
    camera->fov=2*std::atan((jar?1.645f:2.21f)*std::max(1.f,1.73f/GetAspect())/7.5f);
    camera->zNearP=.1f;camera->zFarP=90;
    camera->UpdateCamera();
}
void Presentation::measureBreakage(){
    const int shot=(frame-1)/160,n=(frame-1)%160;
    auto& chips=effects.fragments.stats;
    if(shot<2){
        if(n==8)check(battle.pots[3].whole,"intact amphora");
        if(n==46||n==55){
            check(!battle.pots[3].whole&&battle.urnsBroken==1,"one amphora broken by contact");
            check(chips.count==(shot?14:10),"reduced debris density");
        }
        if(n==159)check(chips.bounces>0&&chips.slept>0,"chips bounce and settle");
    }else{
        const auto& enemy=battle.foes[0];
        if(n==30)check(enemy.feet.rise()>.002f&&enemy.reaction.lift==0,"hound pursuit");
        if(n>=36&&enemy.reaction.lift>.188f)inspected|=1;
        if(enemy.reaction.compression>.04f)inspected|=2;
        if(n==145)check(inspected==3&&enemy.reaction.lift==0,"hound launched and landed");
    }
    for(int f:{8,28,35,48,51,55,64,70,78,87,104,121,152})
        if(n==f)snap="impact-"+std::to_string(shot)+"-"+std::to_string(n);
}
}
