#pragma once
#include "../src/combat.hpp"

namespace vow::qa {
// An input-only player for repeatable test runs. Uses the same movement, collision,
// cooldowns, damage and wave logic as the live game.
struct Pilot {
    int tickNo=0;
    int style=0;
    Input last{};
    Input decide(const Battle& world) {
        const Hero& h=world.hero;
        const Foe* best=nullptr;
        float closest=1000;
        Input cmd;
        tickNo++;
        if(style==3)return {};
        if(tickNo%8!=1){
            last.attackPressed=last.dash=last.special=false;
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
        if(closest>1.91f) cmd.move=n;
        else if(closest<1.01f)cmd.move=-n*.66f;
        else if(style!=2)cmd.move=n.right()*.69f;
        cmd.special=h.special<.034f&&(closest>3.18f||best->boss()||best->kind==Kind::Titan);
        cmd.attack=closest<2.96f;
        cmd.attackPressed=cmd.attack&&!last.attack;
        V dodge{};
        for(const auto& e:world.foes) if(e.state==State::Windup && e.duration-e.time<.112f){
            switch(e.move){
            case Move::Bite: case Move::Dash:{
                V d=e.dest-e.pos;
                float proj=sat(dot(h.pos-e.pos,d)/(d.len2()+.001f));
                if((e.pos+d*proj-h.pos).len()<laneWidth(e)+.76f)dodge=e.facing.right();
                break;
            }
            case Move::Hammer:case Move::Quake:
                if((h.pos-e.dest).len()<areaRadius(e)+.67f)dodge=(h.pos-e.dest).unit(n);
                break;
            case Move::Nova:if((h.pos-e.pos).len()<3.35f)dodge=n;break;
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
        if(dodge.len2()>.1f&&h.dodge>=1&&h.dashLock<=0 && style!=2 && (style!=1||tickNo%96<54)){
            cmd.dash=true;
            cmd.move=dodge;
        }
        return last=cmd;
    }
};
}
