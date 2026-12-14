#include "../src/studio_playback.hpp"
#include <cstdio>
#include <set>

using namespace vow;
using namespace vow::studio;

int studioTests(){
    int checks=0,fails=0,scenes=0,ticks=0;
    std::string scene="transport";
    #define EXPECT(c) do{++checks;if(!(c)){printf("FAIL %s:%d %s\n",scene.c_str(),__LINE__,#c);++fails;}}while(0)
    Transport tr;
    tr.reset(120);
    for(int n=0;n<144;++n)tr.update(1./144.);
    EXPECT(tr.frame==120);
    EXPECT(tr.update(1./120.)&&tr.frame==0);
    tr.first=13;tr.last=49;
    tr.seek(13);tr.play(-1);EXPECT(tr.frame==49);
    tr.speed=.25f;
    for(int n=0;n<20;++n)tr.update(1./60.);
    EXPECT(tr.frame==39);
    tr.update(.9);EXPECT(tr.frame==49);
    tr.loop=false;tr.update(2);EXPECT(tr.frame==13&&!tr.running);
    tr.play();tr.update(2);EXPECT(tr.frame==49&&!tr.running);
    tr.toggle();EXPECT(tr.running&&tr.frame==13);

    Tape tape;
    std::set<int> moves,invocations,gifts;
    using T=ShotType;
    for(int role=-1;role<=10;++role)for(int w=0;w<(role<0?3:1);++w){
        const Arm arm=Arm(w);
        std::set<std::string> ids;
        for(auto& shot:library(role,arm,{{"Idle",2,61}})){
            scene=std::to_string(role)+"/"+std::to_string(w)+"/"+shot.id;
            EXPECT(ids.insert(shot.id).second);
            EXPECT(shot.weapon(arm)==arm||rarity(shot.gift())==GradeOfGift::Mastery);
            tape.record(shot,arm);
            ++scenes;
            if(shot.single()){EXPECT(tape.frames.empty());continue;}
            EXPECT(tape.last+1==int(tape.frames.size()));
            const auto& b=tape.frames.back();
            std::set<int> cues,bolts;
            int warned=-1;
            float maxChill=0,maxBurn=0;
            int brands=0,active=0;
            for(auto& f:tape.frames){
                ++ticks;
                for(auto& e:f.events){
                    if(e.type==Cue::Warn)warned=e.value;
                    cues.insert(int(e.type));
                }
                for(auto& v:f.bolts)if(v.life>0)bolts.insert(int(v.shot));
                int living=0;
                for(auto& e:f.foes)if(e.alive()){
                    ++living;
                    maxChill=std::max(maxChill,e.chill);
                    maxBurn=std::max(maxBurn,e.burn);
                    brands=std::max(brands,e.brands);
                    EXPECT(std::isfinite(e.pos.len2()));
                }
                active=std::max(living,active);
                EXPECT(std::isfinite(f.hero.pos.len2()));
                auto& span=tape.ensemble;
                auto inside=[&](V p){return p.x>=span.lo.x&&p.x<=span.hi.x&&p.z>=span.lo.z&&p.z<=span.hi.z;};
                EXPECT(span.top>=2.41f&&inside(f.hero.pos));
                for(auto& actor:f.foes)if(actor.alive())EXPECT(inside(actor.pos));
            }
            auto event=[&](Cue c){return cues.count(int(c))>0;};
            auto shotOf=[&](Shot t){return bolts.count(int(t))>0;};
            int m=-1;
            for(auto& p:tape.marks){
                EXPECT(m<p.frame&&p.frame<=tape.last);
                EXPECT(tape.adjacent(m,1)==p.frame);
                if(m>=0)EXPECT(tape.adjacent(p.frame,-1)==m);
                m=p.frame;
            }
            switch(shot.type){
            case T::Attack:EXPECT(warned==shot.index);moves.insert(warned);EXPECT(tape.marks.size()>=2);break;
            case T::Slain:EXPECT(event(Cue::Vanquish)&&!b.foes[0].alive());break;
            case T::React:EXPECT(event(Cue::Impact));break;
            case T::Freeze:EXPECT(maxChill>0);break;
            case T::Marks:EXPECT(brands==3&&event(Cue::LanceHit));break;
            case T::Burn:EXPECT(maxBurn>0);break;
            case T::Omen:EXPECT(event(Cue::Breaker)&&event(Cue::Portent));break;
            case T::Seal:EXPECT(active>1&&event(Cue::Fury));break;
            case T::Arrival:EXPECT(event(Cue::Spawn));break;
            case T::Reinforce:EXPECT(event(Cue::Drop)&&active>=2);break;
            case T::Chase:EXPECT((b.foes[0].pos-tape.frames.front().foes[0].pos).len()>1);break;
            case T::Swing:EXPECT(b.hero.combo==shot.index&&b.hits>0);break;
            case T::Combo:EXPECT(b.hero.serial==3&&b.hits>=3);break;
            case T::Dash:EXPECT(event(Cue::Dash));break;
            case T::DashStrike:EXPECT(event(Cue::Flourish)&&b.hits);break;
            case T::Dodge:EXPECT(event(Cue::Evade));break;
            case T::Counter:EXPECT(event(Cue::Reprisal)&&b.hits);break;
            case T::Break:EXPECT(event(Cue::LanceHit)&&event(Cue::Swipe));break;
            case T::Cast:EXPECT(event(Cue::LanceHit));break;
            case T::Hit:EXPECT(event(Cue::Hurt));break;
            case T::Fall:EXPECT(b.result==Result::Defeat);break;
            case T::Call:EXPECT(event(Cue::Invoke)&&b.invocations==1);invocations.insert(shot.index);break;
            case T::Walk:case T::Run:case T::Brake:case T::Orbit:EXPECT(event(Cue::Foot));break;
            case T::Gift:{
                auto g=shot.gift();
                gifts.insert(int(g));
                EXPECT(b.has(g));
                switch(g){
                case Gift::Brand:case Gift::Scorch:EXPECT(event(Cue::FireTick));break;
                case Gift::Pyre:EXPECT(b.kills&&event(Cue::Burst));break;
                case Gift::Starburst:case Gift::Wildfire:case Gift::IceStep:case Gift::Briars:case Gift::Meteor:
                    EXPECT(event(Cue::Burst));break;
                case Gift::ColdEdge:case Gift::Winter:case Gift::Avalanche:case Gift::Corona:EXPECT(maxChill>0);break;
                case Gift::Shatter:EXPECT(shotOf(Shot::Splinter));break;
                case Gift::Frostguard:EXPECT(event(Cue::Protect));break;
                case Gift::Conduit:case Gift::VoltStep:case Gift::Static:case Gift::Thunderhead:case Gift::TwinStars:
                    EXPECT(event(Cue::Arc));break;
                case Gift::HighWind:EXPECT(tape.at(128).hero.dodge<1);break;
                case Gift::Heart:EXPECT(b.hero.hp==140);break;
                case Gift::Harvest:EXPECT(event(Cue::Heal)&&b.kills);break;
                case Gift::Bramble:EXPECT(event(Cue::Shard));break;
                case Gift::Phoenix:EXPECT(event(Cue::Revive));break;
                case Gift::Echo:EXPECT(event(Cue::Strike));break;
                case Gift::ShadeStep:EXPECT(event(Cue::Slice)&&b.hits);break;
                case Gift::Knives:case Gift::Phantom:EXPECT(shotOf(Shot::Knife));break;
                case Gift::Execution:EXPECT(b.damageDealt>aspect(arm).damage[0]);break;
                case Gift::Trident:EXPECT(b.hits>=3);break;
                case Gift::Return:EXPECT(b.hits>=2);break;
                case Gift::Tempo:EXPECT(b.hero.serial==3&&b.hits>=3);break;
                case Gift::Zeal:EXPECT(b.charge>25);break;
                case Gift::Flare:EXPECT(b.damageDealt>=96);break;
                case Gift::Flashfire:EXPECT(maxBurn>0&&event(Cue::Arc));break;
                case Gift::BloodRose:EXPECT(event(Cue::Heal)&&event(Cue::Burst));break;
                case Gift::Afterdark:EXPECT(event(Cue::Shard)&&event(Cue::Heal));break;
                case Gift::TideKnot:EXPECT(b.perfect>0&&b.hero.hp==84);break;
                case Gift::Shoal:EXPECT(shotOf(Shot::Dart));break;
                case Gift::Toll:EXPECT(b.gold==55&&b.hits);break;
                case Gift::Crescent:EXPECT(shotOf(Shot::Crescent));break;
                case Gift::Bellows:EXPECT(event(Cue::Invoke)&&b.starfire>0);break;
                case Gift::Sunwheel:EXPECT(shotOf(Shot::Wheel));break;
                case Gift::Lionheart:EXPECT(shotOf(Shot::Guard));break;
                case Gift::Silk:EXPECT(event(Cue::Slice)&&brands==3);break;
                case Gift::Bloom:EXPECT(event(Cue::Blossom));break;
                case Gift::Comet:EXPECT(shotOf(Shot::Comet));break;
                case Gift::Gravity:EXPECT(event(Cue::Vortex));break;
                default:EXPECT(false);
                }
                break;
            }
            default:break;
            }
        }
    }
    EXPECT(moves.size()==1+int(Move::Whirlpool));
    EXPECT(invocations.size()==patronCount&&gifts.size()==giftCount);
    printf("Studio | %d takes, %d ticks, %d moves, %d invocations, %d gifts | %d checks, %d failures\n",
           scenes,ticks,int(moves.size()),int(invocations.size()),int(gifts.size()),checks,fails);
    return fails?1:0;
}
