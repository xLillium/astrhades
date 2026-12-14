#pragma once
#include "math.hpp"

namespace vow::pursuit {
// These systems observe a completed combat tick. They never steer AI, consume
// gameplay random numbers, advance tells or displace a damage volume.
inline V limited(V v,float radius){
    return v.len2()>sq(radius)?v.unit()*radius:v;
}

// The combat direction can change in one tick when the hero passes
// through a guardian or an enemy commits to a windup. Let the eyes and
// chest lead a short pivot. Foot anchors rotate with the visible body.
struct Pivot {
    float angle=0,rate=0,look=0;
    bool started=false;
    void advance(V target,float limit,float dt){
        if(!started){angle=target.angle();started=true;return;}
        float delta=wrapAngle(target.angle()-angle);
        // Keep turning the same way through the ambiguous half turn.
        if(std::abs(delta)>3.01f&&delta*rate<0)delta+=rate>0?tau:-tau;
        const float goal=std::clamp(delta*34.f,-limit,limit);
        const float step=dt*limit*25.f;
        rate+=std::clamp(goal-rate,-step,step);
        float arc=rate*dt;
        if(std::abs(delta)<.00025f||(delta*arc>0&&std::abs(arc)>=std::abs(delta))){
            arc=delta;
            rate=0;
        }
        angle=wrapAngle(angle+arc);
        look=mix(look,std::clamp((delta-arc)*.77f,-.771f,.771f),approach(28,dt));
    }
};

// Sample resolved displacement, including knockback and the end of a rush.
// One response follows the frame of the body and a second catches up more
// slowly. Their difference reverses on braking and settles at steady speed.
// Angular velocity is already unwrapped by Pivot. No render-frame history.
struct Inertia {
    V previous{},drive{},drift{};
    float turn=0,trail=0;
    bool started=false;
    void advance(V pos,float scale,float angularSpeed,float dt){
        if(dt<=0)return;
        const V step=(pos-previous)/scale;
        if(!started||step.len2()>sq(.67f)){
            *this={};
            previous=pos;started=true;
            return;
        }
        previous=pos;
        const V speed=limited(step/(dt*4.6f),1.f);
        const float quick=approach(28,dt),slow=approach(9.2f,dt);
        drive=mix(drive,speed,quick);
        drift=mix(drift,drive,slow);
        turn=mix(turn,std::clamp(angularSpeed*.103f,-1.f,1.f),quick);
        trail=mix(trail,turn,slow);
    }
    V load(V facing)const{return limited(drive-drift,.82f).rot(-facing.angle());}
};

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
    float release=0;
    bool started=false;

    static V socket(int i,bool hound){
        float s=i&1?1.f:-1.f;
        // The ash hound carries its forepaws more narrowly than the rear.
        if(hound)return i<2?V{s*.201f,.384f}:V{s*.272f,-.479f};
        return {s*.329f,-s*.124f};
    }
    static int group(int i){return (i^(i>>1))&1;}
    void plant(V p,float a,float scale,bool hound){
        for(int i=0;i<(hound?4:2);i++){
            auto& foot=feet[i];
            foot.anchor=p+socket(i,hound).rot(a)*scale;
            foot.angle=a;
            foot.lift=0;
        }
        heading=a;previous=p;velocity={};u=1;weight=release=0;started=true;
    }
    void advance(V p,V facing,float scale,bool hound,bool airborne,float dt){
        float a=facing.angle();
        if(!started||(p-previous).len2()>sq(.67f*scale)){
            plant(p,a,scale,hound);
            return;
        }
        int count=hound?4:2;
        if(airborne){
            // Carry the current stride off the ground. Resetting it on
            // launch would straighten four legs in the first impact frame.
            const float last=release;
            release=sat(release+dt/.118f);
            if(release>=1){
                plant(p,a,scale,hound);
                release=1;
                return;
            }
            const float retain=smooth(1-release)/smooth(1-last);
            for(int i=0;i<count;i++){
                auto& f=feet[i];
                const V local=(f.anchor-previous).rot(-heading)/scale;
                f.anchor=p+mix(socket(i,hound),local,retain).rot(a)*scale;
                f.angle=a+wrapAngle(f.angle-heading)*retain;
                f.lift*=retain;
            }
            velocity*=retain;
            weight*=retain;
            heading=a;
            previous=p;
            return;
        }
        if(release>0){
            plant(p,a,scale,hound);
            return;
        }
        // A knockback can exceed a leg length in two ticks. Keep the
        // normal stride planted and skid only the excess with the body.
        V travel=(p-previous)/(dt*scale);
        if(travel.len2()>sq(5.15f)){
            const V slip=(travel-limited(travel,5.15f))*(dt*scale);
            for(int i=0;i<count;i++){
                feet[i].anchor+=slip;
                feet[i].from+=slip;
            }
        }
        velocity=mix(velocity,limited(travel,5.f),approach(31,dt));
        float turn=wrapAngle(a-heading)/dt;
        previous=p;heading=a;
        float speed=velocity.len();
        float pace=std::max(speed,std::abs(turn)*(hound?.62f:.36f));
        weight=mix(weight,sat((pace-.12f)/(hound?3.6f:1.9f)),approach(hound?19.f:12.45f,dt));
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
            V safe=rest+limited(offset-rest,hound?.314f:.497f);
            float s=i&1?1.f:-1.f;
            safe.x=s*std::clamp(s*safe.x,hound?.161f:.204f,hound?(i<2?.389f:.436f):.527f);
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
