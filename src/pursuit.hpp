#pragma once
#include "math.hpp"

namespace vow::pursuit {
// These systems observe a completed combat tick. They never steer AI, consume
// gameplay random numbers, advance tells or displace a damage volume.
inline V limited(V v,float radius){
    return v.len2()>sq(radius)?v.unit()*radius:v;
}

struct Reaction {
    V bend{},rate{},lag{};
    float lift=0,vertical=0,compression=0,load=0;

    void strike(V direction,float strength,bool launched){
        const V axis=direction.unit();
        // The small immediate deflection also reads on the first hit-stop frame.
        bend=limited(bend+axis*(strength*.067f),.32f);
        rate=limited(rate+axis*(strength*10.4f),15.f);
        if(launched)vertical=std::max(vertical,3.54f*(1-sat(lift/.23f)));
    }
    void advance(float dt){
        // A damped torso, with a second, slower response at the neck and tail.
        rate+=(bend*(-676.f)-rate*34.f)*dt;
        bend=limited(bend+rate*dt,.34f);
        lag=mix(lag,bend,approach(25.f,dt));
        load-=(484.f*compression+30.f*load)*dt;
        compression=std::max(0.f,compression+load*dt);
        if(compression==0)load=0;
        if(lift>0||vertical>0){
            lift+=(vertical-16.f*dt)*dt;
            vertical-=32.f*dt;
            if(lift<=0){
                load=-vertical;
                lift=vertical=0;
            }
        }
    }
    Frame bank(V vector,V facing)const{
        V local=vector.rot(-facing.angle());
        return roll(-local.x)*pitch(local.z);
    }
    Frame body(V facing)const{return bank(bend,facing);}
    Frame follow(V facing)const{return bank((lag-bend)*.82f,facing);}
};

// One swinging leg at a time for the giants, diagonal pairs for a trotting
// hound. World anchors retain both position and heading through body turns.
struct Contacts {
    struct Foot { V anchor{},from{}; float angle=0,fromAngle=0,lift=0; };
    Foot feet[4]{};
    V previous{},velocity{};
    float heading=0,u=1,duration=0,high=0,weight=0;
    int pair=0;
    bool started=false;

    static V socket(int i,bool hound){
        float s=i&1?1.f:-1.f;
        return hound?V{s*.298f,i<2?.55f:-.55f}:V{s*.329f,-s*.124f};
    }
    static int group(int i){return (i^(i>>1))&1;}
    void plant(V p,float a,float scale,bool hound){
        for(int i=0;i<(hound?4:2);i++){
            auto& foot=feet[i];
            foot.anchor=p+socket(i,hound).rot(a)*scale;
            foot.angle=a;
            foot.lift=0;
        }
        heading=a;previous=p;velocity={};u=1;weight=0;started=true;
    }
    void advance(V p,V facing,float scale,bool hound,bool airborne,float dt){
        float a=facing.angle();
        if(!started||airborne||(p-previous).len2()>sq(.23f*scale)){
            plant(p,a,scale,hound);
            return;
        }
        int count=hound?4:2;
        V travel=(p-previous)/(dt*scale);
        velocity=mix(velocity,limited(travel,5.f),approach(31,dt));
        float turn=wrapAngle(a-heading)/dt;
        previous=p;heading=a;
        float speed=velocity.len();
        float pace=std::max(speed,std::abs(turn)*(hound?.62f:.36f));
        weight=mix(weight,sat((pace-.12f)/(hound?3.6f:1.9f)),approach(22,dt));
        if(u>=1){
            float errors[2]{};
            for(int i=0;i<count;i++){
                V error=(feet[i].anchor-p)/scale-socket(i,hound).rot(a);
                errors[group(i)]=std::max(errors[group(i)],error.len2());
            }
            if(pace<.27f){
                if(std::max(errors[0],errors[1])<sq(.14f))return;
                pair=errors[0]>errors[1]?0:1;
            }else pair^=1;
            for(int i=0;i<count;i++)if(group(i)==pair){
                feet[i].from=feet[i].anchor;
                feet[i].fromAngle=feet[i].angle;
            }
            u=0;
            high=(hound?.157f:.204f)*(.38f+.62f*sat(pace/2.1f));
            duration=hound?std::clamp(.454f/std::max(pace,1.f),.101f,.169f):
                           std::clamp(.692f/std::max(pace,1.f),.164f,.277f);
            // End on a simulated contact. A nearly complete extra tick here
            // would drag an already flat paw by a full tick of root travel.
            duration=std::round(duration/dt)*dt;
        }
        u+=dt/duration;
        if(u+.5f*dt/duration>=1)u=1;
        for(int i=0;i<count;i++){
            auto& foot=feet[i];
            V rest=socket(i,hound);
            if(group(i)==pair){
                // Lead by half a stance at touchdown. Updating the target during
                // swing lets an interrupted pursuit brake without a planted skid.
                float horizon=duration*(1.5f-u);
                V target=rest.rot(a+std::clamp(turn*horizon,-.35f,.35f))+velocity*horizon;
                foot.anchor=mix(foot.from,p+target*scale,smooth(u));
                foot.angle=foot.fromAngle+wrapAngle(a-foot.fromAngle)*smooth(u);
                foot.lift=high*sq(std::sin(pi*u));
            }
            // Yield only outside joint reach, e.g. after separation or a pivot.
            V offset=(foot.anchor-p).rot(-a)/scale;
            V safe=rest+limited(offset-rest,hound?.385f:.497f);
            float s=i&1?1.f:-1.f;
            safe.x=s*std::clamp(s*safe.x,hound?.161f:.204f,hound?.491f:.527f);
            foot.anchor=p+safe.rot(a)*scale;
            foot.angle=a+std::clamp(wrapAngle(foot.angle-a),-.545f,.545f);
        }
    }
    Frame local(int i,float scale,bool hound)const{
        auto& foot=feet[i];
        float s=i&1?1.f:-1.f;
        V point=started?(foot.anchor-previous).rot(-heading)/scale:socket(i,hound);
        float tilt=foot.lift*1.52f*std::cos(pi*u);
        return move(lift(point,(hound?.106f:.084f)+foot.lift))*
               yaw((foot.angle-heading)+s*(hound?.054f:.15f))*pitch(tilt);
    }
    float rise()const{return std::max(feet[0].lift,feet[1].lift);}
    float sway()const{return feet[0].lift-feet[1].lift;}
};
}
