#include "combat.hpp"

namespace vow {
namespace {
void fade(float& t,float delta){t=std::max(0.f,t-delta);}
}
void Battle::spawn(Kind kind,V pos,float delay,bool elite){
    for(auto& e:foes){
        if(e.alive())continue;
        int id=int(&e-foes.data());
        e={};
        e.id=id;e.kind=kind;
        switch(kind){
        case Kind::Hound:e.hp=58;e.radius=.49f;break;
        case Kind::Seer:e.hp=84;e.radius=.46f;break;
        case Kind::Titan:e.hp=175;e.radius=.72f;break;
        case Kind::Regent:e.hp=8120;e.radius=.98f;e.size=1.36f;break;
        case Kind::Harpy:e.hp=76;e.radius=.48f;break;
        case Kind::Ward:e.hp=159;e.radius=.68f;break;
        case Kind::Reaper:e.hp=120;e.radius=.6f;break;
        case Kind::Warden:e.hp=2280;e.radius=1.06f;e.size=1.32f;break;
        case Kind::Oracle:e.hp=4830;e.radius=.84f;e.size=1.49f;break;
        }
        float growth=e.boss()?1:1+.48f*room.realm()+.032f*(wave-1);
        e.hp=int(e.hp*growth*(1+.14f*heat)+.5f);
        if(elite){
            e.elite=true;e.size*=1.17f;e.radius*=1.17f;
            e.armor=e.armorMax=int(e.hp*.64f);
        }
        if((hero.pos-pos).len()<2.65f)pos=-pos*.89f;
        e.pos=room.resolve(pos,e.radius+.06f);
        e.maxHp=e.hp;
        e.facing=(hero.pos-e.pos).unit({0,-1});
        e.walk=dice.unit()*tau;
        e.delay=.15f+id*.058f;
        e.enter(State::Arrival,e.boss()?1.02f:.78f);
        e.time=-delay;
        ++waveCount;
        return;
    }
}
void Battle::reinforce(){
    static constexpr Kind decks[][7]={
        {Kind::Seer,Kind::Hound,Kind::Titan,Kind::Harpy,Kind::Hound,Kind::Reaper,Kind::Hound},
        {Kind::Titan,Kind::Harpy,Kind::Reaper,Kind::Seer,Kind::Harpy,Kind::Hound,Kind::Titan},
        {Kind::Reaper,Kind::Hound,Kind::Seer,Kind::Harpy,Kind::Reaper,Kind::Titan,Kind::Titan}
    };
    Dice rng{branchSeed(room.seed,wave,13)};
    int shift=rng.index(7);
    for(int i=0;i<reserves;i++){
        V p{};
        float best=-1;
        for(int k=0;k<32;k++){
            V trial=room.resolve({rng.sym()*room.floor.x,rng.sym()*room.floor.z},1);
            float score=std::min(5.f,(trial-hero.pos).len()-2.35f);
            for(auto& e:foes)if(e.alive())score=std::min(score,(trial-e.pos).len());
            if(score>best){best=score;p=trial;}
        }
        spawn(decks[room.realm()][(i+shift)%7],p,.24f+i*.29f,i==0&&room.type==RoomType::Champion);
    }
    reserves=0;
    play(Cue::Drop,{},hero.facing);
}
int Battle::sentinels()const{
    int n=0;
    for(const auto& e:foes)if(e.alive()&&!e.boss())++n;
    return n;
}
void Battle::seal(Foe& e){
    e.angry=true;e.bound=true;enraged=true;
    e.enter(State::Recover,1);
    e.vel=e.knock={};e.chill=e.burn=0;
    play(Cue::Fury,e.pos,e.facing,0,2,e.kind);
    trauma=.7f;freeze=.107f;
    marks={};rings={};omen={};nextOmen=.61f;clearBolts(e.pos,28);
    hero.knock=(hero.pos-e.pos).unit(-e.facing)*21;
    hero.invuln=std::max(hero.invuln,.44f);
    if(e.kind==Kind::Warden){
        spawn(Kind::Hound,{-7.7f,4.4f},.23f,true);
        spawn(Kind::Hound,{7.7f,4.4f},.49f,true);
    }else if(e.kind==Kind::Oracle){
        spawn(Kind::Harpy,{-7.7f,4.4f},.13f);
        spawn(Kind::Harpy,{7.7f,4.4f},.34f);
        spawn(Kind::Ward,{0,-6.8f},.58f);
    }else{
        spawn(Kind::Ward,{-6.7f,4.4f},.21f);
        spawn(Kind::Ward,{6.7f,4.4f},.32f);
        spawn(Kind::Reaper,{-4.1f,-4.75f},.39f,true);
        spawn(Kind::Titan,{4.1f,-4.75f},.59f);
    }
}

void Battle::mark(V p,float delay,float radius,Kind owner,int damage){
    for(auto& m:marks)if(!m.active){
        m={room.resolve(p,.11f),0,delay,radius,true,owner,damage};
        return;
    }
}
void Battle::choose(Foe& e){
    const V delta=hero.pos-e.pos;
    const float d=delta.len();
    e.facing=delta.unit(e.facing);e.origin=e.pos;e.dest=hero.pos;
    e.vel={};e.connected=false;e.knock={};
    float duration=.54f;
    switch(e.kind){
    case Kind::Hound:e.move=Move::Bite;break;
    case Kind::Seer:e.move=Move::Fan;break;
    case Kind::Titan:e.move=Move::Hammer;break;
    case Kind::Harpy:e.move=(e.cycles&1)?Move::Fan:Move::Dive;break;
    case Kind::Ward:e.move=Move::Hex;break;
    case Kind::Reaper:e.move=e.cycles%2&&d>3.64f?Move::Dive:Move::Sweep;break;
    case Kind::Warden:{
        static constexpr Move plan[]={Move::Dash,Move::Sweep,Move::Quake,Move::Dash,Move::Quake,Move::Surge};
        e.move=plan[e.cycles%6];break;
    }
    case Kind::Oracle:{
        static constexpr Move plan[]={Move::Surge,Move::Fan,Move::Whirlpool,Move::Orbit,Move::Surge,Move::Whirlpool};
        e.move=plan[e.cycles%6];break;
    }
    case Kind::Regent:{
        static constexpr Move plan[]={Move::Dash,Move::Quake,Move::Nova,Move::Judgment,Move::Dash,Move::Orbit,Move::Sweep};
        e.move=plan[e.cycles%7];break;
    }
    }
    if(e.move==Move::Quake&&d>6.27f)e.move=Move::Dash;
    if(e.boss()&&e.move==Move::Sweep&&d>5.16f)e.move=Move::Surge;
    switch(e.move){
    case Move::Bite:
        e.dest=room.resolve(e.pos+e.facing*std::clamp(d+1.f,2.4f,5.25f),e.radius);
        duration=.51f;break;
    case Move::Dive:
        e.dest=room.resolve(e.pos+e.facing*std::clamp(d+1.6f,3.8f,9.3f),e.radius);
        duration=.74f;break;
    case Move::Fan:duration=e.boss()?.72f:.91f;break;
    case Move::Hammer:
        e.dest=room.resolve(e.pos+e.facing*std::clamp(d,.91f,2.2f),.2f);
        duration=1.04f;break;
    case Move::Dash:
        e.dest=room.resolve(e.pos+e.facing*std::clamp(d+2.31f,4.6f,12.41f),e.radius);
        duration=.76f;break;
    case Move::Sweep:duration=e.boss()?.96f:.81f;e.dest=e.pos;break;
    case Move::Quake:
        e.dest=room.resolve(e.pos+e.facing*std::clamp(d,.6f,2.35f),.2f);
        duration=.97f;break;
    case Move::Nova:duration=.94f;break;
    case Move::Orbit:duration=1.03f;break;
    case Move::Surge:e.dest=e.pos;duration=.94f;break;
    case Move::Hex:
        duration=1.15f;
        mark(hero.pos,duration,1.73f,e.kind,13);
        if(room.realm()>0)mark(hero.pos+hero.velocity*.51f,duration+.39f,1.68f,e.kind,13);
        break;
    case Move::Whirlpool:
        duration=1.02f;
        mark(hero.pos,duration,1.84f,e.kind,14);
        for(int i=0;i<8;i++)mark(hero.pos+dir(tau*i/8+clock)*4.18f,duration+.12f*i,1.78f,e.kind,14);
        if(e.angry)mark(hero.pos+hero.velocity*.63f,duration+.78f,2.1f,e.kind,15);
        break;
    case Move::Judgment:
        duration=1.21f;
        mark(hero.pos,duration,1.93f,e.kind);
        for(int i=0;i<6;++i)mark(hero.pos+dir(tau*i/6+e.walk)*3.94f,duration+.19f,1.65f,e.kind);
        if(e.angry){
            mark(hero.pos+hero.velocity*.41f,duration+.59f,2.14f,e.kind);
            mark(e.pos,duration+.49f,2.61f,e.kind);
        }
        break;
    }
    if(e.move!=Move::Judgment&&e.move!=Move::Hex&&e.move!=Move::Whirlpool)
        duration*=(e.angry?.83f:e.elite?.93f:1)*(1-.035f*heat);
    ++e.cycles;
    e.enter(State::Windup,duration);
    play(Cue::Warn,e.pos,e.facing,int(e.move),duration,e.kind);
}

void Battle::release(Foe& e){
    float recovery=.86f;
    V d=e.facing;
    auto radial=[&](V from,int count,float speed,int damage,float offset=0){
        for(int i=0;i<count;++i){
            V n=d.rot(tau*i/count+offset);
            shoot(from+n*.64f,n*speed,damage,false,true,Shot::Enemy,e.kind);
        }
    };
    auto sendRing=[&](V p,float delay){
        for(auto& r:rings)if(!r.live){
            r={p,-delay,true,false,e.kind};return;
        }
    };
    switch(e.move){
    case Move::Bite:case Move::Dash:case Move::Dive:
        e.enter(State::Rush,e.boss()?.306f:e.move==Move::Dive?.29f:.218f);
        e.origin=e.pos;
        play(Cue::Pounce,e.pos,d,0,e.boss()?1.86f:1,e.kind);
        return;
    case Move::Fan:{
        int n=e.boss()?(e.angry?5:4):e.elite?2:1;
        float speed=e.boss()?7.4f:e.kind==Kind::Harpy?6.6f:5.64f;
        for(int i=-n;i<=n;i++)shoot(e.pos+d*.37f,d.rot(i*.246f)*speed,e.boss()?13:9,
            false,e.boss(),Shot::Enemy,e.kind);
        play(Cue::Cast,e.pos,d,0,1,e.kind);recovery=.63f;
        break;
    }
    case Move::Hammer:case Move::Quake:case Move::Sweep:{
        float r=areaRadius(e);
        V delta=hero.pos-e.dest;
        int damage=e.boss()?23:e.kind==Kind::Reaper?14:18;
        if(delta.len()<r+heroRadius*.45f)hurt(damage,delta.unit(d),e.boss()?12.f:9.6f,e.kind);
        play(Cue::Smash,e.dest,d,e.move==Move::Sweep?2:0,r,e.kind);
        trauma=std::max(trauma,e.boss()?.56f:.41f);
        if(e.angry||e.elite)radial(e.dest,e.boss()?10:6,5.2f,9);
        if(e.kind==Kind::Warden&&e.move==Move::Quake)sendRing(e.dest,.12f);
        recovery=e.move==Move::Sweep?.77f:1.025f;
        break;
    }
    case Move::Nova:case Move::Orbit:{
        int n=e.angry?18:13;
        bool orbit=e.move==Move::Orbit;
        radial(e.pos,n,orbit?6.28f:e.angry?6.13f:5.27f,11);
        if(orbit)radial(e.pos,n,3.61f,10,pi/n);
        play(Cue::Cast,e.pos,d,0,1.66f,e.kind);
        trauma=std::max(trauma,.41f);
        break;
    }
    case Move::Surge:
        sendRing(e.pos,0);
        if(e.angry)sendRing(e.pos,.81f);
        play(Cue::Smash,e.pos,d,1,1.47f,e.kind);
        recovery=.85f;break;
    case Move::Whirlpool:{
        V p=room.resolve(e.pos*-1.54f,e.radius+.67f);
        if((p-hero.pos).len()<3.54f||(p-e.pos).len()<4.25f)
            p=room.resolve(-hero.pos.unit({0,-1})*6.38f,1.2f);
        play(Cue::Blink,e.pos,p-e.pos);
        e.pos=p;recovery=.62f;break;
    }
    case Move::Hex:recovery=1.26f;break;
    case Move::Judgment:recovery=.97f;break;
    }
    e.enter(State::Recover,recovery*(e.angry?.59f:e.boss()?.83f:1));
}

// Resolve the actual impulse before the enemy tries to steer or the crowd moves.
// Only the inward part of a launch can cause a slam. A glancing scrape, a push
// from another foe or the edge of a shallow pool never counts as a wall.
bool Battle::push(Foe& e,float dt){
    e.knock*=std::exp(-9.8f*dt);
    if(e.state==State::Rush||e.state==State::Windup){e.flight=0;return false;}
    V next=e.pos+e.knock*dt;
    if(e.flight<=0){e.pos=next;return false;}
    fade(e.flight,dt);
    e.pos=room.resolve(next,e.radius);
    if(hero.hp<=0)return false;
    shatterUrns(e.pos,e.radius+.084f);
    V correction=e.pos-next;
    if(correction.len2()<1.e-9f)return false;
    V normal=correction.unit();
    if(dot(normal,e.knock)>-1.72f)return false;
    e.flight=0;
    bool edge=(room.floor.clamp(next,e.radius)-next).len2()>1.e-9f;
    if(!edge&&room.clearLine(next,next,e.radius,true))return false;
    e.vel={};
    e.knock=normal*4.68f;
    inflict(e,34,normal,0,Cause::Wall,true);
    if(e.alive())e.enter(State::Flinch,.41f);
    trauma=std::max(trauma,.53f);
    freeze=std::max(freeze,.043f);
    addCharge(5);
    return true;
}

void Battle::stepFoe(Foe& e,float dt){
    if(!e.alive())return;
    if(e.state==State::Arrival&&e.time<=0&&e.time+dt>0)play(Cue::Spawn,e.pos,e.facing,0,e.size,e.kind);
    fade(e.flash,dt);fade(e.hit,dt);fade(e.chill,dt);fade(e.frozen,dt);
    if(e.frozen>0)return;
    if(e.chill>0)dt*=.65f;
    e.time+=dt;
    fade(e.delay,dt);
    V to=hero.pos-e.pos;
    float dist=to.len();
    V n=to.unit(e.facing);
    if(push(e,dt))return;
    if(e.bound){
        e.facing=n;
        if(!sentinels()){
            e.bound=false;
            e.enter(State::Track);e.delay=.36f;e.cycles=e.kind==Kind::Regent?3:e.kind==Kind::Oracle?2:5;
            play(Cue::WardBreak,e.pos,n,0,2.1f,e.kind);
        }else if(e.time>2.65f){
            e.time=0;
            mark(hero.pos,1.18f,1.98f,e.kind,14);
            play(Cue::Warn,e.pos,n,int(Move::Hex),1.18f,e.kind);
        }
        return;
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
        if(e.kind==Kind::Seer||e.kind==Kind::Oracle){
            float range=std::clamp((dist-6.37f)*.7f,-1.f,1.f);
            V v=n*range+n.right()*(strafe*.49f*std::cos(.94f*clock+e.id));
            if((room.resolve(e.pos+v*.38f,.71f)-(e.pos+v*.38f)).len()>.13f)v=n*.22f-n.right()*(strafe*.83f);
            desired=v*(e.boss()?3.4f:2.17f);
            ready=dist<15.2f||e.boss();
        }else if(e.kind==Kind::Titan){
            desired=n*(dist<1.53f?.08f:1.96f);
            ready=dist<3.41f;
        }else if(e.kind==Kind::Hound){
            desired=dist<1.38f?n.right()*strafe*1.56f:
                (n+n.right()*(strafe*.28f*std::sin(e.walk*.33f+e.id))).unit()*3.89f;
            ready=dist<4.64f;
            for(auto& ally:foes)if(ally.kind==Kind::Hound&&ally.state==State::Windup&&ally.time<.21f)ready=false;
        }else if(e.kind==Kind::Harpy){
            desired=(n+n.right()*(strafe*.64f*std::sin(clock*3.59f))).unit()*4.25f;
            ready=dist<8.38f;
        }else if(e.kind==Kind::Ward)ready=true;
        else if(e.kind==Kind::Reaper){
            desired=(n+n.right()*(strafe*.15f)).unit()*4.62f;
            ready=dist<2.77f||((e.cycles&1)&&dist<8.19f);
        }else{
            desired=n*(dist<1.86f?.32f:e.angry?4.25f:3.26f);
            ready=true;
        }
        if(e.kind!=Kind::Ward&&!room.clearLine(e.pos,hero.pos,e.radius*.68f,e.kind==Kind::Seer)){
            ready=false;
            desired=room.steer(e.pos,hero.pos,e.radius)*std::max(2.4f,desired.len());
        }
        if(e.elite)desired*=1.13f;
        e.vel=mix(e.vel,desired,approach(11,dt));
        e.walk+=e.vel.len()*(e.kind==Kind::Hound?3.5f:2.27f)*dt;
        e.pos=room.resolve(e.pos+e.vel*dt,e.radius);
        if(e.delay<=0&&ready)choose(e);
        break;
    }
    case State::Windup:
        if(e.time>=e.duration)release(e);
        break;
    case State::Rush:{
        float t=e.progress();
        e.pos=mix(e.origin,e.dest,smooth(t));
        e.walk+=24*dt;
        V offset=hero.pos-e.pos;
        if(!e.connected&&offset.len()<laneWidth(e)+heroRadius*.7f){
            e.connected=true;
            hurt(e.boss()?19:e.elite?14:10,e.facing,e.boss()?10.6f:6.7f,e.kind);
        }
        if(e.time>=e.duration){
            if(e.kind==Kind::Warden)conjure(Hazard::Fault,e.origin,e.facing);
            e.enter(State::Recover,e.boss()?(e.angry?.46f:.64f):.67f);
        }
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
    e.pos=room.resolve(e.pos,e.radius);
}

void Battle::separate(){
    for(auto& a:foes){
        if(!a.targetable()||a.state==State::Rush)continue;
        bool fixed=a.state==State::Windup||a.kind==Kind::Ward;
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
            if(b.state!=State::Windup&&b.kind!=Kind::Ward)b.pos+=half;
        }
        a.pos=room.resolve(a.pos,a.radius);
    }
    hero.pos=room.resolve(hero.pos,heroRadius,hero.act==Act::Dash);
}
}
