#pragma once
#include "studio.hpp"
#include "presentation.hpp"
namespace vow::studio {
// Objects before this boundary belong to the court. Lights and visibility are
// switched in-place so that changing the set never reloads a character.
struct Set {
    struct Prop {Id id;bool visible,shadow;};
    struct Lamp {Id id;float intensity;};
    std::vector<Prop> props;
    std::vector<Lamp> lamps;
    Id floor{},key{},rim{},fill{},pool{};
    int active=-1;
    std::array<Id,12> boxes{};
    float half=2,distance=9;
    P pivot{},eye{},aim{};
    void build(Presentation& game);
    void present(Presentation& game,const Desk& desk,const Battle& b,float t);
    void frame(Presentation& game,const Desk& desk,const Battle& b);
    V project(P p,const Layout& box)const;
};
// Temporary render overrides, scoped to one Studio frame. Each pass uses
// the same live mesh and skeleton, including when a pooled skin changes owner.
struct Display {
    struct Subset {Id mesh;size_t index;Id material;};
    struct Object {Id id;XMFLOAT4 color,rim,glow;bool shadow;};
    struct Variant {Id original,unlit;};
    std::vector<Subset> subsets;
    std::vector<Object> objects;
    std::vector<Variant> variants;
    Id clay{};
    Id material(Id original,Pass pass);
    void restore(const Desk& desk);
    void apply(Presentation& game,const Desk& desk);
};
struct Snapshot;
struct Projection {
    // Lazily checkpoint the display-only state between ticks, including
    // ribbons, inertial pose filters, callback clocks and cloth. Never
    // copy a whole Wicked scene or retain a separate skin per frame.
    static constexpr int stride=24;
    std::vector<std::unique_ptr<Snapshot>> checkpoints;
    std::unique_ptr<Snapshot> start,held;
    Display display;
    int next=0;
    float clock=0;
    bool inGrid=false;
    Projection();
    ~Projection();
    void restart(Presentation& game,int last);
    void show(Presentation& game,Desk& desk);
    void step(Presentation& game,Desk& desk,int n,bool present,bool audible);
    void skeleton(Presentation& game,Desk& desk);
};
}
