#include "audio.hpp"
#include <sstream>
namespace vow {
namespace sound=wi::audio;
void Audio::load(bool mute,bool record){
    silent=mute;
    if(record)cueSheet.open("take.tsv");
    constexpr const char* names[]={
        "oath","war","avar","caldera","slash0","slash1","slash2",
        "impact0","impact1","impact2","step0","step1","step2",
        "dash","evade","lance","shatter","hurt","fall","snarl","rush",
        "brace","invocation","bolt","crash","summon","fury","wave","clear",
        "focus","decide","victory","defeat"
    };
    static_assert(std::size(names)==Count);
    for(int i=0;i<Count;i++){
        auto& clip=bank[i];
        clip.name=names[i];
        const bool bed=i<=Caldera;
        std::string path=std::string("../assets/audio/")+names[i]+(bed?".ogg":".wav");
        if(!sound::CreateSound(path,&clip.sound))continue;
        int n=(bed||i>=Fury)?1:3;
        for(int j=0;j<n;j++){
            auto& voice=clip.voices[j];
            if(i<=Guardian)voice.type=sound::SUBMIX_TYPE_MUSIC;
            voice.SetLooped(bed);
            if(!sound::CreateSoundInstance(&clip.sound,&voice))break;
            sound::SetVolume(0,&voice);
            ++clip.capacity;
        }
        loaded+=clip.capacity>0;
    }
    if(!loaded)return;
    sound::SetVolume(silent||unfocused?0.f:.89f);
    for(int i=0;i<=Caldera;i++){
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
    if(c==Choice::Play||c==Choice::Title){
        // Don't let a previous run's fanfare spill into the next fight.
        for(int i=Slash0;i<Count;i++){
            auto& clip=bank[i];
            clip.cooldown=0;
            for(unsigned j=0;j<std::min(clip.plays,clip.capacity);j++)sound::Pause(&clip.voices[j]);
        }
        duck=0;
    }
    if(c==Choice::Move||c==Choice::Changed)play(Focus,.46f,.036f);
    else if(c!=Choice::Quiet&&c!=Choice::Exit)play(Decide,.46f);
}
void Audio::emit(const Signal& e,V listener){
    float x=e.pos.x-listener.x;
    switch(e.type){
    case Cue::Spawn:play(Summon,e.kind==Kind::Regent?.73f:.36f,.25f,x);break;
    case Cue::Wave:play(Wave,.44f);break;
    case Cue::Clear:play(Clear,.56f);break;
    case Cue::Foot:play(Track(Step0+steps++%3),.31f);break;
    case Cue::Swipe:play(Track(Slash0+e.value-1),e.value==3?.6f:.5f);break;
    case Cue::Impact:
        if(impactLock<=0){
            play(Track(Hit0+hits++%3),e.size>1?.74f:.57f);
            impactLock=.043f;
            duck=std::max(duck,e.size>1?.34f:.22f);
        }
        break;
    case Cue::Vanquish:play(Fall,e.size>1?.63f:.44f,.083f,x);break;
    case Cue::Dash:play(Dash,.59f);break;
    case Cue::Evade:play(Evade,.49f);break;
    case Cue::Lance:play(Lance,.63f);break;
    case Cue::LanceHit:play(Shatter,.62f,.052f);break;
    case Cue::Warn:
        switch(Move(e.value)){
        case Move::Bite:play(Snarl,.59f,.14f,x);break;
        case Move::Hammer:case Move::Quake:case Move::Dash:play(Brace,.68f,.14f,x);break;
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
    }
}
void Audio::update(const GameUI& ui,const Battle& b,float dt){
    if(!loaded)return;
    for(auto& c:bank)c.cooldown=std::max(c.cooldown-dt,0.f);
    impactLock-=dt;
    duck*=std::exp(-7.3f*dt);
    if(fxVolume!=ui.options.effects){
        fxVolume=ui.options.effects;
        sound::SetSubmixVolume(sound::SUBMIX_TYPE_SOUNDEFFECT,sq(fxVolume*.1f));
    }
    if(musicVolume!=ui.options.music){
        musicVolume=ui.options.music;
        sound::SetSubmixVolume(sound::SUBMIX_TYPE_MUSIC,sq(musicVolume*.1f));
    }
    bool title=ui.overTitle();
    bool over=!title&&b.result!=Result::Active;
    bool playing=ui.screen==Screen::Fight&&!over;
    float gain=1-duck;
    float pulse=playing?(b.rest>0?.29f:.81f):0;
    float horns=playing&&b.wave==waves?.61f+.2f*b.rage:0;
    loop(Theme,gain*(title?.83f:over?.145f:playing?.62f:.42f),dt,over?5.f:3.f);
    loop(Rhythm,gain*pulse,dt,playing?3.f:6.f);
    loop(Guardian,gain*horns,dt,playing?1.9f:6);
    loop(Caldera,playing?.27f:.15f,dt);
    if(cueSheet.is_open()){
        cueSheet<<videoFrame++<<"\tbed\t"<<bank[Theme].gain<<'\t'<<bank[Rhythm].gain<<'\t'
                <<bank[Guardian].gain<<'\t'<<bank[Caldera].gain<<'\t'<<musicVolume<<'\t'<<fxVolume<<'\n';
    }
}
std::string Audio::report()const{
    std::ostringstream s;
    s<<"Audio "<<loaded<<"/"<<int(Count)<<" clips, "<<triggers<<" events, music frames";
    for(int i=0;i<=Guardian;i++)s<<" "<<sound::GetTotalSamplesPlayed(&bank[i].voices[0]);
    return s.str();
}
}
