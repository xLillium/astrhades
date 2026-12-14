#include "ensemble.hpp"
#include "fx.hpp"

namespace vow::cast {
namespace {
// Glints are part of the performance, so they stop with the rig. All larger
// circles and lanes on the ground remain under the simulation's control.
void flecks(P point,float clock,float extent,fx::Ink tint,int count,bool sink=false){
    using namespace fx;
    for(int k=0;k<count;k++){
        const float u=frac(k*.618034f+clock*(.66f+.031f*k));
        const float a=clock*2.7f+k*2.42f;
        const float pulse=std::sin(pi*u);
        P axis=lift(dir(a));
        P p=point+(axis*((.116f+.074f*pulse)*(1-u*.5f))+Y*((sink?-1.f:1.f)*u*.27f))*extent;
        const float r=extent*(.008f+.015f*pulse);
        spark(p,screenUp*r,screenRight*(r*.37f),alpha(tint,pulse),alpha(tint,0),1.9f);
    }
}
// A miniature of the eclipse held between the Seer's hands. The halo
// collapses as the fan leaves the mask, then reforms during recovery.
void omen(P origin,float scale,float t,float phase,bool gentle,bool studio){
    using namespace fx;
    const float spin=gentle?0.f:t*1.717f;
    const float open=1-smooth((phase-.437f)/.065f)*smooth((.928f-phase)/.204f);
    if(open<=.001f)return;
    const float dark=(gentle?.67f:1)*open;
    const float r=scale*(.071f+.011f*std::sin(spin))*(1+.278f*smooth(phase/.37f)*smooth((1-phase)*3))*open;
    auto c=color(0xfacbff,dark,2.77f);
    auto h=color(0xbe3aff,dark,1.76f);
    flare(origin,r*3.4f,alpha(h,.53f*dark));
    auto radial=[](float v){return screenUp*std::cos(v)+screenRight*std::sin(v);};
    auto p=origin+toward*(r*.031f);
    const int sides=studio?32:16;
    P a=radial(0)*r;
    for(int k=1;k<=sides;k++){
        P b=radial(k*tau/sides)*r;
        tri(p,p+a,p+b,color(0x0d061b,open),color(0x591688,open),color(0x591688,open));
        quad(p+a*.89f,p+a,p+b,p+b*.89f,c,h,h,c);
        a=b;
    }
    for(int i=0;i<4;i++){
        P d=radial(spin+pi*.5f*i);
        spark(p+d*r*1.33f,d*(r*.381f),cross(toward,d)*(r*.118f),c,h);
    }
    star(p+toward*r*.05f,r*.51f,c);
}
void exhale(const Frame& nostril,float side,float cycle,float charge){
    using namespace fx;
    const float h=nostril.y.len();
    const float jet=smooth((cycle-.592f)/.073f)*smooth((.904f-cycle)/.234f);
    const float pulse=std::max(jet,charge*.716f);
    if(pulse<=.004f)return;
    const auto ash=color(0xff9f58,.21f,1.56f);
    const auto coal=color(0xff591e,.68f,3.54f);
    const auto gold=color(0xffd675,.83f,3.72f);
    flare(nostril.o,h*.068f*pulse,alpha(coal,pulse*.59f));
    for(int k=0;k<9;k++){
        const float u=frac(k*.618034f+cycle*8.15f);
        const float a=std::sin(u*pi);
        const float edge=side*(.051f*std::sin(20.3f*k+u*5)+.165f);
        P pt=nostril({u*edge,u*(.213f*u-.278f+.079f*std::cos(k*3.1f)),.017f+u*.396f*pulse});
        const float r=h*(.019f+u*.089f);
        glow(pt,screenRight*r,screenUp*r*.75f,alpha(ash,.134f*a*pulse),8);
        if(k%2==0){
            P axis=(screenUp*.009f+screenRight*(side*.007f))*h*a;
            spark(pt,axis,cross(toward,axis)*.376f,alpha(gold,a*pulse),alpha(coal,0));
        }
    }
}
}
void accents(const Rig& rig,const Pose& pose,const Frame& base,float time,float wind,bool studio,bool gentle){
    using namespace fx;
    const auto at=[&](const char* name){return base*rig.socket(pose,name);};
    const auto type=Kind(rig.type);
    const float scale=base.y.len(),intensity=(gentle?.41f:1)*(studio?.81f:1);
    const float breath=.5f+.5f*std::sin(3.71f*time);
    if(rig.type==Ione){
        const auto forge=at("Forge").o+base.y*.214f;
        const float u=pose.attack;
        const float open=smooth((u-.195f)/.256f)*smooth((.892f-u)/.203f);
        const auto point=at("Light").o+base.y*(.069f*open);
        const auto gold=color(0xff9a27,intensity,2.52f);
        const auto white=color(0xffedb5,intensity,4.62f);
        const auto hot=color(0xff4105,intensity,2.12f);
        const float r=scale*(.016f+.053f*open+.004f*breath);
        flare(point,4.1f*r,alpha(hot,.52f));
        star(point,.76f*r,white);
        // Fire gathers along an arc. The returning embers do not travel
        // back through the face when the offering is lowered.
        const float gather=smooth((u-.131f)/.128f)*smooth((.535f-u)/.103f);
        if(!gentle&&gather>.001f){
            flare(forge,scale*.18f,alpha(gold,.42f*gather));
            for(int k=0;k<19;k++){
                const float f=smooth((u-.151f-k*.006f)/.251f);
                const float arc=std::sin(f*pi);
                const P pt=mix(forge,point,f)+(base.y*(.361f+.031f*std::cos(k*3.1f))+
                    base.z*(.689f+.024f*std::sin(k*3.1f)))*arc;
                const P axis=mix(base.z*.046f,-base.y*.032f,f);
                spark(pt,axis,cross(toward,axis)*.23f,alpha(white,gather*arc),alpha(gold,0));
            }
        }
        // Twelve spokes echo the raised sun on the maker's apron.
        if(open>.001f){
            const auto inner=alpha(white,open);
            const auto outer=alpha(gold,open*.44f);
            const float spin=gentle?0:time*.49f;
            for(int k=0;k<12;k++){
                const auto a=spin+k*tau/12;
                const auto d=screenUp*std::cos(a)+screenRight*std::sin(a);
                const float len=r*(k%2?.43f:.82f)*open;
                spark(point+d*(r*.69f),d*len,cross(toward,d)*(.126f*r),inner,outer,.68f);
            }
            if(!gentle)flecks(point,time,scale*open*.814f,alpha(gold,.88f),studio?13:7);
        }
        return;
    }
    if(rig.type==Nema){
        const auto lamp=at("Light").o;
        const auto sea=color(0x20ffd7,intensity,2.14f);
        const auto surf=color(0xc1fffd,intensity,3.8f);
        if(studio){
            flare(lamp,scale*(.29f+.04f*breath+.11f*wind),alpha(sea,.316f));
            star(at("Flame").o,scale*.048f,alpha(surf,.72f));
            if(!gentle)flecks(lamp,time,scale*.816f,alpha(surf,.8f),8,true);
        }
        // A small spirit crosses from the lantern to the offering palm.
        // Its return arc continues while a keepsake is being chosen.
        const float u=pose.attack;
        const float size=smooth((u-.17f)/.14f)*smooth((.871f-u)/.159f);
        if(size>.001f){
            const auto palm=at("Hand1").o+base.y*.089f+base.z*.087f;
            const float length=scale*(.091f+.031f*breath);
            flare(palm,length*size*1.631f,alpha(sea,.52f));
            star(palm,length*size*.354f,surf);
            const float swim=smooth((u-.219f)/.26f)*smooth((.794f-u)/.218f);
            if(!gentle){
                const float f=3.176f*time;
                const P loop=base.z*(.091f*std::sin(f))+base.x*(.092f*std::cos(f));
                const P body=mix(lamp,palm,swim)+loop+base.z*(.243f*std::sin(pi*swim));
                const float speed=(1-swim)*(1-2*smooth((u-.479f)/.097f));
                const P dir=(palm-lamp)*speed+(base.z*std::cos(f)-base.x*std::sin(f))*.317f;
                koi(body,dir,time,.198f*scale*size,sea);
            }
        }
        return;
    }
    if(type==Kind::Seer||type==Kind::Oracle){
        const bool tide=type==Kind::Oracle;
        const Ink aura=color(tide?0x2bf7e7:0xb533ff,intensity,2.1f);
        const Ink core=color(tide?0x9cffff:0xf8b0ff,intensity,3.8f);
        const float radius=scale*(.232f+.039f*breath+.189f*wind);
        auto gem=at("Breast").o+toward*(scale*.016f);
        flare(gem,radius*.64f,alpha(aura,.47f));
        star(gem,radius*(.131f+.051f*breath),alpha(core,.85f));
        for(auto name:{"Hand0","Hand1"}){
            auto hand=at(name);
            const auto v=hand.o+base.z*(.071f+.037f*wind)+Y*(.069f*scale);
            flare(v,radius,alpha(aura,.27f+.174f*wind));
            if(!gentle){
                flecks(v,time,scale*(.71f+wind*.47f),alpha(core,.83f),studio||tide?9:5,tide);
                if(wind>.16f)star(v,radius*wind*.198f,alpha(core,wind));
            }
        }
        if(!tide){
            P sphere=mix(at("Hand0").o,at("Hand1").o,.5f)+base.z*.067f;
            omen(sphere,scale,time,pose.attack,gentle,studio);
        }
        if(!studio&&type==Kind::Seer){
            auto floor=base.o+Y*.036f;
            for(int j=0;j<3;j++)
                band(floor,.453f*scale,.481f*scale,alpha(aura,.45f),alpha(core,.12f),time*.64f+tau*j/3,1.52f,12);
        }
    }else if(type==Kind::Regent){
        // The small solar corona rides in the upturned palm. It closes
        // with that hand before the full attack pattern appears.
        const Ink gilt=color(0xffad31,intensity,2.4f);
        const Ink sun=color(0xffdf8b,intensity,3.8f);
        const auto gem=at("Breast").o+toward*(scale*.026f);
        const auto brow=at("Sun").o;
        flare(gem,scale*(.197f+.097f*wind),alpha(gilt,.52f));
        star(gem,scale*(.041f+.069f*wind),alpha(sun,.88f));
        flare(brow,scale*(.076f+.061f*wind),alpha(gilt,.54f));
        const auto hand=at("Hand1");
        const float support=smooth((-hand.y.unit().y-.312f)*2.46f)*
                            (1-smooth(pose.attack*7)*smooth((1-pose.attack)*7));
        if(support>.007f){
            const auto o=hand.o+Y*(scale*(.153f+.033f*breath))-hand.y*.049f;
            float radius=scale*support*(.076f+.009f*breath);
            flare(o,radius*3.1f,alpha(gilt,.61f*support));
            auto radial=[&](float a){return screenUp*std::cos(a)+screenRight*std::sin(a);};
            P a=radial(0)*radius;
            for(int j=1;j<=24;j++){
                P b=radial(j*tau/24)*radius;
                tri(o,o+a*.717f,o+b*.717f,sun,gilt,gilt);
                quad(o+a*.923f,o+a,o+b,o+b*.923f,sun,gilt,gilt,sun);
                a=b;
            }
            for(int j=0;j<8;j++){
                auto axis=radial(j*(tau/8)+(gentle?0.f:.512f*time));
                const float f=j%2==0?.654f:.292f;
                spark(o+axis*(radius*1.21f),axis*(f*radius),
                      cross(axis,toward)*(radius*.111f),sun,gilt,.36f);
            }
        }
        for(int i=0;i<2;++i){
            auto wing=at(i?"Wing1":"Wing0").o;
            auto edge=at(i?"Fringe1":"Fringe0").o;
            auto eye=at(i?"Eye1":"Eye0").o;
            auto day=at(i?"Hand1":"Hand0").o;
            flare(eye,.048f*scale,alpha(gilt,.29f+.26f*wind));
            if(wind>.05f){
                flare(day,scale*(.204f+.248f*wind),alpha(gilt,wind*.53f));
                if(!gentle){
                    star(wing,.118f*scale*wind,alpha(sun,.786f*wind));
                    flecks(edge,time+.74f*i,scale*(1+wind),alpha(gilt,wind),8,true);
                }
            }
            if(!gentle)flecks(at(i?"Gleam1":"Gleam0").o,time+i*.64f,
                                scale*(.67f+.48f*wind),alpha(sun,.59f),studio?7:4);
        }
    }else if(type==Kind::Titan){
        const auto kiln=at("Coal").o;
        const auto eye=color(0xff9031,intensity,3.83f);
        const auto glow=color(0xff5418,intensity,2.44f);
        const auto sparks=color(0xffdc86,intensity,3.63f);
        const float pulse=.51f+.49f*breath;
        const auto impact=smooth((pose.attack-.472f)*36)*smooth((.628f-pose.attack)*9);
        const float heat=std::max(wind,impact);
        for(auto name:{"Eye0","Eye1"})flare(at(name).o,scale*(.065f+.063f*wind),alpha(eye,.31f+.211f*wind));
        flare(kiln,scale*(.441f+.144f*pulse+heat*.233f),alpha(glow,.248f+.35f*heat));
        for(auto name:{"Blast","Cinder"}){
            auto p=at(name).o;
            flare(p,scale*(.243f+.148f*heat),alpha(eye,.333f+.24f*wind));
            if(!gentle&&wind>.06f)flecks(p,time,.89f*scale,alpha(sparks,wind),6);
        }
        if(!gentle)flecks(kiln,time*.916f,scale*1.637f,glow,studio?13:7);
        if(impact>.002f){
            auto o=at("Blast").o;
            o.y=base.o.y+.063f;
            flare(o,scale*.702f,alpha(eye,.641f*impact));
            if(!gentle)for(int j=0;j<12;j++){
                const auto d=lift(dir(j*tau/12));
                const auto u=sat((pose.attack-.487f)*7.71f);
                const auto h=.54f+.181f*std::sin(j*3.4f);
                const auto pt=o+(d*(.133f+u*h)+Y*((1-u)*u*h*1.6f))*scale;
                const auto n=(d+Y*(1.12f-2*u))*(scale*impact*.084f);
                spark(pt,n,cross(n,toward)*.149f,sparks,glow);
            }
        }
    }else if(type==Kind::Harpy){
        // A red down feather spins out from each wrist of the wing. A
        // narrow amber seam travels along both outer pinions in the cue.
        const auto rose=color(0xf81143,intensity,2.4f);
        const auto sun=color(0xffba70,intensity,3.8f);
        const float echo=smooth((pose.attack-.438f)*14)*smooth((.727f-pose.attack)*7);
        const float chant=std::max(wind,echo);
        flare(at("Throat").o,scale*(.114f+.204f*chant),alpha(rose,.24f+.51f*chant));
        for(int i=0;i<2;++i){
            const auto inner=at(i?"Alula1":"Alula0").o;
            const auto outer=at(i?"Wing1":"Wing0").o;
            const auto wrist=at(i?"Hand1":"Hand0").o;
            const auto claw=at(i?"Claw1":"Claw0").o;
            if(chant>.011f){
                flare(wrist,scale*(.17f+.134f*chant),alpha(rose,.63f*chant));
                flare(claw,.19f*scale,alpha(rose,.42f*chant));
                star(outer,.076f*scale*chant,alpha(sun,.71f*chant));
                if(!gentle){
                    flecks(wrist,time+.28f*i,.91f*scale,alpha(sun,chant*.88f),5);
                    star(mix(inner,outer,wind),.037f*scale*wind,alpha(sun,.94f*wind));
                }
            }
            if(gentle)continue;
            for(int j=0;j<(studio?4:2);++j){
                const float f=frac(time*.936f+.47f*i+j*.275f);
                const float a=f*5.38f+j*1.14f+3.1f*i;
                const float strength=std::sin(f*pi);
                const auto pos=mix(inner,outer,.18f+.16f*j)+base.x*(.112f*std::cos(a))-
                                Y*(f*f*.624f*scale)-base.z*(f*.36f);
                const auto tilt=screenRight*std::sin(a)-screenUp*std::cos(a);
                const auto shaft=tilt*(scale*.041f*strength);
                const auto span=cross(toward,shaft)*(.36f+.13f*std::cos(a*3));
                spark(pos,shaft,span,alpha(rose,.66f*strength),alpha(sun,.69f*strength),1.751f);
            }
        }
    }else if(type==Kind::Reaper){
        // The red thread in the Mourner's story unspools in the empty
        // hand. Lay it across the palm in space so it stays put on turns.
        const auto spirit=color(0xf01835,intensity,2.38f);
        const auto sparkLight=color(0xff9a78,intensity,3.54f);
        auto gem=at("Jewel");
        auto palm=at("Hand0");
        const auto tip=at("Tip").o;
        const float pulse=smooth((pose.attack-.374f)*9)*smooth((.739f-pose.attack)*7);
        const float flareUp=std::max(wind,pulse);
        for(auto eye:{"Eye0","Eye1"}){
            auto pos=at(eye).o;
            flare(pos,scale*(.071f+.031f*wind),alpha(spirit,.626f+.17f*wind));
            star(pos,.016f*scale,alpha(sparkLight,.57f+.38f*wind));
        }
        for(float side:{-1.f,1.f}){
            const auto o=gem.o+gem.y*(side*.149f);
            flare(o,scale*(.21f+.055f*breath+.161f*flareUp),alpha(spirit,.58f+.23f*wind));
            if(!gentle)star(o,scale*(.052f+.094f*wind),alpha(sparkLight,.7f+.27f*wind));
        }
        if(!gentle){
            P prev{};
            const int count=studio?27:16;
            for(int j=0;j<=count;++j){
                const float f=float(j)/count;
                const float r=.029f+(.048f+.051f*wind)*std::sin(f*pi);
                const float a=f*tau*1.521f+time*3.1f;
                const auto p=palm({.027f-.164f*f,-.025f-.034f*f+r*std::cos(a),r*std::sin(a)});
                if(j){
                    const auto n=cross(toward,p-prev).unit()*(scale*(.0024f+.0037f*wind));
                    const float glow=.517f*std::sin(f*pi)+.391f*wind;
                    quad(prev-n,prev+n,p+n,p-n,alpha(spirit,glow));
                }
                prev=p;
            }
            flecks(prev,time,scale*(.447f+.741f*wind),alpha(spirit,.714f),studio?8:4,true);
            if(flareUp>.017f){
                flare(tip,scale*.241f,alpha(spirit,.82f*flareUp));
                star(tip,scale*.103f*flareUp,sparkLight);
                flecks(at("Arc").o,time,scale*(.911f+flareUp),alpha(sparkLight,flareUp),7);
            }
        }
    }else if(type==Kind::Ward){
        const auto axis=at("Axis"),gem=at("Gem");
        const auto iris=at("Pupil");
        const float flash=smooth((pose.attack-.404f)*10.42f)*smooth((.624f-pose.attack)*8.06f);
        const float visible=smooth((dot(iris.z.unit(),toward)+.02f)*1.48f);
        const auto violet=color(0xaf36ff,intensity,1.94f);
        const auto pale=color(0xfbdbff,intensity,3.54f);
        flare(gem.o,scale*(.311f+wind*.087f),alpha(violet,.191f+.243f*wind));
        if(visible>0){
            flare(iris.o,scale*(.14f+breath*.017f+flash*.263f),alpha(violet,(.14f+flash*.71f)*visible));
            if(flash>0){
                const auto p=iris.o+toward*(scale*.009f);
                spark(p,iris.x*(.371f*flash),iris.y*.019f,alpha(pale,visible*flash),alpha(violet,0));
            }
        }
        // Each point of light tracks an individual broken arc, even when
        // the eight pieces lift apart at the height of Hex.
        if(!gentle){
            int k=0;
            for(auto name:{"Shard0","Shard1","Shard2","Shard3","Shard4","Shard5","Shard6","Shard7"}){
                P p=at(name).o;
                const float f=frac(.724f*time+.618034f*k++);
                const float t=std::sin(f*pi);
                const auto v=(p-axis.o).unit();
                const auto end=p+v*(scale*(.106f+.133f*f+.079f*wind));
                const auto d=v*(scale*t*(.0114f+.05f*wind));
                spark(end,d,cross(toward,d)*.38f,alpha(pale,t*.89f),alpha(violet,0));
                if(flash>.01f)star(p,scale*.057f*flash,pale);
            }
            if(wind>.05f){
                for(auto name:{"Hand0","Hand1"}){
                    const auto tip=at(name).o;
                    flare(tip,.14f*scale,alpha(violet,wind*.71f));
                    flecks(tip,time,scale*wind*.64f,alpha(pale,wind),4);
                }
            }
        }
    }else if(type==Kind::Hound||type==Kind::Warden){
        auto seal=at("Breast");
        const auto fire=color(0xff6216,intensity,2.5f);
        flare(seal.o,scale*(.134f+wind*.186f),alpha(fire,.33f+.112f*breath));
        if(!gentle&&(studio||wind>.12f))
            flecks(seal.o+base.z*.06f,time,scale*(.679f+.552f*wind),fire,studio?9:5);
        if(type==Kind::Warden){
            if(wind>.05f)
                for(auto name:{"Hand0","Hand1"})
                    flare(at(name).o,.48f*scale*wind,alpha(fire,wind*.45f));
            if(!gentle){
                const float f=frac(time/rig.clip("Idle")->seconds);
                exhale(at("Breath0"),1,f,wind);
                exhale(at("Breath1"),-1,f,wind);
            }
        }
    }
}
}


namespace vow::cast {
void Wake::draw(const Rig& rig,const Pose& pose,const Frame& base,const Foe& e,bool gentle){
    using namespace fx;
    const auto phase=pose.attack;
    const bool run=travelling(e.move),tide=e.kind==Kind::Oracle;
    const bool bull=e.kind==Kind::Warden,dog=e.kind==Kind::Hound;
    const bool ash=bull||dog||e.kind==Kind::Titan;
    const bool rose=e.kind==Kind::Reaper||e.kind==Kind::Harpy;
    const bool shade=e.kind==Kind::Seer;
    const float start=run?.435f:.274f,end=run?.82f:.758f;
    if(gentle||phase<start||phase>end||e.kind==Kind::Ward||e.bound){
        count=0;
        return;
    }
    const float duration=run?(dog?.105f:.089f):tide?.18f:.145f;
    const float clock=e.animClock,scale=base.y.len();
    const float gain=smooth((phase-start)*10)*smooth((end-phase)*8);
    Tap now;
    now.stamp=clock;
    if(dog||(bull&&run)){
        auto head=base*rig.socket(pose,"Focus");
        for(int i=0;i<2;++i){
            float s=i?1.f:-1.f;
            // Measured in the bind pose, relative to the facial socket.
            now.tip[i]=head(dog?P{s*.086f,-.006f,.042f}:P{s*.24f,.551f,-.01f});
        }
    }else if(e.kind==Kind::Titan){
        now.tip[0]=(base*rig.socket(pose,"Blast")).o;
        now.tip[1]=(base*rig.socket(pose,"Cinder")).o;
    }else if(e.kind==Kind::Harpy){
        now.tip[0]=(base*rig.socket(pose,run?"Claw0":"Fringe0")).o;
        now.tip[1]=(base*rig.socket(pose,run?"Claw1":"Fringe1")).o;
    }else if(e.kind==Kind::Reaper){
        now.tip[0]=(base*rig.socket(pose,"Tip")).o;
        now.tip[1]=(base*rig.socket(pose,"Arc")).o;
    }else if(e.kind==Kind::Regent&&(run||e.move==Move::Nova||e.move==Move::Orbit)){
        now.tip[0]=(base*rig.socket(pose,"Fringe0")).o;
        now.tip[1]=(base*rig.socket(pose,"Fringe1")).o;
    }else{
        now.tip[0]=(base*rig.socket(pose,"Hand0")).o;
        now.tip[1]=(base*rig.socket(pose,"Hand1")).o;
    }
    if(count){
        auto& last=path[count-1];
        // Recycled pool slot, jump across the room or rewind.
        if(kind!=e.kind||move!=e.move||clock<last.stamp||clock-last.stamp>duration||
           (last.tip[0]-now.tip[0]).len2()>sq(run?4.6f:2.69f))count=0;
    }
    kind=e.kind;move=e.move;
    while(count>1&&(count==int(path.size())||clock-path[1].stamp>duration)){
        std::move(path.begin()+1,path.begin()+count,path.begin());
        --count;
    }
    if(count==0||clock>path[count-1].stamp+.0001f)path[count++]=now;
    if(count<2)return;
    const Ink edge=color(tide?0xb5fff7:shade?0xffccff:rose?0xffc7cf:0xffe6a3,.84f,2.44f);
    const Ink body=color(tide?0x02dfe5:shade?0xa222ff:rose?0xf71053:ash?0xff4a09:0xffa306,.66f,1.76f);
    const float radius=scale*(dog?.031f:bull&&run?.049f:shade?.062f:.094f);
    for(int k=0;k<2;k++){
        float length=0;
        for(int j=1;j<count;j++)length+=(path[j].tip[k]-path[j-1].tip[k]).len();
        float light=gain*smooth(length/(scale*(run?1.19f:.762f)));
        if(light<.004f)continue;
        P old{},side{};
        float oldWeight=0;
        for(int j=0;j<count;j++){
            P tangent=path[std::min(j+1,count-1)].tip[k]-path[std::max(j-1,0)].tip[k];
            P normal=cross(tangent,toward).unit();
            if(normal.len2()<.5f)normal=screenUp;
            if(j&&dot(normal,side)<0)normal=-normal;
            float age=sat((clock-path[j].stamp)/duration);
            float weight=(1-age*age)*light;
            float spread=radius*(1-.78f*age);
            P point=path[j].tip[k]+Y*(age*age*radius*1.41f);
            P w=normal*spread;
            if(j){
                auto strip=[&](float a,float b,Ink left,Ink right){
                    quad(old+side*a,old+side*b,point+w*b,point+w*a,
                         alpha(left,oldWeight),alpha(right,oldWeight),
                         alpha(right,weight),alpha(left,weight));
                };
                strip(-1,-.217f,alpha(body,0),body);
                strip(-.217f,.218f,edge,edge);
                strip(.218f,1.73f,body,alpha(body,0));
                if(!dog)strip(1.13f,1.267f,alpha(edge,.58f),alpha(body,.12f));
            }
            old=point;side=w;oldWeight=weight;
        }
        flare(now.tip[k],radius*2.7f,alpha(edge,light*.51f));
    }
}
}
