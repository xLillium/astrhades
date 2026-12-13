#pragma once
#include "combat.hpp"
#include "geometry.hpp"

namespace vow {
// A bounded visual pool. Each piece collides with the room and floor, never
// with actors or input. All surfaces in a shard share one rigid transform.
class Fragments {
    struct Form {
        Id mesh{};
        std::vector<P> points;
        float radius=0;
    };
    struct Piece {
        Frame axes;
        P center{},velocity{},spin{};
        float size=1,remaining=0;
        int form=0;
        bool sleeping=false;
        float scale()const{return size*smooth(remaining/.236f);}
        P support(const Form& shape)const;
    };
    std::array<Form,4> forms;
    std::array<Piece,48> pool;
    std::array<Id,48> objects{};
    Dice dice{0x52394cebu};
    int cursor=0;
public:
    struct Stats {int count=0,bounces=0,slept=0,peak=0;};
    Stats stats;
    void build();
    void reset();
    void burst(const Signal& e,bool reduced);
    void advance(float dt,const Chamber& room);
    void submit(bool visible);
    bool valid(bool visible)const;
};
}
