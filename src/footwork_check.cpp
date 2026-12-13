#include "presentation.hpp"

namespace vow {
// Read the posed joints after FK, the contact solve and hand attachment.
// Remove the actor transform so moving the entire body cannot masquerade
// as arm swing or a change of weight.
struct PoseProbe {
    struct FrameSample {
        float hip,shoulders,bank,lean;
        P left,right,head,chest;
    };
    static FrameSample measure(const HeroRig& rig){
        const auto& m=rig.world;
        const P hips=m[rig.thigh[0]].o-m[rig.thigh[1]].o;
        const P base=m[rig.hip].o;
        const P right=m[rig.arm[0].upper].o,left=m[rig.arm[1].upper].o;
        const P shoulder=right-left;
        const P spine=(right+left)*.5f-base;
        return {std::atan2(-hips.z,hips.x),std::atan2(-shoulder.z,shoulder.x),
                std::atan2(shoulder.y,shoulder.flat().len()),std::atan2(spine.z,spine.y),
                m[rig.arm[1].wrist].o-left,m[rig.arm[0].wrist].o-right,
                m[rig.head].o-base,spine};
    }
};

// Cancel at ten different points in the revolution or buffer a cast.
// Sample the posed joints, including the first display frame of the handoff.
static void cancelScan(Presentation& game){
    auto& rig=game.actors.hero;
    std::ofstream out("cancel-scan.csv");
    game.check(out.good(),"write cancellation trace");
    out<<"hz,arm,tempo,direction,cancel,frames,hip,shoulder,look,head,tilt,flex\n";
    for(int hz:{60,120})for(int arm=0;arm<3;arm++)for(int tempo=0;tempo<2;tempo++)
    for(int i:{-1,1,3,6})for(int key=0;key<=10;++key){
        Battle battle;
        battle.practice(Arm(arm));
        if(tempo)battle.grant(Gift::Tempo);
        auto& h=battle.hero;
        const V step=i<0?V{}:dir(i*pi/4);
        h.pos=V{0,1.35f}-step*3.25f;
        const Act exit=key==10?Act::Cast:Act::Dash;
        const float at=key==10?.475f:.022f+.066f*key;
        float hip=0,shoulder=0,gaze=0,head=0,tilt=0,oldLook=0,time=0;
        PoseProbe::FrameSample old{};
        RigMetrics metrics;
        int frames=0;
        bool sent=false;
        for(int tickIndex=0;tickIndex<218;++tickIndex){
            Input in;
            in.aim={0,-1};in.move=step;
            in.attack=tickIndex>=36&&h.serial<3;
            if(!sent&&h.combo==3&&h.act==Act::Swing&&h.progress()>=at){
                if(exit==Act::Dash)in.dash=true;
                else in.special=true;
                sent=true;
            }
            battle.advance(in);battle.events.clear();time+=tick;
            if((tickIndex+1)%(120/hz))continue;
            if(frames&&h.act!=exit)break;
            const auto pose=rig.animate(h,battle.arm,time,0,false);
            rig.measure(metrics);
            const auto now=PoseProbe::measure(rig);
            const float look=pose.head.z.flat().angle();
            auto delta=[](float a,float b){return std::abs(wrapAngle(a-b))*180/pi;};
            if(h.act==exit){
                ++frames;
                hip=std::max(hip,delta(now.hip,old.hip));
                shoulder=std::max(shoulder,delta(now.shoulders,old.shoulders));
                gaze=std::max(gaze,delta(look,oldLook));
            }
            if(tickIndex>30){
                head=std::max(head,(old.head-now.head).len());
                tilt=std::max(tilt,delta(now.lean,old.lean));
            }
            old=now;oldLook=look;
        }
        out<<hz<<','<<arm<<','<<tempo<<','<<i<<','<<key<<','<<frames<<','
           <<hip<<','<<shoulder<<','<<gaze<<','<<head<<','<<tilt<<','
           <<std::acos(std::clamp(metrics.alignment,-1.f,1.f))*180/pi<<'\n';
        game.check(sent&&frames>=hz/8,"spin interrupted on schedule");
        game.check(std::max({hip,shoulder,gaze})*hz<4050,"one continuous turn out of a spin");
        game.check(head*hz<5.6f&&tilt*hz<540,"steady upper body through attack and recovery");
        game.check(metrics.alignment>.8387f&&metrics.soleHeight>=0,"interruption retains contacts");
    }
}

static void postureScan(Presentation& game,std::ofstream& file){
    auto& rig=game.actors.hero;
    file<<"arm,shot,frame,cycle,speed,yaw,hip,shoulder,bank,lean,wrist";
    for(auto part:{"left","right","head","chest","look","prop","second"})
        for(char axis:{'X','Y','Z'})file<<','<<part<<axis;
    file<<"\n";
    for(Arm arm:{Arm::Dawnfire,Arm::Talons,Arm::Meridian})for(int i=-1;i<=19;i++){
        Battle b;
        b.practice(arm);
        auto& h=b.hero;
        const V front={0,-1},d=front.rot(tau*(i%8)/8.f);
        h.pos=-d*(i<8?1.56f:5.5f);
        h.facing=h.seek=front;
        RigMetrics metrics;
        float lo=20,hi=-20,peakHead=0,peakHand=0,peakLean=0;
        P hand{},second{},head{};
        double hips=0,shoulders=0,together=0;
        int samples=0;
        for(int frame=0;frame<(i<0?720:180);frame++){
            Input in;
            in.aim=front;
            if(frame>=24&&frame<122&&i>=0)in.move=d*(i<8?.29f:1.f);
            if(i==16){
                in.move={};in.aim=front.rot(1.63f*smooth((frame-40)/5.f)-2.87f*smooth((frame-91)/12.f));
            }
            if(i==17&&frame>=64)in.move=frame<121?-d:V{};
            if(i==18&&frame>=42&&frame<113)in.attack=true;
            if(i==19)in.dash=frame==50;
            b.advance(in);
            in.dash=false;
            b.advance(in);
            b.events.clear();
            const auto pose=rig.animate(h,arm,frame/60.f,0,false);
            RigMetrics now;
            rig.measure(now);
            metrics.alignment=std::min(metrics.alignment,now.alignment);
            metrics.soleHeight=std::min(metrics.soleHeight,now.soleHeight);
            const auto p=PoseProbe::measure(rig);
            const float degree=180/pi;
            if(frame>0){
                peakHead=std::max(peakHead,(p.head-head).len());
                peakHand=std::max({peakHand,(pose.primary.o-hand).len(),(pose.secondary.o-second).len()});
            }
            hand=pose.primary.o;second=pose.secondary.o;head=p.head;
            if(i<0||(frame>=42&&frame<121)){
                lo=std::min(lo,p.shoulders);
                hi=std::max(hi,p.shoulders);
                peakLean=std::max(peakLean,std::abs(p.lean));
                hips+=p.hip;shoulders+=p.shoulders;together+=p.hip*p.shoulders;
                ++samples;
            }
            file<<int(arm)<<','<<i<<','<<frame<<','<<h.gaitCycle()<<','<<h.groundSpeed.len()<<','
                <<pose.base.z.flat().angle()*degree<<','<<p.hip*degree<<','<<p.shoulders*degree
                <<','<<p.bank*degree<<','<<p.lean*degree<<','<<std::acos(now.alignment)*degree;
            for(P v:{p.left,p.right,p.head,p.chest,pose.head.z,pose.primary.o,pose.secondary.o})
                file<<','<<v.x<<','<<v.y<<','<<v.z;
            file<<'\n';
        }
        game.check(metrics.alignment>std::cos(.576f)&&metrics.soleHeight>=0,"posture limits");
        if(i>=0&&i<16){
            game.check(together*samples<hips*shoulders,"hips and shoulders counter-rotate");
            game.check(hi-lo>.109f&&hi-lo<.64f,"upper-body stride range");
            game.check(peakLean<.208f,"rib cage stays balanced");
        }
        if(i<0)game.check(hi-lo>.06f&&peakHand<.038f,"idle weight transfer");
        if(i<16||i==17)game.check(peakHead<.037f&&peakHand<.10f,"smooth launch, reversal and braking");
    }
}

namespace {
struct Slice {int shot,n;};
Slice current(const Presentation& game){
    const int frame=game.frame-1;
    if(game.dashStudy)return {20+frame/60,frame%60};
    return {(game.comboStudy?28:game.reactions?16:0)+frame/120,frame%120};
}
// Sample the actual skin and attachments at independent display rates. This
// does not advance the live battle or require hundreds of rendered runs.
void audit(Presentation& game,std::ofstream& file,int rate,float speed,int slice){
    auto& rig=game.actors.hero;
    const auto weapon=game.ui.profile().arm;
    const V d=dir(tau*slice/32.f);
    Hero h;
    h.pos={};h.facing=h.seek={0,1};
    h.groundSpeed=h.velocity=d*speed;
    const float dt=1.f/rate;
    const float duration=steps::length(runBlend(speed),d)*steps::reach(speed)/speed;
    Footprint previous[2]{};
    const int frames=int(std::ceil(duration*rate*2));
    float low=1,high=0,hips=0,dy=0,hipAcceleration=0,ankleAcceleration=0;
    float drift=0,peak=0,gap=10,extension=0;
    float flex=pi;
    int ground=0,air=0;
    P previousChange[2]{};
    for(int i=0;i<frames;i++){
        h.walk=tau*(dt*i/duration+.0482f);
        h.pos=d*((dt*i-duration)*speed);
        const auto pose=rig.animate(h,weapon,i*dt,0,false);
        Footprint boot[2];
        for(int k=0;k<2;k++){
            auto& p=boot[k];
            p=rig.footprint(pose.base,k);
            const auto& b=previous[k];
            low=std::min(low,p.clearance);
            high=std::max(high,p.clearance);
            flex=std::min(flex,std::acos(std::clamp(dot((p.hip-p.knee).unit(),(p.knee-p.ankle).unit()),-1.f,1.f)));
            if(i&&b.clearance<.015f&&p.clearance<.015f){
                const bool rear=b.heel.y+p.heel.y<b.ball.y+p.ball.y;
                float shift=(rear?p.heel-b.heel:p.ball-b.ball).flat().len();
                drift+=shift;
                peak=std::max(peak,shift);
                ground++;
            }
            const P delta=p.ankle-b.ankle;
            if(i>1)ankleAcceleration=std::max(ankleAcceleration,(delta-previousChange[k]).len()*rate*rate);
            previousChange[k]=delta;
            previous[k]=p;
        }
        const float y=.5f*(boot[0].hip.y+boot[1].hip.y);
        if(i>1)hipAcceleration=std::max(hipAcceleration,std::abs((y-hips)-dy)*rate*rate);
        dy=y-hips;
        hips=y;
        for(auto r:{boot[0].heel,boot[0].ball})for(auto l:{boot[1].heel,boot[1].ball})
            gap=std::min(gap,(r-l).len());
        extension=std::max(extension,(boot[0].ankle-boot[1].ankle).len());
        if(std::min(boot[0].clearance,boot[1].clearance)>.015f)air++;
    }
    // Distance limits scale with elapsed time, not the number of frames.
    // Include both ends of a rolling step rather than testing only flat soles.
    game.check(low>=0&&high<.49f&&flex>.25f,"gait range");
    game.check(gap>.17f&&extension<1.53f,"boot spacing");
    game.check(ground>frames/5&&(speed>2.85f||air==0),"support duration");
    game.check(ground>0&&drift*rate/ground<.19f&&peak<.064f,"grounded drift");
    file<<rate<<','<<speed<<','<<slice<<','<<frames<<','<<ground<<','<<air<<','<<low<<','<<high<<','
        <<drift*1000/std::max(ground,1)<<','<<peak*1000<<','<<gap<<','<<extension<<','
        <<hipAcceleration<<','<<ankleAcceleration<<','<<flex*180/pi<<'\n';
}

// Pivot under cursor snaps, continuous turns, and a reversal before
// contact. Check world-space support on the skinned heel and forefoot.
void turnScan(Presentation& game){
    auto& rig=game.actors.hero;
    std::ofstream out("pivot-scan.csv");
    game.check(out.good(),"write pivot matrix");
    out<<"hz,mode,angle,frames,support,gap,knees,yawRate,hipRate,error,lift,roll\n";
    for(int hz:{30,60,90,120,144,240})for(int mode=0;mode<4;mode++)for(int slice=-8;slice<=8;slice++){
        Hero h;
        const float arc=slice*pi/8,dt=1.f/hz;
        const float start=-2.63f;
        float drift=0,gap=10,knees=10,yawRate=0,hipRate=0,error=0,lift=0,roll=0;
        float initial[2]{},previous[2]{},hips=0;
        Footprint last[2]{};
        for(int i=0;i<=hz;i++){
            const float t=i*dt;
            const float angle=arc*(mode==0?float(i>0):mode==1?smooth(t/.288f):
                mode==2?smooth(t/.087f)-1.5f*smooth((t-.123f)/.196f):7.f*std::min(t,.72f));
            h.seek=h.facing=dir(start+angle);
            auto pose=rig.animate(h,Arm::Dawnfire,t,0,false);
            Footprint feet[]={rig.footprint(pose.base,0),rig.footprint(pose.base,1)};
            gap=std::min(gap,(feet[0].ankle-feet[1].ankle).len());
            knees=std::min(knees,(feet[0].knee-feet[1].knee).len());
            lift=std::max(lift,std::min(feet[0].clearance,feet[1].clearance));
            const V across=(feet[0].hip-feet[1].hip).flat();
            const float pelvis=std::atan2(-across.z,across.x);
            if(i)hipRate=std::max(hipRate,std::abs(wrapAngle(pelvis-hips))*hz);
            hips=pelvis;
            float anchor=10;
            for(int k=0;k<2;k++){
                const auto& f=feet[k];
                const float yaw=(f.ball-f.heel).flat().angle();
                if(i==0)initial[k]=yaw;
                else{
                    yawRate=std::max(yawRate,std::abs(wrapAngle(yaw-previous[k]))*hz);
                    const auto& b=last[k];
                    const float step=std::min((f.heel-b.heel).flat().len(),(f.ball-b.ball).flat().len());
                    if(std::max(b.clearance,f.clearance)<.015f)roll=std::max(roll,step);
                    anchor=std::min(anchor,step);
                }
                if(i==hz)error=std::max(error,std::abs(wrapAngle(yaw-initial[k]-angle)));
                previous[k]=yaw;last[k]=f;
            }
            if(i)drift=std::max(drift,anchor);
        }
        out<<hz<<','<<mode<<','<<slice<<','<<hz+1<<','<<drift<<','<<gap<<','<<knees<<','
           <<yawRate<<','<<hipRate<<','<<error<<','<<lift<<','<<roll<<'\n';
        game.check(lift<.01f&&drift<.008f&&roll<.012f,"one stable pivot support");
        game.check(gap>.22f&&knees>.18f,"turn keeps legs separated");
        game.check(error<.26f,"complete the turn");
        // The last sweep includes more than two full turns at maximum
        // visual tracking speed. A foot completes a longer arc per step.
        if(mode==3)game.check(hipRate<41&&yawRate<88,"continuous turn without branch changes");
        else game.check(hipRate<24&&yawRate<40,"bounded turn speed");
    }
}

// Defeat can interrupt any tick of a turn. Inspect the entire mesh on
// each mount, including the pommel and both ends of a two-handed prop.
void impactScan(Presentation& game,std::ofstream& file){
    auto& actors=game.actors;
    file<<"arm,action,angle,initial,lowest,at,knee,boots,flex\n";
    for(Arm arm:{Arm::Dawnfire,Arm::Talons,Arm::Meridian}){
        const Id id=arm==Arm::Meridian?actors.meridian:arm==Arm::Talons?actors.talons:actors.dawnfire;
        const auto& mesh=*stage().meshes.GetComponent(id);
        const auto low=[&](Frame prop){
            const auto f=prop.scaled(Actors::attachmentScale(arm));
            float y=100;
            for(const auto& v:mesh.vertex_positions)y=std::min(y,f({v.x,v.y,v.z}).y);
            return y;
        };
        for(int act=0;act<6;act++)for(int direction=0;direction<8;direction++)
        for(int key=0;key<8;key++){
            Battle b;
            b.start(37031,House::Sun,0,false,arm);
            b.foes={};b.spawn(Kind::Titan,{9,1},40);
            auto& h=b.hero;
            h.pos={};
            const V push=dir(direction*pi/4);
            if(act!=0)h.groundSpeed=h.velocity=dir(key*pi/4)*6.75f;
            h.walk=key*pi*.25f;
            if(act>1){
                h.act=act==2?Act::Cast:Act::Swing;
                h.combo=act-2;
                h.duration=act==2?.26f:aspect(arm).timing[h.combo-1];
                h.time=h.duration*(key+.5f)/8;
            }
            auto& rig=actors.hero;
            float clock=0;
            rig.animate(h,arm,clock,0,false);
            b.hurt(200,push,8);
            int at=0;
            float lowest=100,boots=1;
            RigMetrics metrics;
            for(int i=0;i<40;i++){
                for(int k=0;k<2;k++){
                    b.advance({});
                    if(b.freeze<=0)clock+=tick;
                }
                auto pose=rig.animate(h,arm,clock,Actors::collapse(b),false);
                rig.measure(metrics);
                auto y=low(pose.base*pose.primary);
                if(arm==Arm::Talons)y=std::min(y,low(pose.base*pose.secondary));
                if(y<lowest){lowest=y;at=i;}
                boots=std::min(boots,std::min(pose.soles[0].y,pose.soles[1].y));
            }
            const float floor=rig.kneeHeight();
            file<<int(arm)<<','<<act<<','<<direction<<','<<key<<','<<lowest<<','<<at<<','
                <<floor<<','<<boots<<','<<std::acos(std::clamp(metrics.alignment,-1.f,1.f))*180/pi<<'\n';
            game.check(b.result==Result::Defeat&&floor>=0&&floor<.006f,"interrupted collapse reaches ground");
            game.check(boots>=0&&metrics.alignment>.8387f,"interrupted pose retains contacts");
            game.check(lowest>0,"mounted mesh clears ground during collapse");
        }
    }
}
}
// Measure planted contacts in full, unbroken combos. Include both speed
// rings and a stationary start, with and without the attack speed gift.
// An odd tick spacing samples both legs and changes the render phase too.
static void comboScan(Presentation& game,std::ofstream& file){
    auto& rig=game.actors.hero;
    file<<"rate,arm,tempo,direction,combo,frames,ground,air,drift,peak,low,high,gap,speed,accel,peakAt,foot,entry,loaded,knee\n";
    for(int rate:{30,60,120})for(int arm=0;arm<3;arm++)for(int tempo=0;tempo<2;tempo++)
    for(int i=-1;i<16;i++)for(int entry=36;entry<72;entry+=5){
        Battle b;
        b.practice(Arm(arm));
        if(tempo)b.grant(Gift::Tempo);
        const V step=i<0?V{}:dir((i%8)*pi/4)*(i<8?1.f:.29f);
        b.hero.pos=V{0,1.35f}-step*3.25f;
        float time=0;
        Footprint old[2]{};
        P velocity[2]{};
        struct Record {
            int frames=0,ground=0,air=0;
            float drift=0,peak=0,low=1,high=0,gap=2,speed=0,accel=0,peakAt=0,loaded=0,knee=0;
            int foot=-1;
        } take[3];
        for(int t=0;t<entry+172;t++){
            Input in;
            in.aim={0,-1};in.move=step;
            in.attack=t>=entry&&b.hero.serial<3;
            b.advance(in);b.events.clear();time+=tick;
            if((t+1)%(120/rate))continue;
            const auto pose=rig.animate(b.hero,b.arm,time,0,false);
            Footprint f[2];
            const bool active=b.hero.act==Act::Swing;
            auto& out=take[std::max(0,b.hero.combo-1)];
            for(int k=0;k<2;k++){
                auto& p=f[k];p=rig.footprint(pose.base,k);
                const auto& q=old[k];
                const P v=(p.ankle-q.ankle)*float(rate);
                if(active){
                    out.low=std::min(out.low,p.clearance);
                    out.high=std::max(out.high,p.clearance);
                    out.speed=std::max(out.speed,v.len());
                    out.accel=std::max(out.accel,(v-velocity[k]).len()*rate);
                    auto flex=[](const Footprint& f){
                        const P a=(f.hip-f.knee).unit(),b=(f.ankle-f.knee).unit();
                        return std::acos(std::clamp(dot(a,b),-1.f,1.f))*180/pi;
                    };
                    out.knee=std::max(out.knee,std::abs(flex(p)-flex(q)));
                    if(p.clearance<.015f&&q.clearance<.015f){
                        const bool heel=p.heel.y+q.heel.y<p.ball.y+q.ball.y;
                        const float slip=(heel?p.heel-q.heel:p.ball-q.ball).flat().len();
                        out.drift+=slip;++out.ground;
                        if(p.clearance<.006f&&q.clearance<.006f)out.loaded=std::max(out.loaded,slip);
                        if(slip>out.peak){out.peak=slip;out.peakAt=b.hero.progress();out.foot=k;}
                    }
                }
                old[k]=p;velocity[k]=v;
            }
            if(active){
                ++out.frames;
                if(std::min(f[0].clearance,f[1].clearance)>.015f)++out.air;
                out.gap=std::min(out.gap,(f[0].ankle-f[1].ankle).len());
            }
        }
        for(int j=0;j<3;j++){
            const auto& x=take[j];
            file<<rate<<','<<arm<<','<<tempo<<','<<i<<','<<j+1<<','<<x.frames<<','<<x.ground<<','
                <<x.air<<','<<x.drift*1000/std::max(x.ground,1)<<','<<x.peak*1000<<','<<x.low<<','
                <<x.high<<','<<x.gap<<','<<x.speed<<','<<x.accel<<','<<x.peakAt<<','<<x.foot<<','
                <<entry<<','<<x.loaded*1000<<','<<x.knee<<'\n';
            game.check(x.frames>2&&x.low>=0&&std::isfinite(x.speed),"complete airborne and grounded action");
            game.check(x.gap>.19f&&x.high<.49f&&x.air<x.frames,"separated feet and visible landing");
            game.check((rate<60||x.ground>0)&&x.drift*rate<2.f*std::max(1,x.ground),"moving contact continuity");
            // A single stutter or crossed step can hide inside a good mean.
            game.check(x.peak<(rate==30?.066f:.042f)&&x.loaded<(rate==30?.043f:.029f),
                       "no one-frame slide under a planted boot");
            game.check(x.speed<42.f&&x.knee<(rate==30?78.f:rate==60?56.f:38.f),
                       "continuous ankle and knee through a change of support");
            if(i<0)game.check((j==2||!x.air)&&x.drift*rate<.5f*x.ground,"standing weight transfer");
        }
    }
}

// Sweep a held, released, redirected or reversed stick. Vary the tick
// on which the renderer last saw the airborne pose before touchdown.
static void landingScan(Presentation& game,std::ofstream& file){
    auto& rig=game.actors.hero;
    file<<"hz,offset,angle,exit,frames,flight,load,drift,roll,gap,knees,low,peak,heel\n";
    for(int hz:{30,60,120})for(int offset=0;offset<120/hz;++offset)
    for(int i=0;i<32;++i)for(int mode=0;mode<6;++mode){
        Battle b;
        b.practice(game.ui.profile().arm);
        auto& h=b.hero;
        const V front={0,-1},d=front.rot(tau*i/32.f);
        const V exit[]={d,d*.29f,V{},d.right(),-d,d.right()*.62f};
        h.pos=-d*3.48f;
        h.facing=h.seek=front;
        const int stride=120/hz;
        const int begin=36+offset;
        int n=0,flying=0,loaded=0;
        float gap=1,knees=1,low=1,peak=0,roll=0,drift=0,heel=0;
        Footprint last[2]{};
        int lead=-1,land=0;
        for(int frame=0;frame<hz*4/5;++frame){
            for(int j=0;j<stride;j++,n++){
                Input in;
                in.aim=front;
                in.move=n<begin+10?d:exit[mode];
                in.dash=n==begin;
                b.advance(in);
                for(const auto& e:b.events)if(e.type==Cue::Foot&&e.size>1.5f){
                    lead=e.value;
                    land=n+1;
                }
                b.events.clear();
            }
            const auto pose=rig.animate(h,b.arm,n*tick,0,false);
            Footprint feet[]={rig.footprint(pose.base,0),rig.footprint(pose.base,1)};
            float floor=std::min(feet[0].clearance,feet[1].clearance);
            if(h.act==Act::Dash&&floor>.02f)++flying;
            if(land&&n-land<=8){
                peak=std::max(peak,floor);
                heel=std::max(heel,feet[lead].clearance);
                ++loaded;
            }
            if(n>=begin){
                low=std::min(low,floor);
                gap=std::min(gap,(feet[0].ankle-feet[1].ankle).len());
                knees=std::min(knees,(feet[0].knee-feet[1].knee).len());
            }
            if(land&&n-land>=stride){
                for(int k=0;k<2;k++){
                    const auto &p=feet[k],&q=last[k];
                    const bool heelLower=p.heel.y+q.heel.y<p.ball.y+q.ball.y;
                    const float change=(heelLower?p.heel-q.heel:p.ball-q.ball).flat().len();
                    if(p.clearance<.015f&&q.clearance<.015f)roll=std::max(roll,change);
                    if(p.clearance<.006f&&q.clearance<.006f)drift=std::max(drift,change);
                }
            }
            for(int k=0;k<2;++k)last[k]=feet[k];
        }
        game.check(flying>=hz/13&&loaded>=hz/15&&low>=0,"dash flight and recovery");
        game.check(peak<.022f&&heel<.023f,"continuous support through landing");
        game.check(gap>.19f&&knees>.25f,"clearance on a redirect");
        game.check(drift<.04f&&roll<.054f,"grounded landing stability");
        file<<hz<<','<<offset<<','<<i<<','<<mode<<','<<hz*4/5<<','<<flying<<','<<loaded<<','
            <<drift*1000<<','<<roll*1000<<','<<gap<<','<<knees<<','<<low<<','<<peak*1000<<','<<heel*1000<<'\n';
    }
}

// Start and settle against real acceleration and collision resolution.
// Track the heavier part of contact separately from a rolling heel/toe.
static void startScan(Presentation& game){
    auto& rig=game.actors.hero;
    std::ofstream out("start-scan.csv");
    game.check(out.good(),"write launch and braking matrix");
    out<<"hz,speed,angle,frames,samples,drift,start,brake,air,gap,knees,toe,peakTime,accel,anchor,hips,hipRate\n";
    for(int hz:{30,60,120})for(float speed:{.41f,.84f,1.23f,1.9575f,2.85f,4.2f,5.5f,6.75f})for(int i=0;i<32;i++){
        Battle b;
        b.practice(game.ui.profile().arm);
        auto& h=b.hero;
        const V front={0,-1};
        const V d=front.rot(tau*i/32.f);
        const int frames=hz*3/2;
        const float dt=1.f/hz;
        Footprint last[2]{};
        int samples=0,air=0;
        float drift=0,start=0,brake=0,gap=1,knees=1,toe=0,peakTime=0,accel=0,anchor=0,hips=0,hipRate=0;
        P change[2]{};
        for(int frame=0;frame<frames;++frame){
            Input cmd;
            cmd.aim=front;
            float t=frame*dt;
            const bool moving=frame>=hz/10&&frame<hz*9/10;
            cmd.move=moving?d*(speed/6.75f):V{};
            for(int n=0;n<120/hz;n++)b.advance(cmd);
            const auto pose=rig.animate(h,b.arm,t,0,false);
            Footprint feet[2]{};
            float support=10;
            for(int k=0;k<2;k++){
                const auto& q=last[k];
                auto& p=feet[k];
                p=rig.footprint(pose.base,k);
                const P delta=p.ankle-q.ankle;
                if(frame>1)accel=std::max(accel,(delta-change[k]).len()*hz*hz);
                change[k]=delta;
                if(frame>0){
                    const bool heel=p.heel.y+q.heel.y<p.ball.y+q.ball.y;
                    float dist=(heel?p.heel-q.heel:p.ball-q.ball).flat().len();
                    if(p.clearance<.015f&&q.clearance<.015f){
                        support=std::min(support,dist);
                        toe=std::max(toe,dist);
                        if(p.clearance<.006f&&q.clearance<.006f){
                            drift+=dist;
                            ++samples;
                            if(dist>std::max(start,brake))peakTime=t;
                            auto& peak=moving?start:brake;
                            peak=std::max(peak,dist);
                        }
                    }
                    hips=std::max(hips,std::abs(p.hip.y-q.hip.y)*hz);
                    hipRate=std::max(hipRate,(p.hip-q.hip).len()*hz);
                }
                last[k]=p;
            }
            if(support<10)anchor=std::max(anchor,support);
            for(auto r:{feet[0].heel,feet[0].ball})for(auto l:{feet[1].heel,feet[1].ball})
                gap=std::min(gap,(r-l).len());
            knees=std::min(knees,(feet[0].knee-feet[1].knee).len());
            if(std::min(feet[0].clearance,feet[1].clearance)>.015f)++air;
        }
        game.check(samples>frames/4&&drift*hz<.09f*samples,"start and stop tread stability");
        game.check(gap>.195f&&knees>.30f,"separated boots and knees during gather");
        game.check(start<.027f&&brake<.018f&&toe<.048f,"no snap on launch or braking");
        game.check(hips<3.15f&&(speed>2.85f||air==0),"grounded walk and bounded hip rise");
        game.check(last[0].clearance<.006f&&last[1].clearance<.006f,"return to a planted stance");
        out<<hz<<','<<speed<<','<<i<<','<<frames<<','<<samples<<','<<drift*1000/std::max(1,samples)
           <<','<<start*1000<<','<<brake*1000<<','<<air<<','<<gap<<','<<knees<<','<<toe*1000
           <<','<<peakTime<<','<<accel<<','<<anchor*1000<<','<<hips<<','<<hipRate<<'\n';
    }
}

// Use the normal combat integrator in an empty chamber. The dolly follows
// position only, so the floor and both boots stay visible during a turn.
void Presentation::studyMovement(){
    if(movementReel){movementTake();return;}
    const auto [shot,n]=current(*this);
    const V front={0,-1};
    const V travel=front.rot((dashStudy?shot-20:shot%8)*pi*.25f);
    // Repeat the diagonal entries from the matrix with a camera attached.
    const V sequence=shot>=36?dir((shot==36?3:6)*pi/4):
                     dir((shot%2?7:1)*pi/4)*(shot>=34?.29f:1.f);
    if(frame==1){
        if(wi::arguments::HasArgument("--scan")){
            std::ofstream result("footwork-scan.csv");
            check(result.good(),"write rig matrix");
            if(wi::arguments::HasArgument("--body")){
                postureScan(*this,result);
                cancelScan(*this);
            }
            else if(dashStudy)landingScan(*this,result);
            else if(reactions)impactScan(*this,result);
            else if(comboStudy)comboScan(*this,result);
            else{
                turnScan(*this);
                startScan(*this);
                result<<"rate,speed,slice,frames,ground,air,low,high,drift,peak,gap,extension,hipAcc,bootAcc,flex\n";
                for(int rate:{30,60,120})for(float speed:{.41f,.84f,1.23f,1.96f,2.85f,4.2f,5.5f,6.75f})
                    for(int i=0;i<32;i++)audit(*this,result,rate,speed,i);
            }
        }
        footLog.open("footwork.csv");
        check(footLog.good(),"write footwork trace");
        footLog<<"frame,shot,t,side,x,z,vx,vz,yaw,phase,act,clearance";
        for(auto part:{"hip","knee","ankle","heel","ball"})
            for(char axis:{'X','Y','Z'})footLog<<','<<part<<axis;
        footLog<<'\n';
    }
    auto& h=battle.hero;
    if(!n){
        groundPairs=0;bootDrift=0;
        battle.start(37031,House::Sun,0,false,ui.profile().arm);
        battle.phase=Phase::Exits;
        battle.foes={};battle.events.clear();
        effects.reset();clock=0;
        h.pos=shot<8?-travel*(walkStudy?1.34f:4.56f):V{};
        h.facing=h.seek=front;
        if(shot==9||shot==10)h.pos={-4.25f,0};
        if(shot==11)h.pos={1.6f,-2};
        if(shot==12)h.pos={1.4f,1.3f};
        if(shot==13)h.pos={-1,-1.7f};
        if(shot==14)h.pos={2.15f,-2.36f};
        if(shot==15)h.pos={0,battle.room.floor.z-1.6f};
        if(dashStudy)h.pos=-travel*4.05f;
        if(comboStudy)h.pos=V{0,1.45f};
        if(comboStudy&&shot>=32){
            battle.practice(ui.profile().arm);
            if(shot==33||shot==34||shot==36)battle.grant(Gift::Tempo);
            h.pos=V{0,1.35f}-sequence*3.25f;
        }
        if(reactions){
            battle.phase=Phase::Fight;
            battle.spawn(Kind::Titan,{9,1},40);
            h.pos=shot==17?V{2.25f,-2.62f}:V{};
        }
    }
    Input in;
    in.aim=front;
    const bool walking=n>=12&&n<94;
    if(shot<8&&walking)in.move=travel*(walkStudy?.29f:1.f);
    if(shot==8&&walking)in.move=front*(n<35?1.f:n<75?-1.f:1.f);
    if(shot==9){
        if(walking)in.move={1,0};
        in.aim=front.rot(tau*smooth((n-10)/86.f));
    }
    if(shot==10){
        if(walking)in.move={1,0};
        in.aim=front.rot(.37f*std::sin(n*.19635f));
    }
    if(shot==11){
        in.aim=front.rot(pi*smooth((n-15)/7.f)-pi*.66f*smooth((n-57)/19.f));
    }
    if(shot==12){
        if(walking)in.move=front.rot(n<55?pi*.77f:-pi*.77f);
        in.attack=n>=19&&n<61;
        in.dash=n==64;
        in.special=n==83;
    }
    if(shot==13){
        if(n>=8&&n<88)in.move=front.rot(pi*.75f-tau*(n-8)/80.f);
        if(n==48)battle.freeze=.075f;
    }
    if(shot==14&&walking)in.move=front.rot(2.42f)*(.08f+.92f*sq(std::sin(pi*(n-12)/82.f)));
    if(shot==15&&n>=12)in.move=-front;
    if(dashStudy){
        if(n>=8&&n<48)in.move=travel;
        in.dash=n==24;
    }
    if(comboStudy){
        if(shot==29&&walking)in.move=front.rot((n<49?.74f:-.74f)*pi);
        if(shot==30&&walking)in.move=front.rot(.5f*pi);
        if(shot==30)in.aim=front.rot(1.97f*smooth((n-36)/11.f));
        if(shot==31&&n>=19&&n<41)in.move=-front;
        in.attack=n>=16&&h.serial<3;
        in.dash=shot==31&&n==36;
        in.special=shot==30&&n==48;
        if(shot==29&&n==30)battle.freeze=.075f;
        if(shot>=32){
            in.move=sequence;
            in.attack=n>=(shot==33||shot==35?23:18)&&h.serial<3;
            if(shot>=36&&h.act==Act::Swing&&h.combo==3&&h.progress()>=.39f)
                in.dash=true;
        }
    }
    if(reactions){
        if(shot==17&&n<79)in.move=front.rot(.75f*pi);
        if(shot==19){
            in.move=n<71?-front:V{};
            in.attack=n>=20&&n<41;
            in.dash=n==43;
        }
        if(n==31){
            V push=shot==16?-front:shot==17?V{1,0}:shot==18?V{.3f,.954f}:V{-1,0};
            check(battle.hurt(shot==18?200:15,push,8),"impact accepted");
        }
    }
    for(int k=0;k<2;k++){
        battle.advance(in);
        if(battle.freeze<=0)clock+=tick;
        in.dash=in.special=false;
        effects.update(tick*(battle.freeze>0?.29f:1),battle.room);
        for(auto& e:battle.events){audio.emit(e,h.pos);effects.emit(e);}
        battle.events.clear();
    }
    photo.active=true;ui.photoSolo=true;
    const float angle=sideView?1.523f:.52f;
    const float height=.193f;
    const P offset=lift(dir(pi+angle)*std::cos(height),std::sin(height));
    const P target=lift(h.pos,1.201f);
    const float distance=7.6f;
    camera->Eye=xyz(target+offset*distance);
    camera->At=xyz(-offset);camera->Up=xyz(Y);
    camera->aperture_size=.11f;camera->focal_length=distance;
    camera->fov=2*std::atan((comboStudy||(shot>=12&&shot<16)?2.16f:dashStudy?1.787f:1.602f)/distance);
    camera->zNearP=.1f;camera->zFarP=75.f;
    camera->UpdateCamera();
}

void Presentation::measureMovement(){
    if(movementReel){measureTake();return;}
    const auto [shot,n]=current(*this);
    const Hero& h=battle.hero;
    for(int k=0;k<2;k++){
        auto f=actors.hero.footprint(actors.avatar.base,k);
        footLog<<frame<<','<<shot<<','<<n<<','<<k<<','<<h.pos.x<<','<<h.pos.z<<','
               <<h.velocity.x<<','<<h.velocity.z<<','<<actors.avatar.base.z.flat().angle()<<','
               <<h.gaitCycle()<<','<<int(h.act)<<','<<f.clearance;
        for(auto p:{f.hip,f.knee,f.ankle,f.heel,f.ball})footLog<<','<<p.x<<','<<p.y<<','<<p.z;
        footLog<<'\n';
        check(std::isfinite(f.clearance)&&f.clearance>=-.0001f,"boot above floor");
        const auto& b=previousBoot[k];
        if(shot<8&&n>=23&&n<93&&f.clearance<.015f&&b.clearance<.015f){
            const bool rear=f.heel.y+b.heel.y<f.ball.y+b.ball.y;
            bootDrift+=(rear?f.heel-b.heel:f.ball-b.ball).flat().len();
            groundPairs++;
        }
        if((shot==13&&n>=48&&n<=51)||(shot==15&&n>74)){
            check((f.ankle-b.ankle).len()<.0001f,"planted at hit-stop or blocked rim");
        }
        previousBoot[k]=f;
    }
    if(shot<8&&n==93){
        check(groundPairs>(walkStudy?50:20),"sufficient contact samples");
        check(bootDrift<.006f*groundPairs,"mean step drift below 6 mm");
    }
    if(shot==15&&n>74)check(h.groundSpeed.len()<.0001f,"blocked stride");
    if(shot<8&&n==68){
        check(h.velocity.len()>(walkStudy?1.86f:6.64f),"unobstructed movement");
        check(dot(h.facing,V{0,-1})>.999f,"hold aim while moving");
    }
    if(reactions){
        check(std::min(actors.bladeTip.y,actors.otherTip.y)>.025f,"attachments clear floor on impacts");
        if(n==33)check(h.hit==Hero::impactTime,"hit-stop suspends reaction");
        if(shot==16&&n==37)check(actors.boots[0].y>.05f&&actors.boots[1].y<.01f,"step to brace");
        if(shot==16&&n>=55)check(std::max(actors.boots[0].y,actors.boots[1].y)<.01f,"recover both supports");
        if(shot==18&&n>=62){
            const float floor=actors.hero.kneeHeight();
            check(floor>-.0001f&&floor<.006f,"greave rests on floor");
            check(std::max(actors.boots[0].y,actors.boots[1].y)<.01f,"toe and forward boot on floor");
            if(n==65)report+="Greave clearance "+std::to_string(floor*1000)+" mm\n";
        }
        if(shot==19&&n==44)check(h.act==Act::Dash,"dash cancels reaction");
    }
    if(dashStudy){
        check(actors.avatar.base.z.unit().z<-.99f,"visual aim held through directional dodge");
        if(n>=26&&n<=31){
            check(h.act==Act::Dash&&dot(h.dashDir,dir(pi+(shot-20)*pi*.25f))>.99f,"resolved dash direction");
            check(std::min(actors.boots[0].y,actors.boots[1].y)>.02f,"dodge takes flight");
        }
        if(n>=34&&n<=38)check(std::min(actors.boots[0].y,actors.boots[1].y)<.022f,"dodge finds floor");
    }
    if(comboStudy&&shot>=32){
        check(actors.avatar.base.z.unit().z<-.999f,"hold aim on a diagonal entry or spin cancel");
        if(n==102)check(h.serial>=3,"moving combo completed");
    }
    const bool pose=shot==11?(n>=15&&n<43):
                    comboStudy?(n>=15&&n<82&&(shot>=36?n>=40:n%4==0)):
                    dashStudy?(n==22||n==25||n==27||n==29||n==32||n==34||n==36||n==39):
                    reactions?(n==30||n==34||n==37||n==41||n==44||n==48||n==51||n==56||n==63||n==86):
                              (n==32||n==39||n==46||n==53||n==60||n==67);
    if(!film&&!wi::arguments::HasArgument("--trace-only")&&pose)
        snap="gait-"+std::to_string(shot)+"-"+std::to_string(n);
    if(frame==frames)footLog.close();
}
}
