#include "combat.hpp"

namespace vow {
namespace {
constexpr float walkSpeed=6.75f;
constexpr float slashTimes[]={.292f,.275f,.436f};
constexpr int slashDamage[]={24,29,44};
void decay(float& x,float dt){x=std::max(0.f,x-dt);}
}

float areaRadius(const Foe& e){
    return e.move==Move::Quake?(e.angry?3.92f:3.58f):2.39f;
}
float laneWidth(const Foe& e){
    return e.boss()?1.17f:.69f;
}
const char* waveName(int w){
    switch(w){
    case 1:return "THE HUNT";
    case 2:return "IRON AND ASH";
    case 3:return "THE UNBOUND";
    default:return "THE LAST SEAL";
    }
}
Foe* Battle::boss(){
    for(auto& e:foes)if(e.boss()&&e.alive())return &e;
    return nullptr;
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
void Battle::start(){
    *this=Battle{};
    events.reserve(64);
    startWave(1);
}
void Battle::spawn(Kind kind,V pos,float delay){
    for(auto& e:foes){
        if(e.alive())continue;
        int id=int(&e-foes.data());
        e={};
        e.id=id;e.kind=kind;
        switch(kind){
        case Kind::Hound:e.hp=58;e.radius=.49f;break;
        case Kind::Seer:e.hp=84;e.radius=.46f;break;
        case Kind::Titan:e.hp=175;e.radius=.72f;break;
        case Kind::Regent:e.hp=1120;e.radius=.98f;e.size=1.36f;break;
        }
        // Never materialize on top of a player waiting for the next gate.
        if((hero.pos-pos).len()<2.65f)pos=-pos*.89f;
        e.pos=inside(pos,e.radius+.06f);
        e.maxHp=e.hp;
        e.facing=(hero.pos-e.pos).unit({0,-1});
        e.walk=dice.unit()*tau;
        e.delay=.15f+id*.058f;
        e.enter(State::Arrival,e.boss()?1.65f:.78f);
        e.time=-delay;
        ++waveCount;
        return;
    }
}
void Battle::startWave(int number){
    wave=number;
    waveKills=waveCount=0;
    waveAge=rest=0;
    foes={};bolts={};marks={};
    switch(wave){
    case 1:
        spawn(Kind::Hound,{-5.5f,1.3f},0);
        spawn(Kind::Hound,{5.8f,2.4f},.23f);
        spawn(Kind::Hound,{1.44f,6.27f},.55f);
        spawn(Kind::Seer,{-4.56f,5.9f},1.26f);
        break;
    case 2:
        spawn(Kind::Titan,{0,5.87f},0);
        spawn(Kind::Seer,{-7.38f,4.52f},.17f);
        spawn(Kind::Hound,{7.55f,-3.69f},.34f);
        spawn(Kind::Hound,{-7.1f,-4.65f},.59f);
        spawn(Kind::Seer,{8.38f,4.03f},1.25f);
        break;
    case 3:
        spawn(Kind::Hound,{-7.7f,.13f},0);
        spawn(Kind::Titan,{4.4f,5.61f},.2f);
        spawn(Kind::Hound,{7.73f,-2.36f},.49f);
        spawn(Kind::Seer,{-4.2f,6.4f},.8f);
        spawn(Kind::Titan,{-3.54f,-5.75f},1.07f);
        spawn(Kind::Seer,{7.17f,4.69f},1.52f);
        spawn(Kind::Hound,{2.75f,-6.59f},3.66f);
        break;
    case 4:
        spawn(Kind::Regent,{0,4.44f},0);
        break;
    }
    play(Cue::Wave,{}, {},wave);
}

void Battle::act(const Input& in,float dt){
    auto& h=hero;
    decay(h.comboTime,dt);decay(h.invuln,dt);decay(h.dashLock,dt);decay(h.special,dt);
    decay(h.hit,dt);decay(h.stagger,dt);
    h.dodge=std::min(2.f,h.dodge+dt/dashRefill);
    V movement=in.move.len2()>1?in.move.unit():in.move;
    if(in.aim.len2()>.035f) h.seek=in.aim.unit();
    else if(movement.len2()>.04f)h.seek=movement.unit();
    h.time+=dt;
    if(h.act!=Act::Free&&h.time>=h.duration)h.act=Act::Free;
    if(h.dashBuffer>0 && h.dodge>=1 && h.dashLock<=0){
        h.act=Act::Dash;
        h.dodge-=1;h.dashLock=.24f;h.dashBuffer=0;
        h.time=0;h.duration=dashTime;
        h.dashDir=movement.unit(h.seek);h.facing=h.dashDir;
        h.invuln=std::max(h.invuln,.249f);
        h.stagger=0;h.knock={};h.evaded=false;
        play(Cue::Dash,h.pos,h.facing);
    }
    bool canAct=h.act==Act::Free&&h.stagger<=0;
    if(h.specialBuffer>0 && h.special<=0 && h.stagger<=0 &&
        (canAct||(h.act==Act::Swing&&h.progress()>.56f))){
        h.act=Act::Cast;h.time=0;h.duration=.26f;
        h.specialBuffer=0;h.special=lanceRefill;h.struck=false;h.facing=h.seek;
        play(Cue::Lance,h.pos,h.facing);
    }else if(canAct&&(in.attack||h.attackBuffer>0)){
        h.act=Act::Swing;
        h.combo=h.comboTime>0?h.combo%3+1:1;
        h.comboTime=slashTimes[h.combo-1]+.53f;
        h.time=0;h.duration=slashTimes[h.combo-1];h.attackBuffer=0;
        h.facing=h.seek;h.serial++;h.struck=false;
        play(Cue::Swipe,h.pos,h.facing,h.combo);
    }
    decay(h.attackBuffer,dt);decay(h.specialBuffer,dt);decay(h.dashBuffer,dt);
    V displacement{};
    float speed=h.stagger>0?.31f:1;
    if(h.act==Act::Dash){
        float p=h.progress();
        speed=0;
        float next=sat((h.time+dt)/dashTime);
        displacement=h.dashDir*((1.30f-.30f*(p+next))*(next-p)*4.06f);
    } else if(h.act==Act::Swing){
        float p=h.progress();
        speed=p>.57f?.79f:.42f;
        if(p<.44f)displacement=h.facing*((1-p/.44f)*dt*(h.combo==3?8.3f:10.4f));
    } else if(h.act==Act::Cast){
        speed=.54f;
        if(h.time>.071f&&!h.struck){
            h.struck=true;
            shoot(h.pos+h.facing*.19f,h.facing*27.6f,71,true,true);
            h.knock-=h.facing*2.35f;
            trauma=std::max(trauma,.26f);
        }
    } else h.facing=h.seek;
    h.velocity=mix(h.velocity,movement*(walkSpeed*speed),approach(33,dt));
    if(h.act==Act::Dash)h.velocity={};
    float oldWalk=h.walk;
    h.walk+=h.velocity.len()*2.68f*dt;
    if(int(h.walk/pi)!=int(oldWalk/pi))play(Cue::Foot,h.pos,h.facing);
    h.pos=inside(h.pos+displacement+(h.velocity+h.knock)*dt,heroRadius);
    h.knock*=std::exp(-11*dt);
    if(h.act==Act::Swing && h.progress()>.116f && h.progress()<=.566f){
        const bool heavy=h.combo==3;
        float reach=heavy?3.02f:2.66f;
        float cosArc=heavy?-1.f:(h.combo==1?.155f:-.016f);
        float side=h.combo==2?-1.f:1.f;
        float blade=side*cutAngle(h.combo,cutProgress(h.combo,h.progress()));
        for(auto& e:foes){
            if(!e.targetable() || e.lastHit==h.serial)continue;
            V diff=e.pos-h.pos;
            float d=diff.len();
            if(d>reach+e.radius)continue;
            V n=diff.unit(h.facing);
            if(d>.88f && dot(n,h.facing)<cosArc-e.radius*.6f/d)continue;
            // A glancing hit on the leading edge lands before one on the return side.
            float angle=std::atan2(side*dot(n,h.facing.right()),dot(n,h.facing));
            if(angle+std::atan2(e.radius+.19f,d)<blade && h.progress()<.45f)continue;
            e.lastHit=h.serial;
            impact(e,slashDamage[h.combo-1],n,heavy?11.2f:4.15f,heavy);
        }
        if(heavy){
            for(auto& b:bolts)if(b.life>0&&!b.ally&&(b.pos-h.pos).len()<reach){
                play(Cue::Parry,b.pos,h.facing);
                b.life=0;
            }
        }
    }
}

void Battle::impact(Foe& e,int damage,V d,float force,bool heavy,bool bolt){
    auto& h=hero;
    e.hp=std::max(0,e.hp-damage);
    e.hit=.15f;e.flash=.095f;
    float mass=e.boss()?.055f:e.kind==Kind::Titan?.32f:1;
    if(e.state==State::Windup||e.state==State::Rush)mass*=.15f;
    e.knock+=d*(mass*force);
    hits++;
    play(bolt?Cue::LanceHit:Cue::Impact,e.pos-d*e.radius*.59f,d,damage,heavy?1.38f:.92f,e.kind);
    bool fatal=e.hp==0;
    if(!bolt&&!h.struck){
        freeze=std::max(freeze,heavy?.064f:.036f);
        h.struck=true;
    }
    if(bolt&&freeze<=0)freeze=.024f;
    trauma=std::max(trauma,heavy?.54f:.315f);
    if(fatal){
        e.enter(State::Dead,.4f);
        ++kills;++waveKills;
        play(Cue::Vanquish,e.pos,d,0,e.boss()?2.45f:e.kind==Kind::Titan?1.42f:1,e.kind);
        trauma=std::max(trauma,e.boss()?.86f:.51f);
        if(e.boss()){
            freeze=.115f;
            for(auto& other:foes)if(other.alive()){
                play(Cue::Vanquish,other.pos,d,0,.91f,other.kind);
                other.enter(State::Dead);
                kills++;waveKills++;
            }
        }
    }else if(!e.boss() && e.kind!=Kind::Titan &&
        (heavy || (e.state!=State::Windup&&e.state!=State::Rush))){
        e.enter(State::Flinch,heavy?.315f:.14f);
        e.delay=std::max(e.delay,.18f);
    }
}
bool Battle::hurt(int damage,V d,float force){
    auto& h=hero;
    if(h.hp<=0)return false;
    if(h.invuln>0){
        if(!h.evaded&&h.dashLock>0){
            h.evaded=true;perfect++;
            h.special=std::max(0.f,h.special-1.42f);
            play(Cue::Evade,h.pos,h.dashDir);
            freeze=std::max(freeze,.033f);
        }
        return false;
    }
    h.hp=std::max(0,h.hp-damage);
    h.invuln=.68f;h.stagger=.115f;h.hit=.34f;
    h.knock=d*force;
    damageTaken+=damage;
    trauma=std::max(trauma,.66f);
    freeze=std::max(freeze,.057f);
    play(Cue::Hurt,h.pos,d,damage);
    return true;
}
void Battle::shoot(V from,V velocity,int damage,bool ally,bool solar){
    for(Bolt& b:bolts)if(b.life<=0){
        b={};b.pos=from;b.vel=velocity;b.ally=ally;b.solar=solar;
        b.life=ally?.92f:4.6f;b.radius=ally?.62f:solar?.246f:.211f;b.power=damage;
        return;
    }
}
void Battle::mark(V p,float delay,float radius){
    for(auto& m:marks)if(!m.active){
        m={inside(p,.15f),0,delay,radius,true};
        return;
    }
}

void Battle::choose(Foe& e){
    const V delta=hero.pos-e.pos;
    const float d=delta.len();
    e.facing=delta.unit(e.facing);e.origin=e.pos;e.dest=hero.pos;
    e.vel={};e.connected=false;e.knock={};
    float duration=.54f;
    if(e.kind==Kind::Hound){
        e.move=Move::Bite;
        e.dest=inside(e.pos+e.facing*std::clamp(d+1.f,2.4f,5.25f),e.radius);
        duration=.51f;
    }else if(e.kind==Kind::Seer){
        e.move=Move::Fan;
        duration=.91f;
    }else if(e.kind==Kind::Titan){
        e.move=Move::Hammer;
        e.dest=inside(e.pos+e.facing*std::clamp(d,.91f,2.2f),.2f);
        duration=1.04f;
    }else{
        static constexpr Move pattern[]={Move::Dash,Move::Quake,Move::Nova,Move::Judgment,Move::Dash,Move::Nova,Move::Quake};
        e.move=pattern[e.cycles%7];
        if(e.move==Move::Quake && d>5.9f)e.move=Move::Dash;
        switch(e.move){
        case Move::Dash:
            e.dest=inside(e.pos+e.facing*std::clamp(d+2.31f,4.6f,11.8f),e.radius);
            duration=.76f;
            break;
        case Move::Quake:
            e.dest=inside(e.pos+e.facing*std::clamp(d,.6f,2.35f),.2f);
            duration=.97f;
            break;
        case Move::Nova: duration=.94f;break;
        case Move::Judgment:
            duration=1.21f;
            mark(hero.pos,duration,1.93f);
            for(int i=0;i<6;++i)mark(hero.pos+dir(tau*i/6+e.walk)*3.94f,duration+.19f,1.65f);
            if(e.angry){
                mark(hero.pos+hero.velocity*.41f,duration+.59f,2.14f);
                mark(e.pos,duration+.49f,2.61f);
            }
            break;
        default:break;
        }
    }
    if(e.angry&&e.move!=Move::Judgment)duration*=.83f;
    ++e.cycles;
    e.enter(State::Windup,duration);
    play(Cue::Warn,e.pos,e.facing,int(e.move),duration,e.kind);
}
void Battle::release(Foe& e){
    float recovery=.86f;
    V d=e.facing;
    switch(e.move){
    case Move::Bite:case Move::Dash:
        e.enter(State::Rush,e.boss()?.306f:.218f);
        e.origin=e.pos;
        play(Cue::Pounce,e.pos,d,0,e.boss()?1.86f:1,e.kind);
        return;
    case Move::Fan:
        for(int i=-1;i<=1;i++)shoot(e.pos+d*.37f,d.rot(i*.246f)*5.64f,9);
        play(Cue::Cast,e.pos,d,0,1,e.kind);
        recovery=.63f;
        break;
    case Move::Hammer:case Move::Quake:{
        float r=areaRadius(e);
        V delta=hero.pos-e.dest;
        if(delta.len()<r+heroRadius*.45f)hurt(e.boss()?23:18,delta.unit(d),e.boss()?12.f:9.6f);
        play(Cue::Smash,e.dest,d,0,r,e.kind);
        trauma=std::max(trauma,e.boss()?.56f:.41f);
        if(e.angry)for(int i=0;i<10;i++){
            V v=dir(tau*i/10+d.angle());
            shoot(e.dest+v*.49f,v*5.2f,9,false,true);
        }
        recovery=1.025f;
        break;
    }
    case Move::Nova:{
        int n=e.angry?18:13;
        for(int i=0;i<n;++i){
            V v=d.rot(tau*i/n);
            shoot(e.pos+v*.68f,v*(e.angry?6.13f:5.27f),11,false,true);
        }
        play(Cue::Cast,e.pos,d,0,1.66f,e.kind);
        trauma=std::max(trauma,.41f);
        break;
    }
    case Move::Judgment:recovery=.97f;break;
    }
    e.enter(State::Recover,recovery*(e.angry?.68f:1));
}

void Battle::stepFoe(Foe& e,float dt){
    if(!e.alive())return;
    if(e.state==State::Arrival&&e.time<=0&&e.time+dt>0)play(Cue::Spawn,e.pos,e.facing,0,e.size,e.kind);
    e.time+=dt;
    decay(e.delay,dt);decay(e.flash,dt);decay(e.hit,dt);
    V to=hero.pos-e.pos;
    float dist=to.len();
    V n=to.unit(e.facing);
    e.knock*=std::exp(-9.8f*dt);
    if(e.state!=State::Rush&&e.state!=State::Windup)e.pos+=e.knock*dt;
    if(e.boss()&&!e.angry && e.hp<=e.maxHp/2){
        e.angry=true;
        enraged=true;
        play(Cue::Fury,e.pos,e.facing,0,2,e.kind);
        trauma=.7f;
        spawn(Kind::Hound,{-7.7f,4.4f},.23f);
        spawn(Kind::Hound,{7.7f,4.4f},.49f);
    }
    switch(e.state){
    case State::Arrival:
        if(e.time>=e.duration){e.enter(State::Track); e.delay=.24f+.065f*e.id;}
        break;
    case State::Track:{
        float strafe=(e.id%2==0?1.f:-1.f);
        e.facing=dir(e.facing.angle()+wrapAngle(n.angle()-e.facing.angle())*approach(15,dt));
        V desired;
        bool ready=false;
        if(e.kind==Kind::Seer){
            float range=std::clamp((dist-6.37f)*.7f,-1.f,1.f);
            V v=n*range+n.right()*(strafe*.49f*std::cos(.94f*clock+e.id));
            if((inside(e.pos+v*.38f,.71f)-(e.pos+v*.38f)).len()>.13f)v=n*.22f-n.right()*(strafe*.83f);
            desired=v*2.17f;
            ready=dist<15.2f;
        }else if(e.kind==Kind::Titan){
            desired=n*(dist<1.53f?.08f:1.96f);
            ready=dist<3.41f;
        }else if(e.kind==Kind::Hound){
            desired=dist<1.38f?n.right()*strafe*1.56f:
                (n+n.right()*(strafe*.28f*std::sin(e.walk*.33f+e.id))).unit()*3.89f;
            ready=dist<4.64f;
            // Keep a pair of dogs from starting the same charge on the same tick.
            if(ready)for(auto& ally:foes)if(ally.kind==Kind::Hound&&ally.state==State::Windup&&ally.time<.21f)ready=false;
        }else{
            desired=n*(dist<1.86f?.32f:e.angry?4.25f:3.26f);
            ready=true;
        }
        e.vel=mix(e.vel,desired,approach(11,dt));
        e.walk+=e.vel.len()*(e.kind==Kind::Hound?3.5f:2.27f)*dt;
        e.pos=inside(e.pos+e.vel*dt,e.radius);
        if(e.delay<=0&&ready)choose(e);
        break;
    }
    case State::Windup:
        if(e.time>=e.duration)release(e);
        break;
    case State::Rush:{
        float t=e.progress();
        e.pos=mix(e.origin,e.dest,t*t*(3-2*t));
        e.walk+=24*dt;
        V offset=hero.pos-e.pos;
        if(!e.connected && offset.len()<laneWidth(e)+heroRadius*.7f){
            e.connected=true;
            hurt(e.boss()?19:10,e.facing,e.boss()?10.6f:6.7f);
        }
        if(e.time>=e.duration)e.enter(State::Recover,e.boss()?(e.angry?.46f:.64f):.67f);
        break;
    }
    case State::Flinch:case State::Recover:
        if(e.time>=e.duration){
            if(e.state==State::Recover)e.delay=e.boss()?(e.angry?.19f:.33f):
              e.kind==Kind::Seer?1.27f:e.kind==Kind::Titan?.59f:.48f;
            e.enter(State::Track);
        }
        break;
    default:break;
    }
    e.pos=inside(e.pos,e.radius);
}
void Battle::projectiles(float dt){
    auto& h=hero;
    for(auto& b:bolts)if(b.life>0){
        b.age+=dt;
        b.life-=dt;
        V unit=b.vel.unit();
        b.pos+=b.vel*dt;
        if((b.pos-inside(b.pos,-.35f)).len2()>.0025f){
            b.life=0;
            play(Cue::Spark,b.pos,unit,0,b.ally?1.2f:.45f,b.solar?Kind::Regent:Kind::Seer);
            continue;
        }
        if(b.ally){
            for(auto& e:foes){
                if(!e.targetable() || b.hits&(1u<<e.id))continue;
                if((e.pos-b.pos).len2()<sq(e.radius+b.radius)){
                    b.hits|=(1u<<e.id);
                    impact(e,b.power,unit,8.2f,true,true);
                }
            }
        }else if((b.pos-h.pos).len2()<sq(b.radius+heroRadius)){
            hurt(b.power,unit,4.9f);
            b.life=0;
            play(Cue::Spark,b.pos,unit,0,.76f,b.solar?Kind::Regent:Kind::Seer);
        }
    }
    for(auto& m:marks)if(m.active){
        m.time+=dt;
        if(m.time>=m.delay){
            m.active=false;
            V d=h.pos-m.pos;
            if(d.len()<m.radius+heroRadius*.45f)hurt(16,d.unit(h.facing),7.8f);
            play(Cue::Smash,m.pos,{},1,m.radius,Kind::Regent);
            trauma=std::max(trauma,.42f);
        }
    }
}
void Battle::separate(){
    for(auto& a:foes){
        if(!a.targetable()||a.state==State::Rush)continue;
        bool fixed=a.state==State::Windup;
        if(hero.act!=Act::Dash&&hero.dashLock<.015f){
            V d=a.pos-hero.pos;
            float diff=a.radius+heroRadius-d.len();
            if(diff>0){
                V off=d.unit(a.facing)*diff;
                float ratio=fixed?1.f:a.boss()?.85f:a.kind==Kind::Titan?.66f:.23f;
                hero.pos-=off*ratio;
                a.pos+=off*(1-ratio);
            }
        }
        for(auto& b:foes){
            if(b.id<=a.id||!b.targetable()||b.state==State::Rush)continue;
            V d=b.pos-a.pos;
            float overlap=b.radius+a.radius+.19f-d.len();
            if(overlap<=0)continue;
            V half=d.unit(dir(float(a.id)))*(overlap*.48f);
            if(!fixed)a.pos-=half;
            if(b.state!=State::Windup)b.pos+=half;
        }
        a.pos=inside(a.pos,a.radius);
    }
    hero.pos=inside(hero.pos,heroRadius);
}
void Battle::complete(){
    if(hero.hp<=0){
        result=Result::Defeat;
        play(Cue::Lose,hero.pos,hero.facing);
        return;
    }
    for(auto& e:foes)if(e.alive())return;
    bolts={};marks={};
    if(wave==waves){
        result=Result::Victory;
        play(Cue::Win,hero.pos,hero.facing);
    }else{
        rest=2.24f;
        int n=std::min(maxHealth-hero.hp,wave==3?27:16);
        hero.hp+=n;
        hero.special=0;hero.dodge=2;
        heal=n>0?1.75f:0;
        play(Cue::Clear,hero.pos,{},n);
    }
}
void Battle::advance(const Input& in){
    clock+=tick;
    decay(trauma,tick*2.94f);
    if(result!=Result::Active){
        decay(hero.hit,tick);
        decay(freeze,tick);
        if(freeze<=0&&hero.act!=Act::Free){
            hero.time+=tick*(result==Result::Defeat?1.56f:.67f);
            if(hero.time>=hero.duration)hero.act=Act::Free;
        }
        hero.velocity*=std::exp(-12*tick);
        ending+=tick;
        return;
    }
    time+=tick;
    auto& h=hero;
    if(in.attackPressed)h.attackBuffer=.184f;
    if(in.dash)h.dashBuffer=.147f;
    if(in.special)h.specialBuffer=.26f;
    // Edge-triggered input goes into the buffer even during impact freeze.
    if(freeze>0){decay(freeze,tick);return;}
    waveAge+=tick;
    decay(heal,tick);
    rage=mix(rage,enraged?1.f:0.f,approach(2,tick));
    act(in,tick);
    if(rest>0){
        decay(rest,tick);
        projectiles(tick);
        if(rest<=0)startWave(wave+1);
        return;
    }
    for(auto& e:foes)stepFoe(e,tick);
    projectiles(tick);
    separate();
    complete();
}
}
