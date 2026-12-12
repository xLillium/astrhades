#include "journey.hpp"
#include <iterator>

namespace vow {
namespace {
using H=House;
constexpr Patron patrons[]={
    {"Vesta","FLAME",0xff7048,"Inferno","Scorch the whole chamber for 165 damage and ignite every foe for 5s.",1},
    {"Orun","RIME",0x79dfff,"Stillwater","Freeze foes for 3s and shatter all bolts. Guardians slow instead.",4},
    {"Kyr","STORM",0xc394ff,"Tempest","Call down 9 thunderbolts for 53 damage each over 3 seconds.",3},
    {"Dione","GROVE",0x8bef93,"Heartwood","Restore 24 health and send out 3 waves of thorns for 60 damage each.",6},
    {"Lyss","DUSK",0xff82c0,"Nightfall","Become invulnerable for 3s and double your blade damage.",8},
    {"Aurel","SUN",0xffce65,"Sunfall","Smite nearby enemies for 285 damage and destroy incoming bolts.",0}
};
constexpr Blessing gifts[]={
    {"Kindled Edge","BLADE","Blade hits set enemies ablaze for 36 extra damage over 3s.",H::Flame},
    {"Cinder Trail","DASH","Leave a trail of fire for 3s. Enemies in it burn for 28 damage per second.",H::Flame},
    {"Funeral Pyre","SLAY","Slain foes explode for 55 damage. Explosions can set off each other.",H::Flame},
    {"Starburst","SUNLANCE","Each lance impact explodes for 34 damage in a small area.",H::Flame},
    {"Wildfire","FINISHER","Your third swing ignites the ground and blasts nearby foes for 65 damage.",H::Flame},

    {"Glacial Steel","BLADE","Your blade chills foes for 2s. Chilled enemies act 35% slower.",H::Rime},
    {"Winter Step","DASH","End each dash with a burst of frost. Deal 32 damage and chill nearby foes.",H::Rime},
    {"Icebreaker","SUNLANCE","Lances shatter into 6 piercing ice shards on their first hit.",H::Rime},
    {"Frozen Aegis","WARD","Block the first hit in each chamber and chill all enemies.",H::Rime},
    {"Deep Winter","FROST","Every 7s, freeze enemies for 1.8s. Guardians slow instead.",H::Rime},

    {"Chain Spark","BLADE","Each swing forks lightning to 2 more enemies for 24 damage each.",H::Storm},
    {"Thunderstep","DASH","Starting a dash strikes the nearest foe within 7m for 36 damage.",H::Storm},
    {"Tailwind","MOBILITY","Gain a third dash charge. Dashes recharge 25% faster.",H::Storm},
    {"Static Charge","EVADE","A perfect dodge calls 3 bolts of lightning on nearby foes for 45 each.",H::Storm},
    {"Thunderhead","STORM","Every fourth blade hit calls a storm that strikes up to 4 foes for 74 each.",H::Storm},

    {"Verdant Heart","VITALITY","Gain 40 maximum health and restore 40 health immediately.",H::Grove},
    {"Reap in Bloom","SLAY","Restore 2 health per kill and 1 health per blade hit on a guardian.",H::Grove},
    {"Briar Mantle","WARD","Take 18% less damage. Getting hit releases a 45 damage shockwave.",H::Grove},
    {"Thorn Orbit","ORBIT","Two thorns circle you, blocking bolts and cutting foes for 21 damage.",H::Grove},
    {"Second Spring","REBIRTH","Survive a killing blow once this run. Revive at half health with a shockwave.",H::Grove},

    {"Afterimage","BLADE","A shade repeats each slash for 45% damage a moment later.",H::Dusk},
    {"Veil Cutter","DASH","Slice through enemies along your dash for 48 damage each.",H::Dusk},
    {"Night Knives","ORBIT","Fire 3 spectral knives at the nearest enemy every 2s.",H::Dusk},
    {"Last Rites","EXECUTE","Deal 55% more damage to enemies below 35% health.",H::Dusk},
    {"Phantom Dance","BLADE","Every third swing throws 8 piercing blades in a circle.",H::Dusk},

    {"Three Suns","SUNLANCE","Split Sunlance into a fan. Two extra lances deal 45 damage each.",H::Sun},
    {"Homeward Star","SUNLANCE","Your lances return to you and pierce the same enemies again.",H::Sun},
    {"First Light","BLADE","Swing 25% faster and deal 8 more damage per blade hit.",H::Sun},
    {"Fervor","INVOCATION","Charge your invocation 60% faster. Gain 25 charge immediately.",H::Sun},
    {"Daybreak","SUNLANCE","Sunlance recharges in 1.7s and deals 25 more damage.",H::Sun},

    {"Flashfire","FLAME + STORM","Every lightning strike ignites its target and deals 20 extra damage.",H::Flame,H::Storm},
    {"Whiteout","RIME + DUSK","Dashing leaves 5 hunting ice knives that chill their targets.",H::Rime,H::Dusk},
    {"Twin Stars","STORM + SUN","Sunlance sends lightning through up to 3 more enemies per hit.",H::Storm,H::Sun},
    {"Blood Rose","GROVE + FLAME","Every 4th blade hit heals you for 3 and triggers a 48 damage eruption.",H::Grove,H::Flame},
    {"Thorn Moon","DUSK + GROVE","Add 3 spectral thorns to your orbit. All orbit hits restore 1 health.",H::Dusk,H::Grove},
    {"Solar Frost","SUN + RIME","Lances freeze targets for 1.5s. Your blade deals 50% more to chilled foes.",H::Sun,H::Rime},
    {"Sailor's Knot","PERFECT DODGE","Recover 30 health now and 6 on each perfect dodge.",H::Grove},
    {"Ghost Shoal","COMPANION","Two spirit fish send piercing darts at nearby enemies for 35 damage each every 1.8s.",H::Rime},
    {"River Toll","TREASURE","Gain 55 gold. Deal 4% more damage per 20 unspent gold, up to 40%.",H::Sun},
    {"Mooncleaver","FINISHER","Your third strike sends a piercing crescent forward for 105 damage.",H::Dusk},
    {"Falling Star","SUNLANCE","Each lance calls a meteor on its first target for 130 area damage.",H::Flame},
    {"Starfire","INVOCATION","Invoking your patron increases all damage by 75% for 4s.",H::Storm},

    {"Sunwheel","FINISHER","Your third swing hurls a blade that cuts bolts and deals 65 damage each way.",H::Sun},
    {"Lionheart","DASH STRIKE","Strike after a dash to send a wall of fire forward for 86 damage. It clears bolts.",H::Flame},
    {"Silken Step","DASH","Dash through foes to give them 3 marks. Crossing a foe cuts Sunlance cooldown by 1s.",H::Dusk},
    {"Bloodbloom","MARKS","Adding a third mark explodes for 55 damage and restores 2 health. Cast to reset.",H::Grove},
    {"Star Piercer","THRUST","Each thrust launches a spectral spear that pierces enemies for 37 damage.",H::Rime},
    {"Event Horizon","FINISHER","Each spin draws foes within 6m toward you for 65 damage and destroys their bolts.",H::Storm},
};
static_assert(std::size(gifts)==giftCount);
constexpr Contract prizes[]={
    {"Hunt","A blessing",0xffcf77,0,"Take no damage"},
    {"Refuge","Heal 28",0x7affaa,0,"Land lance hits",3},
    {"Hoard","+36 gold",0xffc155,0,"Break urns",3},
    {"Crucible","+12% damage",0xff8551,0,"Evade every eruption"},
    {"Break wards","Rare blessing",0xb68bff,1,"Break both wards",2,8.f},
    {"Elite hunt","2 rare choices",0xff5569,2,"Slay an elite",1,7.f},
    {"Spring","+18 max health",0x5aeedc,0,"Perfect dodge",1},
    {"Guardian","Grand blessing",0xffbf55,3},
    {"Haven","Keepsake",0x80ffc9,0}
};
constexpr Floor floors[]={
    {10.60f,7.95f,3.45f},{8.27f,9.24f,1.77f},{11.73f,6.83f,1.79f},
    {10.84f,9.07f,5.19f},{9.24f,8.52f,2.24f},{11.26f,8.38f,3.19f},
    {11.43f,9.19f,4.96f}
};
constexpr const char* chambers[realmCount][7]={
    {"Cinder Court","Ashen Causeway","Furnace Row","The Kiln","Black Anvil","Hall of Cages","Pit of Chains"},
    {"Mirror Lake","Rain Gallery","Sunken Stoa","Tidal Orrery","Stillwater Hall","Moonlit Quay","The Blue Abyss"},
    {"Rose Court","Silk Passage","Thorn Terrace","Starfall Garden","Ebon Shrine","Veil of Petals","Sunless Throne"}
};
}
const Aspect& aspect(Arm arm){
    static constexpr Aspect arms[]={
        {"Dawnfire","WINGED SWORD","Broad sweeping cuts. Destroy a bolt with your third strike to send a fiery bolt back.",0x68ffcf,
         {.292f,.275f,.436f},{24,29,44},{2.66f,2.66f,3.02f}},
        {"Rose Talons","TWIN BLADES","Rapid cuts leave up to three marks. Sunlance consumes each mark for 20 bonus damage.",0xff81a7,
         {.19f,.194f,.31f},{13,16,27},{2.11f,2.14f,2.49f}},
        {"Meridian","STAR SPEAR","Two piercing thrusts and a wide spin. Strike beyond 2.5 m for 35% more blade damage.",0xc29dff,
         {.353f,.384f,.53f},{33,37,56},{4.14f,4.29f,3.75f}}
    };
    return arms[int(arm)];
}
const Patron& patron(House h){return patrons[unsigned(h)<patronCount?int(h):5];}
const Blessing& giftInfo(Gift g){return gifts[unsigned(g)<giftCount?int(g):0];}
std::array<Gift,perHouse> catalog(House house){
    std::array<Gift,perHouse> result{};
    result.fill(Gift::None);
    int slot=0;
    for(int i=0;i<giftCount&&slot<perHouse;++i)if(gifts[i].house==house)
        result[slot++]=Gift(i);
    return result;
}
GradeOfGift rarity(Gift g){
    if(g>=Gift::Sunwheel&&g<Gift::None)return GradeOfGift::Mastery;
    if(int(g)>=poolCount)return GradeOfGift::Keepsake;
    return int(g)>=30?GradeOfGift::Bond:int(g)%5==4?GradeOfGift::Rare:GradeOfGift::Common;
}
const Contract& contract(RoomType t){return prizes[int(t)];}
const Floor& layoutFloor(int l){return floors[l];}
const char* Chamber::name()const{
    if(haven())return realm()==1?"Lantern Quay":"The Star Forge";
    return chambers[realm()][layout];
}
const char* foeName(Kind k){
    const char* names[]={"Hound","Seer","Titan","Avar","Harpy","Soul ward","Reaper","Bront","Thessa"};
    return names[int(k)];
}
const char* guardianName(int realm){
    const char* names[]={"BRONT, THE CHAINKEEPER","THESSA, THE UNDERTOW","AVAR, THE SUN EATER"};
    return names[realm];
}
const char* realmName(int realm){
    const char* names[]={"The Cinderworks","The Drowned Halls","The Eclipse Gardens"};
    return names[realm];
}
const char* difficultyName(int heat){
    const char* names[]={"Oathbound","Ember I","Ember II","Ember III"};
    return names[std::clamp(heat,0,maxHeat)];
}
uint32_t branchSeed(uint32_t seed,int chamber,int stream,int route){
    uint32_t v=seed+0x9e3779b9u*(chamber+1u)+0x846ca68bu*stream+0xa511e9b3u*route;
    v^=v>>16;v*=0x7feb352du;v^=v>>15;v*=0x846ca68bu;v^=v>>16;
    return v?v:1;
}
int Grimoire::affinity(House h)const{
    int total=0;
    for(int i=0;i<count;++i)if(giftInfo(list[i]).house==h||giftInfo(list[i]).partner==h)++total;
    return total;
}
bool Grimoire::add(Gift g){
    if(unsigned(g)>=giftCount||has(g))return false;
    list[count++]=g;
    mask|=1ull<<unsigned(g);
    return true;
}

Draft deal(uint32_t seed,int depth,int redraw,Source source,const Grimoire& book,int rareSlots,Draft avoid){
    if(source==Source::Haven){
        if(depth==5)return {Gift::TideKnot,Gift::Shoal,Gift::Toll};
        return {Gift::Crescent,Gift::Meteor,Gift::Bellows};
    }
    Dice rng{branchSeed(seed,depth,41+int(source),redraw)};
    Draft out{Gift::None,Gift::None,Gift::None};
    bool shown[patronCount]={};
    int affinity[patronCount];
    for(int i=0;i<patronCount;++i)affinity[i]=book.affinity(House(i));
    static constexpr Gift openers[]={
        Gift::Brand,Gift::Scorch,Gift::IceStep,Gift::Shatter,Gift::Conduit,Gift::VoltStep,
        Gift::Bramble,Gift::Echo,Gift::ShadeStep,Gift::Knives,Gift::Trident,Gift::Return
    };
    for(int slot=0;slot<3;slot++){
        bool premium=slot<rareSlots;
        // Prefer a new patron per card and three new choices after a redraw.
        // Fall back in stages when the remaining rare pool is nearly exhausted.
        for(int pass=0;pass<4&&out[slot]==Gift::None;++pass){
            int total=0;
            for(int i=0;i<poolCount;++i){
                Gift g=Gift(i);
                if(book.has(g)||std::find(out.begin(),out.end(),g)!=out.end())continue;
                if(source==Source::First && std::find(std::begin(openers),std::end(openers),g)==std::end(openers))continue;
                const auto& info=giftInfo(g);
                const auto grade=rarity(g);
                int p=int(info.house);
                if(grade==GradeOfGift::Bond&&(!affinity[p]||!affinity[int(info.partner)]))continue;
                if(pass<3&&premium&&grade==GradeOfGift::Common)continue;
                if(pass<2&&std::find(avoid.begin(),avoid.end(),g)!=avoid.end())continue;
                if(pass==0&&shown[p])continue;
                int weight=grade==GradeOfGift::Bond?36:grade==GradeOfGift::Rare?(premium?18:depth<3?2:6):12;
                if(affinity[p])weight=weight*3/2;
                total+=weight;
                if(rng.index(total)<weight)out[slot]=g;
            }
        }
        shown[int(giftInfo(out[slot]).house)]=true;
    }
    for(int i=2;i>=1;--i)std::swap(out[i],out[rng.index(i+1)]);
    return out;
}

Draft guardianDraft(uint32_t seed,int depth,int redraw,const Grimoire& book,Arm arm,Draft avoid){
    // Leave two grand blessings available. A redraw swaps to the other
    // technique, or to a third blessing if the other technique is already owned.
    auto cards=deal(seed,depth,redraw,Source::Chamber,book,3,avoid);
    int slot=int(branchSeed(seed,depth,86)%3u);
    int first=int(Gift::Sunwheel)+int(arm)*2;
    int side=int(branchSeed(seed,depth,87)&1u)^(redraw&1);
    for(int k=0;k<2;k++){
        Gift g=Gift(first+(side^k));
        if(book.has(g)||std::find(avoid.begin(),avoid.end(),g)!=avoid.end())continue;
        cards[slot]=g;
        break;
    }
    return cards;
}

V Floor::clamp(V p,float r)const{
    p.x=std::clamp(p.x,r-x,x-r);
    p.z=std::clamp(p.z,r-z,z-r);
    float excess=std::abs(p.x)+std::abs(p.z)-(x+z-cut-1.414214f*r);
    if(excess>0){
        p.x-=std::copysign(.5f*excess,p.x);
        p.z-=std::copysign(.5f*excess,p.z);
    }
    return p;
}
std::array<V,8> Floor::rim(float out)const{
    float w=x+out,d=z+out,c=cut+out*.5857864f;
    return {{{-w+c,d},{w-c,d},{w,d-c},{w,-d+c},{w-c,-d},{-w+c,-d},{-w,-d+c},{-w,d-c}}};
}
V Chamber::resolve(V p,float radius,bool ghost)const{
    p=floor.clamp(p,radius);
    if(ghost)return p;
    for(int i=0;i<columnCount;++i){
        V d=p-columns[i].pos;
        float r=columns[i].radius+radius;
        if(d.len2()<r*r)p=columns[i].pos+d.unit({0,-1})*r;
    }
    return p;
}
bool Chamber::clearLine(V a,V b,float radius,bool airborne)const{
    V delta=b-a;
    for(int i=0;i<columnCount;++i){
        if(airborne&&pool(i))continue;
        V d=columns[i].pos-a;
        float q=sat(dot(d,delta)/std::max(.0001f,delta.len2()));
        if((d-delta*q).len2()<sq(columns[i].radius+radius))return false;
    }
    return true;
}
V Chamber::steer(V p,V target,float radius)const{
    V to=target-p,n=to.unit();
    float closest=to.len();
    V best=n;
    for(int i=0;i<columnCount;++i){
        V d=columns[i].pos-p;
        float r=columns[i].radius+radius+.118f;
        float along=dot(d,n),across=dot(d,n.right());
        if(along<=0||along>closest||std::abs(across)>=r)continue;
        closest=along;
        V axis=d.unit(n);
        V side=axis.right()*(across>0?-1.f:1.f);
        float s=sat(r/std::max(.01f,d.len()));
        best=axis*std::sqrt(std::max(0.f,1-s*s))+side*s;
    }
    return best;
}
Chamber chamberFor(uint32_t seed,int depth,int route){
    Chamber a;
    a.depth=depth;
    int realm=a.realm(),beat=a.step();
    a.route=depth==1||beat==3?0:route&1;
    a.seed=branchSeed(seed,depth,2,a.route);
    // Shuffle six plans once per region. Its three pairs of exits never lead
    // to the same floor twice, regardless of earlier route choices.
    int ids[]={0,1,2,3,4,5};
    Dice deck{branchSeed(seed,realm,3)};
    int lock=realm==0?1:0;
    for(int i=5;i>lock;i--)std::swap(ids[i],ids[lock+deck.index(i-lock+1)]);
    a.layout=beat==3?6:ids[2*beat+a.route];
    a.floor=floors[a.layout];
    if(beat==3)a.type=RoomType::Guardian;
    else if(depth>1){
        bool hard=((branchSeed(seed,depth,4)&1u)^unsigned(a.route))!=0;
        constexpr RoomType safer[]={RoomType::Sanctuary,RoomType::Hoard,RoomType::Spring};
        constexpr RoomType risky[]={RoomType::Rift,RoomType::Champion,RoomType::Crucible};
        int index=(beat+int(branchSeed(seed,realm,hard?21:22)%3u))%3;
        a.type=hard?risky[index]:beat==0?RoomType::Haven:safer[index];
    }
    auto column=[&](float x,float z,float r){a.columns[a.columnCount++]={{x,z},r};};
    float s=(a.seed&1u)?1.f:-1.f;
    if(a.haven()){
        for(float sign:{-1.f,1.f}){
            column(sign*4.68f,3.98f,.79f);
            column(sign*5.32f,-2.62f,.72f);
        }
        return a;
    }
    switch(a.layout){
    case 0:if(realm){column(-5.4f,1.3f*s,.79f);column(5.4f,-1.3f*s,.79f);}break;
    case 1:for(float sign:{-1.f,1.f})for(float k:{-1.f,1.f})column(sign*4.04f,k*3.48f,.78f);break;
    case 2:column(-5.21f,0,1.67f);column(5.21f,0,1.67f);break;
    case 3:column(0,0,1.53f);break;
    case 4:column(-3.17f,-2.16f*s,1.01f);column(3.17f,2.16f*s,1.01f);break;
    case 5:column(-6.f,1.87f*s,1.35f);column(6.f,1.87f*s,1.35f);column(0,-2.17f*s,.91f);break;
    default:break;
    }
    if(!a.boss()){
        Dice pots{branchSeed(a.seed,depth,5)};
        for(float sign:{-1.f,1.f}){
            float outer=a.floor.x-.95f;
            float z=a.floor.z-a.floor.cut+.13f;
            for(int i:{-1,1}){
                V p={outer*sign,i*(z-pots.range(.34f,1.21f))};
                a.urns[a.urnCount++]=a.resolve(p,.51f);
            }
            if(a.type==RoomType::Hoard||realm==2)a.urns[a.urnCount++]=
                a.resolve({sign*(a.floor.x-a.floor.cut-1.4f),-a.floor.z+.94f},.51f);
        }
    }
    return a;
}
Pack packFor(const Chamber& r,int heat){
    Pack pack;
    Dice dice{branchSeed(r.seed,r.depth,6)};
    if(r.haven())return pack;
    if(r.boss()){
        Kind guardian[]={Kind::Warden,Kind::Oracle,Kind::Regent};
        pack.sites[0]={guardian[r.realm()],{0,3.55f},0,false};
        pack.count=1;
        return pack;
    }
    if(r.depth==1){
        pack.sites[0]={Kind::Hound,{-5.77f,1.55f},0};
        pack.sites[1]={Kind::Hound,{5.24f,2.41f},.23f};
        pack.sites[2]={Kind::Hound,{dice.sym()*2.16f,6.11f},.52f};
        pack.sites[3]={Kind::Seer,{(r.seed&1)?-5.f:5.f,5.63f},1.04f};
        pack.count=4;
        return pack;
    }
    const bool ward=r.type==RoomType::Rift;
    int n=5+r.realm()*2+(r.step()==2?1:0)+(heat>=2?1:0);
    int elite=r.type==RoomType::Champion?1+r.realm():r.type==RoomType::Crucible?1:0;
    Kind types[]={Kind::Hound,Kind::Seer,Kind::Titan,Kind::Harpy,Kind::Reaper};
    int kinds=r.depth==2?4:5;
    std::array<int,5> weights{0,0,0,0,0};
    for(int i=0;i<n;++i){
        Kind kind;
        if(ward&&i<2)kind=Kind::Ward;
        else{
            int id=i==0?(r.depth==2?2:4):i==1?3:dice.index(kinds);
            auto full=[&](){return weights[id]>=(id==0?4:id==1||id==3?2:2);};
            for(int k=0;k<kinds&&full();++k)id=(id+1)%kinds;
            if(id==1&&weights[3]>=2&&weights[1]>=1)id=0;
            kind=types[id];++weights[id];
        }
        // Select the best of a bounded set of sites. Keep the entrance open
        // and favor a spread so a single forward attack cannot clear the room.
        V best{};
        float bestScore=-1;
        for(int attempt=0;attempt<42;attempt++){
            float side=(i%2)?-1.f:1.f;
            V p={dice.sym()*(r.floor.x-1),dice.range(-r.floor.z+.88f,r.floor.z-1)};
            if(i<2)p={dice.range(1.71f,r.floor.x-.94f)*side,dice.range(1.7f,r.floor.z-1.11f)};
            if(ward&&i<2)p={side*dice.range(3.89f,6.66f),dice.range(-.09f,3.48f)};
            p=r.resolve(p,1.03f);
            float safe=(p-r.arrival()).len();
            float score=std::min(safe-3.1f,4.3f);
            for(int j=0;j<i;++j)score=std::min(score,(p-pack.sites[j].pos).len());
            for(int j=0;j<r.urnCount;++j)score=std::min(score,(p-r.urns[j]).len()+.95f);
            score+=.16f*dice.unit();
            if(score>bestScore){bestScore=score;best=p;}
        }
        float delay=i<4?i*.18f:1.55f+(i-4)*.79f;
        pack.sites[pack.count++]={kind,best,delay,i<elite};
    }
    return pack;
}
}
