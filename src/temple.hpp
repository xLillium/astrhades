#pragma once
#include "geometry.hpp"

namespace vow {
struct Hearth{P p;float scale;Id light;float energy;};
struct Temple{
    std::vector<Hearth> fires;
    std::vector<Id> lavaLights;
    Id gateLight{},sun{};
    void build();
    void update(float clock,float rage);
    void brazier(Shape& shape,P p,float scale);
};
}
