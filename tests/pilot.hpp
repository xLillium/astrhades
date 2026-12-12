#pragma once
#include "../src/combat.hpp"

namespace vow::qa {
// An input-only player for repeatable test runs. Uses the same movement, collision,
// cooldowns, damage and wave logic as the live game.
struct Pilot {
    int tickNo=0;
    int style=0;
    Input last{};
    int route(int depth)const{return (depth+style+depth/3)&1;}
    int pick(const Battle& b)const{
        int select=0,top=-1;
        for(int i=0;i<3;i++){
            Gift g=b.offers[i];const auto& info=giftInfo(g);
            int score=2+int(rarity(g))*6+b.book.affinity(info.house);
            if(g==Gift::Echo||g==Gift::Trident||g==Gift::Tempo||g==Gift::ShadeStep||
               g==Gift::Conduit||g==Gift::Return||g==Gift::Harvest||g==Gift::Knives)score+=5;
            if(g==Gift::Heart&&b.hero.hp<48)score+=10;
            if(g==Gift::TideKnot&&b.hero.hp<b.capacity()*.6f)score+=12;
            if(g==Gift::Shoal||g==Gift::Meteor)score+=6;
            if(score>top){top=score;select=i;}
        }
        return select;
    }
    int purchase(const Battle& b)const{
        if(b.canBuy(0)&&b.hero.hp<b.capacity()*.58f)return 0;
        if(b.canBuy(2))return 2;
        if(b.canBuy(1))return 1;
        return -1;
    }
    int destination(const Battle& b)const{
        if(b.room.market()&&b.gold>=shopPrice[2]&&!(b.shopMask&4))return 2;
        return b.room.exits()==1?0:route(b.wave);
    }
    void visit(Battle& b)const{
        if(b.phaseTime<.26f)return;
        switch(b.phase){
        case Phase::Gift:b.take(pick(b));break;
        case Phase::Shop:{int i=purchase(b);if(i<0)b.leaveShop();else b.buy(i);break;}
        case Phase::Exits:if(b.walkingTo<0)b.request(destination(b));break;
        case Phase::Intro:b.skipIntro();break;
        case Phase::Visit:if(b.walkingTo<0)b.request(3);break;
        default:break;
        }
    }
    Input decide(const Battle& world) {
        const Hero& h=world.hero;
        const Foe* best=nullptr;
        float closest=1000;
        Input cmd;
        tickNo++;
        if(style==3||world.phase!=Phase::Fight)return last=Input{};
        if(tickNo%8!=1){
            last.attackPressed=last.dash=last.special=last.invoke=false;
            return last;
        }
        for(const auto& e:world.foes){
            if(!e.targetable())continue;
            float d=(e.pos-h.pos).len()-e.radius;
            if(d<closest){closest=d;best=&e;}
        }
        if(!best){
            if(world.rest>.21f&&h.pos.len()>1.24f)cmd.move=-h.pos.unit();
            cmd.aim={0,1};
            return last=cmd;
        }
        V n=(best->pos-h.pos).unit({0,1});
        cmd.aim=n;
        bool clear=world.room.clearLine(h.pos,best->pos,.12f);
        float stand=world.arm==Arm::Meridian?3.09f:world.arm==Arm::Talons?1.39f:1.91f;
        if(closest>stand||!clear)cmd.move=world.room.steer(h.pos,best->pos,heroRadius);
        else if(closest<stand*.64f)cmd.move=-n*.66f;
        else if(style!=2)cmd.move=n.right()*.69f;
        cmd.invoke=world.charge>=100&&(best->boss()?closest<4.2f:closest<3.51f&&world.waveCount-world.waveKills>=2);
        cmd.special=clear&&h.special<.034f&&(closest>3.18f||best->brands>=2||best->boss()||best->kind==Kind::Titan);
        cmd.attack=clear&&closest<world.reach(1)+.3f;
        cmd.attackPressed=cmd.attack&&!last.attack;
        V dodge{};
        for(const auto& e:world.foes) if(e.state==State::Windup && e.duration-e.time<.112f){
            switch(e.move){
            case Move::Bite: case Move::Dive: case Move::Dash:{
                V d=e.dest-e.pos;
                float proj=sat(dot(h.pos-e.pos,d)/(d.len2()+.001f));
                if((e.pos+d*proj-h.pos).len()<laneWidth(e)+.76f)dodge=e.facing.right();
                break;
            }
            case Move::Hammer:case Move::Sweep:case Move::Quake:
                if((h.pos-e.dest).len()<areaRadius(e)+.67f)dodge=(h.pos-e.dest).unit(n);
                break;
            case Move::Nova:case Move::Orbit:if((h.pos-e.pos).len()<3.35f)dodge=n;break;
            default:break;
            }
        }
        for(auto& b:world.bolts)if(b.life>0&&!b.ally){
            V offset=h.pos-b.pos;
            if(offset.len()<1.25f&&dot(offset,b.vel)>0&&std::abs(dot(offset,b.vel.unit().right()))<.74f)
                dodge=-b.vel.unit();
        }
        for(auto& m:world.marks)if(m.active&&m.delay-m.time<.115f&&(h.pos-m.pos).len()<m.radius+.4f)
            dodge=(h.pos-m.pos).unit(n);
        for(auto& r:world.rings)if(r.live&&!r.connected&&r.t>=0){
            float delta=(h.pos-r.pos).len()-ringRadius(r);
            if(delta>=-.15f&&delta<.98f)dodge=(r.pos-h.pos).unit(n);
        }
        if(world.omen.live())for(int i=0;i<world.omen.lanes;i++){
            float arrival=world.omen.localAge(i)+.119f;
            if(world.omen.touching[i]||arrival<world.omen.tell||arrival>world.omen.tell+world.omen.duration+.119f)continue;
            auto threat=world.danger(.119f,i);
            if(threat.distance(h.pos)<.26f){
                V along=(threat.b-threat.a).unit();
                V across=along.right();
                if(world.omen.type==Hazard::Surge)dodge=-across;
                else if(world.omen.type==Hazard::Eclipse){
                    dodge=dot(along,h.pos)>0?-across:across;
                    if(h.pos.len()<2.97f)dodge=(dodge+h.pos.unit({1,0})).unit();
                }else dodge=dot(across,h.pos-threat.a)>0?across:-across;
            }
        }
        if(dodge.len2()>.1f&&h.dodge>=1&&h.dashLock<=0 && style!=2 && (style!=1||tickNo%96<54)){
            cmd.dash=true;
            cmd.move=dodge;
        }
        return last=cmd;
    }
};
}
