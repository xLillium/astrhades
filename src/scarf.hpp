#pragma once
#include "geometry.hpp"

namespace vow {
// Secondary motion on the visual clock. All topology and joint weights are
// persistent, only the attachment and the two chains move each frame.
class Scarf {
    static constexpr int links=22;
    static constexpr int nodes=links+1;
    struct Strand {
        Id bone[nodes]{};
        float angle[nodes]{},slope[nodes]{};
    };
    Strand cloth[2]{};
    Id item{};
    P previous{},slipstream{};
    float last=-1;
public:
    void build();
    Id object()const{return item;}
    void turn(float radians);
    void draw(Frame collar,V wind,float dash,float clock,bool display);
};
}
