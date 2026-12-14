#include "combat.hpp"

namespace vow {
namespace {
constexpr float walkSpeed=6.75f;
void decay(float& x,float dt){x=std::max(0.f,x-dt);}
}

float nearestOn(V p,V a,V b){
    V delta=b-a;
    return (p-a-delta*sat(dot(p-a,delta)/std::max(.0001f,delta.len2()))).len();
}
float areaRadius(const Foe& e){
    if(e.move==Move::Sweep)return e.boss()?4.21f:3.13f;
    if(e.move==Move::Quake)return e.angry?3.92f:3.58f;
    return e.elite?2.75f:2.39f;
}
float laneWidth(const Foe& e){
    return e.boss()?1.17f:e.kind==Kind::Harpy?.84f:.69f;
}
Foe* Battle::boss(){
    for(auto& e:foes)if(e.boss()&&e.alive())return &e;
    return nullptr;
}
bool Battle::obscured()const{
    for(const auto& e:foes)if(e.targetable()||e.bound){
        V d=hero.pos-e.pos;
        // The near face of an active guardian shield extends past its feet.
        if(d.z>(e.bound?-1.42f:0.f)&&d.z<(e.boss()?4.6f:e.kind==Kind::Hound?1.26f:2.55f)
           &&std::abs(d.x)<(e.boss()?2.8f:1.04f))return true;
    }
    return false;
}
const Foe* Battle::nearest(V p)const{
    const Foe* best=nullptr;
    float dist=10000;
    for(const auto& e:foes)if(e.targetable()){
        float d=(e.pos-p).len()-e.radius;
        if(d<dist){dist=d;best=&e;}
    }
    return best;
}
void Battle::act(const Input& in,float dt){
    auto& h=hero;
    decay(h.comboTime,dt);decay(h.invuln,dt);decay(h.dashLock,dt);decay(h.special,dt);
    decay(h.hit,dt);decay(h.stagger,dt);decay(h.dashStrike,dt);decay(h.phantom,dt);decay(h.precision,dt);
    h.dodge=std::min(float(dashes()),h.dodge+dt/dashCooldown());
    V movement=in.move.len2()>1?in.move.unit():in.move;
    if(in.aim.len2()>.035f) h.seek=in.aim.unit();
    else if(movement.len2()>.04f)h.seek=movement.unit();
    h.time+=dt;
    const bool landed=h.act==Act::Dash&&h.time>=h.duration;
    if(h.act!=Act::Free&&h.time>=h.duration){
        if(h.act==Act::Dash)dashEnd();
        h.act=Act::Free;
    }
    if(h.invocationBuffer>0&&charge>=100&&phase==Phase::Fight&&h.act!=Act::Dash)call();
    decay(h.invocationBuffer,dt);
    if(h.dashBuffer>0 && h.dodge>=1 && h.dashLock<=0){
        h.act=Act::Dash;
        h.dodge-=1;h.dashLock=.24f;h.dashBuffer=0;
        h.time=0;h.duration=dashTime;
        h.dashDir=movement.unit(h.seek);h.facing=h.dashDir;
        h.invuln=std::max(h.invuln,.249f);
        h.stagger=0;h.knock={};h.evaded=false;
        play(Cue::Dash,h.pos,h.facing);
        dashStart();
    }
    bool canAct=h.act==Act::Free&&h.stagger<=0;
    if(h.specialBuffer>0 && h.special<=0 && h.stagger<=0 &&
        (canAct||(h.act==Act::Swing&&h.progress()>.56f))){
        h.act=Act::Cast;h.time=0;h.duration=.26f;
        h.specialBuffer=0;h.special=castCooldown();h.struck=false;h.facing=h.seek;
        play(Cue::Lance,h.pos,h.facing);
    }else if(canAct&&(in.attack||h.attackBuffer>0)){
        h.act=Act::Swing;
        h.combo=h.comboTime>0?h.combo%3+1:1;
        h.counter=h.precision>0;h.precision=0;
        h.riposte=h.dashStrike>0||h.counter;h.dashStrike=0;h.flourish=false;
        h.duration=aspect(arm).timing[h.combo-1]*(has(Gift::Tempo)?.8f:1)*(h.riposte?.84f:1);
        h.comboTime=h.duration+Hero::comboWindow;
        h.time=0;h.attackBuffer=0;
        h.facing=h.seek;h.serial++;h.struck=false;
        play(Cue::Swipe,h.pos,h.facing,h.combo);
        if(h.counter)play(Cue::Reprisal,h.pos,h.facing,h.combo);
        if(h.riposte)play(Cue::Flourish,h.pos,h.facing,h.combo);
    }
    decay(h.attackBuffer,dt);decay(h.specialBuffer,dt);decay(h.dashBuffer,dt);
    V displacement{};
    float speed=h.stagger>0?.31f:1;
    if(h.act==Act::Dash){
        float p=h.progress();
        h.dashExit=mix(h.dashExit,movement,approach(56.f,dt));
        speed=0;
        float next=sat((h.time+dt)/dashTime);
        displacement=h.dashDir*((1.30f-.30f*(p+next))*(next-p)*4.06f);
    } else if(h.act==Act::Swing){
        float p=h.progress();
        const bool poke=arm==Arm::Meridian&&h.combo!=3;
        speed=p>.57f?.79f:arm==Arm::Talons?.62f:poke?.58f:.42f;
        const float lunge=poke?4.7f:h.combo==3?8.3f:arm==Arm::Talons?13.25f:10.4f;
        if(p<.44f)displacement=h.facing*((1-p/.44f)*dt*lunge);
    } else if(h.act==Act::Cast){
        speed=.54f;
        if(h.time>.071f&&!h.struck){
            h.struck=true;
            int plus=has(Gift::Flare)?25:0;
            shoot(h.pos+h.facing*.19f,h.facing*27.6f,71+plus,true,true);
            if(has(Gift::Trident))for(float a:{-.265f,.265f}){
                V n=h.facing.rot(a);
                shoot(h.pos+n*.17f,n*25.8f,45+plus,true,true);
            }
            h.knock-=h.facing*2.35f;
            trauma=std::max(trauma,.26f);
        }
    } else h.facing=h.seek;
    h.velocity=mix(h.velocity,movement*(walkSpeed*speed),approach(movementResponse,dt));
    if(h.act==Act::Dash)h.velocity={};
    const V before=h.pos;
    h.pos=room.resolve(h.pos+displacement+(h.velocity+h.knock)*dt,heroRadius,h.act==Act::Dash);
    // Separate actual walking from the lunge, dash and external impulses.
    // Tangential motion survives contact with the rim, pushing into it does not.
    const V delta=h.pos-before-displacement-h.knock*dt;
    const float intended=h.velocity.len();
    const float distance=dot(delta,h.velocity)>0?std::min(delta.len(),intended*dt):0;
    h.groundSpeed=delta.unit()*(distance/dt);
    h.braking=movement.len2()<.0001f||distance<.00005f;
    if(landed){
        // A sprint lands over the leading boot. At a slower gather the
        // outside foot needs to open first. Keep sound and dust in sync.
        const V out=h.groundSpeed.unit(h.dashDir).rot(-h.seek.angle());
        const bool gather=movement.len2()<=sq(.65f)&&!h.braking;
        h.leftLead=dot(out,gather?V{1,.644f}:V{-.507f,.421f})>0;
        h.walk=.05f*tau;
        play(Cue::Foot,h.dashTo,h.dashDir,int(h.leftLead),1.54f);
    }
    if(distance<.00005f)h.stationary+=dt;
    else{
        const V local=delta.unit().rot(-h.facing.angle());
        if(landed){
            // A fast exit compresses at the start of the stride. At walk
            // speed move the support window ahead so the toes leave in
            // time, before the next slow step would exhaust the reach.
            const float launch=movement.len()*walkSpeed*speed;
            const float phase=steps::entryPhase(local,launch,runBlend(launch),h.leftLead);
            h.walk=mix(phase,.05f,smooth((launch-4.33f)/1.82f))*tau;
        }else if(h.stationary>.16f){
            // Free the outside boot on a lateral start. The slight forward
            // stagger decides which leg carries the first stride near centre.
            h.leftLead=dot(local,V{1,.644f})>0;
            const float launch=movement.len()*walkSpeed*speed;
            h.walk=steps::entryPhase(local,launch,runBlend(launch),h.leftLead)*tau;
        }
        h.stationary=0;
        const int support=int(h.walk/pi);
        h.walk+=strideAngle(distance,distance/dt,local);
        if(int(h.walk/pi)!=support)
            play(Cue::Foot,h.pos,h.groundSpeed.unit(),int(h.gaitCycle()>=.5f),sat(distance/(dt*walkSpeed)));
    }
    if(h.act==Act::Dash)shatterUrns(h.pos,.86f);
    h.knock*=std::exp(-11*dt);
    if(h.act==Act::Swing && h.progress()>.116f && h.progress()<=.566f){
        const bool heavy=h.combo==3;
        const bool poke=arm==Arm::Meridian&&!heavy;
        const float range=reach(h.combo)+(h.riposte?.39f:0);
        const float extent=poke?range*fall((h.progress()-.14f)*5.7f):range;
        const int base=aspect(arm).damage[h.combo-1]+(has(Gift::Tempo)?8:0)+(h.counter?50:h.riposte?18:0);
        if(!h.flourish){
            h.flourish=true;
            mastery(heavy);
            if(has(Gift::Echo)){
                for(auto& shadow:shadows)if(shadow.delay<=0){
                    shadow={h.pos,h.facing,h.combo,.195f,int(std::lround(.45f*base))};
                    break;
                }
            }
            if(heavy){
                if(has(Gift::Crescent))shoot(h.pos+h.facing*.44f,h.facing*18.6f,105,true,false,Shot::Crescent);
                if(has(Gift::Phantom))scatter(h.pos,h.facing,8,tau,31,Shot::Knife);
                if(has(Gift::Wildfire)){
                    blast(h.pos,3.55f,65,House::Flame);
                    auto* slot=&fires[0];
                    for(auto& f:fires)if(f.life<slot->life)slot=&f;
                    *slot={h.pos,h.pos,2.7f};
                }
            }
        }
        float cosArc=heavy?-1.f:poke?.954f:(h.combo==1?.155f:-.016f);
        float side=h.combo==2?-1.f:1.f;
        float blade=side*cutAngle(h.combo,cutProgress(h.combo,h.progress()));
        for(const auto& pot:pots)if(pot.whole&&(h.pos-pot.pos).len()<extent+.32f&&
            dot((pot.pos-h.pos).unit(),h.facing)>cosArc-.16f)shatterUrns(pot.pos,.11f);
        for(auto& e:foes){
            if(!e.targetable() || e.lastHit==h.serial)continue;
            V diff=e.pos-h.pos;
            float d=diff.len();
            if(d>extent+e.radius||!room.clearLine(h.pos,e.pos,.03f,true))continue;
            V n=diff.unit(h.facing);
            if(d>.88f && dot(n,h.facing)<cosArc-e.radius*(poke?.25f:.6f)/d)continue;
            // A glancing hit on the leading edge lands before one on the return side.
            float angle=std::atan2(side*dot(n,h.facing.right()),dot(n,h.facing));
            if(!poke&&angle+std::atan2(e.radius+.19f,d)<blade && h.progress()<.45f)continue;
            e.lastHit=h.serial;
            bool first=!h.struck;
            bool tip=arm==Arm::Meridian&&d>2.5f;
            int damage=tip?int(std::lround(base*1.35f)):base;
            impact(e,damage,n,heavy?11.2f:arm==Arm::Talons?2.36f:4.15f,heavy);
            if(tip)play(Cue::Shard,e.pos,n,int(Shot::Splinter),.72f);
            onSword(e,first,heavy);
        }
        if(heavy){
            for(auto& b:bolts)if(b.life>0&&!b.ally&&(b.pos-h.pos).len()<range){
                play(Cue::Parry,b.pos,h.facing);
                if(arm==Arm::Dawnfire)shoot(b.pos,-b.vel.unit(-h.facing)*23,38,true,true,Shot::Counter);
                b.life=0;
            }
        }
    }
}

}

namespace vow {
void Battle::shoot(V from,V velocity,int damage,bool ally,bool solar,Shot type,Kind owner){
    for(auto& b:bolts)if(b.life<=0){
        b={};b.pos=from;b.vel=velocity;b.ally=ally;b.solar=solar;
        b.life=ally?.96f:4.6f;b.radius=ally?(type==Shot::Crescent?1.38f:type==Shot::Lance?.62f:.235f):solar?.246f:.211f;
        if(type==Shot::Wheel)b.radius=1.08f;
        if(type==Shot::Guard){b.radius=1.66f;b.life=.43f;}
        if(type==Shot::Comet)b.radius=.47f;
        b.power=damage;b.shot=ally?type:Shot::Enemy;b.owner=owner;
        return;
    }
}
void Battle::projectiles(float dt){
    auto& h=hero;
    for(auto& b:bolts)if(b.life>0){
        b.age+=dt;
        b.life-=dt;
        if(b.returning){
            if((h.pos-b.pos).len()<.51f){b.life=0;continue;}
            b.vel=(h.pos-b.pos).unit()*24.1f;
        }
        V unit=b.vel.unit();
        b.pos+=b.vel*dt;
        bool outside=(b.pos-room.floor.clamp(b.pos,-.34f)).len2()>.0025f;
        bool blocked=!b.returning&&!room.clearLine(b.pos,b.pos,.09f,true);
        bool rebound=!b.returning&&(b.shot==Shot::Wheel||(b.shot==Shot::Lance&&has(Gift::Return)));
        if(outside||blocked||b.life<=0||(rebound&&b.age>=(b.shot==Shot::Wheel?.48f:.56f))){
            if(rebound){
                b.pos=room.floor.clamp(b.pos,.11f);
                b.returning=true;b.hits=0;b.life=1.36f;
                play(Cue::Shower,b.pos,unit,0,.62f);
                continue;
            }
            b.life=0;
            play(Cue::Spark,b.pos,unit,0,b.shot==Shot::Lance?1.2f:.45f,b.solar?Kind::Regent:Kind::Seer);
            continue;
        }
        if(b.ally){
            shatterUrns(b.pos,b.radius);
            if(b.shot==Shot::Wheel||b.shot==Shot::Guard)clearBolts(b.pos,b.radius+.16f);
            for(auto& e:foes){
                if(!e.targetable() || b.hits&(1u<<e.id))continue;
                if((e.pos-b.pos).len2()<sq(e.radius+b.radius)){
                    b.hits|=(1u<<e.id);
                    lanceHit(b,e);
                }
            }
        }else{
            for(int i=0;i<satellites();++i)if((thorn(i)-b.pos).len()<.49f+b.radius){
                play(Cue::Parry,b.pos,unit);
                b.life=0;break;
            }
            if(b.life>0&&(b.pos-h.pos).len2()<sq(b.radius+heroRadius)){
                hurt(b.power,unit,4.9f,b.owner);
                b.life=0;
                play(Cue::Spark,b.pos,unit,0,.76f,b.solar?Kind::Regent:Kind::Seer);
            }
        }
    }
    for(auto& m:marks)if(m.active){
        m.time+=dt;
        if(m.time>=m.delay){
            m.active=false;
            V d=h.pos-m.pos;
            if(d.len()<m.radius+heroRadius*.45f)hurt(m.damage,d.unit(h.facing),7.8f,m.owner);
            play(Cue::Smash,m.pos,{},1,m.radius,m.owner);
            trauma=std::max(trauma,.42f);
        }
    }
    for(auto& ring:rings)if(ring.live){
        ring.t+=dt;
        if(ring.t<0)continue;
        float radius=ringRadius(ring);
        if(radius>23){ring.live=false;continue;}
        V diff=h.pos-ring.pos;
        if(!ring.connected&&std::abs(diff.len()-radius)<.49f){
            ring.connected=true;
            hurt(14,diff.unit(h.facing),6.2f,ring.kind);
        }
    }
}
}
