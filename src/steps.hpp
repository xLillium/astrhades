#pragma once
#include "math.hpp"

namespace vow::steps {
// Rings run clockwise in hero space, +Z forward and +X to the right.
// Both speeds share a timeline. Right contact starts at zero, left at .5.
constexpr float actorSize=1.285f*1.055f;
constexpr const char* takes[2][8]={
    {"Pace_F","Pace_FR","Pace_R","Pace_BR","Pace_B","Pace_BL","Pace_L","Pace_FL"},
    {"Stride_F","Stride_FR","Stride_R","Stride_BR","Stride_B","Stride_BL","Stride_L","Stride_FL"}
};

struct Blend { int from,to;float fraction; };
inline Blend neighbors(V local){
    const float slice=frac(local.angle()/tau)*8;
    const int first=int(slice);
    return {first%8,(first+1)%8,slice-first};
}

// Short steps keep a lightly deflected stick from playing a full stride
// in slow motion. Both the clock and the IK use this same scale.
inline float reach(float speed){return .225f+.775f*smooth(speed/1.21f);}

inline float length(float run,V local){
    // Full right-to-right distance at the actor's scale. The broad arcs
    // around the flanks have shorter steps than the forward sprint.
    float side=sq(local.x);
    float back=sq(std::min(0.f,local.z));
    // Shorten the walking gather across the rear flank. At that angle a
    // longer step would either cross the greaves or overstretch the hip.
    const float gather=smooth((side-.53f)/.34f)*smooth(-local.z/.19f);
    return mix(1.84f-.642f*side-.23f*back-.20f*gather,3.94f-1.20f*side-.94f*back,run);
}

struct Stride {
    float span,duty;
    V lane; // half of the distance between flat ankle paths
};
Stride plan(V local,float speed,float run);
float entryPhase(V local,float speed,float run,bool left);
}
