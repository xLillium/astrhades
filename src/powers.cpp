#include "combat.hpp"

namespace vow {
void Battle::grant(Gift g){
    if(!book.add(g))return;
    if(g==Gift::Heart)restore(40);
    if(g==Gift::TideKnot)restore(30);
    if(g==Gift::Toll)collect(hero.pos,55);
    if(g==Gift::HighWind)hero.dodge=3;
    if(g==Gift::Zeal)addCharge(25.f/1.6f);
    if(g==Gift::Frostguard)guarded=true;
    play(Cue::Accept,hero.pos,hero.facing,int(g),1);
}
void Battle::addCharge(float amount){
    float before=charge;
    charge=std::min(100.f,charge+amount*(has(Gift::Zeal)?1.6f:1));
    if(before<100&&charge>=100)play(Cue::Charge,hero.pos,{},int(invocation));
}
void Battle::restore(int amount,bool announce){
    if(hero.hp<=0)return;
    int gain=std::min(capacity()-hero.hp,amount);
    if(gain<=0)return;
    hero.hp+=gain;heal=.75f;
    if(announce)play(Cue::Heal,hero.pos,{0,1},gain);
}
void Battle::frost(Foe& e,float duration,bool lock){
    if(!e.targetable())return;
    e.chill=std::max(e.chill,duration);
    if(lock&&!e.boss())e.frozen=std::max(e.frozen,duration);
}
void Battle::clearBolts(V center,float radius){
    for(auto& b:bolts)if(b.life>0&&!b.ally&&(b.pos-center).len()<radius){
        play(Cue::Parry,b.pos,b.vel.unit());
        b.life=0;
    }
}
// Only slays may recurse. Mark the victim dead before triggering its pyre.
void Battle::inflict(Foe& e,int damage,V d,float force,Cause origin,bool heavy){
    if(!e.targetable()||damage<=0||hero.hp<=0)return;
    const bool sword=origin==Cause::Blade;
    const bool lance=origin==Cause::Lance;
    const bool major=sword||lance;
    const bool dotDamage=origin==Cause::Burn;
    if(origin==Cause::Volt&&has(Gift::Flashfire)){damage+=20;e.burn=3;}
    float multiplier=(1+.01f*passiveDamage())*(starfire>0?1.75f:1.f);
    if(has(Gift::Execution)&&e.hp*100<e.maxHp*35)multiplier*=1.55f;
    if(sword&&hero.phantom>0)multiplier*=2;
    if(sword&&has(Gift::Corona)&&e.chill>0)multiplier*=1.5f;
    damage=std::max(1,int(damage*multiplier+.5f));
    if(e.boss()&&!e.angry)damage=std::min(damage,e.hp-e.maxHp/2);
    damageDealt+=std::min(damage,e.hp+e.armor);
    if(e.armor>0){
        int absorbed=std::min(e.armor,damage);
        e.armor-=absorbed;
        if(!e.armor)play(Cue::WardBreak,e.pos,d,0,1,e.kind);
        e.hp=std::max(0,e.hp-damage+absorbed);
    }else e.hp=std::max(0,e.hp-damage);
    if(!dotDamage){
        e.flash=major?.095f:.051f;
        float mass=e.boss()?.055f:e.kind==Kind::Ward?0:e.kind==Kind::Titan?.32f:1;
        if(e.state==State::Windup||e.state==State::Rush||e.armor)mass*=.15f;
        // A finisher or dash strike can launch a light, unarmored target.
        // Ignore passive hits, interrupted lunges and immovable foes.
        const bool launch=major&&mass>.9f&&force>0&&(lance||heavy||hero.riposte);
        if(launch){
            e.flight=.222f;
            force=std::max(force,lance?13.5f:hero.counter?19.1f:16.5f);
        }
        float impulse=heavy?1.32f:major?1.f:.46f;
        e.reaction.strike(d,impulse*(.29f+.71f*mass),launch);
        e.knock+=d*(mass*force);
        if(e.flight>0&&e.knock.len2()>sq(20.f))e.knock=e.knock.unit()*20;
        ++hits;
        play(origin==Cause::Wall?Cue::Wall:lance?Cue::LanceHit:sword?Cue::Impact:Cue::Sliver,e.pos-d*e.radius*.59f,d,damage,
            heavy?1.38f:major?.92f:.72f,e.kind);
    }else play(Cue::FireTick,e.pos,d,damage,.7f,e.kind);
    if(sword&&!hero.struck){
        freeze=std::max(freeze,heavy?.064f:.036f);
        hero.struck=true;
    }
    if(lance&&freeze<=0)freeze=.024f;
    if(major){
        trauma=std::max(trauma,heavy?.54f:.315f);
        addCharge(sword?(heavy?5.4f:3.85f):4.5f);
    }
    if(e.hp==0){
        e.enter(State::Dead,.4f);
        ++kills;++waveKills;
        if((room.type==RoomType::Rift&&e.kind==Kind::Ward)||(room.type==RoomType::Champion&&e.elite))
            ++featProgress;
        if(!e.boss())play(Cue::Vanquish,e.pos,d,0,e.kind==Kind::Titan?1.42f:1,e.kind);
        trauma=std::max(trauma,e.boss()?.86f:.51f);
        if(e.boss()){
            freeze=.115f;
            for(auto& other:foes)if(other.alive()){
                play(Cue::Vanquish,other.pos,d,0,.91f,other.kind);
                other.enter(State::Dead);
                kills++;waveKills++;
            }
        }
        if(wave!=lastChamber)collect(e.pos,e.boss()?18:e.elite?5:e.kind==Kind::Ward?4:2);
        if(!e.boss())addCharge(3.35f);
        if(has(Gift::Harvest))restore(2);
        if(has(Gift::Pyre))blast(e.pos,2.98f,55,House::Flame);
        if(e.kind==Kind::Ward){
            clearBolts(e.pos,5.5f);
            play(Cue::WardBreak,e.pos,d,0,1.52f,e.kind);
        }
    }else if(e.boss()&&!e.angry&&e.hp<=e.maxHp/2){
        seal(e);
    }else if(major&&!e.armor&&!e.boss()&&e.kind!=Kind::Titan&&e.kind!=Kind::Ward&&
        (heavy || (e.state!=State::Windup&&e.state!=State::Rush))){
        e.enter(State::Flinch,heavy?.315f:.14f);
        e.delay=std::max(e.delay,.18f);
    }
}

void Battle::impact(Foe& e,int damage,V d,float force,bool heavy,bool bolt){
    inflict(e,damage,d,force,bolt?Cause::Lance:Cause::Blade,heavy);
}
bool Battle::hurt(int damage,V d,float force,Kind culprit){
    auto& h=hero;
    if(h.hp<=0||phase!=Phase::Fight)return false;
    if(h.invuln>0){
        if(!h.evaded&&h.dashLock>0){
            h.evaded=true;perfect++;h.precision=.74f;
            if(room.type==RoomType::Spring)++featProgress;
            if(has(Gift::TideKnot))restore(6);
            h.special=std::max(0.f,h.special-1.42f);
            addCharge(12);
            play(Cue::Evade,h.pos,h.dashDir);
            freeze=std::max(freeze,.033f);
            if(has(Gift::Static))for(int i=0;i<3;i++)chain(h.pos,-1,1,45,9);
        }
        return false;
    }
    if(guarded){
        guarded=false;h.invuln=.7f;
        play(Cue::Protect,h.pos);
        for(auto& e:foes)frost(e,3,false);
        return false;
    }
    damage=int(damage*(1+.14f*heat+.085f*room.realm())*(has(Gift::Briars)?.82f:1)+.5f);
    if(room.type==RoomType::Entry||(room.type==RoomType::Crucible&&culprit==Kind::Ward))
        featLost=true;
    damageTaken+=std::min(damage,h.hp);cause=culprit;
    h.hp=std::max(0,h.hp-damage);
    h.invuln=.68f;h.stagger=.115f;h.hit=Hero::impactTime;
    h.impact=d.unit(-h.facing)*(.62f+.38f*sat(force/10.f));
    h.knock=d*force;
    trauma=std::max(trauma,.66f);
    freeze=std::max(freeze,.057f);
    play(Cue::Hurt,h.pos,d,damage);
    addCharge(9);
    if(!h.hp&&!reborn&&has(Gift::Phoenix)){
        reborn=true;h.hp=capacity()/2;h.invuln=2;h.stagger=0;
        play(Cue::Revive,h.pos);
        clearBolts(h.pos,18);
        blast(h.pos,6.52f,102,House::Grove);
    }else if(h.hp>0&&has(Gift::Briars))blast(h.pos,3.8f,45,House::Grove);
    return true;
}
void Battle::blast(V pos,float range,int damage,House theme){
    play(Cue::Burst,pos,{},int(theme),range);
    shatterUrns(pos,range);
    for(auto& e:foes)if(e.targetable()&&(e.pos-pos).len()<range+e.radius){
        if(theme==House::Rime)frost(e,2.32f,false);
        inflict(e,damage,(e.pos-pos).unit({0,1}),5.2f,Cause::Power);
    }
}
void Battle::chain(V pos,int from,int jumps,int damage,float reach){
    unsigned touched=from>=0?1u<<from:0;
    for(int i=0;i<jumps;i++){
        Foe* best=nullptr;
        float dist=reach;
        for(auto& e:foes)if(e.targetable()&&!(touched&(1u<<e.id))){
            float gap=(e.pos-pos).len();
            if(gap<=dist){dist=gap;best=&e;}
        }
        if(!best)return;
        touched|=1u<<best->id;
        V delta=best->pos-pos;
        play(Cue::Arc,pos,delta,has(Gift::Flashfire),dist,best->kind);
        pos=best->pos;
        inflict(*best,damage,delta.unit(),1.7f,Cause::Volt);
    }
}
void Battle::mastery(bool heavy){
    const auto& h=hero;
    V front=h.pos+h.facing*.42f;
    if(arm==Arm::Dawnfire){
        if(heavy&&has(Gift::Sunwheel)){
            shoot(front,h.facing*16.36f,65,true,true,Shot::Wheel);
            play(Cue::Flourish,front,h.facing);
        }
        if(h.riposte&&has(Gift::Lionheart)){
            shoot(front,h.facing*19.f,86,true,true,Shot::Guard);
            play(Cue::Blaze,front,h.facing);
        }
    }
    if(arm==Arm::Meridian){
        if(!heavy&&has(Gift::Comet)){
            shoot(front,h.facing*26,37,true,false,Shot::Comet);
            play(Cue::Strike,front,h.facing);
        }
        if(heavy&&has(Gift::Gravity)){
            play(Cue::Vortex,h.pos,h.facing,0,6);
            clearBolts(h.pos,6);
            for(auto& e:foes)if(e.targetable()){
                V d=h.pos-e.pos;
                if(d.len()>6+e.radius||!room.clearLine(h.pos,e.pos,.03f,true))continue;
                inflict(e,65,d.unit(h.facing),0,Cause::Power);
                if(e.targetable()&&!e.boss()&&e.kind!=Kind::Ward)
                    e.knock=d.unit(h.facing)*std::max(0.f,d.len()-1.36f)*11.f;
            }
        }
    }
}
void Battle::brand(Foe& e,int count){
    if(!e.targetable()||e.brands==3)return;
    e.brands=std::min(e.brands+count,3);
    if(e.brands==3&&has(Gift::Bloom)){
        play(Cue::Blossom,e.pos,hero.facing,0,2.88f);
        restore(2);
        for(auto& other:foes)if(other.targetable()&&(other.pos-e.pos).len()<2.88f+other.radius)
            inflict(other,55,(other.pos-e.pos).unit(hero.facing),2.6f,Cause::Power);
    }
}
void Battle::onSword(Foe& e,bool first,bool heavy){
    ++bladeHits;
    if(e.alive()){
        if(has(Gift::Brand))e.burn=3;
        if(has(Gift::ColdEdge))frost(e,2,false);
        if(arm==Arm::Talons)brand(e,1);
    }
    if(has(Gift::Harvest)&&e.boss())restore(1);
    if(has(Gift::Conduit)&&first)chain(e.pos,e.id,2,24,7.3f);
    if(bladeHits%4==0){
        if(has(Gift::Thunderhead))chain(hero.pos,-1,4,74,13.4f);
        if(has(Gift::BloodRose)){restore(3);blast(e.pos,3.15f,48,House::Flame);}
    }
    if(heavy&&first&&hero.riposte)addCharge(4);
}
void Battle::lanceHit(Bolt& b,Foe& e){
    V n=b.vel.unit();
    if(b.shot!=Shot::Lance){
        if(b.shot==Shot::Splinter)frost(e,1.86f,false);
        inflict(e,b.power,n,1.8f,Cause::Shadow);
        play(Cue::Shard,e.pos,n,int(b.shot),.44f);
        return;
    }
    if(has(Gift::Meteor)&&!b.star){
        b.star=true;
        for(auto& m:meteors)if(m.delay<=0){
            m={e.pos,.49f};break;
        }
    }
    if(room.type==RoomType::Sanctuary)++featProgress;
    int bonus=e.brands*20;
    if(bonus>0){
        play(Cue::Shard,e.pos,n,int(Shot::Knife),.71f+.33f*e.brands);
        e.brands=0;
    }
    impact(e,b.power+bonus,n,8.2f,true,true);
    if(has(Gift::Corona))frost(e,1.5f,true);
    if(has(Gift::Starburst))blast(e.pos,2.28f,34,House::Flame);
    if(has(Gift::TwinStars))chain(e.pos,e.id,3,33,7.15f);
    if(has(Gift::Shatter)&&!b.fractured){
        b.fractured=true;
        play(Cue::Frost,e.pos,n,0,1.61f);
        int start=0;
        for(int i=0;i<6;++i){
            V d=n.rot(.3f+tau*i/6);
            while(start<maxBullets&&bolts[start].life>0)++start;
            if(start==maxBullets)break;
            shoot(e.pos+d*.24f,d*17.8f,30,true,false,Shot::Splinter);
            bolts[start].hits|=1u<<e.id;
        }
    }
}
void Battle::dashStart(){
    hero.dashFrom=hero.pos;
    if(has(Gift::VoltStep))chain(hero.pos,-1,1,36,7);
    if(has(Gift::Avalanche)){
        // Each knife chooses a target at launch, with a bias toward the dash lane.
        for(int i=-2;i<=2;++i){
            V p=hero.pos+hero.dashDir.right()*(i*.52f);
            const auto* e=nearest(p+hero.dashDir*1.35f);
            V n=e?(e->pos-p).unit(hero.dashDir):hero.dashDir.rot(.23f*i);
            shoot(p,n*(13.9f+.85f*i),15,true,false,Shot::Splinter);
        }
        play(Cue::Knives,hero.pos,hero.dashDir,1);
    }
}
void Battle::dashEnd(){
    auto& h=hero;
    h.pos=room.resolve(h.pos,heroRadius);
    h.dashStrike=.19f;
    const bool left=dot(h.dashDir.rot(-h.seek.angle()),V{-.507f,.421f})>0;
    play(Cue::Foot,h.pos,h.dashDir,int(left),1.54f);
    if(has(Gift::IceStep))blast(h.pos,2.58f,32,House::Rime);
    if(has(Gift::Scorch)){
        auto* slot=&fires[0];
        for(auto& f:fires)if(f.life<slot->life)slot=&f;
        *slot={h.dashFrom,h.pos,3};
        play(Cue::Blaze,h.dashFrom,h.pos-h.dashFrom);
    }
    bool silk=arm==Arm::Talons&&has(Gift::Silk);
    if(has(Gift::ShadeStep)||silk){
        bool refund=false;
        play(Cue::Slice,h.dashFrom,h.pos-h.dashFrom);
        for(auto& e:foes)if(e.targetable()&&nearestOn(e.pos,h.dashFrom,h.pos)<e.radius+.98f){
            if(silk){brand(e,3);refund=true;}
            if(has(Gift::ShadeStep))inflict(e,48,h.dashDir,3,Cause::Shadow);
        }
        if(refund)h.special=std::max(0.f,h.special-1);
    }
}

void Battle::scatter(V center,V aim,int n,float spread,int damage,Shot shot){
    for(int i=0;i<n;++i){
        float a=spread==tau?tau*i/n:spread*(float(i)/std::max(1,n-1)-.5f);
        V d=aim.rot(a);
        shoot(center+d*.21f,d*19.5f,damage,true,false,shot);
    }
    play(Cue::Knives,center,aim);
}
void Battle::call(){
    charge=0;++invocations;
    if(has(Gift::Bellows))starfire=4;
    hero.invocationBuffer=hero.stagger=0;
    hero.invuln=std::max(hero.invuln,.74f);
    play(Cue::Invoke,hero.pos,hero.facing,int(invocation));
    freeze=.084f;trauma=.71f;
    switch(invocation){
    case House::Sun:
        clearBolts(hero.pos,10);
        blast(hero.pos,5.65f,285,invocation);
        break;
    case House::Flame:
        for(auto& e:foes)if(e.targetable()){
            e.burn=5;
            inflict(e,165,(e.pos-hero.pos).unit(),6,Cause::Power);
            play(Cue::Blaze,e.pos);
        }
        break;
    case House::Rime:
        clearBolts(hero.pos,32);
        for(auto& e:foes)frost(e,3,true);
        play(Cue::Frost,hero.pos,{},0,12);
        break;
    case House::Storm:boltsLeft=9;nextBolt=0;break;
    case House::Grove:restore(24);boltsLeft=3;nextBolt=0;break;
    case House::Dusk:hero.phantom=hero.invuln=3;break;
    default:break;
    }
}
void Battle::powers(float dt){
    orbit+=dt*3.93f;
    for(auto& f:fires)if(f.life>0)f.life-=dt;
    for(auto& s:shadows)if(s.delay>0){
        s.delay-=dt;
        if(s.delay<=0){
            play(Cue::Strike,s.pos,s.aim,s.combo);
            for(auto& e:foes)if(e.targetable()){
                V d=e.pos-s.pos;
                bool spear=arm==Arm::Meridian;
                if(d.len()<reach(s.combo)+.47f+e.radius&&(s.combo==3||dot(s.aim,d.unit())>(spear?.86f:-.15f))&&room.clearLine(s.pos,e.pos)){
                    inflict(e,s.damage,d.unit(),.5f,Cause::Shadow);
                }
            }
        }
    }
    if(phase!=Phase::Fight)return;
    if(starfire>0)starfire-=dt;
    for(auto& m:meteors)if(m.delay>0){
        m.delay-=dt;
        if(m.delay<=0){
            blast(m.pos,2.95f,130,House::Sun);
            play(Cue::Blaze,m.pos,{},0,1.3f);
            trauma=std::max(trauma,.37f);
        }
    }
    if(has(Gift::Shoal)){
        shoalClock-=dt;
        if(shoalClock<=0&&nearest(hero.pos)){
            for(int i=0;i<2;++i){
                V p=fish(i);
                const auto* e=nearest(p);
                V n=(e->pos-p).unit(hero.facing);
                shoot(p,n*20.8f,35,true,false,Shot::Dart);
            }
            shoalClock=1.8f;
            play(Cue::Knives,hero.pos,hero.facing,1,.65f);
        }
    }
    if(boltsLeft>0){
        nextBolt-=dt;
        if(nextBolt<=0){
            --boltsLeft;
            if(invocation==House::Grove){
                blast(hero.pos,5.2f,60,House::Grove);
                nextBolt=.76f;
            }else{
                chain(hero.pos,-1,1,53,30);
                nextBolt=.345f;
            }
        }
    }
    if(has(Gift::Winter)){
        winterClock-=dt;
        if(winterClock<=0){
            for(auto& e:foes)frost(e,1.8f,true);
            play(Cue::Frost,hero.pos,{},0,11);
            winterClock=7;
        }
    }
    if(has(Gift::Knives)){
        knifeClock-=dt;
        if(knifeClock<=0)if(const auto* enemy=nearest(hero.pos)){
            scatter(hero.pos,(enemy->pos-hero.pos).unit(hero.facing),3,.25f,22,Shot::Knife);
            knifeClock=2;
        }
    }
    for(auto& e:foes)if(e.targetable()){
        if(e.burn>0){
            e.burn-=dt;e.scorchTimer-=dt;
            if(e.scorchTimer<=0&&e.burn>0){
                inflict(e,6,{},0,Cause::Burn);
                e.scorchTimer=.5f;
            }
        }
        if(e.pyreLock>0)e.pyreLock-=dt;
        else for(auto& f:fires)if(f.life>0&&nearestOn(e.pos,f.a,f.b)<e.radius+((f.a-f.b).len2()<.01f?2.36f:.72f)){
            inflict(e,7,{},0,Cause::Burn);
            e.pyreLock=.25f;break;
        }
        if(!e.alive())continue;
        if(e.orbitLock>0)e.orbitLock-=dt;
        else for(int i=0;i<satellites();i++)if((thorn(i)-e.pos).len()<e.radius+.51f){
            inflict(e,21,(e.pos-hero.pos).unit(),1.2f,Cause::Orbit);
            play(Cue::Shard,thorn(i),{},2,.5f);
            if(has(Gift::Afterdark))restore(1);
            e.orbitLock=.34f;break;
        }
    }
}
}
