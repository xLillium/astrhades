#include "archive.hpp"
#include <fstream>
#include <cstring>
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace vow {
namespace {
namespace fs=std::filesystem;
using Word=uint32_t;
using Buffer=std::vector<Word>;
constexpr Word profileMagic=0x46505641,checkpointMagic=0x52435641,version=4;
constexpr int maxWords=256;
enum class Status {Missing,Valid,Broken,Newer};

Word checksum(const Buffer& data){
    Word h=2166136261u;
    for(Word v:data)for(int i=0;i<4;i++){h^=v&255;h*=16777619u;v>>=8;}
    return h;
}
Status read(const fs::path& file,Word magic,Buffer& data){
    std::error_code ec;
    if(!fs::exists(file,ec))return ec?Status::Broken:Status::Missing;
    std::ifstream in(file,std::ios::binary|std::ios::ate);
    if(!in)return Status::Broken;
    auto length=in.tellg();
    if(length<16||length>maxWords*4||int(length)%4)return Status::Broken;
    data.resize(size_t(length)/4);
    in.seekg(0);
    if(!in.read(reinterpret_cast<char*>(data.data()),int(length)))return Status::Broken;
    if(data.front()!=magic)return Status::Broken;
    if(data[1]>version)return Status::Newer;
    Word digest=data.back();data.pop_back();
    return data[1]>=1&&checksum(data)==digest?Status::Valid:Status::Broken;
}
bool swapFile(const fs::path& source,const fs::path& target){
#if defined(_WIN32)
    return MoveFileExW(source.c_str(),target.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
#else
    std::error_code ec;fs::rename(source,target,ec);return !ec;
#endif
}
bool write(const fs::path& file,Buffer& data){
    fs::path temp=file,backup=file,copy=file;
    temp+=".tmp";backup+=".bak";copy+=".prev";
    data.push_back(checksum(data));
    std::ofstream out(temp,std::ios::binary|std::ios::trunc);
    if(!out.write(reinterpret_cast<const char*>(data.data()),data.size()*sizeof(Word)))return false;
    out.close();
    if(!out)return false;
    Buffer old;
    Status status=read(file,data[0],old);
    if(status==Status::Newer)return false;
    if(status==Status::Valid){
        std::error_code ec;
        fs::copy_file(file,copy,fs::copy_options::overwrite_existing,ec);
        if(ec||!swapFile(copy,backup))return false;
    }
    return swapFile(temp,file);
}
struct Reader {
    const Buffer& data;
    size_t cursor=2;
    bool ok=true;
    Word word(){
        if(cursor>=data.size()){ok=false;return 0;}
        return data[cursor++];
    }
    int number(int lo=0,int hi=1000000000){
        Word n=word();
        if(n<Word(lo)||n>Word(hi)){ok=false;return lo;}
        return int(n);
    }
    float scalar(float lo,float hi){
        float x;Word w=word();std::memcpy(&x,&w,4);
        if(!std::isfinite(x)||x<lo||x>hi){ok=false;return lo;}
        return x;
    }
    bool done()const{return ok&&cursor==data.size();}
};
Word bits(float x){Word w;std::memcpy(&w,&x,4);return w;}

template<class Decoder>
void recover(Archive& ar,const char* file,Word signature,Decoder decode){
    fs::path path=ar.folder/file;
    Buffer buf;
    auto attempt=[&](){
        Status status=read(path,signature,buf);
        if(status==Status::Valid){
            Reader r{buf};
            if(!decode(r))return Status::Broken;
        }
        return status;
    };
    Status a=attempt();
    if(a==Status::Newer){ar.readonly=true;return;}
    if(a==Status::Valid)return;
    path+=".bak";
    Status b=attempt();
    if(b==Status::Valid)ar.recovered=true;
    if(b==Status::Newer)ar.readonly=true;
    if(a==Status::Broken&&b!=Status::Valid)ar.failed=true;
}
bool decodeProfile(Reader& r,Profile& profile){
    Profile p;
    p.best=r.number(0,lastChamber);p.attempts=r.number();p.wins=r.number();
    p.heat=r.number(0,maxHeat);p.topHeat=r.number(0,maxHeat);p.fastest=r.number();p.kills=r.number();
    p.cinders=r.number();
    for(auto& i:p.ranks)i=r.number(0,3);
    p.lastSeed=r.word();p.relic=House(r.number(0,patronCount-1));
    p.discovered=r.word();p.discovered|=uint64_t(r.word())<<32;
    if(r.data[1]>=2)p.arm=Arm(r.number(0,2));
    if(!r.done()||p.wins>p.attempts||!p.unlocked(p.relic)||p.heat>p.maxDifficulty()||(p.discovered>>giftCount))return false;
    profile=p;return true;
}
bool decodeRun(Reader& r,Archive& ar){
    if(!r.number(0,1)){if(!r.done())return false;ar.available=false;return true;}
    Word seed=r.word();int wave=r.number(1,lastChamber);
    int route=r.number(0,(1<<wave)-1);
    House call=House(r.number(0,patronCount-1));
    int heat=r.number(0,maxHeat);
    Phase phase=Phase(r.number(0,int(Phase::Visit)));
    if(phase==Phase::Clear||phase==Phase::Crossing||!seed)return false;
    Battle b;
    b.start(seed,call,heat);
    b.journeyMask=route;
    int count=r.number(0,16);
    for(int i=0;i<count;i++)if(!b.book.add(Gift(r.number(0,giftCount-1))))return false;
    if(!r.ok)return false;
    b.startWave(wave,(route>>(wave-1))&1);
    b.gold=r.number(0,maxCoin);b.bonusLife=r.number(0,200);b.forges=r.number(0,4);
    b.hero.hp=r.number(1,b.capacity());b.charge=r.scalar(0,100);b.time=r.scalar(0,1e7f);
    b.reborn=r.number(0,1)!=0;
    b.bonusDraw=r.number(0,1);b.redraws=r.number();b.shopMask=r.number(0,7);
    b.kills=r.number();b.damageTaken=r.number();b.hits=r.number();b.perfect=r.number();b.bladeHits=r.number();
    b.damageDealt=r.number();b.coinsEarned=r.number();b.invocations=r.number();b.urnsBroken=r.number();
    int broken=r.number(0,(1<<maxUrns)-1);
    for(int i=0;i<b.room.urnCount;i++)if(broken&(1<<i))b.pots[i].whole=false;
    b.source=Source(r.number(0,int(Source::Haven)));b.rareSlots=r.number(0,3);
    for(Gift& g:b.offers)g=Gift(r.number(0,giftCount-1));
    V p={r.scalar(-14,14),r.scalar(-12,12)};
    if(r.data[1]>=2)b.arm=Arm(r.number(0,2));
    if(r.data[1]>=4)b.feats=r.number(0,wave);
    if(!r.done()||(phase==Phase::Intro&&!b.room.boss())||(phase==Phase::Shop&&!b.room.market()))return false;
    if(b.room.haven()&&(phase==Phase::Fight||phase==Phase::Intro))return false;
    if(phase==Phase::Visit&&!b.room.haven())return false;
    if(phase==Phase::Gift){
        if(b.room.haven()!=(b.source==Source::Haven))return false;
        if(b.source==Source::Haven&&b.offers!=deal(seed,wave,0,Source::Haven,b.book,0))return false;
        if(b.source==Source::First&&(wave!=1||b.book.count!=0))return false;
        if(b.source==Source::Merchant&&(!b.room.market()||!(b.shopMask&4)))return false;
        for(int i=0;i<3;i++){
            if(b.has(b.offers[i]))return false;
            for(int j=0;j<i;j++)if(b.offers[j]==b.offers[i])return false;
        }
    }
    if(phase==Phase::Shop||phase==Phase::Exits||(phase==Phase::Gift&&b.source!=Source::First)){
        if(b.wave==lastChamber)return false;
        b.foes={};b.enraged=b.room.boss();
        b.waveCount=b.waveKills=b.reserves=0;
        b.hero.pos=b.room.resolve(p,heroRadius);
    }
    b.change(phase);b.events.clear();ar.saved=b;ar.available=true;
    return true;
}
}

void Archive::load(const std::filesystem::path& directory){
    *this=Archive{};folder=directory;
    if(directory.empty()){readonly=true;return;}
    std::error_code ec;
    std::filesystem::create_directories(folder,ec);
    if(ec){failed=true;return;}
    recover(*this,"profile.sav",profileMagic,[&](Reader& r){return decodeProfile(r,profile);});
    recover(*this,"descent.sav",checkpointMagic,[&](Reader& r){return decodeRun(r,*this);});
}
bool Archive::writeProfile(){
    if(readonly||folder.empty())return false;
    const auto& p=profile;
    Buffer d{profileMagic,version,Word(p.best),Word(p.attempts),Word(p.wins),Word(p.heat),
        Word(p.topHeat),Word(p.fastest),Word(p.kills),Word(p.cinders),Word(p.ranks[0]),Word(p.ranks[1]),Word(p.ranks[2]),
        p.lastSeed,Word(p.relic),Word(p.discovered),Word(p.discovered>>32),Word(p.arm)};
    bool ok=write(folder/"profile.sav",d);
    failed|=!ok;return ok;
}
void Archive::resume(Battle& b)const{
    b=saved;
    if(b.phase==Phase::Intro)b.play(Cue::Apparition,{}, {},b.wave);
    if(b.phase==Phase::Fight||b.phase==Phase::Visit)b.play(Cue::Wave,{}, {},b.wave);
    if(b.phase==Phase::Gift)b.play(Cue::Offer,b.hero.pos);
    if(b.phase==Phase::Exits)b.play(Cue::Unseal,b.hero.pos);
}
bool Archive::checkpoint(const Battle& b){
    if(b.phase==Phase::Practice||b.phase==Phase::Clear||b.phase==Phase::Crossing||b.result!=Result::Active)return false;
    saved=b;saved.events.clear();available=true;
    if(readonly||folder.empty())return false;
    Buffer d{checkpointMagic,version,1,b.seed,Word(b.wave),Word(b.journeyMask),Word(b.invocation),
             Word(b.heat),Word(b.phase),Word(b.book.count)};
    for(int i=0;i<b.book.count;i++)d.push_back(Word(b.book.list[i]));
    Word flags=0;
    for(int i=0;i<b.room.urnCount;i++)if(!b.pots[i].whole)flags|=1u<<i;
    d.insert(d.end(),{Word(b.gold),Word(b.bonusLife),Word(b.forges),Word(b.hero.hp),bits(b.charge),
        bits(b.time),Word(b.reborn),Word(b.bonusDraw),Word(b.redraws),Word(b.shopMask),Word(b.kills),
        Word(b.damageTaken),Word(b.hits),Word(b.perfect),Word(b.bladeHits),Word(b.damageDealt),Word(b.coinsEarned),
        Word(b.invocations),Word(b.urnsBroken),flags,Word(b.source),Word(b.rareSlots)});
    for(auto g:b.offers)d.push_back(Word(g));
    d.push_back(bits(b.hero.pos.x));d.push_back(bits(b.hero.pos.z));d.push_back(Word(b.arm));d.push_back(Word(b.feats));
    bool ok=write(folder/"descent.sav",d);
    failed|=!ok;return ok;
}
bool Archive::erase(){
    available=false;
    if(readonly||folder.empty())return false;
    Buffer closed{checkpointMagic,version,0};
    const auto path=folder/"descent.sav";
    bool ok=write(path,closed);
    // Retire both copies, so even a corrupt file cannot resurrect a finished run.
    if(ok){
        Buffer twin{checkpointMagic,version,0};
        ok=write(path,twin);
    }
    failed|=!ok;return ok;
}
int cleared(const Battle& b){
    return b.wave-1+int(b.result==Result::Victory||b.phase==Phase::Exits||b.phase==Phase::Clear||
        b.phase==Phase::Shop||b.phase==Phase::Crossing||(b.phase==Phase::Gift&&b.source!=Source::First));
}
bool Profile::buy(int i){
    if(unsigned(i)>=3||ranks[i]>=3||cinders<price(i))return false;
    cinders-=price(i);++ranks[i];
    return true;
}
void Profile::launch(Battle& b,uint32_t seed){
    ++attempts;
    b.start(seed,relic,heat,true,arm);
    lastSeed=b.seed;
    b.bonusLife=5*ranks[0];b.hero.hp=b.capacity();
    b.gold=8*ranks[1];b.charge=12.f*ranks[2];
}
void Profile::finish(const Battle& b){
    best=std::max(best,cleared(b));
    kills+=b.kills;discovered|=b.book.mask;
    cinders+=earnings(b);
    if(b.result==Result::Victory){
        ++wins;attempts=std::max(wins,attempts);topHeat=std::max(topHeat,b.heat);
        int score=int(b.time*1000);
        if(!fastest||score<fastest)fastest=score;
    }
}
}
