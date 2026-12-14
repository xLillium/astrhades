#pragma once
#include "math.hpp"
#include <array>

namespace vow::clarity {
// A capsule in the image plane, measured in metres at the hero's depth.
// The shield can be metres in front of the player and still cover the helm.
// Sample transparent ornament against the current pose, never against a
// previous frame of the depth buffer. Hazards keep their unmodified outlines.
struct Silhouette {
    P eye{},forward{},up{},right{};
    V low{},axis{};
    float depth=0,invLength2=0;
    V project(P p)const{
        const P d=p-eye;
        const float k=depth/std::max(.01f,dot(d,forward));
        return {dot(d,right)*k,dot(d,up)*k};
    }
    Silhouette()=default;
    Silhouette(P from,P aim,P vertical,P legs,P helm):
        eye(from),forward(aim),up(vertical),right(cross(vertical,aim).unit()){
        depth=dot(mix(legs,helm,.5f)-eye,forward);
        low=project(legs);
        axis=project(helm)-low;
        invLength2=1.f/std::max(.0001f,axis.len2());
    }
    float cover(P p)const{
        if(depth<=0)return 0;
        const V v=project(p)-low;
        const float d2=(v-axis*sat(dot(v,axis)*invLength2)).len2();
        return 1-smooth((d2-sq(.30f))/(sq(1.03f)-sq(.30f)));
    }
    float opacity(P p,float minimum)const{return 1-(1-minimum)*cover(p);}
};

// Place floating labels in HUD coordinates. Reserve the actual projected
// height of the player, then stack older hits above newer ones. Width is the
// measured text width at the peak of its pop, so the glyphs have room to grow.
struct Labels {
    struct Box {float x,y,halfWidth,halfHeight;};
    std::array<Box,30> used{};
    int count=0;
    float width,top;
    Box player;
    Labels(float w,float yMin,V helm,V ground,float radius):
        width(w),top(yMin),player{.5f*(helm.x+ground.x),.5f*(helm.z+ground.z),
          radius+.5f*std::abs(helm.x-ground.x),.5f*std::abs(helm.z-ground.z)+22}{}
    static bool overlap(Box a,Box b){
        return std::abs(a.x-b.x)<a.halfWidth+b.halfWidth&&std::abs(a.y-b.y)<a.halfHeight+b.halfHeight;
    }
    bool place(V& at,float textWidth,float height,float ceiling,float bias){
        if(count==int(used.size()))return false;
        Box item{at.x,at.z,textWidth*.5f+6,height*.5f+2};
        const float border=item.halfWidth+8;
        if(width<2*border)return false;
        item.x=std::clamp(item.x,border,width-border);
        // Every conflict moves up past one label. Check the visor again
        // after each step so an older value can't float back over the face.
        for(int pass=0;pass<=count;++pass){
            if(item.y<ceiling||item.y-item.halfHeight<top)return false;
            if(overlap(item,player)){
                const float dx=player.halfWidth+item.halfWidth+1;
                const float side=std::abs(item.x-player.x)<12?bias:item.x-player.x;
                const float candidate=player.x+std::copysign(dx,side);
                item.x=candidate>=border&&candidate<=width-border?candidate:2*player.x-candidate;
                if(item.x<border||item.x>width-border)return false;
            }
            int i=0;
            while(i<count&&!overlap(item,used[i]))++i;
            if(i==count){
                used[count++]=item;
                at={item.x,item.y};
                return true;
            }
            item.y=used[i].y-used[i].halfHeight-item.halfHeight-1;
        }
        return false;
    }
};
}
