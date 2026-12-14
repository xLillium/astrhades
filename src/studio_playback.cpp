#include "studio_playback.hpp"
#include <cctype>

namespace vow::studio {
namespace {
using T=ShotType;
using S=Shelf;
constexpr const char* attacks[]={"Bite","Hammer","Fan","Dash","Quake","Nova","Judgment","Dive","Sweep","Hex","Surge","Orbit","Whirlpool"};
static_assert(std::size(attacks)==1+int(Move::Whirlpool));
const bestiary::Page& page(int role){
    for(auto& p:bestiary::pages)if(p.role==role)return p;
    return bestiary::pages[0];
}
std::string lower(std::string s){
    for(auto& c:s)c=char(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
std::string title(std::string s){
    for(size_t i=1;i<s.size();i++)if(s[i-1]!=' ')s[i]=char(std::tolower(static_cast<unsigned char>(s[i])));
    return s;
}
constexpr const char* direction[]={"Forward","Forward right","Right","Back right","Backward","Back left","Left","Forward left"};
constexpr const char* compass[]={"n","ne","e","se","s","sw","w","nw"};
}
std::string Scene::group()const{
    if(source())return "Source clip";
    if(type==T::Walk||type==T::Run)return type==T::Walk?"Walk":"Run";
    if(type==T::Call)return std::string(patron(House(index)).name)+"  /  Invocation";
    if(type==T::Gift){
        auto& info=giftInfo(gift());
        switch(rarity(gift())){
        case GradeOfGift::Bond:return "Bond  /  "+title(info.focus);
        case GradeOfGift::Mastery:return std::string(aspect(masteryArm(gift())).name)+"  /  Mastery";
        case GradeOfGift::Keepsake:return gift()<Gift::Crescent?"Nema  /  Keepsake":"Ione  /  Keepsake";
        default:return title(patron(info.house).domain)+"  /  "+title(info.focus);
        }
    }
    if(type==T::Omen)return alternate?"Rematch":"Hazard";
    if(type==T::Attack&&alternate)return isGuardian(Kind(role))?"Enraged":"Elite";
    if(type==T::Offer)return "Traveler";
    if(type==T::Freeze||type==T::Burn||type==T::Marks)return "Status";
    return shelf==S::Motion?"Locomotion":"Live action";
}

std::vector<Scene> library(int role,Arm arm,const std::vector<SourceClip>& clips){
    std::vector<Scene> items;
    auto add=[&](S tab,std::string id,std::string label,std::string detail,T t,int k=0,float span=2.f,bool alt=false){
        items.push_back({tab,std::move(id),std::move(label),std::move(detail),t,k,span,alt,role});
    };
    auto gifts=[&](int from,int end){
        for(int i=from;i<end;++i){
            auto& g=giftInfo(Gift(i));
            add(S::Skills,"gift-"+std::to_string(i),g.name,g.description,T::Gift,i,3.75f);
        }
    };
    if(role==heroRole){
        add(S::Motion,"idle","Ready stance","Breathing, guard and scarf at rest.",T::Idle,0,4);
        for(int run=0;run<2;run++)for(int i=0;i<8;i++){
            std::string gait=run?"Run":"Walk";
            add(S::Motion,lower(gait)+"-"+compass[i],gait+" / "+direction[i],
                "Fixed aim. Inspect the launch, grounded stride, foot plants and settle.",run?T::Run:T::Walk,i,run?2.36f:3.26f);
        }
        add(S::Motion,"brake","Stop and reverse","Sprint to a stop, then backpedal into a diagonal retreat.",T::Brake,0,3.5f);
        add(S::Motion,"pivot","Turn in place","Follow the head, spine and planted feet through two changes of aim.",T::Turn,0,2.7f);
        add(S::Motion,"orbit","Circle strafe","Cross all eight sectors of the movement blend while looking forward.",T::Orbit,0,4.6f);
        add(S::Actions,"combo","Full sequence",aspect(arm).effect,T::Combo,0,2.1f);
        static const char* cuts[][3]={{"Opening cut","Return cut","Sun wheel"},{"Right slash","Left slash","Twin flourish"},{"Lead thrust","Deep thrust","Turning sweep"}};
        for(int i=0;i<3;i++)add(S::Actions,"strike-"+std::to_string(i+1),cuts[int(arm)][i],
            "Strike "+std::to_string(i+1)+" of 3, isolated with a fresh target and the full recovery.",T::Swing,i+1,1.3f);
        add(S::Actions,"dash","Dash","Push off, travel and gather into a new stance.",T::Dash,0,1.17f);
        add(S::Actions,"dash-strike","Dash strike","A buffered attack flows out of the landing.",T::DashStrike,0,1.54f);
        add(S::Actions,"evade","Perfect dodge","Avoid the incoming hit during the dash window.",T::Dodge,0,1.44f);
        add(S::Actions,"reprisal","Reprisal","Evade a hit, then spend the counter window.",T::Counter,0,1.87f);
        add(S::Actions,"lance","Sunlance","Cast, projectile flight, impact and recovery.",T::Cast,0,1.6f);
        add(S::Actions,"cancel","Cast cancel","Interrupt the swing recovery with a buffered Sunlance.",T::Break,0,1.55f);
        add(S::Actions,"hit","Take a hit","Recoil, ground displacement and recovery.",T::Hit,0,1.6f);
        add(S::Actions,"fall","Defeat","Final hit and collapse.",T::Fall,0,1.9f);
        for(int i=0;i<patronCount;i++){
            auto& p=patron(House(i));
            add(S::Skills,"invoke-"+lower(p.domain),p.invocation,p.effect,T::Call,i,i==int(House::Flame)?5.9f:4.08f);
        }
        gifts(0,giftCount);
        for(size_t i=0;i<clips.size();++i){
            auto& c=clips[i];
            auto suffix=c.name=="Walk (Alt)"?"walk-alt":lower(c.name);
            add(S::Source,"raw-"+suffix,c.name,std::to_string(c.keys)+" keys. Imported motion before runtime attachments, contacts and weapon animation.",T::Clip,int(i),c.seconds);
        }
        return items;
    }
    const auto& p=page(role);
    for(size_t i=0;i<clips.size();++i){
        auto& c=clips[i];
        add(S::Motion,"clip-"+lower(c.name),c.name,std::to_string(c.keys)+" keys. Direct skeleton playback before gameplay timing, foot placement and reactions.",T::Clip,int(i),c.seconds);
    }
    if(role>=firstVisitor){
        float seconds=2.8f;
        for(const auto& clip:clips)if(clip.name=="Gift")seconds=clip.seconds;
        add(S::Actions,"offering",p.moves[0].label,p.moves[0].tell,T::Offer,0,seconds+.57f);
        const int offset=role==firstVisitor?int(Gift::TideKnot):int(Gift::Crescent);
        gifts(offset,offset+3);
        return items;
    }
    const Kind kind=Kind(role);
    const bool boss=isGuardian(kind);
    for(int alt=0;alt<2;++alt){
        for(int i=0;i<p.count();i++){
            auto& move=p.moves[i];
            for(int j=0;j<int(std::size(attacks));j++)if(std::string_view(attacks[j])==move.clip){
                auto id=lower(move.clip);
                add(alt?S::Skills:S::Actions,alt?(boss?"rage-":"elite-")+id:id,
                    alt?std::string(boss?"Enraged / ":"Elite / ")+move.label:move.label,
                    move.tell,T::Attack,j,Move(j)==Move::Surge||Move(j)==Move::Orbit?3.92f:2.86f,alt!=0);
            }
        }
    }
    if(boss){
        add(S::Actions,"seal","Sanctuary",bestiary::guard.tell,T::Seal,0,4.38f);
        int realm=kind==Kind::Warden?0:kind==Kind::Oracle?1:2;
        static const char* names[]={"Fault line","Tidal front","Eclipse"};
        static const char* desc[]={"A marked fault erupts across the court.","A moving line of danger crosses the arena.","A rotating shadow sweeps through the court."};
        for(int i=0;i<2;++i)add(S::Skills,i?"rematch":"hazard",std::string(names[realm])+(i?" / Rematch":""),
                                  desc[realm],T::Omen,realm+1,realm==0?2.9f:6.44f,i!=0);
    }
    if(kind==Kind::Ward)add(S::Skills,"reinforce","Call the pack","A living ward calls in reinforcements during a rift encounter.",T::Reinforce,0,2.4f);
    add(S::Actions,"arrive","Arrival","Spawn tell, materialization and release into pursuit.",T::Arrival,0,2.2f);
    if(kind!=Kind::Ward)add(S::Actions,"chase","Pursuit","Tracking and locomotion against a moving target.",T::Chase,0,2.43f);
    add(S::Actions,"impact","Hit reaction","Impact response under the regular combat solver.",T::React,0,1.55f);
    add(S::Actions,"defeat","Defeat",boss?"The last impact and the guardian's fracture sequence.":"The last impact, collapse and dissolve.",T::Slain,0,boss?1.54f:1.41f);
    add(S::Skills,"frost",boss?"Chill":"Freeze","Orun casts Stillwater. Compare slowdown and full immobilization.",T::Freeze,0,4.8f);
    add(S::Skills,"burn","Ignite","A strike with Kindled Edge starts the burn timer.",T::Burn,0,3.52f);
    add(S::Skills,"marks","Rose marks","The Rose Talons leave three marks. Sunlance consumes them.",T::Marks,0,2.28f);
    return items;
}

namespace {
// Stage the target and inputs only. Decisions, timing, ground contacts,
// damage, signals and hit stop still run in Battle::advance.
constexpr int lead=35;
constexpr V south{0,-1},north{0,1};
void setup(Battle& b,Arm arm,int realm){
    b.practice(arm);
    b.room=chamberFor(b.seed,4+4*realm);
    b.room.columnCount=b.room.urnCount=0;
    b.wave=b.room.depth;
    b.nextOmen=999;
}
Foe& place(Battle& b,Kind kind,V p,bool elite=false){
    b.spawn(kind,p,0,elite);
    auto& e=b.foes[b.waveCount-1];
    e.pos=p;
    e.facing=(b.hero.pos-e.pos).unit(south);
    e.delay=999;
    e.enter(State::Track);
    b.change(Phase::Fight);
    return e;
}
int cycle(Kind k,Move move){
    // Offset into the game's actual attack deck. A distant sweep becomes a surge.
    switch(k){
    case Kind::Warden:return move==Move::Surge?5:move==Move::Quake?2:move==Move::Sweep?1:0;
    case Kind::Oracle:return move==Move::Orbit?3:move==Move::Whirlpool?2:move==Move::Fan?1:0;
    case Kind::Regent:return move==Move::Sweep||move==Move::Surge?6:move==Move::Orbit?5:
        move==Move::Judgment?3:move==Move::Nova?2:move==Move::Quake?1:0;
    case Kind::Harpy:return move==Move::Fan;
    case Kind::Reaper:return move==Move::Dive;
    default:return 0;
    }
}
float range(Move m){
    switch(m){
    case Move::Bite:return 3.65f;
    case Move::Hammer:case Move::Quake:case Move::Sweep:return 2.67f;
    case Move::Dash:case Move::Dive:case Move::Fan:return 6.18f;
    case Move::Surge:return 6.15f;
    case Move::Whirlpool:return 4.77f;
    default:return 4.25f;
    }
}
void arrangeCast(Battle& b,const Scene& s){
    auto k=Kind(s.role);
    setup(b,s.type==T::Marks?Arm::Talons:Arm::Dawnfire,
          k==Kind::Oracle||k==Kind::Harpy||k==Kind::Ward?1:k==Kind::Regent||k==Kind::Reaper?2:0);
    if(!isGuardian(k))b.room.type=RoomType::Entry;
    float d=s.type==T::Attack?range(Move(s.index)):s.type==T::Chase?10.4f:
        s.type==T::React||s.type==T::Slain||s.type==T::Burn||s.type==T::Marks?2.36f:4.63f;
    auto& h=b.hero;
    h.pos=south*(d*.5f);
    h.facing=h.seek=north;
    auto& e=place(b,k,north*(d*.5f),!isGuardian(k)&&s.alternate);
    if(s.type==T::Attack){
        e.cycles=cycle(k,Move(s.index));
        if(e.boss()&&s.alternate)b.enraged=e.angry=true;
    }
    if(s.type==T::Arrival)e.enter(State::Arrival,e.boss()?1.02f:.78f);
    if(s.type==T::Omen&&s.alternate)b.heat=maxHeat;
    if(s.type==T::Freeze){b.invocation=House::Rime;b.charge=100;}
    if(s.type==T::Burn)b.book.add(Gift::Brand);
    if(s.type==T::Burn||s.type==T::Marks)e.maxHp=e.hp=std::max(e.hp,1200);
    if(s.type==T::Reinforce){b.room.type=RoomType::Rift;b.wardTimer=lead*tick;b.spawnsLeft=1;}
}
Input directCast(Battle& b,const Scene& s,int n){
    Input input{};
    auto& e=b.foes[0];
    e.delay=999;
    if(s.type==T::Attack&&n==1)e.delay=0; // AI selects this card on the first tick
    if(s.type==T::Chase&&n>lead)input.move=V{.42f,0};
    if(s.type==T::Marks){
        V gap=e.pos-b.hero.pos;
        input.aim=gap.unit(north);
        if(n>=lead&&n<lead+117&&gap.len()>1.73f)input.move=input.aim*.74f;
        input.attack=n>=lead&&b.hero.serial<3;
        input.special=n==lead+117;
    }
    if(n==lead){
        switch(s.type){
        case T::Seal:b.seal(e);break;
        case T::Omen:b.conjure(Hazard(s.index),s.index==int(Hazard::Fault)?e.pos:V{},
                              s.index==int(Hazard::Fault)?e.facing:s.index==int(Hazard::Surge)?V{1,0}:north.rot(.53f));break;
        case T::Freeze:input.invoke=true;break;
        case T::React:case T::Burn:input.attackPressed=true;break;
        case T::Slain:
            e.angry=true;e.hp=1;
            input.attackPressed=true;
            break;
        default:break;
        }
    }
    return input;
}

T example(Gift g){
    switch(g){
    case Gift::HighWind:case Gift::ShadeStep:case Gift::Scorch:case Gift::Silk:
    case Gift::IceStep:case Gift::VoltStep:case Gift::Avalanche:return T::Dash;
    case Gift::Static:case Gift::TideKnot:return T::Dodge;
    case Gift::Frostguard:case Gift::Briars:case Gift::Phoenix:return T::Hit;
    case Gift::Starburst:case Gift::Shatter:case Gift::Trident:case Gift::Return:
    case Gift::TwinStars:case Gift::Meteor:case Gift::Corona:case Gift::Flare:return T::Cast;
    case Gift::Echo:case Gift::Harvest:case Gift::Pyre:case Gift::BloodRose:
    case Gift::Conduit:case Gift::Brand:case Gift::ColdEdge:case Gift::Comet:
    case Gift::Thunderhead:case Gift::Execution:case Gift::Flashfire:return T::Swing;
    case Gift::Bramble:case Gift::Afterdark:case Gift::Winter:case Gift::Shoal:
    case Gift::Heart:case Gift::Knives:return T::Idle;
    case Gift::Bellows:return T::Call;
    case Gift::Lionheart:return T::DashStrike;
    default:return T::Combo;
    }
}
T task(const Scene& s){return s.type==T::Gift?example(s.gift()):s.type;}
void arrangeHero(Battle& b,const Scene& s,Arm selected){
    const Arm arm=s.weapon(selected);
    setup(b,arm,0);
    b.room.type=RoomType::Entry;
    auto& h=b.hero;
    T t=task(s);
    const Gift g=s.gift();
    if(s.shelf==S::Motion){
        if(t==T::Walk||t==T::Run)h.pos=-dir(pi+s.index*pi/4)*(t==T::Walk?3.11f:5.49f);
        if(t==T::Orbit)h.pos={3.2f,0};
        if(t==T::Brake)h.pos={0,3.8f};
        return;
    }
    if(g!=Gift::None){
        if(g==Gift::Heart||g==Gift::Zeal||g==Gift::TideKnot||g==Gift::Toll){
            // These have an immediate effect. Pick them up just before the demonstration.
            if(g==Gift::TideKnot)h.hp=48;
        }else{
            b.grant(g);b.events.clear();
        }
        if(g==Gift::Flashfire)b.book.add(Gift::Conduit);
        if(g==Gift::Thunderhead||g==Gift::BloodRose)b.bladeHits=3;
        if(g==Gift::BloodRose||g==Gift::Harvest||g==Gift::Afterdark||g==Gift::Bloom)h.hp=60;
        if(g==Gift::Winter)b.winterClock=.76f;
        if(g==Gift::Silk)h.special=2.52f;
        if(g==Gift::Phoenix)h.hp=8;
    }
    if(t==T::Call){
        b.charge=100;b.invocation=s.type==T::Call?House(s.index):House::Dusk;
        if(b.invocation==House::Grove)h.hp=49;
    }
    if(t==T::Dash&&s.type!=T::Gift){h.pos={0,2.03f};return;}
    if(t==T::Hit||t==T::Fall||t==T::Dodge){
        h.pos={0,t==T::Dodge?2.f:0.f};
        if(t==T::Fall)h.hp=5;
    }
    const bool across=t==T::Dash||t==T::Dodge;
    float d=t==T::Cast?5.21f:t==T::DashStrike||t==T::Counter?6.31f:
        across?2.14f:t==T::Hit||t==T::Fall?2.82f:g==Gift::Bramble||g==Gift::Afterdark?1.84f:
        arm==Arm::Meridian?3.49f:arm==Arm::Talons?2.03f:2.48f;
    if(t!=T::Hit&&t!=T::Fall)h.pos=north*(g==Gift::HighWind?5.85f:across?2.03f:d*.5f);
    auto target=[&](V offset,Kind k=Kind::Ward)->Foe&{
        auto& e=place(b,k,h.pos+offset);
        e.hp=e.maxHp=1440;
        return e;
    };
    auto& primary=target(south*d);
    if(g==Gift::Pyre||g==Gift::Harvest)primary.hp=6;
    if(g==Gift::Execution)primary.hp=380;
    if(t==T::Call||g==Gift::Flashfire||g==Gift::Conduit||g==Gift::Thunderhead||
       g==Gift::TwinStars||g==Gift::Starburst||g==Gift::Pyre||g==Gift::Shatter||
       g==Gift::Gravity||g==Gift::Trident||g==Gift::Phantom||g==Gift::Winter){
        float spread=g==Gift::Trident?1.74f:2.39f;
        for(float side:{-1.f,1.f})target({side*spread,-d-.21f},g==Gift::Gravity?Kind::Seer:Kind::Ward);
        if(g==Gift::Thunderhead||g==Gift::TwinStars)target({-.51f,-d-2.12f});
    }
}
Input directHero(Battle& b,const Scene& s,int n){
    auto& h=b.hero;
    Input in{};
    in.aim=south;
    const auto t=task(s);
    const auto g=s.gift();
    const int f=n-lead;
    if(s.type==T::Gift&&n==18&&!b.has(g))b.grant(g);
    if(t==T::Walk||t==T::Run){
        if(n>=19&&n<int(s.seconds*tickRate)-68)in.move=dir(pi+s.index*pi/4)*(t==T::Walk?.357f:1.f);
    }else if(t==T::Turn){
        if(f>=0)in.aim=f<146?north.rot(.31f):south;
    }else if(t==T::Brake){
        if(f>=0&&f<152)in.move=south;
        if(f>=195&&f<333)in.move=north.rot(.7854f);
    }else if(t==T::Orbit){
        if(n>=15&&n<495)in.move=dir(pi+(n-15)*tau/480)*.75f;
    }else if(t==T::Dash||t==T::DashStrike||t==T::Dodge||t==T::Counter){
        in.dash=f==0||(g==Gift::HighWind&&(f==43||f==86));
        if((t==T::Dodge||t==T::Counter)&&f==5)b.hurt(14,north,10);
        if((t==T::DashStrike||t==T::Counter)&&f==17)in.attackPressed=true;
    }else if(t==T::Hit||t==T::Fall){
        if(!f)b.hurt(22,north,9.3f,Kind::Ward);
    }else if(t==T::Cast)in.special=!f;
    else if(t==T::Call){
        if(f==-8)b.shoot(h.pos+V{2.25f,-2.36f},{-3.1f,3.2f},12);
        in.invoke=!f;
        if(b.invocation==House::Dusk)in.attack=f>=64&&h.serial<3;
    }else if(t==T::Combo)in.attack=f>=0&&h.serial<3;
    else if(t==T::Swing||t==T::Break){
        if(!f){
            if(s.type==T::Swing&&s.index>1){h.combo=s.index-1;h.comboTime=.2f;}
            in.attackPressed=true;
        }
        if(t==T::Break)in.special=f==9;
    }
    return in;
}
}

void Tape::record(const Scene& choice,Arm arm){
    scene=choice;
    frames.clear();
    travel={};ensemble={};
    marks.clear();
    last=std::max(1,int(std::lround(tickRate*choice.seconds)));
    if(choice.single()){
        empty.practice(arm);
        if(choice.type==T::Offer){
            mark(lead,Beat::Start,"Greeting");
            mark(last/2,Beat::Power,"Gift");
        }
        return;
    }
    frames.reserve(last+1);
    Battle b;
    if(choice.playsHero())arrangeHero(b,choice,arm);else arrangeCast(b,choice);
    frames.push_back(b);
    for(int n=1;n<=last;++n){
        b.events.clear();
        Input input=choice.playsHero()?directHero(b,choice,n):directCast(b,choice,n);
        b.advance(input);
        annotate(n,b,frames.back());
        frames.push_back(b);
    }
    for(const auto& frame:frames){
        travel[0].include(frame.hero.pos,.61f,2.41f);
        for(int i=0;i<maxEnemies;++i){
            const auto& e=frame.foes[i];
            if(!e.alive())continue;
            const auto& p=page(int(e.kind));
            float width=e.kind==Kind::Harpy||e.kind==Kind::Regent?1.26f:e.kind==Kind::Hound?.96f:.75f;
            travel[i+1].include(e.pos,width*e.size,2.08f*p.height*e.size/p.scale);
        }
    }
    for(const auto& path:travel)if(path.top){
        ensemble.include(path.lo,0,path.top);
        ensemble.include(path.hi,0,path.top);
    }
}
int Tape::adjacent(int frame,int sign)const{
    if(sign>0){
        for(const auto& p:marks)if(p.frame>frame)return p.frame;
        return last;
    }
    for(auto it=marks.rbegin();it!=marks.rend();++it)if(it->frame<frame)return it->frame;
    return 0;
}
void Tape::mark(int n,Beat what,const char* text){
    if(!marks.empty()&&marks.back().frame==n){
        if(int(what)>int(marks.back().beat))marks.back()={n,what,text};
        return;
    }
    marks.push_back({n,what,text});
}
void Tape::annotate(int n,const Battle& b,const Battle& p){
    const auto& e=b.foes[0];
    const auto& prev=p.foes[0];
    if(!scene.playsHero()&&e.state!=prev.state){
        if(e.state==State::Windup)mark(n,Beat::Start,"Windup");
        if(prev.state==State::Windup)mark(n,Beat::Release,"Release");
        if(prev.state==State::Rush)mark(n,Beat::Recovery,"Landing");
        if(e.state==State::Track)mark(n,Beat::Recovery,"Track");
        if(e.state==State::Dead)mark(n,Beat::Finish,"Defeat");
    }
    if(b.hero.act==Act::Free&&p.hero.act!=Act::Free)mark(n,Beat::Recovery,"Ready");
    if(b.hero.act==Act::Cast&&b.hero.struck&&!p.hero.struck)mark(n,Beat::Release,"Release");
    if(b.hero.groundSpeed.len2()>.01f&&p.hero.groundSpeed.len2()<=.01f)mark(n,Beat::Motion,"Start");
    if(b.hero.braking&&!p.hero.braking&&p.hero.groundSpeed.len2()>.01f)mark(n,Beat::Motion,"Brake");
    for(auto& q:b.events){
        switch(q.type){
        case Cue::Spawn:mark(n,Beat::Start,"Arrival");break;
        case Cue::Dash:mark(n,Beat::Start,"Dash");break;
        case Cue::Lance:mark(n,Beat::Start,"Cast");break;
        case Cue::Swipe:mark(n,Beat::Start,q.value==1?"Strike 1":q.value==2?"Strike 2":"Strike 3");break;
        case Cue::Warn:mark(n,Beat::Start,"Windup");break;
        case Cue::Foot:if(scene.shelf==S::Motion)mark(n,Beat::Motion,q.value?"Right":"Left");break;
        case Cue::Hurt:case Cue::Impact:case Cue::LanceHit:mark(n,Beat::Contact,"Hit");break;
        case Cue::Evade:mark(n,Beat::Contact,"Dodge");break;
        case Cue::Protect:mark(n,Beat::Contact,"Block");break;
        case Cue::Vanquish:mark(n,Beat::Finish,"Dissolve");break;
        case Cue::Fury:mark(n,Beat::Power,"Seal");break;
        case Cue::Portent:mark(n,Beat::Start,"Omen");break;
        case Cue::Breaker:mark(n,Beat::Release,"Break");break;
        case Cue::Invoke:mark(n,Beat::Power,"Invoke");break;
        case Cue::Drop:mark(n,Beat::Power,"Summon");break;
        case Cue::Accept:mark(n,Beat::Power,"Gift");break;
        case Cue::Arc:mark(n,Beat::Power,"Arc");break;
        case Cue::Frost:mark(n,Beat::Power,"Frost");break;
        case Cue::Knives:mark(n,Beat::Power,"Volley");break;
        case Cue::Revive:mark(n,Beat::Power,"Revive");break;
        case Cue::Burst:case Cue::Blossom:mark(n,Beat::Power,"Burst");break;
        case Cue::Lose:mark(n,Beat::Finish,"Defeat");break;
        default:break;
        }
    }
}

void Transport::reset(int end){
    first=frame=0;last=std::max(1,end);direction=1;remainder=0;
}
void Transport::seek(int n){frame=n;running=false;remainder=0;}
void Transport::play(int dir){
    direction=dir;
    if(frame<first||frame>last||(frame==last&&dir>0)||(frame==first&&dir<0))
        frame=dir>0?first:last;
    running=true;remainder=0;
}
void Transport::toggle(){if(running)running=false;else play(direction);}
bool Transport::update(double dt){
    if(!running||last<=first)return false;
    const double t=remainder+dt*tickRate*std::abs(speed);
    int steps=int(t+1.e-7);
    remainder=t-steps;
    frame+=direction*steps;
    if(frame>=first&&frame<=last)return false;
    if(!loop){frame=std::clamp(frame,first,last);running=false;return false;}
    int length=last+1-first;
    frame=first+((frame-first)%length+length)%length;
    return true;
}
}
