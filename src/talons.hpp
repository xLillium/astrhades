#pragma once
#include "math.hpp"

namespace vow::talon {
// One profile for the sculpt, highlights, trail endpoints and pose tests.
// In the local mesh the luminous lip is on -X and the dark petals on +X.
inline constexpr float size=.711f;
inline constexpr P tip={-.213f,0,1.311f};
inline constexpr P bud={0,0,-.251f};
inline P lip(float u){
    return {mix(-.062f,tip.x,sq(sq(u)))+.046f*std::sin(pi*u),0,mix(.18f,tip.z,u)};
}
}
