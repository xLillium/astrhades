#pragma once
#include "math.hpp"
#include <WickedEngine.h>
#include <array>
#include <vector>
#include <initializer_list>
#include <string>

namespace vow {
using Id=wi::ecs::Entity;
using Hue=uint32_t; // RRGGBB in artist-facing sRGB
inline wi::scene::Scene& stage(){return wi::scene::GetScene();}
inline XMFLOAT3 xyz(P p){return {p.x,p.y,p.z};}
inline P rgb(Hue h){return {float(h>>16&255)/255,float(h>>8&255)/255,float(h&255)/255};}
inline P linear(Hue h){P c=rgb(h);return {sq(c.x),sq(c.y),sq(c.z)};}
inline Hue tint(Hue h,float f){
    auto ch=[f](int x){return int(std::clamp((x&255)*f,0.f,255.f));};
    return (ch(h>>16)<<16)|(ch(h>>8)<<8)|ch(h);
}
inline XMFLOAT4 color(Hue h,float alpha=1,float glow=1){P c=linear(h)*glow;return {c.x,c.y,c.z,alpha};}

enum Surface {
    Rock, Ingot, Cloth, Armor, Stone, Pavement, Magma, Foam, Mist, Drapery, Door,
    Fire, Cinder, Cyan, Purple, Scarlet, LightGold, Lunar, Rose, Azure, S_Count
};
struct Paint {
    Hue c;
    Surface m=Rock;
    Paint(Hue c=0xffffff,Surface m=Rock):c(c),m(m){}
    Paint shaded(float f)const{return {tint(c,f),m};}
};
struct Grade {float y, rx, rz, shift=0;};
void materials();
void realmMaterials(int realm);
Id material(Surface m);
Id instance(Id mesh,const Frame& f={},bool shadow=true,const char* name="Sculpture");
void place(Id object,const Frame& f);
void show(Id object,bool visible);
void radiance(Id object,float value);
Id lamp(P position,Hue hue,float intensity,float range,float radius=.18f);

// Build an indexed mesh with material ranges. Shared meshes support many animated instances.
struct Shape {
    struct Vertex{P p,n;V uv;uint32_t rgba;};
    std::vector<Vertex> vertices;
    std::array<std::vector<uint32_t>,S_Count> indices;
    Frame local;
    bool shadow=true;
    Id bake(const char* label);
    Id build(const char* label){return instance(bake(label),{},shadow,label);}
    void polygon(const P* p,int count,Paint t,P outside={},const V* uv=nullptr);
    void face(P a,P b,P c,Paint t,P n={}){P p[]={a,b,c};polygon(p,3,t,n);}
    void quad(P a,P b,P c,P d,Paint t,P n={}){P p[]={a,b,c,d};polygon(p,4,t,n);}
    void panel(P a,P b,P c,P d,Paint t,P n={},float u=1,float v=1){
        P p[]={a,b,c,d};V uv[]={{0,0},{u,0},{u,v},{0,v}};polygon(p,4,t,n,uv);
    }
    void box(P center,P size,Paint t,float bevel=0);
    void cylinder(P base,float foot,float crown,float h,int n,Paint t,float phase=0);
    void lathe(P center,std::initializer_list<Grade> profile,int n,Paint t,float phase=0,bool caps=true);
    void oval(P center,P radii,Paint t,int sides=10,int rings=6,float phase=0);
    void rod(P a,P b,float ra,float rb,Paint t,int n=7,float phase=0);
    void ring(P center,float r0,float r1,float h,int sides,Paint t,float phase=0,float arc=tau);
    void gem(P base,P tip,P wide,P thick,Paint t,float mid=.43f);
    void slab(std::initializer_list<P> contour,P extrude,Paint t,float bevel=0);
};
}
