#pragma once
// Optional, deterministic balance report. No stat ranks, purchased upgrades
// or profile files. The fourth policy keeps movement and melee only.
static int balanceReport(){
    constexpr int firstSeed=203,samples=36;
    std::printf("Difficulty   Weapon          All   Fewer dashes    No dash   Melee only  (wins in %d)\n",samples);
    for(int heat=0;heat<=maxHeat;++heat)for(Arm arm:{Arm::Dawnfire,Arm::Talons,Arm::Meridian}){
        int wins[4]={};
        for(int key=firstSeed;key<firstSeed+samples;++key)for(int mode=0;mode<4;++mode){
            Battle b;b.start(key,House::Sun,heat,true,arm);
            qa::Pilot a;a.style=mode==3?0:mode;
            for(int i=0;i<tickRate*500&&b.result==Result::Active;++i){
                a.visit(b);Input in=a.decide(b);
                if(mode==3)in.dash=in.special=in.invoke=false;
                b.advance(in);b.events.clear();
            }
            if(b.result==Result::Active){
                std::fprintf(stderr,"Timeout at seed %d, chamber %d, policy %d\n",key,b.wave,mode);
                return 1;
            }
            wins[mode]+=b.result==Result::Victory;
        }
        std::printf("%-13s%-15s%3d%15d%11d%13d\n",difficultyName(heat),aspect(arm).name,
                    wins[0],wins[1],wins[2],wins[3]);
    }
    return 0;
}
