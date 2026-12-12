#include "combat.hpp"

namespace vow {
Span Battle::danger(float prediction,int lane)const{
    const auto& o=omen;
    if(!o.live()||lane<0||lane>=o.lanes)return {};
    float q=o.phase(prediction,lane);
    const auto& f=room.floor;
    V p=o.pivot,u=o.axis;
    float radius=.77f;
    if(o.type==Hazard::Fault&&lane)u=u.rot(lane==1?.56f:-.56f);
    if(o.type==Hazard::Surge){
        if(lane){
            u=-u.right();
            p.x=mix(.06f-f.x,f.x-.06f,q)*u.z;
        }else p.z=mix(f.z-.06f,.06f-f.z,q)*u.x;
        radius=.48f;
    }
    if(o.type==Hazard::Eclipse){
        u=u.rot(q*pi*1.013f);
        if(lane)u=u.right();
        radius=.434f;
    }
    // Clip the line to the octagon, including the bevels at all four corners.
    float lo=-40,hi=40;
    auto clip=[&](V n,float k){
        float v=dot(n,u);
        if(std::abs(v)<.00001f)return;
        float t=(k-dot(n,p))/v;
        if(v>0)hi=std::min(hi,t);else lo=std::max(lo,t);
    };
    for(float side:{-1.f,1.f}){
        clip({side,0},f.x);clip({0,side},f.z);
        for(float end:{-1.f,1.f})clip({side,end},f.x+f.z-f.cut);
    }
    return {p+u*lo,p+u*hi,radius};
}

void Battle::conjure(Hazard type,V origin,V along){
    if(omen.live()||type==Hazard::None)return;
    ++omens;
    bool fault=type==Hazard::Fault;
    float warning=fault?1.06f:1.55f;
    float length=fault?.64f:type==Hazard::Surge?3.14f:3.26f;
    int lanes=rematch()?(fault?3:2):1;
    omen={type,origin,along.unit({1,0}),0,warning,length,lanes,{}};
    play(Cue::Portent,origin,along,int(type));
}

void Battle::hazards(float dt){
    if(room.type==RoomType::Rift&&spawnsLeft){
        wardTimer-=dt;
        if(wardTimer<=0){
            for(auto& ward:foes)if(ward.kind==Kind::Ward&&ward.targetable()&&spawnsLeft>0){
                if(waveCount-waveKills>=maxEnemies)break;
                V direction=(hero.pos-ward.pos).unit(ward.facing);
                if((hero.pos-ward.pos).len()<4.24f)direction=-direction;
                V p=room.resolve(ward.pos+direction*2.08f,.83f);
                spawn(room.realm()==2&&spawnsLeft%2?Kind::Harpy:Kind::Hound,p,.16f);
                --spawnsLeft;
                play(Cue::Drop,p,direction);
            }
            wardTimer=4.78f;
        }
    }
    if(!room.boss())return;
    Foe* e=boss();
    if(!e||e->bound)return;
    if(!omen.live()){
        if(e->kind==Kind::Warden)return;
        nextOmen-=dt;
        if(nextOmen>0)return;
        if(e->kind==Kind::Oracle)conjure(Hazard::Surge,{},{omens%2?-1.f:1.f,0});
        else conjure(Hazard::Eclipse,{},hero.pos.unit({0,1}).rot(-.663f));
    }
    omen.age+=dt;
    for(int lane=0;lane<omen.lanes;++lane){
        float t=omen.localAge(lane);
        if(t<omen.tell||t>=omen.tell+omen.duration+dt)continue;
        if(t-dt<omen.tell&&(!lane||omen.type==Hazard::Surge)){
            play(Cue::Breaker,e->pos,{},int(omen.type));
            trauma=std::max(trauma,.286f);
        }
        Span line=danger(0,lane);
        float distance=line.distance(hero.pos);
        if(distance<=.168f&&!omen.touching[lane]){
            omen.touching[lane]=true;
            V dir=(line.b-line.a).unit().right();
            if(dot(dir,hero.pos-line.a)<0)dir=-dir;
            hurt(omen.type==Hazard::Fault?16:omen.type==Hazard::Surge?17:21,dir,6.6f,e->kind);
        }
        if(distance>.4f)omen.touching[lane]=false;
    }
    if(omen.localAge(omen.lanes-1)>=omen.tell+omen.duration){
        omen={};
        nextOmen=e->angry?1.79f:2.86f;
    }
}
}
