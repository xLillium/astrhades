#include "combat.hpp"

namespace vow {
namespace {
void fade(float& t){t=std::max(0.f,t-tick);}
}

void Battle::change(Phase next){
    phase=next;phaseTime=0;++phaseSerial;walkingTo=-1;
    hero.dashBuffer=hero.attackBuffer=hero.specialBuffer=hero.invocationBuffer=0;
}
void Battle::start(uint32_t key,House call,int difficulty,bool offer,Arm equipped){
    *this=Battle{};
    events.reserve(100);
    seed=key?key:1;
    invocation=call;
    arm=equipped;
    heat=std::clamp(difficulty,0,maxHeat);
    startWave(1);
    if(offer){
        events.clear();
        openDraft(Source::First);
    }
}

void Battle::practice(Arm equipped){
    // A real, empty first chamber with no encounter, rewards or exits.
    start(37031,House::Sun,0,false,equipped);
    foes={};pots={};waveCount=reserves=0;
    hero.pos={};hero.seek=hero.facing={0,-1};
    events.clear();
    change(Phase::Practice);
}

void Battle::startWave(int number,int side){
    ++serial;
    wave=number;
    featProgress=0;featLost=false;
    waveKills=waveCount=reserves=0;hazard=3.8f;
    waveAge=rest=rage=trauma=freeze=heal=orbit=0;
    boltsLeft=0;meteors={};shoalClock=.66f;starfire=0;
    enraged=false;crossing=-1;
    omen={};omens=0;nextOmen=1.89f;wardTimer=3.41f;spawnsLeft=4;
    foes={};bolts={};marks={};fires={};rings={};shadows={};pots={};
    room=chamberFor(seed,number,side);
    if(!room.step())bonusDraw=1;
    journeyMask|=room.route<<(wave-1);
    for(int i=0;i<room.exits();i++)routes[i]=chamberFor(seed,number+1,i);
    dice={branchSeed(room.seed,wave,7)};
    int hp=hero.hp;
    hero=Hero{};
    hero.hp=hp;hero.pos=room.arrival();hero.dodge=float(dashes());
    winterClock=7;knifeClock=1.36f;guarded=has(Gift::Frostguard);
    shopMask=0;redraws=0;
    // A second group can enter as the first group falls. Its health and
    // location are independent of when the previous enemies were slain.
    if(!room.boss()&&!room.haven()&&wave>1)reserves=2+room.realm()*2+int(room.step()==2);
    auto pack=packFor(room,heat);
    for(int i=0;i<pack.count;i++){
        const auto& site=pack.sites[i];
        spawn(site.kind,site.pos,site.delay,site.elite);
    }
    for(int i=0;i<room.urnCount;i++)pots[i]={room.urns[i],true,2+dice.index(3)};
    change(room.haven()?Phase::Visit:room.boss()?Phase::Intro:Phase::Fight);
    play(room.boss()?Cue::Apparition:Cue::Wave,{}, {},wave);
}

void Battle::skipIntro(){
    if(phase!=Phase::Intro)return;
    change(Phase::Fight);
    play(Cue::Wave,{}, {},wave);
}
std::array<Gift,2> Battle::previews()const{
    // At a fork the book is fixed until the next clear. Preview a real card
    // without advancing the encounter's random stream or preselecting a pick.
    std::array<Gift,2> out{Gift::None,Gift::None};
    if(room.exits()!=2)return out;
    for(int i=0;i<2;++i){
        const auto& next=routes[i];
        if(next.haven())continue;
        auto draft=deal(next.seed,next.depth,0,Source::Chamber,book,contract(next.type).rareSlots);
        int best=-1;
        for(Gift g:draft){
            if(i&&g==out[0])continue;
            int rank=int(rarity(g))*10+book.affinity(giftInfo(g).house);
            if(rank>best){best=rank;out[i]=g;}
        }
    }
    return out;
}
Draft Battle::draw(Draft avoid)const{
    if(source==Source::Chamber&&room.boss())
        return guardianDraft(room.seed,wave,redraws,book,arm,avoid);
    Draft resultCards=deal(source==Source::Chamber?room.seed:seed,wave,redraws,source,book,rareSlots,avoid);
    if(source==Source::First&&heat>0){
        // Rematches let a build start with a technique. Keep three different
        // patrons and offer the opposite technique on each redraw.
        int side=int(branchSeed(seed,wave,87)&1u)^(redraws&1);
        Gift technique=Gift(int(Gift::Sunwheel)+2*int(arm)+side);
        int slot=int(branchSeed(seed,wave,86)%3u);
        for(int i=0;i<3;i++)if(giftInfo(resultCards[i]).house==giftInfo(technique).house)slot=i;
        resultCards[slot]=technique;
    }
    return resultCards;
}
void Battle::openDraft(Source type){
    source=type;
    rareSlots=source==Source::Chamber?contract(room.type).rareSlots:source==Source::Merchant?1:0;
    offers=draw({Gift::None,Gift::None,Gift::None});
    redraws=0;
    change(Phase::Gift);
    play(Cue::Offer,hero.pos);
}
bool Battle::reroll(){
    if(phase!=Phase::Gift||source==Source::Haven||gold<redrawPrice())return false;
    gold-=redrawPrice();
    if(bonusDraw)bonusDraw--;
    ++redraws;
    offers=draw(offers);
    phaseTime=0;
    ++phaseSerial;
    play(Cue::Chime,hero.pos);
    return true;
}
bool Battle::take(int slot){
    if(phase!=Phase::Gift||unsigned(slot)>=3||book.has(offers[slot]))return false;
    grant(offers[slot]);
    if(source==Source::First){
        change(Phase::Fight);
        play(Cue::Wave,{}, {},wave);
    }else if(source==Source::Merchant)change(Phase::Shop);
    else{
        change(Phase::Exits);
        play(Cue::Unseal,hero.pos);
    }
    return true;
}
bool Battle::canBuy(int i)const{
    return phase==Phase::Shop&&unsigned(i)<3&&!(shopMask&(1<<i))&&gold>=shopPrice[i]&&(i!=0||hero.hp<capacity());
}
bool Battle::buy(int slot){
    if(!canBuy(slot))return false;
    gold-=shopPrice[slot];
    shopMask|=1<<slot;
    play(Cue::Trade,hero.pos);
    ++phaseSerial;
    if(slot==2)openDraft(Source::Merchant);
    else if(slot==0)restore(35);
    else{bonusLife+=20;restore(20);}
    return true;
}
void Battle::leaveShop(){
    if(phase==Phase::Shop)change(Phase::Exits);
}

void Battle::collect(V p,int amount){
    gold=std::min(maxCoin,gold+amount);
    coinsEarned+=amount;
    play(Cue::Collect,p,(hero.pos-p).unit(),amount);
}
void Battle::shatterUrns(V p,float radius){
    for(auto& pot:pots)if(pot.whole&&(pot.pos-p).len2()<sq(radius+.34f)){
        pot.whole=false;urnsBroken++;
        if(phase==Phase::Fight&&room.type==RoomType::Hoard)++featProgress;
        play(Cue::Crush,pot.pos,(pot.pos-hero.pos).unit());
        collect(pot.pos,pot.coins);
    }
}
int Battle::wardsLeft()const{
    int n=0;
    for(const auto& e:foes)if(e.kind==Kind::Ward&&e.alive())++n;
    return n;
}
int Battle::nearbyTarget()const{
    if(phase!=Phase::Exits)return -1;
    if(room.market()&&(hero.pos-room.well()).len()<2.08f)return 2;
    for(int i=0;i<room.exits();i++)if((hero.pos-room.gate(i)).len()<2.29f)return i;
    return -1;
}
// Selecting a sign starts an interruptible walk. Cross only at the actual gate.
bool Battle::request(int target){
    if(phase==Phase::Visit&&target==3){
        walkingTo=3;
        return true;
    }
    if(phase!=Phase::Exits||target<0||(target>=room.exits()&&!(target==2&&room.market())))return false;
    walkingTo=target;
    if(nearbyTarget()==target&&hero.act!=Act::Dash){
        if(target==2){
            hero.velocity=hero.groundSpeed={};hero.act=Act::Free;
            change(Phase::Shop);
            play(Cue::Offer,hero.pos);
        }else{
            crossing=target;
            travelStart=hero.pos;
            hero.act=Act::Free;hero.velocity=hero.groundSpeed={};hero.knock={};
            hero.facing=(room.gate(crossing)-hero.pos+V{0,.92f}).unit({0,1});
            change(Phase::Crossing);
            play(Cue::Travel,hero.pos,hero.facing);
        }
    }
    return true;
}
void Battle::cross(){
    float t=sat(phaseTime/crossingTime);
    const auto previous=hero.pos;
    hero.pos=mix(travelStart,room.gate(crossing)+V{0,1.77f},smooth(t*1.17f));
    float travel=(hero.pos-previous).len();
    float speed=travel/tick;
    hero.walk+=strideAngle(travel,speed);
    hero.groundSpeed=hero.velocity=hero.facing*std::min(speed,6.75f);
    if(t>=1)startWave(wave+1,crossing);
}
void Battle::complete(){
    if(hero.hp<=0){
        result=Result::Defeat;
        ++phaseSerial;
        play(Cue::Lose,hero.pos,hero.facing);
        return;
    }
    if(reserves&&waveCount-waveKills<=1)reinforce();
    for(auto& e:foes)if(e.alive())return;
    bolts={};marks={};rings={};fires={};shadows={};meteors={};omen={};boltsLeft=0;starfire=0;
    if(wave==lastChamber){
        result=Result::Victory;++phaseSerial;
        play(Cue::Win,hero.pos,hero.facing);
        return;
    }
    if(featMet())++feats;
    int before=hero.hp;
    switch(room.type){
    case RoomType::Sanctuary:restore(28,false);break;
    case RoomType::Spring:bonusLife+=18;restore(18,false);break;
    case RoomType::Hoard:collect(hero.pos,36);break;
    case RoomType::Crucible:++forges;break;
    default:break;
    }
    restore(room.boss()?24:6,false);
    hero.special=0;hero.dodge=float(dashes());hero.phantom=0;
    hero.dashLock=0;hero.knock={};hero.hit=0;hero.invuln=0;
    hero.dashStrike=hero.precision=0;hero.comboTime=0;
    rest=clearDelay();
    change(Phase::Clear);
    play(Cue::Clear,hero.pos,{},hero.hp-before);
}

void Battle::advance(const Input& input){
    float death=finale();
    if(death>=0&&death<breakTime&&death+tick>=breakTime){
        const auto& e=foes[0];
        play(Cue::Vanquish,e.pos,-e.facing,0,2.45f,e.kind);
        trauma=.57f;
    }
    clock+=tick;phaseTime+=tick;
    trauma=std::max(0.f,trauma-tick*2.94f);
    auto& h=hero;
    if(result!=Result::Active||phase==Phase::Clear){
        fade(h.hit);fade(freeze);
        if(freeze<=0&&h.act!=Act::Free){
            h.time+=tick*(result==Result::Defeat?1.56f:.67f);
            if(h.time>=h.duration)h.act=Act::Free;
        }
        h.velocity*=std::exp(-12*tick);
        h.groundSpeed={};
        if(result!=Result::Active)ending+=tick;
        else{
            fade(rest);
            if(!rest){
                h.act=Act::Free;h.velocity={};
                h.pos=room.resolve(h.pos,heroRadius);
                openDraft(Source::Chamber);
            }
        }
        return;
    }
    if(phase==Phase::Intro){
        if(phaseTime>=introductionTime)skipIntro();
        return;
    }
    if(phase==Phase::Crossing){cross();return;}
    if(offerOpen())return;
    Input in=input;
    if(phase==Phase::Visit){
        if(in.move.len2()>.045f||in.dash)walkingTo=-1;
        V offset=room.host()-h.pos;
        if(walkingTo==3)in.aim=in.move=offset.unit(h.facing);
        in.attack=in.special=in.attackPressed=in.invoke=false;
        if(in.dash)h.dashBuffer=.147f;
        act(in,tick);
        if((room.host()-h.pos).len()<2.65f){
            h.pos=room.host()-(room.host()-h.pos).unit({0,1})*2.39f;
            h.groundSpeed=h.velocity=h.knock={};h.facing=h.seek=(room.host()-h.pos).unit();
            h.act=Act::Free;h.dodge=float(dashes());h.invuln=h.dashLock=h.dashStrike=0;
            openDraft(Source::Haven);
        }
        return;
    }
    if(phase==Phase::Exits){
        if(in.move.len2()>.045f||in.dash||in.special||in.attackPressed)walkingTo=-1;
        if(walkingTo>=0){
            if(nearbyTarget()==walkingTo){
                request(walkingTo);
                if(phase!=Phase::Exits)return;
            }
            in.aim=in.move=room.steer(h.pos,room.goal(walkingTo),heroRadius);
        }
    }else time+=tick;
    if(in.attackPressed)h.attackBuffer=.184f;
    if(in.dash)h.dashBuffer=.147f;
    if(in.special)h.specialBuffer=.26f;
    if(in.invoke&&phase==Phase::Fight)h.invocationBuffer=.31f;
    // Keep input edges, including casts and dodges, through impact pauses.
    if(freeze>0){fade(freeze);return;}
    waveAge+=tick;
    const auto& job=contract(room.type);
    if(job.deadline>0&&waveAge>job.deadline&&featProgress<job.target)featLost=true;
    fade(heal);
    rage=mix(rage,enraged&&phase==Phase::Fight?1.f:0.f,approach(2,tick));
    act(in,tick);
    powers(tick);
    if(phase==Phase::Practice){projectiles(tick);return;}
    if(phase==Phase::Exits){
        if(room.haven()&&(h.pos-room.host()).len()<1.25f)
            h.pos=room.host()+(h.pos-room.host()).unit({0,-1})*1.25f;
        projectiles(tick);return;
    }
    if(room.type==RoomType::Crucible){
        hazard-=tick;
        if(hazard<=0){
            V n=dir(dice.unit()*tau);
            int k=room.realm()+1;
            for(int i=-k;i<=k;i++)mark(h.pos+n*(3.28f*i),1.1f+.075f*std::abs(i),1.63f,Kind::Ward,13);
            play(Cue::Warn,h.pos,n,int(Move::Hex),1.16f,Kind::Ward);
            hazard=4.8f-.42f*room.realm();
        }
    }
    hazards(tick);
    for(auto& e:foes)stepFoe(e,tick);
    projectiles(tick);
    separate();
    for(auto& e:foes)if(e.alive()&&e.frozen<=0){
        float dt=e.chill>0?.65f*tick:tick;
        e.animClock+=dt;
        e.pivot.advance(e.facing,e.turnLimit(),dt);
        e.inertia.advance(e.pos,e.size,e.pivot.rate,dt);
        e.reaction.advance(dt);
        if(e.kind==Kind::Hound||e.kind==Kind::Titan||e.kind==Kind::Regent||e.kind==Kind::Warden)
            e.feet.advance(e.pos,e.heading(),e.size,e.kind==Kind::Hound,
                           e.state==State::Rush||e.reaction.lift>.01f,dt);
    }
    complete();
}
}
