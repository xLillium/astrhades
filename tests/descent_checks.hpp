#pragma once
#include "../src/archive.hpp"
#include <chrono>
#include <string>
#include <fstream>

static void routes(){
    Dice dice{783711};
    for(int sample=0;sample<768;sample++){
        uint32_t key=dice.next();
        Grimoire book;
        for(int depth=1;depth<=lastChamber;depth++){
            auto a=chamberFor(key,depth,0),b=chamberFor(key,depth,1);
            if(depth!=1&&depth%4){
                CHECK(a.type!=b.type&&a.layout!=b.layout);
                CHECK(contract(a.type).rareSlots+contract(b.type).rareSlots<=2);
            }
            if(a.step()&&a.step()<3)for(int prev=depth-a.step();prev<depth;prev++)
                for(int route:{0,1}){
                    int id=chamberFor(key,prev,route).layout;
                    CHECK(id!=a.layout&&id!=b.layout);
                }
            for(const auto& r:{a,b}){
                const auto pack=packFor(r,sample%4);
                CHECK(pack.count>=(r.haven()?0:1)&&pack.count<=maxEnemies);
                CHECK((pack.count==0)==r.haven());
                CHECK(pack.count==1?r.boss():!r.boss());
                CHECK((r.resolve(r.arrival(),heroRadius)-r.arrival()).len()<.0001f);
                for(int i=0;i<pack.count;i++){
                    const auto& site=pack.sites[i];
                    CHECK((site.pos-r.arrival()).len()>3.19f);
                    CHECK((site.pos-r.resolve(site.pos,.44f)).len()<.001f);
                    CHECK((r.type==RoomType::Rift&&i<=1)==(site.kind==Kind::Ward));
                }
                CHECK(r.urnCount<=maxUrns&&r.columnCount<=maxPillars);
                for(int i=0;i<r.urnCount;i++){
                    auto q=r.urns[i];
                    CHECK((r.resolve(q,.45f)-q).len()<.01f);
                    for(int j=0;j<i;j++)CHECK((q-r.urns[j]).len()>.81f);
                }
                for(int i=0;i<3;i++){
                    if(i>=r.exits()&&!(i==2&&r.market()))continue;
                    V q=r.goal(i);
                    CHECK((r.resolve(q,heroRadius)-q).len()<.001f);
                    V pos=r.resolve({r.floor.x*dice.sym(),r.floor.z*dice.sym()},heroRadius);
                    for(int k=0;k<350&&(pos-q).len()>1.39f;k++)
                        pos=r.resolve(pos+r.steer(pos,q,heroRadius)*.098f,heroRadius);
                    if((q-pos).len()>=1.4f)std::printf("Path failed %u depth %d side %d layout %d dest %d at %.2f %.2f\n",key,depth,r.route,r.layout,i,pos.x,pos.z);
                    CHECK((pos-q).len()<1.4f);
                }
            }
            if(depth>1){
                Battle test;test.seed=key;test.book=book;
                test.room=chamberFor(key,depth-1,0);test.routes={a,b};
                auto previews=test.previews();
                CHECK(previews==test.previews());
                if(!a.boss())CHECK(previews[0]!=previews[1]);
                for(int side:{0,1}){
                    test.room=test.routes[side];test.wave=depth;
                    Gift shown=previews[side];
                    if(test.room.boss()||test.room.haven()){CHECK(shown==Gift::None);continue;}
                    CHECK(shown!=Gift::None&&!book.has(shown));
                    test.openDraft(Source::Chamber);
                    CHECK(std::find(test.offers.begin(),test.offers.end(),shown)!=test.offers.end());
                }
            }
            Source source=depth==1?Source::First:Source::Chamber;
            auto draw=deal(key,depth,0,source,book,source==Source::First?0:contract(a.type).rareSlots);
            CHECK(draw==deal(key,depth,0,source,book,source==Source::First?0:contract(a.type).rareSlots));
            auto replacement=deal(key,depth,1,source,book,0,draw);
            for(auto& cards:{draw,replacement})for(int i=0;i<3;i++){
                Gift g=cards[i];
                CHECK(g!=Gift::None&&!book.has(g));
                for(int j=0;j<i;j++)CHECK(g!=cards[j]);
                if(rarity(g)==GradeOfGift::Bond){
                    CHECK(book.affinity(giftInfo(g).house)>0&&book.affinity(giftInfo(g).partner)>0);
                }
            }
            for(auto g:replacement)CHECK(std::find(draw.begin(),draw.end(),g)==draw.end());
            auto card=draw[dice.index(3)];
            CHECK(book.add(card)&&book.has(card)&&!book.add(card));
        }
    }
}

static void powersAndProgress(){
    Battle b;
    b.start(519,House::Flame,0,true);
    auto initial=b.offers;
    step(b,136);CHECK(b.waveAge==0&&b.phase==Phase::Gift&&b.hero.hp==100);
    CHECK(b.reroll()&&b.offers!=initial&&b.redrawPrice()==16&&!b.reroll());
    auto pick=b.offers[1];CHECK(b.take(1)&&b.has(pick)&&!b.take(0)&&b.phase==Phase::Fight);
    b.hero.hp=83;
    b.foes={};b.waveKills=b.waveCount;
    step(b,130);CHECK(b.phase==Phase::Gift&&b.source==Source::Chamber&&b.hero.hp==89);
    CHECK(b.take(2)&&b.phase==Phase::Exits);
    int hp=b.hero.hp;
    step(b,240);CHECK(b.wave==1&&b.phase==Phase::Exits);
    CHECK(!b.request(2)&&b.request(1));
    step(b,18,Input{{1,0}});
    CHECK(b.walkingTo==-1&&b.wave==1);
    CHECK(b.request(1));
    for(int i=0;i<840&&b.wave==1;i++)b.advance({});
    CHECK(b.wave==2&&b.book.count==2&&b.room.route==1&&b.hero.hp==hp);
    b.startWave(3);b.foes={};b.reserves=0;b.waveKills=b.waveCount;step(b,127);
    CHECK(b.take(0)&&b.phase==Phase::Exits);
    b.gold=120;b.hero.hp=21;
    CHECK(b.request(2));
    step(b,540);CHECK(b.phase==Phase::Shop);
    CHECK(b.buy(0)&&b.hero.hp==56&&!b.buy(0));
    CHECK(b.buy(1)&&b.hero.hp==76&&!b.buy(1));
    CHECK(b.buy(2)&&b.phase==Phase::Gift&&b.gold==7);
    CHECK(b.take(1)&&b.phase==Phase::Shop&&!b.buy(2));
    b.leaveShop();CHECK(b.phase==Phase::Exits&&b.request(0));
    for(int i=0;i<520&&b.wave==3;i++)b.advance({});
    CHECK(b.wave==4&&b.phase==Phase::Intro&&b.boss());
    b.skipIntro();step(b,130);auto* boss=b.boss();CHECK(boss&&boss->targetable());
    b.impact(*boss,99999,{},0,true);
    CHECK(boss->hp==boss->maxHp/2&&boss->bound&&!boss->targetable()&&b.sentinels()==2);
    b.impact(*boss,99999,{},0,true);CHECK(boss->hp==boss->maxHp/2);
    step(b,166);for(auto& e:b.foes)if(!e.boss()&&e.alive())b.impact(e,99999,{},0,true);
    step(b,30);CHECK(!boss->bound&&boss->targetable());
    b.events.clear();b.impact(*boss,99999,{},0,true);
    step(b,24);CHECK(b.phase==Phase::Clear&&b.finale()>=0&&b.finale()<breakTime);
    for(const auto& event:b.events)CHECK(event.type!=Cue::Vanquish);
    step(b,42);CHECK(b.finale()>breakTime);
    int burst=0;
    for(const auto& event:b.events)burst+=event.type==Cue::Vanquish&&event.kind==Kind::Warden;
    CHECK(burst==1);
    step(b,111);CHECK(b.phase==Phase::Gift&&b.finale()<0);
    for(int i=0;i<patronCount;i++){
        b=exercise();b.invocation=House(i);b.charge=100;b.hero.hp=50;
        b.spawn(Kind::Titan,{0,3},0);b.foes[1].enter(State::Track);b.foes[1].delay=90;
        Input cmd;cmd.invoke=true;step(b,1,cmd);
        CHECK(b.charge<4&&b.invocations==1&&b.hero.invuln>0);
        if(i==int(House::Dusk))CHECK(b.hero.phantom>2.9f);
        if(i==int(House::Rime))CHECK(b.foes[1].frozen>2.9f);
        if(i==int(House::Grove))CHECK(b.hero.hp==74);
    }
    b=exercise();
    b.grant(Gift::Phoenix);b.grant(Gift::Frostguard);b.grant(Gift::Heart);b.grant(Gift::HighWind);
    CHECK(b.hero.hp==140&&b.hero.dodge==3);
    CHECK(!b.hurt(999,{},0)&&b.hero.hp==140&&!b.guarded);
    step(b,99);
    CHECK(b.hurt(999,{},0)&&b.hero.hp==70&&b.reborn);
    step(b,254);CHECK(b.hurt(999,{},0)&&b.hero.hp==0);
    b=exercise();
    b.grant(Gift::Brand);b.spawn(Kind::Titan,{0,3},0);b.foes[1].enter(State::Recover,30);
    Input cmd;cmd.aim={0,1};cmd.attackPressed=true;step(b,420,cmd);
    CHECK(b.foes[1].hp==175-24-36);
    b=exercise();
    b.grant(Gift::Return);b.spawn(Kind::Titan,{0,3},0);b.foes[1].enter(State::Recover,30);
    cmd={};cmd.aim={0,1};cmd.special=true;step(b,154,cmd);CHECK(b.foes[1].hp==175-142);
    for(int i=0;i<giftCount;i++){
        b.start(9003+i);b.grant(Gift(i));b.startWave(7,i%2);
        CHECK(b.book.count==1&&b.has(Gift(i)));
        qa::Pilot a;
        for(int k=0;k<1600;k++){b.advance(a.decide(b));b.events.clear();}
        CHECK(std::isfinite(b.hero.pos.x)&&b.hero.hp<=b.capacity()&&b.damageDealt>0);
    }
}

static void wallImpacts(){
    auto launch=[](V from,V direction,bool heavy=true,bool lance=false,int armor=0,bool dash=false){
        auto b=exercise();
        b.spawn(Kind::Reaper,from,0);
        auto& e=b.foes[1];
        e.enter(State::Recover,5);e.armor=armor;
        b.hero.riposte=dash;
        b.impact(e,20,direction,lance?8.2f:heavy?11.2f:4.15f,heavy,lance);
        return b;
    };
    auto count=[](const Battle& b){
        return std::count_if(b.events.begin(),b.events.end(),[](auto& e){return e.type==Cue::Wall;});
    };
    for(int subtype=0;subtype<3;++subtype){
        Battle b=launch({9.36f,0},{1,0},subtype==0,subtype==1,0,subtype==2);
        b.pots[0]={{9.9f,0},true,4};
        step(b,36);
        const auto& e=b.foes[1];
        CHECK(e.hp==66&&e.state==State::Flinch&&e.flight==0);
        CHECK(e.knock.x<0&&e.pos.x<=b.room.floor.x-e.radius+.001f);
        CHECK(count(b)==1&&b.gold==4&&!b.pots[0].whole&&b.charge>=8.85f);
        step(b,95);CHECK(count(b)==1);
    }
    for(bool water:{false,true}){
        Battle b=launch({3.31f,0},{1,0});
        b.room.layout=water?2:3;b.room.columnCount=1;b.room.columns[0]={{5.39f,0},.87f};
        step(b,46);
        CHECK(count(b)==(water?0:1));
        CHECK(b.foes[1].hp==(water?100:66));
    }
    for(auto b:{launch({9.93f,0},{1,0},false),launch({9.93f,0},{1,0},true,false,99),
                launch({10,0},{.02f,.9998f}),launch({3,0},{1,0}),launch({9.93f,0},{-1,0})}){
        step(b,82);CHECK(count(b)==0);
    }
    for(auto type:{Kind::Titan,Kind::Ward,Kind::Warden,Kind::Oracle,Kind::Regent}){
        auto b=exercise();b.spawn(type,{9.47f,0},0);auto& e=b.foes[1];
        e.enter(State::Recover,5);
        b.impact(e,11,{1,0},17,true);CHECK(e.flight==0);
        step(b,50);CHECK(count(b)==0);
    }
    auto b=launch({9.56f,0},{1,0});
    b.foes[1].hp=13;
    step(b,52);CHECK(b.kills==1&&b.waveKills==1&&b.gold==2&&count(b)==1);
}

static void armory(){
    Battle b=exercise();b.grant(Gift::Zeal);CHECK(std::abs(b.charge-25)<.001f);
    b.arm=Arm::Talons;
    b.spawn(Kind::Titan,{0,2.8f},0);
    Foe& e=b.foes[1];
    e.hp=e.maxHp=450;e.enter(State::Recover,30);
    Input cmd;cmd.aim={0,1};cmd.attack=true;
    for(int i=0;i<110&&e.brands<3;i++)step(b,1,cmd);
    CHECK(e.brands==3&&b.hits==3&&e.hp==450-13-16-27);
    step(b,55);
    e.pos=b.hero.pos+V{0,2.88f};
    cmd.attack=false;cmd.special=true;step(b,60,cmd);
    CHECK(e.brands==0&&e.hp==450-13-16-27-71-60);
    b=exercise();b.arm=Arm::Meridian;
    b.spawn(Kind::Titan,{0,4.35f},0);b.spawn(Kind::Titan,{2.97f,.4f},0);
    for(int j:{1,2})b.foes[j].enter(State::Recover,30);
    cmd={};cmd.aim={0,1};cmd.attackPressed=true;step(b,72,cmd);
    CHECK(b.foes[1].hp==175-45&&b.foes[2].hp==175);
    CHECK(b.hero.pos.z<.47f);
    b.startWave(4);CHECK(b.arm==Arm::Meridian);
    b=exercise();b.arm=Arm::Meridian;b.grant(Gift::Echo);
    b.spawn(Kind::Titan,{0,2.75f},0);b.foes[1].pos={0,2.2f};b.foes[1].enter(State::Recover,30);step(b,72,cmd);
    CHECK(b.foes[1].hp==175-33-15);
}

static void masteries(){
    Grimoire library;
    for(int i=0;i<patronCount;++i){
        auto domain=catalog(House(i));
        for(auto g:domain)CHECK(g!=Gift::None&&giftInfo(g).house==House(i)&&library.add(g));
        CHECK(rarity(domain[4])==GradeOfGift::Rare&&rarity(domain[5])==GradeOfGift::Bond);
        CHECK(rarity(domain[6])==GradeOfGift::Keepsake&&rarity(domain[7])==GradeOfGift::Mastery);
    }
    CHECK(library.count==giftCount);
    for(int run=1;run<=120;run++)for(Arm arm:{Arm::Dawnfire,Arm::Talons,Arm::Meridian}){
        Battle b;b.start(run);b.arm=arm;
        b.startWave(4);b.openDraft(Source::Chamber);
        auto pick=[&](){
            int n=0,id=0;
            for(int i=0;i<3;i++)if(rarity(b.offers[i])==GradeOfGift::Mastery){
                CHECK(masteryArm(b.offers[i])==arm);id=i;n++;
            }
            CHECK(n==1);return id;
        };
        Gift first=b.offers[pick()];
        CHECK(b.reroll());
        int second=pick();CHECK(b.offers[second]!=first);
        CHECK(b.take(second));
        b.startWave(5);CHECK(b.bonusDraw==1);
        b.startWave(8);b.openDraft(Source::Chamber);
        CHECK(b.offers[pick()]==first);
        CHECK(b.reroll());
        for(auto g:b.offers)CHECK(rarity(g)!=GradeOfGift::Mastery);
    }
    auto target=[](Gift g,float distance){
        auto b=exercise();b.arm=masteryArm(g);b.grant(g);
        b.spawn(Kind::Titan,{0,distance},0);b.foes[1].enter(State::Recover,30);
        return b;
    };
    Input hit;hit.attackPressed=true;hit.aim={0,1};
    auto b=target(Gift::Sunwheel,5.63f);
    b.hero.combo=2;b.hero.comboTime=.69f;
    b.shoot({0,4.2f},{0,.001f},15);
    step(b,136,hit);
    CHECK(b.foes[1].hp==175-130&&b.bolts[0].life<=0);
    b=target(Gift::Lionheart,5.6f);b.hero.dashStrike=.19f;
    b.shoot({.98f,4.2f},{0,.001f},15);step(b,71,hit);
    CHECK(b.foes[1].hp==175-86&&b.bolts[0].life<=0);
    b=target(Gift::Bloom,2.8f);b.hero.hp=71;
    Input repeat=hit;repeat.attack=true;
    for(int k=0;k<110&&b.foes[1].brands<3;k++)step(b,1,repeat);
    CHECK(b.hero.hp==73&&b.foes[1].brands==3&&b.foes[1].hp==175-13-16-27-55);
    b=target(Gift::Silk,2.81f);b.hero.special=2.88f;
    b.spawn(Kind::Hound,{1.14f,3.8f},0);b.foes[2].enter(State::Recover,30);
    Input glide;glide.dash=true;glide.aim=glide.move={0,1};step(b,33,glide);
    CHECK(b.foes[1].brands==3&&b.foes[2].brands==3);
    CHECK(b.hero.special>1.5f&&b.hero.special<1.7f);
    b=target(Gift::Comet,6.42f);step(b,59,hit);
    CHECK(b.foes[1].hp==175-37);
    b=target(Gift::Gravity,5.95f);b.hero.combo=2;b.hero.comboTime=1;
    b.shoot({-4.1f,0},{.001f,0},15);step(b,31,hit);
    CHECK(b.foes[1].hp<=175-65&&b.foes[1].pos.z<3.96f&&b.bolts[0].life<=0);
}

static void keepsakes(){
    Battle b;
    for(int depth:{5,9}){
        for(int i=0;i<3;i++){
            b.start(72051);
            b.startWave(depth,!chamberFor(b.seed,depth,0).haven());
            CHECK(b.room.haven()&&b.phase==Phase::Visit&&!b.remaining());
            step(b,481);CHECK(b.phase==Phase::Visit&&b.time==0&&b.request(3));
            step(b,111);CHECK(b.phase==Phase::Gift&&b.source==Source::Haven&&!b.reroll());
            Gift g=b.offers[i];CHECK(rarity(g)==GradeOfGift::Keepsake);
            CHECK(b.take(i)&&b.has(g)&&b.phase==Phase::Exits);
            CHECK(b.request(i%2));step(b,420);
            CHECK(b.wave==depth+1&&b.has(g)&&b.room.route==i%2);
        }
    }
    b=exercise();b.hero.hp=41;b.grant(Gift::TideKnot);CHECK(b.hero.hp==71);
    Input cmd;cmd.dash=true;cmd.aim={1,0};step(b,1,cmd);
    CHECK(!b.hurt(9,{},0)&&b.hero.hp==77);
    CHECK(!b.hurt(9,{},0)&&b.hero.hp==77);
    b=exercise();b.grant(Gift::Toll);CHECK(b.gold==55&&b.passiveDamage()==8);
    b.gold=210;CHECK(b.passiveDamage()==40);
    b.gold=39;CHECK(b.passiveDamage()==4);
    b=exercise();b.grant(Gift::Bellows);b.call();CHECK(b.starfire>=3.99f);
    b.spawn(Kind::Titan,{0,3.8f},0);b.foes[1].enter(State::Recover,42);
    b.impact(b.foes[1],40,{},0,false);CHECK(b.foes[1].hp==105);
    step(b,520);CHECK(b.starfire<=0);
    b=exercise();b.grant(Gift::Meteor);
    b.spawn(Kind::Titan,{0,3.8f},0);b.foes[1].enter(State::Recover,42);
    cmd={};cmd.aim={0,1};cmd.special=true;step(b,34,cmd);
    CHECK(b.foes[1].hp==104&&b.meteors[0].delay>0);
    step(b,67);CHECK(!b.foes[1].alive());
    b=exercise();b.grant(Gift::Crescent);b.hero.combo=2;b.hero.comboTime=.4f;
    b.spawn(Kind::Titan,{0,7.1f},0);b.foes[1].enter(State::Recover,42);
    cmd={};cmd.aim={0,1};cmd.attackPressed=true;step(b,72,cmd);
    CHECK(b.foes[1].hp==70);
    b=exercise();b.grant(Gift::Shoal);
    b.spawn(Kind::Titan,{0,6.45f},0);b.foes[1].enter(State::Recover,42);
    step(b,168);CHECK(b.foes[1].hp==105);
}

static void guardianHazards(){
    Battle b;
    for(int k=0;k<3;++k){
        b.start();b.startWave((k+1)*4);b.skipIntro();
        b.foes[0].enter(State::Recover,70);
        b.nextOmen=99;
        Hazard type=k==0?Hazard::Fault:k==1?Hazard::Surge:Hazard::Eclipse;
        b.conjure(type,{},{1,0});
        for(int i=0;i<560;i++){
            Span area=b.danger(i*.01f);
            CHECK((b.room.floor.clamp(area.a,0)-area.a).len()<.001f);
            CHECK((b.room.floor.clamp(area.b,0)-area.b).len()<.001f);
            CHECK(area.distance((area.a+area.b)*.5f)<0);
            CHECK(area.distance(area.a+(area.b-area.a).unit().right()*1.7f)>.7f);
        }
        b.hero.pos=k==1?V{0,b.room.floor.z-.47f}:V{};
        step(b,int(b.omen.tell*tickRate)-3);CHECK(b.hero.hp==maxHealth);
        Battle dash=b;
        Input cmd;cmd.dash=true;cmd.move={1,0};
        step(dash,10,cmd);CHECK(dash.hero.hp==maxHealth&&dash.perfect==1&&dash.hero.precision>0);
        cmd={};cmd.aim={1,0};cmd.attack=true;step(dash,26,cmd);
        CHECK(dash.hero.act==Act::Swing&&dash.hero.counter);
        step(b,10);CHECK(b.hero.hp<maxHealth&&b.damageTaken>0);
        step(b,480);CHECK(!b.omen.live());
    }
    b.start();b.foes={};b.waveKills=b.waveCount;
    step(b,2);CHECK(b.phase==Phase::Clear&&b.feats==1&&earnings(b)==2);
    b.start();CHECK(b.hurt(3,{},0));b.foes={};b.waveKills=b.waveCount;
    step(b,8);CHECK(b.phase==Phase::Clear&&!b.feats&&earnings(b)==1);
    for(int key=1;key<4096;key++){
        if(chamberFor(key,2,0).type!=RoomType::Rift)continue;
        b.start(key);b.startWave(2);
        b.hero.invuln=36;
        int n=b.waveCount;
        step(b,464);CHECK(b.wardsLeft()==2&&b.waveCount==n+2);
        for(auto& e:b.foes)if(e.kind==Kind::Ward&&e.alive())b.impact(e,99999,{},0,true);
        CHECK(!b.wardsLeft()&&b.featMet());step(b,660);
        CHECK(b.waveCount==n+2&&b.featMet());
        return;
    }
    CHECK(false);
}

// Resume a full descent from fresh Archive objects, once at each legal
// boundary, so saves are exercised with real builds and route histories.
static void interruptedRun(){
    namespace fs=std::filesystem;
    fs::path folder=fs::temp_directory_path()/("VowResume_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    for(int i=0;i<6;i++){
        Archive active;active.load(folder);
        active.profile.arm=Arm(i%3);
        active.profile.heat=i<3?0:i-2;
        Battle b;active.profile.launch(b,i<3?37031+i*7919:37031);
        qa::Pilot a;
        int snapshots=0;
        bool save=true;
        for(int n=0;n<60000&&b.result==Result::Active;n++){
            if(save&&b.phase!=Phase::Clear&&b.phase!=Phase::Crossing){
                ++snapshots;
                CHECK(active.checkpoint(b));
                if(snapshots==1){
                    Battle practice;
                    practice.practice(Arm((i+1)%3));
                    for(int t=0;t<1200;t++){
                        Input move{};
                        move.aim={0,-1};move.move=dir(t*tick);
                        move.dash=t%110==0;move.attack=t%300<140;move.special=t%140==0;
                        practice.advance(move);practice.events.clear();
                    }
                    CHECK(practice.phase==Phase::Practice&&practice.result==Result::Active&&!practice.nearest({}));
                    CHECK(!active.checkpoint(practice)&&active.saved.seed==b.seed&&active.saved.phase==b.phase);
                    CHECK(active.saved.arm==b.arm&&active.profile.arm==b.arm);
                }
                Archive disk;disk.load(folder);CHECK(disk.available&&!disk.failed&&!disk.recovered);
                const auto& c=disk.saved;
                CHECK(c.wave==b.wave&&c.seed==b.seed&&c.room.type==b.room.type&&c.room.route==b.room.route);
                CHECK(c.arm==b.arm&&c.heat==b.heat&&c.phase==b.phase&&c.book.mask==b.book.mask&&c.feats==b.feats);
                CHECK(c.hero.hp==b.hero.hp&&c.gold==b.gold&&c.charge==b.charge&&c.time==b.time);
                CHECK(c.offers==b.offers&&c.journeyMask==b.journeyMask&&c.shopMask==b.shopMask);
                disk.resume(b);
            }
            int serial=b.phaseSerial;
            a.visit(b);b.advance(a.decide(b));b.events.clear();
            save=b.phaseSerial!=serial;
        }
        CHECK(b.result==Result::Victory&&snapshots>=36);
        active.profile.finish(b);CHECK(active.erase()&&active.writeProfile());
        Archive finished;finished.load(folder);
        CHECK(!finished.available&&!finished.failed&&!finished.recovered);
        CHECK(finished.profile.heat==b.heat&&finished.profile.topHeat==b.heat&&finished.profile.arm==b.arm);
    }
    for(auto name:{"profile.sav","profile.sav.bak","descent.sav","descent.sav.bak"})fs::remove(folder/name);
    fs::remove(folder);
}

// Exercise older layouts without opening any real player files. Version 1
// predated arm selection, and versions 2 and 3 predated the feat counter.
static void earlierSaves(){
    namespace fs=std::filesystem;
    fs::path folder=fs::temp_directory_path()/("VowUpgrade_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(folder);
    auto fixture=[&](const char* name,std::vector<uint32_t> words){
        uint32_t hash=2166136261u;
        for(uint32_t word:words)for(int shift=0;shift<32;shift+=8)
            hash=(hash^((word>>shift)&255))*16777619u;
        words.push_back(hash);
        std::ofstream out(folder/name,std::ios::binary|std::ios::trunc);
        CHECK(out.write(reinterpret_cast<const char*>(words.data()),words.size()*sizeof(uint32_t)));
    };
    for(uint32_t version:{1u,2u,3u}){
        std::vector<uint32_t> p{0x46505641u,version,3,2,0,0,0,0,15,12,1,1,0,81991,2,1,0};
        std::vector<uint32_t> run{
            0x52435641u,version,1,81991,3,0,2,0,0,3,0,5,21, // chamber 3, three gifts
            42,5,0,63,0x41c80000,0x41400000,                // gold, health, 25 charge, 12 s
            0,0,1,0,12,42,30,1,11,490,40,0,2,2,            // counters, second urn broken
            1,0,5,9,21,0,0                                 // previous draft and position
        };
        if(version>=2){p.push_back(2);run.push_back(1);}
        fixture("profile.sav",p);fixture("descent.sav",run);
        Archive a;a.load(folder);
        CHECK(!a.failed&&!a.recovered&&!a.readonly&&a.available);
        CHECK(a.profile.cinders==12&&a.profile.best==3&&a.profile.relic==House::Storm);
        CHECK(a.profile.arm==(version==1?Arm::Dawnfire:Arm::Meridian));
        Battle b;a.resume(b);
        CHECK(b.wave==3&&b.book.count==3&&b.has(Gift::ShadeStep)&&b.feats==0);
        CHECK(b.arm==(version==1?Arm::Dawnfire:Arm::Talons));
        CHECK(b.hero.hp==63&&b.capacity()==105&&b.charge==25&&b.time==12&&b.gold==42);
        CHECK(!b.pots[1].whole&&b.kills==12&&b.invocation==House::Storm);
        CHECK(a.writeProfile()&&a.checkpoint(b));
        Archive updated;updated.load(folder);
        CHECK(updated.available&&!updated.failed&&updated.saved.book.mask==b.book.mask);
        CHECK(updated.saved.arm==b.arm&&updated.profile.arm==a.profile.arm);
    }
    for(auto name:{"profile.sav","profile.sav.bak","descent.sav","descent.sav.bak"})fs::remove(folder/name);
    fs::remove(folder);
}

static void persistence(){
    namespace fs=std::filesystem;
    fs::path folder=fs::temp_directory_path()/("VowTest_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    Archive a;
    a.load(folder);CHECK(!a.available&&!a.failed);
    Battle b;
    a.profile.cinders=10;CHECK(a.profile.buy(0)&&a.profile.buy(1)&&!a.profile.buy(2));
    a.profile.arm=Arm::Talons;
    a.profile.launch(b,200);
    CHECK(b.hero.hp==105&&b.gold==8);
    CHECK(a.checkpoint(b)&&a.writeProfile());
    a.profile.best=7;a.profile.relic=House::Storm;a.profile.arm=Arm::Meridian;
    CHECK(b.reroll()&&a.checkpoint(b)&&a.writeProfile());
    Archive disk;disk.load(folder);
    CHECK(!disk.failed&&disk.available&&disk.profile.relic==House::Storm&&disk.saved.redraws==1&&disk.saved.offers==b.offers);
    CHECK(disk.saved.bonusDraw==0&&disk.saved.hero.hp==105);
    CHECK(disk.saved.arm==Arm::Talons&&disk.profile.arm==Arm::Meridian);
    disk.resume(b);CHECK(b.take(1)&&b.phase==Phase::Fight);
    b.startWave(7,1);b.foes={};b.reserves=0;b.waveKills=b.waveCount;
    step(b,155);CHECK(b.take(0));
    b.hero.pos=b.room.well();b.gold=115;b.pots[1].whole=false;
    CHECK(b.request(2)&&b.buy(2)&&a.checkpoint(b));
    disk.load(folder);CHECK(disk.available&&!disk.failed&&disk.saved.offers==b.offers);
    disk.resume(b);CHECK(b.wave==7&&b.room.route==1&&b.book.count==2&&b.gold==60);
    CHECK(!b.pots[1].whole&&b.take(0)&&!b.buy(2)&&b.buy(1));
    CHECK(a.checkpoint(b));
    {std::ofstream corrupt(folder/"descent.sav",std::ios::binary);corrupt<<"torn";}
    disk.load(folder);CHECK(disk.recovered&&disk.available&&disk.saved.phase==Phase::Gift);
    CHECK(disk.erase());
    disk.load(folder);CHECK(!disk.available&&!disk.failed&&disk.profile.best==7);
    b.start(87367);
    b.startWave(5,!chamberFor(b.seed,5,0).haven());
    CHECK(a.checkpoint(b));disk.load(folder);CHECK(disk.available&&!disk.failed);
    disk.resume(b);CHECK(b.phase==Phase::Visit&&b.request(3));step(b,144);
    CHECK(b.source==Source::Haven&&a.checkpoint(b));
    disk.load(folder);CHECK(disk.available&&disk.saved.offers==b.offers);
    disk.resume(b);CHECK(b.take(1)&&a.checkpoint(b));
    disk.load(folder);CHECK(disk.available&&disk.saved.phase==Phase::Exits&&disk.saved.has(Gift::Shoal));
    CHECK(disk.erase());
    auto profile=folder/"profile.sav";
    {std::fstream future(profile,std::ios::binary|std::ios::in|std::ios::out);
        uint32_t v=99;future.seekp(4);future.write(reinterpret_cast<char*>(&v),4);}
    disk.load(folder);CHECK(disk.readonly&&!disk.writeProfile());
    {std::ofstream corrupt(profile,std::ios::binary);corrupt<<"torn";}
    disk.load(folder);CHECK(disk.recovered&&!disk.readonly&&disk.profile.best==0&&disk.profile.attempts==1);
    for(auto name:{"profile.sav","profile.sav.bak","descent.sav","descent.sav.bak"})fs::remove(folder/name);
    fs::remove(folder);
}
