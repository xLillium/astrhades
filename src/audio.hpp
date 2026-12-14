#pragma once
#include "interface.hpp"
#include <fstream>

namespace vow {
// Decode once. The five equal-length music parts stay in sync throughout a run.
class Audio {
    enum Track {
        Theme, Rhythm, Guardian, Abyss, Eclipse, Caldera, Falls, Breeze, Slash0, Slash1, Slash2, Hit0, Hit1, Hit2,
        Step0, Step1, Step2, Dash, Evade, Lance, Shatter, Hurt, Fall, Snarl, Rush,
        Brace, Invocation, Bolt, Crash, Summon, Fury, Wave, Clear, Focus, Decide,
        Victory, Defeat, Reveal, Accept, Redraw, Ready, Trade, Heal, Unlock, Travel,
        Arrival, Ascend, Arc, Frost, Blaze, Shade, Break, Coins, Pot, Thorn, Count
    };
    struct Clip {
        const char* name=nullptr;
        wi::audio::Sound sound;
        std::array<wi::audio::SoundInstance,3> voices;
        unsigned capacity=0,plays=0;
        float gain=0,cooldown=0;
    };
    std::array<Clip,Count> bank;
    std::ofstream cueSheet;
    int videoFrame=1;
    bool silent=false,unfocused=false;
    int loaded=0,fxVolume=-1,musicVolume=-1;
    unsigned steps=0,hits=0,triggers=0;
    float duck=0,impactLock=0;
    void play(Track id,float volume,float lock=.03f,float x=0);
    void loop(Track id,float value,float dt,float speed=3);
public:
    void load(bool mute,const char* recording=nullptr);
    void focus(bool active);
    void audition(float dt,int level);
    void menu(Choice c);
    void emit(const Signal& e,V listener);
    void update(const GameUI& ui,const Battle& b,float dt);
    std::string report()const;
};
}
