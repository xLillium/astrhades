#pragma once
#include "combat.hpp"
#include "geometry.hpp"

namespace vow {
// Fine particles are simulated and shaded by Wicked. Broad streaks, damage
// cues and floor warnings keep their separate, exact combat timelines.
class ImpactParticles {
    struct Batch {
        P at;
        wi::Color color;
        int flakes,haze;
    };
    std::array<Batch,64> queued{};
    int pending=0;
    Id sparks{},mist{};
    float elapsed=0;
    V last{};
    bool wake=false;
    void burst(P at,wi::Color color,int flakes,int haze=0);
public:
    bool build();
    void reset();
    void advance(float dt){elapsed+=dt;}
    void contact(P sole,int realm,bool landing);
    void emit(const Signal& e,float height);
    void submit(const Hero& hero,bool reduced,bool visible);
    struct Stats {uint32_t lit=0,soft=0;};
    Stats peak{};
    bool frozen()const;
    bool hidden()const;
};
}
