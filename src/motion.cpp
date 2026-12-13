#include "motion.hpp"

namespace vow::motion {
ArmKey ArmKey::operator+(ArmKey b)const{
    return {azimuth+b.azimuth,bank+b.bank,lift+b.lift,bend+b.bend,
            twist+b.twist,tilt+b.tilt,cant+b.cant};
}
ArmKey ArmKey::operator-(ArmKey b)const{return *this+b*(-1);}
ArmKey ArmKey::operator*(float s)const{
    return {azimuth*s,bank*s,lift*s,bend*s,twist*s,tilt*s,cant*s};
}
Stance Stance::operator+(const Stance& b)const{return {turn+b.turn,right+b.right,left+b.left};}
Stance Stance::operator-(const Stance& b)const{return *this+b*(-1);}
Stance Stance::operator*(float s)const{return {turn*s,right*s,left*s};}

namespace {
constexpr float rad=pi/180.f;
constexpr ArmKey freeHand={13,33,-7,84,-10,0,1};
constexpr ArmKey brace={23,34,-23,76,-14,-4,2};
constexpr ArmKey counter={37,42,-39,78,-18,6,-3};
constexpr ArmKey reach={36,40,65,36,49,-6,-2};
constexpr ArmKey carry={-9,19,-6,29,14,13,-4};
constexpr ArmKey low={7,19,-8,21,3,7,-2};
constexpr Stance sword={9,{-29,36,6,49,14,-16,-2},freeHand};
// The Talons are a matched pair. The raised hand frames the visor while
// the second sits across the cuirass. Preserve that stagger on the return.
constexpr ArmKey high={3,15,48,102,35,7,2};
constexpr ArmKey lowGuard={-24,69,-3,100,-11,-8,12};
constexpr ArmKey trail={31,35,4,91,29,1,-2};
constexpr Stance talons={12,high,lowGuard};
constexpr Stance crossed={7,{-33,23,68,52,61,0,-13},{-70,59,10,53,-3,0,13}};
constexpr Stance staff={22,{-33,27,-16,67,36,-19,-7},{4,21,18,75,-76,-9,-2}};
constexpr Stance drawStaff={39,{-35,39,-53,90,33,-21,-6},{4,-1,4,83,-64,-4,-3}};
// Leave space for the animated collarbones to roll during a moving lunge.
// The two-handed solve can then keep the wrists close to their keyed angles.
constexpr Stance thrust={69,{-63,36,25,32,27,17,7},{10,25,32,36,-84,0,-7}};
constexpr Stance lowThrust={65,{-68,37,13,38,9,16,9},{4,22,40,26,-76,-2,-7}};
constexpr Stance staffWheel={0,{-23,32,-33,97,57,-3,-4},{-5,14,17,54,-84,-10,-4}};

// Through each impact the incoming and outgoing segments share a tangent.
// The hand stays in the follow-through for the opening of a chained strike.
struct Key {float at;Stance pose;};
template<size_t N> Stance curve(float time,const Key (&keys)[N]){
    for(size_t i=1;i<N;i++){
        auto& a=keys[i-1];auto& b=keys[i];
        if(time>b.at)continue;
        float dt=b.at-a.at,u=sat((time-a.at)/dt);
        Stance before{},after{};
        if(i>1)before=(b.pose-keys[i-2].pose)*(dt/(b.at-keys[i-2].at));
        if(i+1<N)after=(keys[i+1].pose-a.pose)*(dt/(keys[i+1].at-a.at));
        return mix(a.pose,b.pose,smooth(u))+before*(u*sq(1-u))-after*(sq(u)*(1-u));
    }
    return keys[N-1].pose;
}
Stance twinCut(int combo,float p,Stance ready){
    // Offset the arcs vertically. Each blade stays anchored in its own glove
    // through the catches, the hand-off of momentum and the double orbit.
    constexpr ArmKey draw={35,19,68,101,28,4,1};
    constexpr ArmKey highSlice={47,25,75,94,-23,2,7};
    constexpr ArmKey lowSlice={39,28,65,89,-22,5,8};
    constexpr ArmKey across={32,18,53,92,-42,-14,9};
    constexpr ArmKey wheel={56,47,48,78,36,-16,-8};
    constexpr Stance inside={-24,lowGuard,high};
    constexpr Stance outside={19,high,lowGuard};
    if(combo==1){
        const Key keys[]={{0,ready},{.128f,{14,draw,lowGuard}},{.273f,{-39,highSlice,trail}},
            {.446f,{-77,across,trail}},{.685f,{-56,high,lowGuard}},{1,inside}};
        return curve(p,keys);
    }
    if(combo==2){
        const Key keys[]={{0,inside},{.128f,{-14,lowGuard,draw}},{.269f,{36,trail,lowSlice}},
            {.446f,{77,trail,across}},{.685f,{56,lowGuard,high}},{1,outside}};
        return curve(p,keys);
    }
    Stance folded=crossed;folded.turn-=360;
    const Key keys[]={{0,outside},{.107f,{55,wheel,wheel}},{.29f,{-93,wheel,wheel}},
        {.548f,{-289,wheel,wheel}},{.77f,folded},{1,folded}};
    return curve(p,keys);
}
Stance stroke(Arm arm,int combo,float p,Stance ready){
    if(arm==Arm::Talons)return twinCut(combo,p,ready);
    if(arm==Arm::Meridian&&combo!=3){
        Stance end=combo==1?thrust:lowThrust;
        Stance coast=mix(staff,drawStaff,.52f);
        const Key keys[]={{0,combo==1?ready:coast},{.129f,drawStaff},{.36f,end},
                          {.54f,mix(end,staff,.17f)},{.81f,staff},{1,coast}};
        return curve(p,keys);
    }
    const ArmKey draw={32,24,22,60,8,14,0};
    const ArmKey center={34,21,51,21,47,19,3};
    const ArmKey across={6,21,37,21,57,20,2};
    const ArmKey tucked={8,27,19,57,41,12,-2};
    const ArmKey returnCut={31,32,49,24,42,21,6};
    const ArmKey wide={41,29,25,53,4,15,0};
    const Stance inside{-34,tucked,brace};
    const Stance outside{21,wide,freeHand};
    if(combo==1){
        const Key keys[]={{0,ready},{.151f,{31,draw,freeHand}},
            {.277f,{-27,center,brace}},{.466f,{-69,across,counter}},
            {.717f,{-53,tucked,brace}},{1,inside}};
        return curve(p,keys);
    }
    if(combo==2){
        const Key keys[]={{0,inside},{.111f,{-57,across,counter}},
            {.269f,{-24,returnCut,brace}},{.482f,{35,wide,freeHand}},
            {.742f,{31,draw,freeHand}},{1,outside}};
        return curve(p,keys);
    }
    // Unwrap the torso rotation through a full revolution. In particular,
    // crossing +/-180 degrees never reverses the arms or the blade.
    const ArmKey wheel={62,42,42,21,21,22,3};
    const Stance out=arm==Arm::Meridian?staff:outside;
    Stance sweep=arm==Arm::Meridian?staffWheel:Stance{0,wheel,brace};
    Stance start=sweep,pass=sweep,follow=sweep,stop=ready;
    if(arm==Arm::Meridian){
        start.turn=-63;pass.turn=-289;follow.turn=-372;stop.turn-=360;
    }else{
        start.turn=67;pass.turn=-62;follow.turn=-288;stop.turn-=360;
    }
    const Key keys[]={{0,out},{.109f,start},{.291f,pass},{.576f,follow},{.846f,stop},{1,stop}};
    return curve(p,keys);
}
}

Pose sample(const Hero& h,Arm weapon,float moving,float run,float cycle,float breath,float loss){
    const bool spear=weapon==Arm::Meridian,paired=weapon==Arm::Talons;
    Stance guard=spear?staff:paired?talons:sword;
    const float step=std::sin(cycle*tau);
    Stance jog;
    if(spear)jog={27,{-43,26,-23,64,33,-21,-10},{6,27,6,83,-81,-10,-2}};
    else if(paired)jog={13,trail,{-3,64,-2,96,-14,-20,12}};
    else jog={12,carry,{-2,27,15,69,2,-5,2}};
    jog.turn+=step*7;
    jog.right.lift-=step*(spear?3:paired?11:6);
    jog.left.lift+=step*(spear?3:paired?11:18);
    jog.left.bend+=step*(spear?0:6);
    Stance result=mix(guard,jog,moving*(.59f+.41f*run));
    result.right.lift+=breath*.97f;
    result.left.lift+=breath*.84f;
    result.turn+=breath*.82f;
    const float p=h.progress();
    float open=paired||spear?0.f:.63f,support=spear?1.f:0.f;
    if(h.act==Act::Swing){
        result=stroke(weapon,h.combo,p,h.combo==1?result:guard);
        open*=1-.48f*std::sin(pi*p);
    }else if(h.act==Act::Free&&h.comboTime>0&&h.combo>0&&(h.combo<3||paired)){
        auto last=h.combo==3?crossed:stroke(weapon,h.combo,1,guard);
        result=mix(result,last,1-smooth((.53f-h.comboTime)/.226f));
    }else if(h.act==Act::Dash){
        float weight=smooth(p/.245f)*(1-smooth((p-.61f)/.39f));
        Stance leap=spear?drawStaff:paired?Stance{28,{41,42,3,84,25,-4,-1},{-19,85,-6,88,-22,-11,14}}:
                    Stance{29,{-5,38,-28,43,33,-7,1},{16,35,54,38,-22,6,-1}};
        result=mix(result,leap,weight);
        if(!paired&&!spear)open=mix(open,.91f,weight);
    }else if(h.act==Act::Cast){
        float weight=smooth(p/.28f)*(1-smooth((p-.408f)/.592f));
        ArmKey braceSpell={5,54,-40,91,-36,15,3};
        Stance salute=paired?Stance{49,trail,{49,24,52,80,-13,-22,14}}:
                       spear?thrust:Stance{46,braceSpell,reach};
        result=mix(result,salute,weight);
        if(!paired&&!spear)open=mix(open,1.f,weight);
    }
    if(loss>0){
        Stance fallen=spear?staff:paired?Stance{3,trail,trail}:Stance{-9,carry,low};
        if(h.combo==3&&h.act==Act::Swing&&p>.36f)fallen.turn-=360;
        result=mix(result,fallen,loss);
    }
    return {result,support,open};
}

float Facing::advance(const Hero& h,float dt,bool reset){
    // The logical aim is immediate. Turn the mesh over several frames when the
    // cursor crosses the hero, and look back towards the aim as a dash lands.
    const float target=h.facing.angle();
    if(reset){angle=target;return angle;}
    if(dt<=0)return angle;
    const bool landing=h.act==Act::Dash&&h.progress()>.68f&&h.seek.len2()>.5f;
    float delta=wrapAngle((landing?h.seek.angle():target)-angle);
    float limit=dt*(h.act==Act::Free?22.f:36.f);
    if(h.act==Act::Cast||h.act==Act::Swing){
        // Even a sped-up first cut must face its target by the contact frame.
        float deadline=h.act==Act::Cast?.063f:h.duration*.193f;
        limit=std::max(limit,std::abs(delta)*dt/std::max(dt,deadline-h.time+dt));
    }
    angle=wrapAngle(angle+std::clamp(delta,-limit,limit));
    return angle;
}

Pose Playback::advance(const Hero& h,Arm weapon,float moving,float run,float cycle,float breath,
                       float loss,float dt,bool reset){
    // Keep a cancelled stroke's pose, not its animation clock. Fade only the
    // angular difference from the start of the new action. Its contact point
    // still arrives on the simulation tick even with an attack-speed gift.
    if(reset||arm!=weapon){
        interval=0;
    }else if(act!=h.act||(act==Act::Swing&&combo!=h.combo)){
        Hero first=h;first.time=0;
        const auto start=sample(first,weapon,moving,run,cycle,breath,loss);
        offset.stance=value.stance-start.stance;
        offset.stance.turn=wrapAngle(offset.stance.turn*rad)/rad;
        offset.open=value.open-start.open;
        elapsed=h.act==Act::Free?0.f:h.time;
        interval=h.act==Act::Free?.093f:h.act==Act::Swing?h.duration*.154f:
                 h.act==Act::Dash?.045f:.062f;
    }else if(elapsed<interval)elapsed+=dt;
    arm=weapon;act=h.act;combo=h.combo;
    value=sample(h,weapon,moving,run,cycle,breath,loss);
    if(elapsed<interval){
        const float amount=1-smooth(elapsed/interval);
        value.stance=value.stance+offset.stance*amount;
        value.open=sat(value.open+offset.open*amount);
    }
    return value;
}

Chain build(ArmKey key,int side,float heading,P shoulder,float humerus,float radius,Arm weapon){
    const float s=side?-1.f:1.f;
    const Frame plane=yaw(heading+s*rad*key.azimuth)*roll(s*rad*key.bank);
    const Frame upper=plane*pitch(pi-rad*key.lift);
    const Frame lower=upper*pitch(-rad*std::clamp(key.bend,14.f,130.f));
    const float twist=rad*s*std::clamp(key.twist,-85.f,85.f);
    Chain c;
    c.upper=move(shoulder)*upper;
    // Rotate the forearm with the palm. A small remainder at the glove
    // preserves volume at the elbow of this rig, which has no twist joint.
    c.forearm=move(c.upper(Y*humerus))*lower*yaw(.83f*twist);
    c.hand=move(c.forearm(Y*radius))*lower*yaw(twist)
          *pitch(rad*std::clamp(key.tilt,-22.f,24.f))*roll(s*rad*std::clamp(key.cant,-14.f,14.f));
    // Each line was fitted through the finger curl in wrist-local space.
    // Both gloves use -Z for the index finger. Fit once in palm space and
    // keep the entire prop rigidly attached throughout the animation.
    c.socket=move({-.021f*s,side?.092f:.074f,-.008f})*forward({.19f*s,.47f,-.862f},X);
    if(weapon==Arm::Talons){
        // Reverse both together, then mirror the curve of the two rose blades.
        // This is a fixed local transform for the entire animation set.
        c.socket=c.socket*pitch(pi)*roll((side?-52.f:132.f)*rad);
    }
    return c;
}

namespace {
Frame redirect(const Frame& f,P from,P to){
    // Minimum rotation between two unit directions, without discarding roll.
    const P axis=cross(from,to);
    const float k=1+dot(from,to);
    if(k<.0001f)return f;
    auto apply=[&](P v){return v+cross(axis,v)+cross(axis,cross(axis,v))/k;};
    return {f.o,apply(f.x),apply(f.y),apply(f.z)};
}
void seat(Chain& c,P axis,float strength){
    auto grip=c.grip();
    P target=mix(grip.z,axis,strength).unit();
    c.hand=redirect(c.hand,grip.z,target);
    // The backswing moves the collarbones as well. Fit the elbow again to
    // account for this motion while keeping the palm centered on the shaft.
    const P shoulder=c.upper.o;
    const P wrist=grip.o-c.hand.vec(c.socket.o);
    const float a=(c.forearm.o-shoulder).len(),b=(c.hand.o-c.forearm.o).len();
    const P along=(wrist-shoulder).unit();
    float d=std::clamp((wrist-shoulder).len(),.14f,a+b-.0004f);
    P pole=(c.upper.y-along*dot(c.upper.y,along)).unit();
    float mid=(a*a-b*b+d*d)/(2*d);
    P elbow=shoulder+along*mid+pole*std::sqrt(std::max(0.f,a*a-mid*mid));
    c.hand.o=shoulder+along*d;
    c.upper=redirect(c.upper,c.upper.y,(elbow-shoulder).unit());
    c.forearm=redirect(c.forearm,c.forearm.y,(c.hand.o-elbow).unit());
    c.forearm.o=elbow;
}
}
void connect(Chain& main,Chain& guide,float strength){
    if(strength<=0)return;
    P axis=(guide.grip().o-main.grip().o).unit();
    seat(main,axis,strength);
    seat(guide,axis,strength);
}
}
