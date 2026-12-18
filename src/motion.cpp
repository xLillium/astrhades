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
constexpr ArmKey high={9,8,50,99,41,15,7};
constexpr ArmKey lowGuard={3,25,30,72,40,-18,-12};
constexpr ArmKey trail={31,35,4,91,32,8,1};
constexpr Stance talons={11,high,lowGuard};
constexpr Stance crossed={9,{-41,17,66,57,84,14,-4},{-27,14,21,65,75,-2,-12}};
constexpr Stance talonRun={17,{11,33,-14,106,19,-7,0},{14,40,19,93,23,0,-4}};
constexpr Stance talonDash={24,{14,46,-20,99,14,-19,1},{17,31,9,92,31,-8,-8}};
constexpr Stance talonCast={38,{-8,48,-40,121,25,-19,-6},{26,4,43,77,43,-10,-13}};
constexpr Stance staff={22,{-33,27,-16,67,36,-19,-7},{4,21,18,75,-76,-9,-2}};
constexpr Stance drawStaff={39,{-35,39,-53,90,33,-21,-6},{4,-1,4,83,-64,-4,-3}};
// Leave space for the animated collarbones to roll during a moving lunge.
// The two-handed solve can then keep the wrists close to their keyed angles.
constexpr Stance thrust={69,{-63,36,25,32,27,17,7},{10,25,32,36,-84,0,-7}};
constexpr Stance lowThrust={65,{-68,37,13,38,9,16,9},{4,22,40,26,-76,-2,-7}};
constexpr Stance staffWheel={0,{-23,32,-33,97,57,-3,-4},{-5,14,17,54,-84,-10,-4}};

// At a cross the hands change sides before the high one drops. Bias the
// horizontal and vertical parts of that transition separately so the gloves
// have room even when a dash or a cast interrupts the recovery.
Stance unfold(Stance from,Stance to,float weight){
    Stance out=mix(from,to,weight);
    const float crossedAmount=smooth((-from.right.azimuth-3)/31)*smooth((-from.left.azimuth-2)/18);
    const float arc=weight*(1-weight)*crossedAmount;
    auto clear=[&](ArmKey& k,ArmKey a,ArmKey b){
        k.azimuth+=arc*(b.azimuth-a.azimuth+28);
        k.lift-=arc*(b.lift-a.lift)*.85f;
        k.bend-=arc*(b.bend-a.bend)*.6f;
    };
    clear(out.right,from.right,to.right);
    clear(out.left,from.left,to.left);
    return out;
}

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
    // The opening motion falls diagonally. Its answer climbs into the turn.
    // The free hand gathers the next gesture while the leading one settles.
    constexpr ArmKey draw={52,28,76,94,14,10,9};
    constexpr ArmKey highSlice={69,46,80,98,-33,-2,11};
    constexpr ArmKey lowSlice={46,40,47,105,-24,-8,11};
    constexpr ArmKey follow={36,36,39,109,-33,-17,12};
    constexpr ArmKey rise={47,30,70,89,-34,-13,11};
    constexpr Stance inside={-11,lowGuard,high};
    constexpr Stance outside={13,high,lowGuard};
    if(combo==1){
        const Key keys[]={{0,ready},{.128f,{16,draw,lowGuard}},{.281f,{-44,highSlice,trail}},
            {.474f,{-78,follow,trail}},{.718f,{-48,high,lowGuard}},{1,inside}};
        return curve(p,keys);
    }
    if(combo==2){
        const Key keys[]={{0,inside},{.128f,{-14,lowGuard,draw}},{.268f,{42,trail,lowSlice}},
            {.465f,{76,trail,rise}},{.724f,{48,lowGuard,high}},{1,outside}};
        return curve(p,keys);
    }
    // A widening spiral, one high arc and a lower, delayed echo. Keep the
    // hands on separate paths as the shoulders decelerate into the cross.
    constexpr ArmKey open={52,51,51,81,39,-6,-5};
    constexpr ArmKey crest={60,60,55,78,43,-5,-5};
    constexpr ArmKey echo={49,34,41,85,33,-12,-6};
    constexpr ArmKey close={16,15,68,85,55,8,2};
    Stance folded=crossed;folded.turn-=360;
    const Key keys[]={{0,outside},{.105f,{45,open,trail}},{.27f,{-82,crest,echo}},
        {.519f,{-273,open,echo}},{.646f,{-321,close,trail}},
        {.825f,{-354,crossed.right,crossed.left}},{1,folded}};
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

Pose sample(const Hero& h,Arm weapon,float moving,float run,float cycle,float breath,float loss,V direction){
    const bool spear=weapon==Arm::Meridian,paired=weapon==Arm::Talons;
    Stance guard=spear?staff:paired?talons:sword;
    // The opposite shoulder follows the stepping foot. A retreat keeps
    // the arms close to guard, with a shorter diagonal counter-swing.
    const float beat=cycle*tau;
    const float lead=smooth((direction.z+.85f)/1.85f);
    const float stride=std::cos(beat+.31f)*direction.z;
    const float cross=.56f*std::sin(beat-.09f)*direction.x;
    const float step=(stride+cross)*(.54f+.46f*lead);
    const float weight=std::cos(beat*2-.42f);
    Stance jog;
    if(spear)jog={27,{-43,26,-23,64,33,-21,-10},{6,27,6,83,-81,-10,-2}};
    else if(paired)jog=talonRun;
    else jog={12,carry,{-2,27,15,69,2,-5,2}};
    jog=mix(guard,jog,.16f+.84f*lead);
    jog.turn+=step*(paired?4:7)-direction.x*(spear?3:6);
    jog.right.bank+=std::max(0.f,direction.x)*5;
    jog.left.bank-=std::min(0.f,direction.x)*7;
    jog.right.bend+=weight*(spear?1.f:2.f);
    jog.left.bend+=weight*(spear?1.f:2.f);
    jog.right.lift-=step*(spear?3:paired?9:6);
    jog.left.lift+=step*(spear?3:paired?7:18);
    if(paired){
        jog.right.bend+=step*7;
        jog.left.bend-=step*10;
    }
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
        const float u=smooth((Hero::comboWindow-h.comboTime)/returnTime);
        result=h.combo==3?unfold(last,result,u):mix(last,result,u);
    }else if(h.act==Act::Dash){
        float weight=smooth(p/.245f)*(1-smooth((p-.61f)/.39f));
        Stance leap=spear?drawStaff:paired?talonDash:
                    Stance{29,{-5,38,-28,43,33,-7,1},{16,35,54,38,-22,6,-1}};
        const V travel=h.dashDir.rot(-h.seek.angle()).unit({0,1});
        const float back=smooth(-travel.z);
        const float side=std::abs(travel.x);
        // Keep a compact guard on a retreat. On a side skip open the
        // leading shoulder, with the opposite arm balancing the landing.
        leap=mix(leap,guard,.85f*back+.28f*side*side);
        leap.turn+=travel.x*(spear?8.f:15.f);
        if(!spear){
            leap.right.bank+=9*std::max(0.f,travel.x)+4*back;
            leap.left.bank+=11*std::max(0.f,-travel.x)+3*back;
            leap.right.lift-=6*back;
            leap.left.lift+=8*back;
        }
        result=mix(result,leap,weight);
        if(!paired&&!spear)open=mix(open,.91f,weight);
    }else if(h.act==Act::Cast){
        float weight=smooth(p/.28f)*(1-smooth((p-.408f)/.592f));
        ArmKey braceSpell={5,54,-40,91,-36,15,3};
        Stance salute=paired?talonCast:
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

// A short load, then a smaller recovery past neutral. The helmet trails
// the upper back. Both are sampled on the hit clock, including hit-stop.
Reaction react(const Hero& h,float heading){
    if(h.hit<=0)return {};
    const float t=Hero::impactTime-h.hit;
    auto impulse=[](float u){
        const float load=smooth(u/.057f)*(1-smooth((u-.057f)/.114f));
        const float settle=smooth((u-.113f)/.076f)*(1-smooth((u-.189f)/.116f));
        return load-.186f*settle;
    };
    float amount=h.act==Act::Dash?1-smooth(h.progress()/.32f):h.act==Act::Free?1.f:.61f;
    const V push=h.impact.rot(-heading)*amount;
    return {push*impulse(t),push*impulse(t-.026f),
            push.len()*smooth(t/.091f)*(1-smooth((t-.091f)/.191f))};
}

float Facing::advance(const Hero& h,float dt,bool reset){
    // A dodge moves along dashDir while the upper body tracks the aim.
    // Avoid two half-turns in one dodge when backing away from the cursor.
    const bool dodge=h.act==Act::Dash&&h.seek.len2()>.5f;
    const float target=(dodge?h.seek:h.facing).angle();
    if(reset){angle=target;return angle;}
    if(dt<=0)return angle;
    float delta=wrapAngle(target-angle);
    float limit=dt*(h.act==Act::Free||dodge?22.f:36.f);
    if(h.act==Act::Cast||h.act==Act::Swing){
        // Even a sped-up first cut must face its target by the contact frame.
        float deadline=h.act==Act::Cast?.063f:h.duration*.193f;
        limit=std::max(limit,std::abs(delta)*dt/std::max(dt,deadline-h.time+dt));
    }
    angle=wrapAngle(angle+std::clamp(delta,-limit,limit));
    return angle;
}

Pose Playback::advance(const Hero& h,Arm weapon,float moving,float run,float cycle,float breath,
                       float loss,float dt,bool reset,V direction){
    // Keep a cancelled stroke's pose, not its animation clock. Fade only the
    // angular difference from the start of the new action. Its contact point
    // still arrives on the simulation tick even with an attack-speed gift.
    if(reset||arm!=weapon){
        skipReturn=false;
        interval=0;
    }else if(act!=h.act||(act==Act::Swing&&combo!=h.combo)){
        // A cancelled combo can stay chainable after a dash. Its old
        // animation must not reappear when that dash ends.
        skipReturn=weapon==Arm::Talons&&h.act==Act::Free&&(act==Act::Dash||act==Act::Cast);
        Hero first=h;first.time=0;
        if(skipReturn)first.comboTime=0;
        const auto start=sample(first,weapon,moving,run,cycle,breath,loss,direction);
        offset.stance=value.stance-start.stance;
        offset.stance.turn=wrapAngle(offset.stance.turn*rad)/rad;
        previous=value.stance;
        offset.open=value.open-start.open;
        elapsed=h.act==Act::Free?0.f:h.time;
        interval=h.act==Act::Free?.093f:h.act==Act::Swing?h.duration*.154f:
                 h.act==Act::Dash?.045f:.062f;
    }else if(elapsed<interval)elapsed+=dt;
    arm=weapon;act=h.act;combo=h.combo;
    Hero current=h;
    if(skipReturn)current.comboTime=0;
    value=sample(current,weapon,moving,run,cycle,breath,loss,direction);
    targetTurn=value.stance.turn;
    if(elapsed<interval){
        const float amount=1-smooth(elapsed/interval);
        if(weapon==Arm::Talons&&h.act!=Act::Free){
            const auto pose=unfold(previous,value.stance,1-amount);
            value.stance.right=pose.right;
            value.stance.left=pose.left;
            value.stance.turn+=offset.stance.turn*amount;
        }else value.stance=value.stance+offset.stance*amount;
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
        // The rose profile curves towards local -X. Mirror the mounts in
        // palm space. Forearm motion carries the edge through the whole cut.
        c.socket=c.socket*pitch(pi)*roll(-s*150.f*rad)*yaw(-8.f*rad);
        c.socket.o=side?P{.0315f,.0947f,-.0081f}:P{-.0317f,.0763f,-.0066f};
    }else{
        // Seat the broad face of the guard along the knuckles. Rolling about
        // the grip leaves the tip, reach and two-handed shaft solve unchanged.
        c.socket=c.socket*roll((weapon==Arm::Meridian?-74.f:-57.f)*rad);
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
    const float radius=std::sqrt(std::max(0.f,a*a-mid*mid));
    const P centre=shoulder+along*mid;
    P elbow=centre+pole*radius;
    c.hand.o=shoulder+along*d;
    // Both grip points are fixed. The elbow still has a circular locus
    // around the shoulder-to-wrist axis. Let it follow the glove a little
    // on a hard change of direction instead of taking it all at the wrist.
    const float bend=dot(c.hand.y,(c.hand.o-elbow).unit());
    const P tangent=cross(along,pole);
    const float follow=smooth((.93969f-bend)/.078f);
    if(follow>0){
        const float arc=std::clamp(-dot(c.hand.y,tangent)*1.58f,-.312f,.312f)*follow;
        const P relaxed=centre+(pole*std::cos(arc)+tangent*std::sin(arc))*radius;
        if(dot(c.hand.y,(c.hand.o-relaxed).unit())>bend)elbow=relaxed;
    }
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
