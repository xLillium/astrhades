#pragma once
#include "math.hpp"
#include <array>

namespace vow {
constexpr float halfWidth=10.6f,halfDepth=7.95f,cut=3.45f;
inline std::array<V,8> rim(float out=0) {
    float w=halfWidth+out,d=halfDepth+out;
    float c=cut+out*.5857864f;
    return {{{-w+c,d},{w-c,d},{w,d-c},{w,-d+c},{w-c,-d},{-w+c,-d},{-w,-d+c},{-w,d-c}}};
}
inline V inside(V p,float r=.44f) {
    const float w=halfWidth-r,d=halfDepth-r;
    p.x=std::clamp(p.x,-w,w);
    p.z=std::clamp(p.z,-d,d);
    float excess=std::abs(p.x)+std::abs(p.z)-(halfWidth+halfDepth-cut-1.414214f*r);
    if(excess>0){
        p.x-=std::copysign(.5f*excess,p.x);
        p.z-=std::copysign(.5f*excess,p.z);
    }
    return p;
}
}
