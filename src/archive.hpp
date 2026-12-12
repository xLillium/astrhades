#pragma once
#include "combat.hpp"
#include <filesystem>

namespace vow {
// Long-term progress and the current descent are intentionally independent.
// A checkpoint is a room boundary, never a copy of live actors or render state.
struct Profile {
    int best=0,attempts=0,wins=0,heat=0,topHeat=0,fastest=0,kills=0;
    int cinders=0;
    int ranks[3]={};
    uint32_t lastSeed=0;
    House relic=House::Sun;
    Arm arm=Arm::Dawnfire;
    uint64_t discovered=0;
    bool unlocked(House h)const{return best>=patron(h).clearToUnlock;}
    int maxDifficulty()const{return wins?std::min(maxHeat,topHeat+1):0;}
    int price(int i)const{return 4+ranks[i]*4;}
    bool buy(int i);
    void launch(Battle& b,uint32_t seed);
    void finish(const Battle& b);
};
int cleared(const Battle& b);
inline int earnings(const Battle& b){
    int n=cleared(b);
    return n+b.feats+3*(n/4)+2*std::min(n/4,b.heat)+(n==lastChamber?5:0);
}
struct Archive {
    Profile profile;
    Battle saved;
    std::filesystem::path folder;
    bool available=false,readonly=false,recovered=false,failed=false;
    void load(const std::filesystem::path& directory);
    bool writeProfile();
    bool checkpoint(const Battle& b);
    bool erase();
    void resume(Battle& b)const;
};
}
