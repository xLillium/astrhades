#include "locomotion.hpp"

namespace vow::steps {
// A retreat across the stance can put both ankles behind the hip on
// touchdown. Read the stick in flight and open space for that next step.
static V landingOffset(int k,V exit){
    const V d=exit.unit();
    const float s=k?-1.f:1.f;
    const float cross=sq(dot(d,V{.639f,.769f}));
    const float open=smooth((cross-.31f)/.66f)*smooth((exit.len()-.55f)/.34f);
    return (V{.212f*s,.218f*d.z-.045f*s}-ready(k).at)*open;
}

Stride plan(V local,float speed,float run){
    const float lateral=std::abs(local.x),side=sq(local.x);
    const float forward=std::max(0.f,local.z),back=std::max(0.f,-local.z);
    const float span=reach(speed)*length(run,local)/actorSize;
    const float duty=mix(.515f-.016f*side,.226f+.033f*sq(back),run)-.044f*std::sin(pi*run)
                     -.021f*sq(forward)*smooth((run-.025f)/.39f)*(1-run);
    const float stagger=local.x*side*(.161f+.05f*local.z-.316f*smooth((back-.22f)/.44f));
    // At walking speed there can be two planted feet. Plan enough width
    // for the gather *before* contact, including the rear three-quarter arc.
    const float gap=std::abs(2*stagger+.5f*span*local.z*(local.x>0?1:-1));
    float gather=smooth((duty-.347f)/.124f)*(1-smooth((gap-.214f)/.117f));
    float width=.133f+.095f*side*side;
    width=mix(width,std::max(width,.084f+.25f*span*lateral),gather);
    return {span,duty,{width,-stagger}};
}

float entryPhase(V local,float speed,float run,bool left){
    // Choose a point in the contact window where a boot at rest can
    // support the projected motion until toe-off. Solve for how far the
    // hip can travel before it would pull that ankle out of reach.
    const auto stride=plan(local,speed,run);
    const V leg=ready(int(left)).at-V{left?-.117f:.117f,0};
    const float along=dot(leg,local);
    const float room=along+std::sqrt(std::max(.01f,sq(.391f)-leg.len2()+sq(along)));
    const float phase=1-room/(stride.span*stride.duty);
    return stride.duty*std::clamp(phase+.023f,.356f,.815f);
}

void Mixer::advance(const Hero& h,float heading,float dt,bool reset,bool display){
    frameTime=dt;
    if(reset){
        *this=Mixer{};
        facing=pivot[0]=pivot[1]=heading;
        for(int k=0;k<2;k++){
            auto& boot=feet[k];
            boot.local=ready(k);
            boot.last=boot.local;
            boot.last.at=h.pos+(boot.local.at*actorSize).rot(heading);
            boot.last.yaw+=heading;boot.last.knee+=heading;
        }
    }else if(dt<=0&&!display)return;
    const V local=h.groundSpeed.rot(-heading);
    const float rate=local.len();
    const float change=wrapAngle(heading-facing);
    facing=heading;
    lag=display?0:std::clamp((lag-change)*std::exp(-14*dt),-.81f,.81f);
    turn=mix(turn,dt>0?std::clamp(change/dt,-12.f,12.f):0.f,approach(14,dt));
    // Filter the contributions, not the angle. A 180 degree reversal passes
    // through both poses without choosing an arbitrary side to spin through.
    if(rate>.08f||reset){
        const V v=local.unit({0,1});
        const auto b=neighbors(v);
        const float a=reset||move<.01f?1.f:approach(23,dt);
        for(int i=0;i<8;i++){
            const float amount=i==b.from?1-b.fraction:i==b.to?b.fraction:0.f;
            weight[i]=mix(weight[i],amount,a);
        }
        travel=mix(travel.rot(-change),v,a);
    }
    const float before=speed;
    speed=mix(speed,rate,approach(rate>speed?25.f:17.f,dt));
    brake=mix(brake,travel*((speed-before)/std::max(.001f,dt)),approach(12,dt));
    run=runBlend(speed);
    const bool stop=h.braking&&h.act==Act::Free;
    move=mix(move,stop?0.f:smooth(rate/.239f),approach(!stop&&rate>speed?26.f:15.f,dt));
    if(move<.001f)move=0;
    cycle=h.gaitCycle();

    const bool landing=dashing&&h.act!=Act::Dash;
    if(landing){
        // The free action retains the previous action's clock. A cancel
        // resets it on the transition tick. The first draw can be one
        // to several simulation ticks after the landing.
        touchdown=std::min(dt,h.act==Act::Free?std::max(tick,h.time-h.duration):h.time+tick);
        // A render interval can span the last displacement and several
        // following ticks. Recover the exact landing instead of pinning
        // the airborne position from the previous rendered frame.
        for(int k=0;k<2;k++){
            auto& boot=feet[k];
            boot.last=ready(k);
            boot.last.at+=landingOffset(k,h.dashExit.rot(-heading));
            boot.last.at=h.dashTo+(boot.last.at*actorSize).rot(heading);
            boot.last.yaw+=heading;boot.last.knee+=heading;
            boot.velocity={};
        }
    }

    if(h.act!=Act::Swing)attackSerial=-1;
    else if(attackSerial!=h.serial){
        attackSerial=h.serial;
        // The leg already ahead of the push has room to absorb it. A leg
        // still high in the air is a poor choice of support on an interrupt.
        for(auto& foot:feet){
            foot.entry=foot.last;
            foot.entryLocal=foot.local.at;
            foot.caught=false;
        }
        const V axis=(h.facing*6+h.groundSpeed).unit(h.facing);
        brace=int(dot(feet[1].entry.at-feet[0].entry.at,axis)>=
                  (feet[1].entry.lift-feet[0].entry.lift)*2.65f);
        auto& boot=feet[brace];
        const float side=brace?-1.f:1.f;
        const float air=smooth((boot.entry.lift-.005f)/.032f);
        // Project the stance into the first part of the transfer. If the
        // next landing would cross the centreline, widen a free step or
        // have a loaded foot roll off sooner. Store the decision once.
        const V at=(boot.entry.at-h.pos-h.groundSpeed*(h.duration*.128f)).rot(-heading)/actorSize;
        const float room=std::clamp(.142f-side*at.x,0.f,.367f);
        landingShift=V{side*(room*air),0}.rot(heading);
        earlyRelease=smooth((.048f-side*at.x)/.142f)*(1-air);
    }

    if(!dashing&&h.act==Act::Dash)for(auto& foot:feet)foot.takeoff=foot.local;
    dashing=h.act==Act::Dash;
    if(dashing)touchdown=1;
    else if(!landing)touchdown=std::min(touchdown+dt,1.f);
    compression=smooth(touchdown/.043f)*(1-smooth((touchdown-.043f)/.117f));
    const bool active=!stop&&(rate>.053f||(travelling&&speed>.827f));
    elapsed+=dt;
    if(reset||display||h.act!=Act::Free||elapsed>.265f)transition=Transition::Steady;
    if(!reset&&!display&&h.act==Act::Free&&(active!=travelling||landing)){
        transition=active?Transition::Launch:Transition::Brake;
        elapsed=landing?touchdown:dt;
        for(auto& foot:feet){
            foot.from=foot.last;
            foot.carry=foot.velocity;
            foot.planted=false;
        }
        first=active?int(cycle>=.5f):landing?int(!h.leftLead):int(feet[1].from.lift>feet[0].from.lift);
    }
    // A stationary hit needs a catch step. Keep the unweighted boot back
    // for a beat, then recover it into the stance. Any command can take over.
    if(!reset&&!display&&!active&&move<.09f&&h.act==Act::Free&&h.hp>0&&h.hit>lastHit){
        transition=Transition::Recoil;
        elapsed=0;
        first=int(dot(h.impact.rot(-heading),V{-.507f,.421f})>0);
        for(auto& foot:feet){foot.from=foot.last;foot.planted=false;}
    }
    lastHit=h.hit;
    travelling=active;
    if(display||move>.08f||h.act!=Act::Free||transition!=Transition::Steady){
        stepping=-1;replant=orbit=0;
        for(int k=0;k<2;k++){pivot[k]=heading;rise[k]=0;}
        return;
    }
    // A held orbit can wind the cursor around faster than alternating
    // short steps. Accumulate signed travel so an ordinary flick or a
    // reversal still uses the quieter pivot, then take longer steps.
    orbit=std::clamp(orbit*std::exp(-1.6f*dt)+change,-6.f,6.f);
    if(stepping<0){
        float r=wrapAngle(heading-pivot[0]),l=wrapAngle(heading-pivot[1]);
        if(std::max(std::abs(r),std::abs(l))>.239f){
            stepping=std::abs(std::abs(r)-std::abs(l))<.035f?(r>0?0:1):
                     std::abs(r)>std::abs(l)?0:1;
            replant=0;
            startYaw=pivot[stepping];
            arc=0;
        }
    }
    if(stepping>=0){
        const int lead=stepping;
        // The support is immovable. Move one boot to a bounded spot on
        // the turn, updating the landing target early in its flight.
        const float support=wrapAngle(pivot[1-lead]-startYaw);
        const float changeSpeed=dt>0?std::abs(change/dt):0.f;
        const float forward=turn*std::min(.048f,changeSpeed*.004f);
        const float target=heading+forward;
        // Select the branch relative to the stationary leg. Relative to
        // the airborne boot the target can be exactly a half-turn away.
        const float fast=smooth((changeSpeed-10.f)/8.f)*smooth((std::abs(orbit)-pi)/.556f);
        float delta=wrapAngle(target-pivot[1-lead]);
        if(std::abs(orbit)>pi&&delta*turn<0&&std::abs(delta)>1.94f)delta+=std::copysign(tau,turn);
        const float goal=support+std::clamp(delta,-1.61f,1.61f);
        const float span=2.775f+.289f*fast;
        arc=mix(arc,std::clamp(goal,-span,span),1-smooth((replant-.28f)/.5f));
        const float shortStep=7.8f+std::min(4.7f,.36f*std::abs(turn))+6.27f*fast;
        const float rate=std::min(shortStep,(21.6f+29.8f*fast)/std::max(.1f,std::abs(arc)));
        replant=sat(replant+dt*rate);
        pivot[lead]=wrapAngle(startYaw+arc*smooth(replant));
        const float flight=mix(smooth(replant),replant,.773f);
        rise[lead]=(.032f+.058f*smooth(std::abs(arc)/1.22f))*std::sin(pi*flight);
        if(replant>=1){stepping=-1;rise[lead]=0;}
    }
}

Goal Mixer::target(const Hero& h,int k,Goal guard,V sample,float height,float tilt,
                   float warp,float size,bool lock){
    const float s=k?-1.f:1.f;
    float pivotYaw=wrapAngle(pivot[k]-facing);
    const V stance=guard.at;
    guard.at=stance.rot(pivotYaw);
    if(k==stepping){
        // Gather at the knee while the boot crosses. A circular path
        // would force the tip through a much longer arc on a quick turn.
        const V from=stance.rot(startYaw-facing);
        const V to=stance.rot(startYaw+arc-facing);
        guard.at=mix(guard.at,mix(from,to,smooth(replant)),.79f);
    }
    guard.yaw+=pivotYaw;
    const float centre=pivotOffset();
    guard.knee+=std::clamp(centre,-.92f,.92f)+.67f*wrapAngle(pivotYaw-centre);
    guard.lift+=rise[k];
    auto& foot=feet[k];
    auto finish=[&](Goal g){
        const auto previous=foot.last;
        foot.local=foot.last=g;
        foot.last.at=h.pos+(g.at*size).rot(facing);
        foot.last.yaw+=facing;
        foot.last.knee+=facing;
        if(frameTime>.0001f)
            foot.velocity=lift((foot.last.at-previous.at)/size,g.lift-previous.lift)/frameTime;
        return g;
    };
    auto transfer=[&](Goal dest,float u,float rise){
        const auto& from=foot.from;
        const V at=(from.at-h.pos).rot(-facing)/size;
        const float remain=1-smooth(u);
        const float arc=rise*std::sin(pi*sat(u))*smooth((at-dest.at).len()/.208f);
        dest.at=mix(dest.at,at,remain);
        dest.yaw+=wrapAngle(from.yaw-facing-dest.yaw)*remain;
        dest.knee+=wrapAngle(from.knee-facing-dest.knee)*remain;
        dest.tilt=mix(dest.tilt,from.tilt,remain);
        dest.lift=mix(dest.lift,from.lift,remain)+arc;
        return dest;
    };
    if(h.act==Act::Dash){
        // The small airborne interval is keyed to the same clock as the
        // burst of movement. Unfold the leading leg before the landing.
        foot.planted=false;
        const float u=sat((h.time+tick)/h.duration);
        const float air=std::sin(pi*sat(u));
        const float extension=smooth((u-.29f)/.51f);
        const float push=smooth(u/.28f)*(1-smooth((u-.68f)/.32f));
        const V d=h.dashDir.rot(-facing).unit({0,1});
        const float lateral=sq(d.x);
        const float ahead=smooth(.5f+s*(d.x-.77f*d.z)*.74f);
        const float reach=mix(.088f,.209f,ahead*extension);
        Goal flight=k?Goal{{-.158f,.127f+.178f*extension},.045f,.24f-.37f*extension,
                             .19f*air+.06f*(1-extension),-.115f}:
                        Goal{{.165f,-.351f-.041f*air},.127f,.574f,.168f*air,.20f};
        const float back=smooth(-d.z);
        // Backward propulsion comes from the forward boot. On the flank
        // separate the knees and let the trailing leg gather in mid-air.
        flight.at.x+=d.x*(reach-.102f*(1-ahead))+.027f*lateral*s;
        flight.at.z=mix(flight.at.z,k?.247f+.101f*air:-.105f-.214f*extension,back);
        flight.at.z*=1-.434f*lateral;
        flight.tilt=mix(flight.tilt,k?.512f:-.179f,back);
        flight.tilt=mix(flight.tilt,.354f-.46f*ahead,lateral);
        flight.knee+=d.x*.246f+s*.19f*lateral;
        flight.yaw+=d.x*.256f;
        flight.lift+=air*(.068f*(1-ahead)-.046f*extension*ahead);
        Goal leap{mix(guard.at,flight.at,push),mix(guard.yaw,flight.yaw,push),
                  mix(guard.tilt,flight.tilt,push),flight.lift,mix(guard.knee,flight.knee,push)};
        leap.at+=landingOffset(k,h.dashExit.rot(-facing))*smooth((u-.537f)/.45f);
        if(u<.36f){
            const auto& a=foot.takeoff;
            const float w=smooth(u/.36f);
            leap={mix(a.at,leap.at,w),mix(a.yaw,leap.yaw,w),mix(a.tilt,leap.tilt,w),
                  mix(a.lift,leap.lift,w),mix(a.knee,leap.knee,w)};
        }
        // Displacement has already consumed a physics tick in the first
        // frame. The sole must be off the floor before it can travel.
        leap.lift+=.029f*smooth(u/.05f)*(1-smooth(u/.265f));
        return finish(leap);
    }
    if(transition==Transition::Recoil){
        const bool lead=first==k;
        const float u=sat((elapsed-(lead?0.f:.086f))/(lead?.137f:.175f));
        const V at=(foot.from.at-h.pos).rot(-facing)/size;
        // An impulse can push the whole pose farther than one leg reaches.
        // Yield at the edge of the reach instead of snapping the knee taut.
        const float yield=smooth(((at-guard.at).len()-.118f)/.518f);
        auto goal=transfer(guard,u,lead?.082f:.069f);
        goal.at=mix(goal.at,guard.at,yield);
        return finish(goal);
    }
    if(transition==Transition::Brake){
        // The outstanding run velocity is still decaying. Preserve the
        // loaded foot in the room while the freer boot lands, then gather.
        const bool lead=first==k;
        const float u=sat((elapsed-(lead?0.f:.124f))/(lead?.124f:.133f));
        Goal g=transfer(guard,sat((u-.086f)/.828f),0);
        const float distance=(foot.from.at-h.pos-(guard.at*size).rot(facing)).len();
        float arc=(lead?.079f:.065f)*std::sin(pi*u)*smooth(distance/.114f);
        if(lead){
            // Carry momentum from swing into the catch. This cubic starts
            // at the incoming velocity and reaches zero velocity on landing.
            const float air=smooth((foot.from.lift-.018f)/.089f);
            const float fade=sq(1-sat(elapsed/.104f));
            const P offset=foot.carry*(air*elapsed*fade*std::min(1.f,12.f/std::max(.01f,foot.carry.len())));
            g.at+=offset.flat().rot(-facing);
            g.lift=std::max(0.f,g.lift+offset.y);
            arc*=1-.88f*air*(1-smooth((u-.367f)/.46f));
        }else{
            // Both boots can be off the ground when the command ends.
            // Land the lower one on its own side of the projected stop,
            // leaving a lane for the other boot to pass. The residual
            // distance is the geometric tail of the fixed velocity filter.
            const float coast=tick/std::expm1(movementResponse*tick);
            const V at=(foot.from.at-h.pos-h.groundSpeed*coast).rot(-facing)/size;
            V safe=at;
            safe.x=s*std::max(.052f,s*safe.x);
            const V hip{s*.104f,0};
            if((safe-hip).len2()>sq(.351f))safe=hip+(safe-hip).unit()*.351f;
            const float catchUp=smooth(foot.from.lift/.025f)*smooth(elapsed/.052f);
            g.at+=(safe-at)*(catchUp*(1-smooth(sat((u-.086f)/.828f))));
            g.lift*=1-smooth(elapsed/.069f);
            g.lift+=.029f*smooth(foot.from.lift/.025f)*smooth((safe-at).len()/.119f)*
                    std::sin(pi*sat(elapsed/.061f));
        }
        g.lift+=arc;
        return finish(g);
    }
    if(move==0||(!travelling&&move<.07f&&h.act==Act::Free)){foot.planted=false;return finish(guard);}

    const float t=frac(cycle-.5f*k);
    const float lateral=std::abs(travel.x);
    const float forward=std::max(0.f,travel.z),back=std::max(0.f,-travel.z);
    const float side=sq(lateral);
    const float amount=reach(speed);
    const auto stride=plan(travel,speed,run);
    const float span=stride.span,duty=stride.duty;
    const float swing=sat((t-duty)/(1-duty));
    const float air=std::sin(pi*swing);

    // Zero horizontal ground velocity through load and release. Recover
    // the recorded arc as the foot rises, and sweep back into the next plant.
    const float cross=sat((swing-.023f)/.954f);
    const float recover=smooth(cross)+.81f*sq(cross*(1-cross))*(1-2*cross);
    const float advance=span*(.5f*duty-t+recover);
    V predicted=stride.lane*s+travel*advance-V{0,.014f};
    predicted=mix(predicted,sample,.34f*air*air*amount);
    // Gather under the hips on a side step. The airborne leg stays in its
    // own lane as it passes the supporting knee.
    predicted.x+=s*air*smooth(air/.45f)*side*std::clamp(.146f-s*predicted.x,-.126f,.214f);
    const float knee=travel.x*(.288f+.579f*travel.z-.274f*back)+s*(.153f+.27f*lateral);
    const float yaw=travel.x*(.324f+.477f*travel.z-.243f*back)+s*.134f*lateral;
    const float up=std::max(0.f,air*(1+(forward-back)*(.5f-swing)*1.13f));
    const float high=mix(.077f+.025f*forward,.152f+.175f*forward,run);
    const float lift=amount*(up*high*.74f+air*std::clamp(height,0.f,.44f)*.26f)*(1+.69f*sq(1-air));
    const float land=(.21f*back+.065f*lateral-.125f*forward)*(1-smooth(t/(duty*.47f)));
    const float push=(.072f+.269f*forward-.158f*back)*smooth((t-duty*.57f)/(.43f*duty));
    const float pitch=amount*mix(land+push,(.21f*back+.065f*lateral-.125f*forward),smooth(swing))+
                      air*(.44f*forward*(1-swing)+.18f*back*swing+.31f*tilt);

    Goal result{mix(guard.at,predicted,move),mix(guard.yaw,yaw,move),
                mix(guard.tilt,pitch,move),mix(guard.lift,lift,move),mix(guard.knee,knee,move)};
    // A boot is pinned in chamber coordinates, independent of aim and of the
    // local space of either clip. Release gradually on a redirect or lunge.
    const bool launch=transition==Transition::Launch;
    if(launch&&k==first&&elapsed<.19f){
        // A sprint can outrun the blended walking phase during acceleration.
        // Roll off the starting foot before the leg reaches full extension.
        V ankle=(foot.from.at-h.pos).rot(-facing)/size;
        float stretch=(ankle-V{s*.111f,0}).len();
        float free=smooth((h.groundSpeed.len()-2.86f)/1.07f)*smooth((stretch-.288f)/.169f);
        float peel=free*(1-smooth(swing/.36f))*(1-smooth((elapsed-.123f)/.067f));
        peel*=smooth((touchdown-.078f)/.047f);
        result.lift=std::max(result.lift,.079f*peel);
        result.tilt=mix(result.tilt,.263f,peel);
    }
    const float hold=h.act==Act::Swing?smooth((h.progress()-.306f)/.168f):warp;
    const float grip=lock?hold*(launch?1.f:smooth((move-.22f)/.58f)):0.f;
    if(grip<=0||swing>=.57f)foot.planted=false;
    else if(!foot.planted&&t<duty&&(launch||move>.78f)){
        const bool start=launch&&first==k&&elapsed<.106f;
        foot.ground=start?foot.from.at:h.pos+(result.at*size).rot(facing);
        foot.yaw=start?foot.from.yaw:facing+result.yaw;
        foot.planted=true;
        foot.released=false;
    }
    if(foot.planted){
        // The procedural swing can start while the toe still carries
        // weight, especially as an opening walk becomes a run.
        if(t>=duty&&result.lift>.015f)foot.released=true;
        if(!foot.released){
            const V at=(foot.ground-h.pos).rot(-facing)/size;
            const float error=(at-result.at).len();
            const float w=1-smooth((error-.33f)/.415f);
            foot.offset=(at-result.at)*w;
            foot.twist=wrapAngle(foot.yaw-facing-result.yaw)*w;
        }
        // Carry only the correction into the swing. Continuing to pull at
        // the old world anchor would store motion and then snap the toe free.
        const float pin=grip*(1-smooth((swing-.049f)/.521f));
        result.at+=foot.offset*pin;
        result.yaw+=foot.twist*pin;
    }
    if(launch&&k!=first&&elapsed<.109f)result=transfer(result,elapsed/.109f,.063f);
    return finish(result);
}

// Keep the incoming boot in chamber space while the lunge travels beneath
// the pelvis. The opposite foot steps through to catch the second half.
// The simulation is authoritative, including changes in speed at the rim.
Goal Mixer::drive(const Hero& h,int k,Goal stride,float rotation,float size,V hip){
    auto& foot=feet[k];
    const bool spin=h.combo==3;
    const bool support=k==brace;
    const float p=sat((h.time+tick)/h.duration);
    const float s=k?-1.f:1.f;
    auto blend=[](Goal a,Goal b,float t){
        return Goal{mix(a.at,b.at,t),a.yaw+wrapAngle(b.yaw-a.yaw)*t,
                    mix(a.tilt,b.tilt,t),mix(a.lift,b.lift,t),a.knee+wrapAngle(b.knee-a.knee)*t};
    };
    const float local=facing+rotation;
    Goal from=foot.entry;
    from.at=(from.at-h.pos).rot(-local)/size;
    from.yaw=wrapAngle(from.yaw-local);
    from.knee=wrapAngle(from.knee-local);
    // Acquire the pin just before touchdown. At high speed a single
    // physics tick at the end of a landing can cover several centimetres.
    auto hold=[&](Goal& g,bool contact){
        if(!foot.caught&&contact){
            foot.contact=h.pos+(g.at*size).rot(local);
            foot.contactYaw=local+g.yaw;
            foot.caught=true;
        }
        if(foot.caught){
            g.at=(foot.contact-h.pos).rot(-local)/size;
            g.yaw=wrapAngle(foot.contactYaw-local);
        }
    };
    const Goal rest=ready(k);
    const float quick=smooth((.256f-h.duration)/.106f)*move;
    const float cross=support?earlyRelease:0.f;
    const float liftOff=support?(spin?.063f:mix(.341f-.045f*move,.095f,cross)):0.f;
    const float touchdown=spin?(support?.812f:.673f):(support?mix(.723f,.54f,cross):.356f+.088f*quick);
    const float t=sat((p-liftOff)/(touchdown-liftOff));
    const float airborne=std::sin(pi*t);
    Goal goal=rest;
    if(spin){
        // Fold the trailing leg under the body. Rotating a running stride
        // at full extension would describe a wide circle on the floor.
        const float gather=smooth(p/.194f)*(1-smooth((p-.39f)/.297f));
        goal.at=V{.123f*s,k?.071f:-.084f};
        goal.tilt=(k?.324f:.619f)*gather;
        goal.knee=mix(rest.knee,s*.22f,gather);
        const float lifted=smooth((from.lift-.005f)/.038f);
        const float u=std::max(0.f,p-(support?.056f:.012f)*(1-lifted));
        const float tuck=sat(u/.241f);
        const V gathered=mix(foot.entryLocal,goal.at,tuck*(1.39f-.39f*tuck));
        goal=blend(from,goal,smooth(t/.337f));
        goal.at=mix(from.at,gathered,mix(smooth(u/.168f),.6f+.4f*sat(u/.176f),lifted));
        goal.lift+=airborne*(support?.159f:.108f);
    }else{
        // A running catch leads the centre of mass slightly. The contact
        // stays fixed until its release into the locomotion cycle.
        // Keep a foot in flight moving with the actor. A loaded one
        // belongs to the floor, even while the root is accelerating.
        const float carry=smooth((from.lift-.022f)/(support?.089f:.077f));
        from.at=mix(from.at,foot.entryLocal,carry*(support?.81f:.904f));
        if(support)from.at+=landingShift.rot(-local)*(1-sq(1-sat(p/.168f)));
        const V motion=h.groundSpeed.rot(-local)*(h.duration/size);
        const float runIn=smooth(speed/4.5f);
        goal.at=mix(rest.at,V{s*.171f,-s*.079f},runIn);
        goal.at+=motion*(support?.066f:.176f);
        if(!support){
            goal.at.z+=.049f*runIn;
            hold(goal,t>=.891f);
        }
        const V delta=from.at-hip;
        const float reach=delta.len();
        const float free=smooth((reach-.343f+.033f*runIn)/(.146f-.026f*runIn));
        // Release from the ball of the foot before a fast strike runs
        // out of leg. Limit the length in the air as well, so straightening
        // the knee cannot whip a trailing boot back towards the old pin.
        const float loose=smooth((from.lift-.007f)/.073f)*(1-smooth(p/.438f));
        const float allowed=.367f+.274f*loose;
        if(reach>allowed){
            const float d=reach-allowed;
            from.at=hip+delta*((allowed+.095f*d/(d+.095f))/reach);
        }
        from.lift*=1-smooth(p/(support?.401f:.451f));
        from.lift+=free*.041f*(1-loose);
        from.tilt*=1-smooth(p/(support?.249f:.469f));
        goal=blend(from,goal,mix(smooth(t),t,move*.39f*(1-smooth((t-.615f)/.381f))));
        goal.lift+=airborne*(support?.089f:.074f)*(1-.48f*smooth(from.lift/.107f));
        goal.tilt+=airborne*(k?-.18f:.34f);
    }
    // Let the next running contact overtake the landing, but never drag
    // an unweighted foot across the ground to meet the gait underneath.
    const float start=spin?.443f:support?.308f:.655f;
    const float end=spin?.775f:support?.694f:.991f;
    const float resume=smooth((p-start)/(end-start));
    const float gap=smooth((goal.at-stride.at).len()/.167f);
    const float contact=1-smooth((stride.lift-.002f)/.031f);
    goal=blend(goal,stride,resume);
    goal.lift+=.056f*gap*4*resume*(1-resume)*contact;
    if(!spin&&!support&&move>0){
        // The catch foot peels up just before the run path draws it
        // forward. Height must lead horizontal travel through the blend.
        const float peel=sat((p-.601f)/.393f);
        goal.lift=std::max(goal.lift,.198f*move*gap*peel*(1-peel));
    }
    if(spin){
        goal.lift=std::max(goal.lift,.048f*smooth(p/.19f)*(1-smooth((p-.615f)/.072f)));
        // Land one beat before recovering to a run. At that point the
        // independent pelvis turn is complete, even on a shortened combo.
        if(!support&&p>.424f){
            Goal catchStep=rest;
            const float active=smooth(speed/4.7f);
            catchStep.at=mix(rest.at,V{s*.183f,-s*.104f},active);
            catchStep.at+=h.groundSpeed.rot(-local)*(h.duration*.135f/size);
            // Use one pin for a catch and the following step when their
            // contacts overlap. This avoids a tiny second step in place.
            if(foot.planted&&!foot.released){
                const float match=1-smooth(((stride.at-catchStep.at).len()-.123f)/.133f);
                catchStep.at=mix(catchStep.at,stride.at,match);
                catchStep.yaw+=wrapAngle(stride.yaw-catchStep.yaw)*match;
            }
            hold(catchStep,p>=.631f);
            const float land=smooth((p-.424f)/.22f);
            const float release=smooth((p-.821f)/.178f);
            const float step=smooth((goal.at-catchStep.at).len()/.114f);
            const float height=goal.lift;
            goal=blend(goal,catchStep,land*(1-release));
            const float kick=sat((p-.784f)/.216f);
            goal.lift=height*(1-smooth((p-.576f)/.105f)*(1-release))+.196f*step*kick*(1-kick);
        }
    }
    foot.last=foot.local=goal;
    foot.last.at=h.pos+(goal.at*size).rot(local);
    foot.last.yaw+=local;
    foot.last.knee+=local;
    return goal;
}
}
