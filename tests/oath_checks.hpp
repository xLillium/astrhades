#pragma once
// Progression, collision and input-only runs for the three unlockable oaths.
static void oaths(){
    for(uint32_t key=1;key<=96;++key)for(Arm arm:{Arm::Dawnfire,Arm::Talons,Arm::Meridian}){
        for(int level=0;level<=maxHeat;level++){
            Profile p;p.arm=arm;p.heat=level;
            Battle b;p.launch(b,key);
            CHECK(b.arm==arm&&b.phase==Phase::Gift&&b.source==Source::First);
            auto countTechniques=[&](){
                int n=0;
                for(int i=0;i<3;i++){
                    Gift g=b.offers[i];
                    for(int j=0;j<i;++j)CHECK(giftInfo(g).house!=giftInfo(b.offers[j]).house);
                    if(rarity(g)==GradeOfGift::Mastery){
                        ++n;
                        CHECK(masteryArm(g)==arm);
                    }
                }
                CHECK(n==int(level!=0));
            };
            countTechniques();Draft first=b.offers;
            CHECK(b.reroll());countTechniques();
            for(auto old:first)CHECK(std::find(b.offers.begin(),b.offers.end(),old)==b.offers.end());
            if(!level)continue;
            qa::Pilot a;
            CHECK(b.take(a.pick(b))&&rarity(b.book.list[0])==GradeOfGift::Mastery);
            for(int i:{4,8}){
                b.startWave(i);b.openDraft(Source::Chamber);
                for(auto g:b.offers)CHECK(!b.has(g));
                CHECK(b.take(a.pick(b)));
                CHECK((rarity(b.book.list[i/4])==GradeOfGift::Mastery)==(i==4));
                CHECK(earnings(b)==i+3*(i/4)+2*std::min(i/4,level));
            }
        }
    }
    for(int k=0;k<3;++k)for(int level=0;level<=maxHeat;++level){
        Battle b;b.start(1631,House::Sun,level);
        b.startWave(4+4*k);b.skipIntro();
        b.foes[0].enter(State::Recover,70);b.nextOmen=99;
        Hazard type=k==0?Hazard::Fault:k==1?Hazard::Surge:Hazard::Eclipse;
        b.conjure(type,{},{1,0});
        const auto& o=b.omen;
        CHECK(b.rematch()==(level>k));
        CHECK(o.lanes==(level<=k?1:k==0?3:2));
        for(int lane=0;lane<o.lanes;++lane){
            for(int i=0;i<583;i+=3){
                Span span=b.danger(i*.01f,lane);
                CHECK((b.room.floor.clamp(span.a,0)-span.a).len()<.001f);
                CHECK((b.room.floor.clamp(span.b,0)-span.b).len()<.001f);
                CHECK((span.b-span.a).len()>5);
            }
            // Stand in this lane at activation, away from the others. Move
            // along the line on a second attempt to exercise the dodge window.
            Battle victim=b;
            victim.omen.age=o.tell-o.localAge(lane)-2.5f*tick;
            auto hit=victim.danger(0,lane);
            V axis=(hit.b-hit.a).unit();
            V target=(hit.a+hit.b)*.5f+axis*4.33f;
            if(type==Hazard::Surge)target=(hit.a+hit.b)*.5f+axis.right()*.46f;
            victim.hero.pos=target;
            CHECK(hit.distance(target)<.1f);
            for(int j=0;j<o.lanes;++j)if(j!=lane)CHECK(victim.danger(0,j).distance(target)>.55f);
            step(victim,2);CHECK(victim.hero.hp==maxHealth);
            Battle dash=victim;
            Input cmd;cmd.move=axis;cmd.dash=true;step(dash,10,cmd);
            CHECK(dash.hero.hp==maxHealth&&dash.perfect==1&&dash.hero.precision>0);
            step(victim,6);CHECK(victim.hero.hp<maxHealth&&victim.omen.touching[lane]);
        }
        // At an intersection a single dodge must not earn multiple counters.
        if(o.lanes>1&&type!=Hazard::Surge){
            b.hero.pos={};b.omen.age=o.tell-.001f;
            Input evade;evade.dash=true;evade.move={1,0};step(b,6,evade);
            CHECK(b.hero.hp==maxHealth&&b.perfect==1);
        }
        // Stop once the last lane fades, before the next cast can begin.
        for(int i=0;i<860&&b.omen.live();++i)b.advance({});
        CHECK(!b.omen.live());
    }
    for(Arm arm:{Arm::Dawnfire,Arm::Talons,Arm::Meridian}){
        Profile p;p.arm=arm;
        CHECK(p.maxDifficulty()==0);
        for(int heat=0;heat<=maxHeat;heat++){
            CHECK(p.maxDifficulty()==heat);
            p.heat=heat;
            Battle b;p.launch(b,37031);
            qa::Pilot pilot;
            int patterns=0;
            for(int i=0;i<60000&&b.result==Result::Active;++i){
                pilot.visit(b);b.advance(pilot.decide(b));b.events.clear();
                if(b.rematch()&&b.omen.lanes>1)patterns|=1<<b.room.realm();
            }
            CHECK(b.result==Result::Victory);
            CHECK(patterns==(1<<heat)-1);
            int balance=p.cinders;
            p.finish(b);
            CHECK(p.cinders==balance+26+b.feats+2*heat);
            CHECK(p.wins==heat+1&&p.topHeat==heat);
        }
    }
}
