#include "posture.hpp"

namespace vow::motion {
void SpinExit::apply(Angles& a,Act action,float heading,float dt,bool spin,bool reset){
    if(reset)*this={};
    const float target=a.turn+heading;
    if(spin){
        if(!spinning)speed=0;
        else if(dt>0)speed=std::clamp(wrapAngle(target-previous)/dt,-61.f,61.f);
        previous=target;
        relative={wrapAngle(a.hips-a.turn),wrapAngle(a.feet-a.turn),wrapAngle(a.gaze-a.turn)};
        spinning=true;
        active=false;
    }else if(cancel(action)){
        if(spinning){
            // Pick the branch once. Close to a half-turn, the incoming
            // angular momentum decides which way the body will travel.
            const float advance=speed*.031f;
            error=wrapAngle(previous-target+advance)-advance;
            length=.074f+.061f*smooth(std::abs(error)/pi);
            age=0;
            spinning=false;
            active=true;
        }
        // Hermite decay of the angular error and velocity. The new action
        // is live throughout. Let the visor reacquire aim a little earlier.
        age+=dt;
        const float u=sat(age/length);
        const float w=smooth(u);
        const float d=error*(1-w)+speed*age*sq(1-u);
        a.hips=a.turn+d+mix(relative.x,a.hips-a.turn,w);
        a.feet=a.turn+d+mix(relative.y,a.feet-a.turn,w);
        a.gaze=a.turn+d+mix(relative.z,a.gaze-a.turn,smooth(u*1.14f));
        a.turn+=d;
        if(u>=1)active=false;
    }else spinning=active=false;
}

P UpperBody::Response::follow(P target,float rate,float dt,bool reset){
    // Closed form of a critically damped spring with its velocity preserved
    // across direction changes. A paused or hit-stopped tick is an identity.
    if(reset){position=target;velocity={};}
    else if(dt>0){
        const P x=position-target;
        const P c=velocity+x*rate;
        const float decay=std::exp(-rate*dt);
        position=target+(x+c*dt)*decay;
        velocity=(velocity-c*(rate*dt))*decay;
    }
    return position;
}

Posture UpperBody::advance(const Hero& h,Arm arm,const steps::Mixer& feet,float heading,
                           float time,float loss,float dt,bool reset,bool display,float midline){
    const bool paired=arm==Arm::Talons,spear=arm==Arm::Meridian;
    const bool free=h.act==Act::Free,cut=h.act==Act::Swing;
    const float p=h.progress(),phase=feet.cycle*tau;
    const V d=feet.travel;
    reset=reset||arm!=previous;
    previous=arm;
    const float strideWeight=feet.move*steps::reach(feet.speed);
    const float effort=strideWeight*(.565f+.435f*feet.run);
    // Compare velocities in the chamber before projecting into aim space.
    // Turning in place must not look like a sudden change of travel.
    if(reset)velocity=h.groundSpeed;
    velocity=mix(velocity,h.groundSpeed,approach(14,dt));
    V change=(h.groundSpeed-velocity).rot(-heading)/6.75f;
    if(change.len2()>1)change=change.unit();
    const float angle=display?0.f:feet.lag;
    const float active=free?1.f:0.f;
    if(reset){amount=entry=active;freeTime=1;}
    else if(action!=h.act){entry=amount;freeTime=0;}
    action=h.act;
    freeTime=std::min(1.f,freeTime+dt);
    amount=mix(entry,active,smooth(free?freeTime/.115f:p/(cut?.23f:.38f)));
    const float fade=amount*(1-loss);
    const float breathRate=free?effort:1.f;
    recovery=reset?breathRate:mix(recovery,breathRate,approach(breathRate>recovery?4.7f:1.55f,dt));
    const float inhale=time*2.35f+.34f*std::sin(time*1.41f);
    const float breath=(std::sin(inhale)+.19f*std::sin(2*inhale-.39f))*
        (.8f+.61f*recovery)*(1-.68f*strideWeight)*fade;
    const float relax=fade*(1-strideWeight);
    const float rock=std::sin(1.37f*time+.55f*std::sin(.67f*time))*relax;

    // Right support starts on the wrap. Transfer mass into the stance
    // leg, unwind the pelvis first, then let the opposite shoulder follow.
    const float plant=std::sin(phase+.42f);
    const float stride=d.z*std::cos(phase+.17f)+.81f*d.x*std::sin(phase-.11f);
    const float recoil=std::sin(2*phase-.21f);
    const float drive=effort*active;
    // The stride phase can change instantly when the opposite foot takes
    // the lead after a brake. Transport the loaded hip through that change.
    const P weight=hips.follow({stride*effort,plant*effort,0},71.f,dt,reset);
    P thorax=ribs.follow({stride*drive,plant*drive,recoil*drive},39,dt,reset);
    P loose=elbows.follow({stride*drive,plant*drive,recoil*drive},spear?23.f:28.f,dt,reset);
    P impulse=load.follow({change.x*active,change.z*active,angle*active},33,dt,reset);

    Posture out;
    // Transport the direction and the carry weight together through a
    // stop. A reversal passes through a balanced pose rather than instantly
    // pulling the elbow from the side to the front of the chest.
    const P path=travel.follow(lift(d*strideWeight,strideWeight),38,dt,reset);
    out.carry=sat(path.y);
    out.direction=path.flat()/std::max(.0001f,path.y);
    const float align=mix(.286f,.81f*midline+.146f*d.x,feet.move);
    const auto bias=stance.follow({align,feet.run,0},42,dt,reset);
    out.alignment=bias.x;
    out.run=bias.y;
    out.shift={.021f*weight.y*fade+.014f*rock,.0047f*breath,-.008f*rock};
    out.pelvis=-.141f*weight.x*fade+.031f*rock;
    out.ribs=((paired?.102f:spear?.061f:.083f)*thorax.x+.31f*impulse.z)*fade-.019f*rock;
    out.bank=(-.047f*thorax.y-.141f*impulse.x-.046f*impulse.z)*fade+.019f*rock;
    out.lean=(.037f*thorax.z+.161f*impulse.y)*fade-.032f*breath;
    // Shoulder blades slide independently of the chest. The clavicle on
    // the pushing side also reaches briefly into the action, then recoils.
    const float thrust=cut?smooth(p/.187f)*(1-smooth((p-.255f)/.364f)):0;
    const float main=spear?.24f:1.f,other=spear?.24f:-.23f;
    // If a dash interrupts a cut, unwind the pushing shoulder rather than
    // clearing its offset. The lower body catches first, then the shoulder
    // girdle, then the loose ends of the arms. Preserve both sides on pause.
    const P push=clavicles.follow({(h.combo==2?other:main)*thrust,
                                  (h.combo==2?main:other)*thrust,feet.compression},69,dt,reset);
    const P catchUp=landing.follow({push.z,push.x,push.y},52,dt,reset);
    const float absorb=(.34f*feet.compression+.66f*push.z)*(1-loss);
    for(int k=0;k<2;k++){
        const float s=k?-1.f:1.f;
        const float lead=k?push.y:push.x;
        const float settleBack=(k?catchUp.z:catchUp.y)-lead;
        const float lift=(k?.051f:.072f)*breath-.12f*absorb;
        out.shoulder[k]=lift+(.064f*s*thorax.y-.044f*loose.z)*fade+
                        (.097f*lead-.041f*settleBack)*(1-loss);
        out.reach[k]=((spear?.037f:.089f)*s*thorax.x-.045f*impulse.y)*fade+
                     .023f*breath-(.154f*lead-.042f*settleBack)*(1-loss);
    }

    // Stagger the elbow, forearm and free fingers. Both hands of a
    // two-handed carry have to move together before the socket solve.
    const float swing=loose.x*fade;
    const float roll=loose.y*fade;
    const float down=loose.z*fade+(.23f*feet.compression+.91f*catchUp.x)*(1-loss);
    const float trail=(thorax.x-loose.x)*fade;
    const float stop=impulse.y*fade;
    out.armLag=.15f*impulse.z*fade-.032f*trail;
    auto& r=out.arms.right;
    auto& l=out.arms.left;
    if(spear){
        r.lift= 3.4f*roll-3.1f*down-4*stop+1.6f*breath;
        l.lift= 3.5f*roll-3.5f*down-3*stop+1.2f*breath;
        r.bend=-2.2f*roll+2.f*down-2.8f*swing;
        l.bend=-2.f*roll+2.f*down+2.6f*swing;
        r.azimuth=2.f*trail;
        l.azimuth=-r.azimuth;
    }else if(paired){
        r.lift=-10*swing-3.7f*roll-4.1f*down-6*stop+2.1f*breath;
        l.lift= 11*swing+4.4f*roll-3.7f*down-8*stop+1.3f*breath;
        r.bend= 4*swing+5*roll+3.4f*trail+1.6f*down;
        l.bend=-6*swing-4*roll-3.5f*trail+2.1f*down;
        r.bank= 4*roll-3*trail+1.6f*breath;
        l.bank=-4*roll+4*trail-.7f*breath;
        r.twist= 3.6f*trail-1.6f*roll;
        l.twist=-3.6f*trail+1.6f*roll;
    }else{
        r.lift=-7*swing-3*roll-4.5f*down-6*stop+1.8f*breath;
        l.lift=13*swing+4*roll-3.3f*down-9*stop+.9f*breath;
        r.bend= 4*swing+4*roll+2.5f*down-1.4f*breath;
        l.bend=-6*swing-5*roll+5.1f*trail+2.f*down;
        r.bank= 2.7f*roll+1.6f*trail+1.5f*breath;
        l.bank=-5*roll+5*trail-.8f*breath;
        l.azimuth=7.8f*swing+4*stop;
        r.tilt=3.1f*trail+1.5f*down;
        out.open=.116f*roll-.07f*down-.067f*breath;
    }

    // The visor anticipates changes of aim. Let the neck take a little of
    // the step impulse while keeping the horizon much steadier than the trunk.
    const float cue=display?0.f:wrapAngle(h.seek.angle()-heading);
    P focus=gaze.follow({std::clamp(.65f*cue-.19f*angle,-.38f,.38f)*active,
                         .034f*thorax.z+.10f*impulse.y,.03f*thorax.y+.05f*impulse.z},51,dt,reset);
    out.look=(focus.x-.028f*thorax.x)*fade+.022f*rock;
    out.nod=focus.y*fade-.014f*breath+.031f*absorb;
    out.tilt=focus.z*fade-.025f*rock;

    // Let the fighter find a comfortable balance after a quiet moment.
    // First shift the weight and settle the arms. Later the eyes lead a
    // shorter glance, with the shoulders following in a smaller arc.
    const bool quiet=free&&!loss&&h.hit<=0&&h.comboTime<=0&&
                     (display||(feet.move<.023f&&std::abs(feet.turn)<.24f));
    if(reset||!quiet)still=0;
    else if(dt>0)still+=dt;
    const float t=std::fmod(still,11.6f);
    auto beat=[&](float start,float peak,float leave,float end){
        return smooth((t-start)/(peak-start))*(1-smooth((t-leave)/(end-leave)));
    };
    const float ease=beat(1.19f,2.38f,3.83f,4.87f)-.74f*beat(6.32f,7.36f,8.7f,9.82f);
    const float resetGrip=beat(3.21f,3.66f,3.76f,4.43f)-.49f*beat(7.82f,8.33f,8.47f,9.08f);
    const float check=beat(2.06f,2.38f,2.68f,3.26f)-beat(6.06f,6.41f,7.01f,7.78f);
    const P rest=settle.follow({ease,resetGrip,check},28,dt,reset)*fade;
    out.shift+=P{.026f,-.008f,-.022f}*rest.x;
    out.pelvis+=.046f*rest.x;
    out.ribs+=.057f*rest.x-.032f*rest.z;
    out.shoulder[0]+=.076f*rest.y-.037f*rest.x;
    out.shoulder[1]+=.046f*rest.x-.029f*rest.y;
    out.lean+=.036f*rest.y-.041f*rest.x;
    out.bank+=.038f*rest.x;
    out.look-=(display?.168f:.081f)*rest.z;
    out.tilt+=.039f*rest.z-.026f*rest.y;
    out.nod+=.046f*rest.y-.022f*rest.z;
    if(spear){
        r.lift+=2.9f*rest.y-1.6f*rest.x;
        l.lift+=2.1f*rest.y-1.1f*rest.x;
    }else{
        r.lift+=5.4f*rest.y-3.1f*rest.x;
        r.bend+=3.8f*rest.y;
        r.bank+=2.1f*rest.x;
        l.lift-=3.9f*rest.x;
        l.bend+=2.8f*rest.x+1.6f*rest.y;
        l.bank+=(paired?2.f:5.8f)*rest.z;
        if(!paired)out.open+=.139f*rest.x-.17f*rest.y;
    }
    return out;
}
}
