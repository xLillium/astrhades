#include "audio.hpp"
#include <sstream>
namespace vow {
namespace sound=wi::audio;
void Audio::load(bool mute,const char* recording){
    silent=mute;
    if(recording)cueSheet.open(recording);
    constexpr const char* names[]={
        "oath","war","avar","abyss","eclipse","caldera","falls","breeze","slash0","slash1","slash2",
        "impact0","impact1","impact2","step0","step1","step2",
        "dash","evade","lance","shatter","hurt","fall","snarl","rush",
        "brace","invocation","bolt","crash","summon","fury","wave","clear",
        "focus","decide","victory","defeat","offer","accept","draw","ready","trade","heal",
        "unseal","travel","arrival","ascend","arc","frost","blaze","shade","wardbreak","coins","urn","thorn"
    };
    static_assert(std::size(names)==Count);
    for(int i=0;i<Count;i++){
        auto& clip=bank[i];
        clip.name=names[i];
        const bool bed=i<=Breeze;
        std::string path=std::string("../assets/audio/")+names[i]+(bed?".ogg":".wav");
        if(!sound::CreateSound(path,&clip.sound))continue;
        int n=(bed||(i>=Fury&&i<=Defeat))?1:3;
        for(int j=0;j<n;j++){
            auto& voice=clip.voices[j];
            if(i<=Eclipse)voice.type=sound::SUBMIX_TYPE_MUSIC;
            voice.SetLooped(bed);
            if(!sound::CreateSoundInstance(&clip.sound,&voice))break;
            sound::SetVolume(0,&voice);
            ++clip.capacity;
        }
        loaded+=clip.capacity>0;
    }
    if(!loaded)return;
    sound::SetVolume(silent||unfocused?0.f:.89f);
    for(int i=0;i<=Breeze;i++){
        if(bank[i].capacity)sound::Play(&bank[i].voices[0]);
    }
}
void Audio::focus(bool active){
    unfocused=!active;
    if(loaded&&!silent)sound::SetVolume(active?.89f:0.f);
}
void Audio::loop(Track id,float value,float dt,float speed){
    auto& clip=bank[id];
    if(!clip.capacity||std::abs(value-clip.gain)<.00001f)return;
    clip.gain=mix(clip.gain,value,approach(speed,dt));
    if(std::abs(value-clip.gain)<.0001f)clip.gain=value;
    sound::SetVolume(clip.gain,&clip.voices[0]);
}
void Audio::play(Track id,float volume,float lock,float x){
    auto& clip=bank[id];
    if(!clip.capacity||clip.cooldown>0)return;
    clip.cooldown=lock;
    auto* v=&clip.voices[clip.plays%clip.capacity];
    if(clip.plays++>=clip.capacity)sound::Stop(v);
    // Keep alerts readable even with a threat on the opposite edge of the arena.
    if(id>=Fall&&id<=Summon){
        sound::SoundInstance3D source;
        source.emitterPos={std::clamp(x*.078f,-.79f,.79f),0,.54f};
        sound::Update3D(v,source);
    }
    sound::SetVolume(volume,v);
    sound::Play(v);
    if(cueSheet.is_open()){
        cueSheet<<videoFrame<<'\t'<<clip.name<<'\t'<<volume<<'\t'<<x<<'\n';
    }
    ++triggers;
}
void Audio::menu(Choice c){
    if(c==Choice::Play||c==Choice::Retry||c==Choice::Title||c==Choice::Continue){
        // Don't let a previous run's fanfare spill into the next fight.
        for(int i=Slash0;i<Count;i++){
            auto& clip=bank[i];
            clip.cooldown=0;
            for(unsigned j=0;j<std::min(clip.plays,clip.capacity);j++)sound::Pause(&clip.voices[j]);
        }
        duck=0;
    }
    if(c==Choice::Move||c==Choice::Changed)play(Focus,.46f,.036f);
    else if(c==Choice::Stored)play(Trade,.49f);
    else if(c!=Choice::Quiet&&c!=Choice::Exit&&c!=Choice::Select)play(Decide,.41f);
}
void Audio::emit(const Signal& e,V listener){
    float x=e.pos.x-listener.x;
    switch(e.type){
    case Cue::Spawn:play(Summon,isGuardian(e.kind)?.73f:.36f,.25f,x);break;
    case Cue::Wave:play(Wave,.44f);break;
    case Cue::Clear:play(Clear,.56f);break;
    case Cue::Foot:
        play(Track(Step0+steps++%3),.128f+.187f*e.size);
        break;
    case Cue::Swipe:play(Track(Slash0+e.value-1),e.value==3?.6f:.5f);break;
    case Cue::Impact:
        if(impactLock<=0){
            play(Track(Hit0+hits++%3),e.size>1?.74f:.57f);
            impactLock=.043f;
            duck=std::max(duck,e.size>1?.34f:.22f);
        }
        break;
    case Cue::Vanquish:
        play(Fall,e.size>1?.63f:.44f,.083f,x);
        if(isGuardian(e.kind)){
            play(e.kind==Kind::Oracle?Frost:e.kind==Kind::Regent?Ascend:Break,.64f,.18f,x);
            play(Crash,.57f,.24f,x);
            duck=std::max(duck,.41f);
        }
        break;
    case Cue::Wall:
        play(Crash,.51f,.106f,x);play(Shatter,.36f,.092f,x);
        duck=std::max(duck,.24f);break;
    case Cue::Dash:play(Dash,.59f);break;
    case Cue::Evade:play(Evade,.56f);break;
    case Cue::Vortex:play(Arc,.38f,.16f,x);play(Shatter,.37f,.2f,x);break;
    case Cue::Blossom:play(Shade,.33f,.08f,x);play(Thorn,.59f,.08f,x);break;
    case Cue::Reprisal:play(Shatter,.36f,.09f);break;
    case Cue::Portent:play(e.value==int(Hazard::Surge)?Frost:Brace,.53f,.12f);break;
    case Cue::Breaker:play(e.value==int(Hazard::Eclipse)?Arc:e.value==int(Hazard::Fault)?Crash:Rush,.57f,.1f);break;
    case Cue::Lance:play(Lance,.63f);break;
    case Cue::LanceHit:play(Shatter,.62f,.052f);break;
    case Cue::Warn:
        switch(Move(e.value)){
        case Move::Bite:case Move::Dive:play(Snarl,.59f,.14f,x);break;
        case Move::Hammer:case Move::Quake:case Move::Dash:case Move::Sweep:play(Brace,.68f,.14f,x);break;
        default:play(Invocation,.48f,.18f,x);break;
        }
        break;
    case Cue::Pounce:play(Rush,.69f,.091f,x);break;
    case Cue::Smash:play(Crash,e.value?.63f:.82f,.108f,x);duck=std::max(duck,.37f);break;
    case Cue::Cast:play(Bolt,.59f,.06f,x);break;
    case Cue::Spark:break;
    case Cue::Parry:play(Evade,.42f,.09f);break;
    case Cue::Hurt:play(Hurt,.71f);duck=.56f;break;
    case Cue::Fury:play(Fury,.66f);duck=.5f;break;
    case Cue::Win:play(Victory,.63f);break;
    case Cue::Lose:play(Defeat,.72f);break;
    case Cue::Arc:play(Arc,.43f,.12f,x);break;
    case Cue::Frost:case Cue::Protect:case Cue::Blink:play(Frost,.43f,.24f,x);break;
    case Cue::Blaze:play(Blaze,.44f,.13f,x);break;
    case Cue::Burst:play(House(e.value)==House::Rime?Frost:Blaze,.52f,.13f,x);break;
    case Cue::Revive:case Cue::Invoke:play(Ascend,.78f,.21f);duck=.64f;break;
    case Cue::Heal:if(e.value>2)play(Heal,.38f,.46f);break;
    case Cue::WardBreak:play(Break,.52f,.18f,x);break;
    case Cue::Charge:play(Ready,.61f,.5f);break;
    case Cue::Flourish:play(Slash2,.33f,.09f);break;
    case Cue::Knives:case Cue::Slice:case Cue::Strike:play(Shade,.33f,.18f,x);break;
    case Cue::Shard:case Cue::Sliver:play(Thorn,.28f,.093f,x);break;
    case Cue::Collect:play(Coins,.32f,.11f,x);break;
    case Cue::Crush:play(Pot,.66f,.12f,x);break;
    case Cue::Offer:play(Reveal,.62f,.35f);break;
    case Cue::Accept:play(Accept,.53f,.36f);break;
    case Cue::Travel:play(Travel,.67f,.55f);break;
    case Cue::Unseal:play(Unlock,.64f,.51f);break;
    case Cue::Chime:play(Redraw,.59f,.24f);break;
    case Cue::Trade:play(Trade,.65f,.14f);break;
    case Cue::Apparition:play(Arrival,.82f,.62f);break;
    case Cue::Drop:play(Summon,.65f,.58f,x);break;
    default:break;
    }
}
void Audio::audition(float dt,int level){
    if(!loaded)return;
    for(auto& c:bank)c.cooldown=std::max(c.cooldown-dt,0.f);
    impactLock-=dt;
    duck*=std::exp(-7.3f*dt);
    if(fxVolume!=level){
        fxVolume=level;
        sound::SetSubmixVolume(sound::SUBMIX_TYPE_SOUNDEFFECT,sq(fxVolume*.1f));
    }
}
void Audio::update(const GameUI& ui,const Battle& b,float dt){
    if(!loaded)return;
    audition(dt,ui.options.effects);
    if(musicVolume!=ui.options.music){
        musicVolume=ui.options.music;
        sound::SetSubmixVolume(sound::SUBMIX_TYPE_MUSIC,sq(musicVolume*.1f));
    }
    bool title=ui.overTitle();
    bool over=!title&&b.result!=Result::Active;
    bool playing=ui.screen==Screen::Fight&&!over;
    float gain=1-duck;
    float pulse=playing?(b.phase==Phase::Fight?.81f:b.offerOpen()?.074f:.26f):0;
    float horns=playing&&b.room.boss()&&b.phase==Phase::Fight?.61f+.2f*b.rage:0;
    int realm=title?0:b.room.realm();
    float music=gain*(title?.83f:over?.145f:playing?.62f:.42f);
    loop(Theme,realm==0?music:0,dt,over?5.f:2.43f);
    loop(Abyss,realm==1?music:0,dt,over?5.f:2.43f);
    loop(Eclipse,realm==2?music:0,dt,over?5.f:2.43f);
    loop(Rhythm,gain*pulse,dt,playing?3.f:6.f);
    loop(Guardian,gain*horns,dt,playing?1.9f:6);
    for(int i=0;i<3;i++)loop(Track(Caldera+i),realm==i?(playing?.264f:.15f):0,dt);
    if(cueSheet.is_open()){
        cueSheet<<videoFrame++<<"\tbed";
        for(int i=0;i<=Breeze;i++)cueSheet<<'\t'<<bank[i].gain;
        cueSheet<<'\t'<<musicVolume<<'\t'<<fxVolume<<'\n';
    }
}
std::string Audio::report()const{
    std::ostringstream s;
    s<<"Audio "<<loaded<<"/"<<int(Count)<<" clips, "<<triggers<<" events, music frames";
    for(int i=0;i<=Eclipse;i++)s<<" "<<sound::GetTotalSamplesPlayed(&bank[i].voices[0]);
    return s.str();
}
}
