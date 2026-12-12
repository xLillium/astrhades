#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace vow {
constexpr float pi = 3.141592654f, tau = 2*pi;
inline float sq(float x) {return x*x;}
inline float sat(float x) {return std::clamp(x,0.f,1.f);}
inline float smooth(float x){x=sat(x);return x*x*(3-2*x);}
inline float fall(float x){return 1-sq(1-sat(x));}
inline float frac(float x){return x-std::floor(x);}
inline float approach(float speed,float dt){return 1-std::exp(-speed*dt);}
inline float wrapAngle(float a){return a-tau*std::floor((a+pi)/tau);}
template<class T> inline T mix(T a,T b,float f){return a+(b-a)*f;}

struct V {
    float x=0, z=0;
    V operator+(V v)const{return {x+v.x,z+v.z};}
    V operator-(V v)const{return {x-v.x,z-v.z};}
    V operator-()const{return {-x,-z};}
    V operator*(float f)const{return {x*f,z*f};}
    V operator/(float f)const{return {x/f,z/f};}
    V& operator+=(V v){return *this=*this+v;}
    V& operator-=(V v){return *this=*this-v;}
    V& operator*=(float s){return *this=*this*s;}
    float len2()const{return x*x+z*z;}
    float len()const{return std::sqrt(len2());}
    V unit(V fallback)const{float l=len();return l>.00001f?*this/l:fallback;}
    V unit()const{return unit({0,0});}
    V right()const{return {z,-x};}
    float angle()const{return std::atan2(x,z);}
    V rot(float a)const{return *this*std::cos(a)+right()*std::sin(a);}
};
inline V dir(float a){return {std::sin(a),std::cos(a)};}
inline float dot(V a,V b){return a.x*b.x+a.z*b.z;}

struct P {
    float x=0,y=0,z=0;
    P operator+(P v)const{return {x+v.x,y+v.y,z+v.z};}
    P operator-(P v)const{return {x-v.x,y-v.y,z-v.z};}
    P operator-()const{return {-x,-y,-z};}
    P operator*(float f)const{return {x*f,y*f,z*f};}
    P operator/(float f)const{return {x/f,y/f,z/f};}
    P& operator+=(P v){return *this=*this+v;}
    P& operator*=(float f){return *this=*this*f;}
    float len2()const{return x*x+y*y+z*z;}
    float len()const{return std::sqrt(len2());}
    P unit()const{float l=len();return l>.00001f?*this/l:P{};}
    V flat()const{return {x,z};}
};
constexpr P X{1,0,0}, Y{0,1,0}, Z{0,0,1};
inline P lift(V v,float y=0){return {v.x,y,v.z};}
inline float dot(P a,P b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline P cross(P a,P b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}

// Column vectors of a local frame. Compose parent * child before handing it to Wicked.
struct Frame {
    P o={}, x=X,y=Y,z=Z;
    P vec(P p)const{return x*p.x+y*p.y+z*p.z;}
    P operator()(P p)const{return o+vec(p);}
    Frame operator*(const Frame& b)const{return {(*this)(b.o),vec(b.x),vec(b.y),vec(b.z)};}
    Frame scaled(float f)const{return {o,x*f,y*f,z*f};}
    Frame at(P p)const{return {(*this)(p),x,y,z};}
};
inline Frame move(P p){return {p};}
inline Frame yaw(float a){V v=dir(a);return {{},lift(v.right()),Y,lift(v)};}
inline Frame pitch(float a){float s=std::sin(a),c=std::cos(a);return {{},X,{0,c,s},{0,-s,c}};}
inline Frame roll(float a){float s=std::sin(a),c=std::cos(a);return {{},{c,s,0},{-s,c,0},Z};}
inline Frame upAxis(P v,P ref=Z){
    P y=v.unit();
    if(std::abs(dot(y,ref))>.99f) ref=std::abs(y.y)<.8f?Y:X;
    P x=cross(y,ref).unit();
    return {{},x,y,cross(x,y)};
}
inline Frame forward(P v,P up=Y){
    P z=v.unit();
    if(std::abs(dot(z,up))>.99f) up=std::abs(z.z)<.8f?Z:X;
    P x=cross(up,z).unit();
    return {{},x,cross(z,x),z};
}

struct Dice {
    uint32_t state=0x8be419u;
    uint32_t next(){state^=state<<13;state^=state>>17;state^=state<<5;return state;}
    float unit(){return (next()>>8)*(1.f/16777216);}
    float range(float a,float b){return a+(b-a)*unit();}
    float sym(){return unit()*2-1;}
    int index(int n){return int(next()%n);}
};
}
