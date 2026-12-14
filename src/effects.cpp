#include "effects.hpp"

namespace vow {
namespace {
using namespace fx;
const Ink danger={2.56f,.0f,.033f,.98f};
const Ink hot={4.55f,.461f,.067f,1};
const Ink pink={3.23f,.016f,.318f,1};
const Ink vio={1.28f,.009f,3.54f,1};
const Ink purple={.612f,.072f,1.95f,1};
const Ink sea={.043f,3.72f,2.38f,1};
const Ink ice={2.35f,5.25f,4.87f,1};
const Ink gleam={6.29f,3.16f,.357f,1};
const Ink sun={7.33f,5.42f,2.1f,1};

void diamond(P p,V axis,float size,Ink c){
    P a=lift(axis)*size,b=lift(axis.right())*size*.524f;
    quad(p-a,p+b,p+a,p-b,c);
}
// Every cleared seal kindles ten of the forty inlaid stones in the floor mosaic.
void seals(const Battle& world,bool mild){
    bool victory=world.result==Result::Victory;
    float charge=world.phase==Phase::Clear?smooth(world.phaseTime/world.clearDelay()):
                 (world.phase==Phase::Exits||world.phase==Phase::Crossing||world.phase==Phase::Shop||
                  (world.phase==Phase::Gift&&world.source!=Source::First))?1.f:
                 victory?smooth(world.ending*1.52f):0;
    float bound=(world.room.step()+charge)*10;
    if(bound<=0)return;
    float pulse=std::sin(charge*pi)*(mild?.42f:1);
    P center=Y*.019f;
    Ink glint=fade({1.63f,.58f,.093f,1},ice,pulse*.38f);
    for(int i=0;i<40;i++){
        float glow=sat(bound-i);
        if(glow<=0)continue;
        V v=dir((i+.5f)*pi/20);
        P o=center+lift(v*(world.room.realm()==0?4.68f:world.room.realm()==1?4.89f:5.22f));
        float ignite=sat(1-std::abs(i+.66f-bound)*.39f)*pulse;
        fx::glow(o,X*.426f,Z*.426f,alpha(gleam,glow*(.031f+.26f*ignite)));
        diamond(o,v,.107f,alpha(glint,glow*(.42f+.57f*ignite)));
        if(ignite>.03f)star(o+Y*.093f,.257f*ignite,alpha(sun,ignite));
    }
    float extent=tau*(bound*.025f);
    float inner=world.room.realm()==0?4.087f:world.room.realm()==1?4.401f:4.913f;
    band(center,inner,inner+.028f,alpha(glint,.19f+.49f*pulse),alpha(glint,.13f+.19f*pulse),0,extent,108);
    if(pulse>0){
        float r=.216f+charge*4.91f;
        band(center,r*.848f,r,alpha(gleam,0),alpha(gleam,.105f*pulse),0,tau,86);
        circle(center,r,.018f,alpha(gleam,.395f*pulse),88);
    }
}
void telegraph(P p,float r,float q,bool summon=false){
    Ink base=summon?purple:danger;
    Ink edge=summon?vio:hot;
    // Keep the exact outer edge saturated. The centre is often shared
    // by a second warning, player effects and the contact shadow.
    float power=summon?.074f+.087f*q:.095f+.116f*q;
    disc(p,r,alpha(base,power),52);
    band(p,r*.74f,r,alpha(base,0),alpha(base,.126f+.083f*q),0,tau,64);
    circle(p,r,.121f,alpha({.019f,0,.006f,1},.93f),64);
    circle(p,r,.062f,fade(base,edge,q),64);
    circle(p,r*.91f,.02f,alpha(edge,.657f),64);
    band(p,r*(1-q)*.763f,r*.928f,alpha(edge,.083f*q),alpha(edge,0));
    circle(p,r*(.945f-.839f*q),.033f+q*.029f,alpha(edge,.76f));
    for(int i=0;i<8;i++){
        V n=dir(i*pi/4);
        diamond(p+lift(n)*r*.938f,n,.125f+.036f*q,edge);
    }
    if(!summon){
        for(int i=0;i<4;i++){
            P a=lift(dir(i*pi*.5f+.7854f));
            stroke(p+a*.138f,p+a*.419f,.032f,fade(danger,hot,q));
        }
    }
}
void tell(const Foe& e,float t,const cast::Marks& mark,bool mild){
    float p=e.progress();
    P o=lift(e.pos,.044f);
    if(e.state==State::Arrival){
        if(e.time<0)return;
        float r=e.boss()?1.64f:.844f;
        Ink c=e.kind==Kind::Seer||e.kind==Kind::Ward?vio:e.kind==Kind::Oracle?sea:
              e.kind==Kind::Regent?gleam:e.kind==Kind::Harpy||e.kind==Kind::Reaper?danger:hot;
        circle(o,r*fall(2.2f*p),.063f,alpha(c,1-p*p),32);
        band(o,.12f,r*1.07f,alpha(c,.07f),alpha(c,.38f*(1-p)),0,tau,32);
        if(e.kind==Kind::Warden||e.kind==Kind::Hound||e.kind==Kind::Titan){
            const float landing=sat((p-.432f)/.399f);
            if(landing>0&&landing<1){
                const float end=r*(.37f+1.013f*fall(landing));
                band(o,end-.16f*r,end,alpha(c,0),alpha(gleam,.61f*(1-landing)),0,tau,32);
            }
        }
        float h=std::sin(p*pi)*1.764f;
        for(int j=0;j<12;j++){
            V n=dir(t*1.43f+tau*j/12);
            P a=o+lift(n)*(r*.916f),b=a+Y*h*(1+.37f*std::cos(j*1.1f));
            P w=lift(n.right())*.088f;
            tri(a+w,a-w,b,alpha(c,1-p),alpha(c,1-p),alpha(c,0));
        }
        return;
    }
    if(e.state==State::Rush){
        P d=lift(e.facing),side=lift(e.facing.right());
        for(float s:{-1.f,1.f}){
            P a=o+side*(s*e.radius*.781f)+Y*.439f;
            if(mild||!mark.visible){
                tri(a+side*.119f,a-side*.119f,a-d*(1.09f*e.size),hot,danger,alpha(danger,0));
                continue;
            }
            // Skimming fragments lift either side of the charge. The bright
            // trails themselves are attached to the animated silhouette.
            const float light=smooth(p*7)*smooth((1-p)*6);
            const auto ink=e.kind==Kind::Harpy||e.kind==Kind::Reaper?danger:hot;
            for(int j=0;j<(e.boss()?11:5);j++){
                float u=frac(e.animClock*5.603f+j*.618f+.275f*s);
                float r=.051f+.161f*sq(std::sin(j*3.771f));
                float amp=std::sin(u*pi);
                P q=o+side*(s*(e.radius*(.745f+.55f*u)))+
                    (Y*(.063f+amp*1.72f*r)-d*(u*(1.279f+2.01f*r)))*e.size;
                P tangent=side*(-.311f*s)+d+Y*(.31f*(u-.48f));
                spark(q,tangent*r,cross(toward,tangent)*r*.138f,alpha(ink,light*amp),alpha(danger,0),1.81f);
            }
        }
        return;
    }
    if(e.state!=State::Windup)return;
    V n=e.facing;
    P side=lift(n.right()),f=lift(n);
    switch(e.move){
    case Move::Bite:case Move::Dive:case Move::Dash:{
        P end=lift(e.dest,.044f);
        float w=laneWidth(e);
        P a=side*w,edge=f*.048f;
        quad(o+a,o-a,end-a,end+a,alpha(danger,.149f+.112f*p));
        P cap=mix(o,end,p);
        quad(o+a,o-a,cap-a,cap+a,alpha(hot,.091f));
        for(float s:{-1.f,1.f}){
            stroke(o+a*s,end+a*s,.062f,{.073f,.001f,.007f,.76f});
            stroke(o+a*s,end+a*s,.035f,danger);
            stroke(o+a*s,cap+a*s,.037f,hot);
        }
        band(end,w-.033f,w+.033f,hot,hot,n.angle()-pi*.5f,pi,18);
        for(int i=0;i<3;i++){
            float q=.78f-.208f*i;
            P c=mix(o,end,q+.062f*frac(p*2));
            P a0=c-f*.238f-side*w*.42f,a1=c-f*.238f+side*w*.42f;
            Ink col=alpha(hot,p<q?.67f:.948f);
            quad(a0,c,c-edge*2,a0-edge*2,col);
            quad(a1,c,c-edge*2,a1-edge*2,col);
        }
        break;
    }
    case Move::Surge:
        for(int i=0;i<3;i++){
            float q=frac(p*1.63f+i/3.f);
            circle(o,.96f+q*2.96f,.052f,alpha(hot,1-q));
        }
        circle(o,.871f,.08f,danger);
        break;
    case Move::Hammer:case Move::Quake:case Move::Sweep:
        telegraph(lift(e.dest,.036f),areaRadius(e),p);
        break;
    case Move::Fan:{
        int count=e.boss()?(e.angry?5:4):e.elite?2:1;
        for(int i=-count;i<=count;i++){
            V n1=n.rot(i*.246f);
            P d=lift(n1);
            P a=o+d*.52f,b=o+d*7.7f,w=lift(n1.right())*(.076f+.032f*p);
            quad(a-w,a+w,b+w,b-w,alpha(vio,.53f),alpha(vio,.53f),alpha(vio,.043f),alpha(vio,.043f));
            stroke(a,a+d*(1.32f+3.9f*p),.019f,alpha(vio,.83f));
            diamond(a+d*(1.32f+3.9f*p),n1,.163f,vio);
        }
        band(o,.89f,.93f,vio,vio,n.angle()-pi*p,tau*p,42);
        break;
    }
    case Move::Nova:case Move::Orbit:{
        int count=e.angry?18:13;
        circle(o,1.59f,.04f,hot);
        circle(o,1.59f*p,.079f,danger);
        for(int i=0;i<count;i++){
            V d=n.rot(i*tau/count);
            P a=o+lift(d*1.19f),b=o+lift(d*(2.68f+2.01f*p)),w=lift(d.right()*.074f);
            tri(a+w,a-w,b,alpha(hot,.73f),alpha(hot,.73f),alpha(hot,.03f));
            diamond(o+lift(d)*(1.56f+.456f*p),d,.208f,hot);
        }
        break;
    }
    default:break;
    }
    P peak=mark.visible?mark.crown:o+Y*(e.kind==Kind::Hound?1.57f:e.kind==Kind::Seer?2.86f:e.boss()?5.26f:3.37f);
    Ink warn=e.kind==Kind::Seer?vio:hot;
    if(p>.59f){
        float pulse=fall((p-.59f)*7);
        flare(peak,.334f*pulse,alpha(warn,.49f));
        spark(peak,screenUp*.235f*pulse,screenRight*.077f,fade(warn,sun,p),warn,.61f);
        star(peak-screenUp*.232f,.068f,warn);
    }
}
void comet(const Bolt& b){
    P p=lift(b.pos,b.ally?1.09f:.866f+.049f*std::sin(b.age*9));
    P d=lift(b.vel.unit()),a=cross(d,toward).unit();
    if(b.shot==Shot::Wheel){
        float turn=b.age*22.f;
        Ink c=b.returning?ice:gleam;
        band(p,.33f,1.02f,alpha(sea,0),alpha(sea,.36f));
        circle(p,.98f,.062f,c);
        circle(p,.72f,.043f,sea);
        for(int j=0;j<8;j++){
            float phase=turn+j*tau/8;
            P ray=lift(dir(phase));
            P tip=lift(dir(phase+.19f));
            tri(p+ray*.68f,p+ray*1.03f,p+tip*1.26f,sea,c,sun);
            band(p,.89f,1.16f,alpha(c,0),alpha(c,.48f),phase,.28f,5);
        }
        spark(p,lift(dir(turn))*.81f,lift(dir(turn+pi/2))*.15f,ice,sea,.68f);
        star(p,.42f,sun);
        return;
    }
    if(b.shot==Shot::Guard){
        float q=b.age*31;
        P side=lift(b.vel.unit().right());
        for(int j=-12;j<=12;j++){
            float f=j/12.f;
            P base=p+side*(1.72f*f)-d*(.89f*f*f)-Y*.77f;
            float size=(1.61f+.26f*std::cos(q+j*4.3f))*(1-.45f*std::abs(f));
            tri(base-side*.21f,base+side*.21f,base+Y*(size*1.4f)-d*.98f,
                alpha(hot,.65f),alpha(gleam,.49f),alpha(hot,0));
            spark(base+Y*.64f,Y*size*.48f,side*.13f,gleam,alpha(hot,.02f),.51f);
        }
        star(p,.61f,sun);
        return;
    }
    if(b.shot==Shot::Comet){
        float length=std::min(b.age*27,3.8f);
        spark(p,d*.96f,a*.257f,ice,vio,.579f);
        tri(p+a*.138f,p-a*.138f,p-d*length,sea,ice,alpha(vio,0));
        spark(p-d*.52f,a*.47f,d*.106f,sun,gleam);
        for(float side:{-1.f,1.f}){
            P edge=p-d*.43f+a*.23f*side;
            tri(edge,edge+a*.078f*side,p-d*length+a*.16f*side,ice,vio,alpha(sea,0));
        }
        return;
    }
    if(b.shot==Shot::Crescent){
        Ink edge={4.9f,1.14f,5.6f,1},faint={.679f,.069f,2.39f,0};
        P s=lift(b.vel.unit().right());
        P last{},inside{};
        Ink c{};
        for(int j=0;j<=28;j++){
            float x=j/14.f-1;
            P pt=p+s*(x*1.42f)+d*(.383f-1.142f*sq(x))+Y*(.433f*x);
            P base=pt-d*(.781f*(1-sq(x))+.019f);
            Ink bright=alpha(edge,1-sq(x));
            if(j)quad(last,pt,base,inside,c,bright,faint,faint);
            last=pt;inside=base;c=bright;
        }
        spark(p,d*.72f,a*.133f,ice,edge);
        return;
    }
    if(b.ally&&b.shot!=Shot::Lance){
        Ink c=b.shot==Shot::Counter?Ink{5.7f,1.975f,.117f,1}:b.shot==Shot::Knife?pink:Ink{.115f,1.725f,2.77f,1};
        tri(p+a*.138f,p-a*.138f,p-d*1.05f,c,c,alpha(c,0));
        spark(p,d*.538f,a*.143f,ice,c,.57f);
        glow(p,d*.79f,a*.31f,alpha(c,.53f));
        return;
    }
    if(b.ally){
        float tail=std::min(b.age*27,3.56f);
        for(int i=0;i<4;i++){
            float s=i%2==0?1.f:-1.f;
            P origin=p+a*(s*(i<2?.114f:.226f));
            P b0=origin-d*tail;
            quad(origin,origin-a*(s*.081f),b0-a*(s*.011f),b0,gleam,sun,alpha(gleam,0),alpha(hot,0));
        }
        tri(p+a*.244f,p-a*.244f,p-d*tail,sun,gleam,alpha(hot,0));
        spark(p,d*.954f,a*.239f,sun,gleam,.91f);
        for(float s:{-1.f,1.f}){
            P wing=p-d*.58f+a*s*.604f;
            tri(p+d*.302f,p-d*.174f,wing,gleam,hot,sun);
            tri(p-d*.06f,p-d*.446f,wing-d*.316f,gleam,hot,gleam);
        }
        glow(p,d*1.27f,a*.59f,alpha(gleam,.33f));
        star(p,.716f,sun);
        return;
    }
    Ink c=b.solar?hot:vio;
    float r=b.radius;
    P o=lift(b.pos,.035f);
    glow(o,X*.42f,Z*.34f,alpha(c,.46f));
    tri(p+a*r,p-a*r,p-d*1.23f,c,c,alpha(c,0));
    flare(p,r*2.83f,alpha(c,.476f));
    glow(p,screenRight*r,screenUp*r,{.025f,.004f,.036f,1});
    for(int i=0;i<14;i++){
        V v=dir(i*tau/14+b.age*6),v2=dir((i+1)*tau/14+b.age*6);
        P a1=screenRight*v.x+screenUp*v.z,b1=screenRight*v2.x+screenUp*v2.z;
        quad(p+a1*r,p+b1*r,p+b1*r*.61f,p+a1*r*.61f,c,c,sun,sun);
    }
    spark(p,screenUp*r*.98f,screenRight*r*.61f,sun,c);
}
}
void Effects::build(){
    fragments.build();
    if(!particles.build())wi::backlog::post("GPU impact atlases unavailable, using mesh effects alone.",wi::backlog::LogLevel::Warning);
    motes.reserve(1200);pulses.reserve(100);
    for(auto& id:lamps)id=lamp({},0xffffff,0,4,.63f);
}
void Effects::reset(){
    fragments.reset();
    particles.reset();
    motes.clear();pulses.clear();footfall=false;
}
void Effects::light(P pos,Hue h,float power,float radius){
    if(active==int(lamps.size()))return;
    Id id=lamps[active++];
    auto& l=*stage().lights.GetComponent(id);
    l.color=xyz(linear(h));l.intensity=power*sight.opacity(pos,.43f);l.range=radius;
    place(id,move(pos));
}
void Effects::emit(const Signal& s,bool reduced){
    int n=0;
    float life=.58f;
    Ink tint=gleam;
    float spread=1,height=1;
    switch(s.type){
    case Cue::Foot:pendingStep=s;footfall=true;return;
    case Cue::Impact:case Cue::LanceHit:
        n=int(s.size*20);spread=1.38f*s.size;
        height=s.kind==Kind::Hound?.836f:s.kind==Kind::Titan?1.44f:s.kind==Kind::Regent?1.93f:1.28f;
        break;
    case Cue::Vanquish:
        n=int(35*s.size);tint=s.kind==Kind::Seer?vio:hot;
        if(s.kind==Kind::Oracle)tint=ice;
        if(s.kind==Kind::Regent)tint=gleam;
        spread=2*s.size;life=1.09f;
        break;
    case Cue::Wall:
        n=27;spread=1.59f;tint=gleam;height=.83f;life=.593f;
        break;
    case Cue::Hurt:n=21;tint=pink;spread=1.53f;break;
    case Cue::Dash:n=29;tint=sea;spread=.74f;life=.352f;break;
    case Cue::Evade:n=12;tint=sea;spread=1.42f;life=.68f;break;
    case Cue::Lance:n=17;spread=1.19f;life=.37f;break;
    case Cue::Smash:n=int(14*s.size);tint=hot;spread=s.size;life=.73f;height=.18f;break;
    case Cue::Pounce:case Cue::Spawn:
        n=13;tint=s.kind==Kind::Seer||s.kind==Kind::Ward?vio:s.kind==Kind::Oracle?sea:
                  s.kind==Kind::Regent?gleam:s.kind==Kind::Harpy||s.kind==Kind::Reaper?danger:hot;
        height=.13f;life=.42f;break;
    case Cue::Cast:tint=s.kind==Kind::Seer?vio:hot;n=11;break;
    case Cue::Spark:n=7;tint=s.kind==Kind::Seer?vio:gleam;break;
    case Cue::Parry:n=13;tint=sea;break;
    case Cue::Fury:n=57;tint=hot;spread=2.86f;life=1.48f;break;
    case Cue::Clear:n=22;tint=sea;life=1.12f;break;
    case Cue::Win:n=71;tint=gleam;life=1.16f;spread=2.06f;break;
    case Cue::Arc:n=6;tint=vio;life=.241f;break;
    case Cue::Vortex:n=21;tint=vio;life=.496f;spread=2.f;break;
    case Cue::Blossom:n=21;tint=pink;life=.464f;spread=1.28f;break;
    case Cue::Flourish:n=9;tint=sea;life=.361f;break;
    case Cue::Strike:case Cue::Slice:n=7;tint=pink;life=.353f;break;
    case Cue::Blaze:n=17;tint=hot;life=.56f;break;
    case Cue::Frost:life=.792f;tint=ice;n=26;break;
    case Cue::Shard:n=4;tint=s.value==2?sea:ice;life=.247f;break;
    case Cue::Burst:case Cue::Invoke:
        tint=color(patron(House(s.value)).color,1,2.2f);
        n=s.type==Cue::Burst?22:47;spread=1.84f;life=s.type==Cue::Burst?.516f:1.04f;break;
    case Cue::WardBreak:n=39;tint=gleam;life=.628f;spread=2.24f;break;
    case Cue::Sliver:n=5;tint=ice;life=.457f;break;
    case Cue::FireTick:n=3;tint=hot;life=.434f;break;
    case Cue::Charge:case Cue::Revive:case Cue::Protect:
        n=25;tint=s.type==Cue::Protect?ice:sea;life=.87f;break;
    case Cue::Heal:n=s.value>=4?19:3;tint=sea;life=.68f;break;
    case Cue::Collect:n=4;tint=gleam;life=.658f;break;
    case Cue::Crush:n=reduced?4:9;tint=gleam;life=.54f;height=.607f;break;
    case Cue::Blink:n=27;tint=ice;life=.56f;spread=1.81f;break;
    case Cue::Accept:n=22;tint=color(patron(giftInfo(Gift(s.value)).house).color,1,2);life=.78f;break;
    case Cue::Shower:case Cue::Knives:n=7;tint=gleam;life=.27f;break;
    case Cue::Lose:n=36;tint=pink;life=.61f;spread=.86f;break;
    default:return;
    }
    particles.emit(s,height);
    fragments.burst(s,reduced);
    pulses.push_back({s,0,life});
    if(motes.size()>=1024)return;
    for(int i=0;i<n&&motes.size()<1024;++i){
        V d=dir(dice.unit()*tau);
        P p=lift(s.pos+d*dice.range(.02f,.293f),height+dice.sym()*.186f);
        P v=lift(d*dice.range(1.02f,5.88f)*spread,dice.range(-1.25f,4.99f));
        float dur=dice.range(.146f,.471f);
        float size=dice.range(.014f,.039f);
        float drag=2.96f,gravity=10.f;
        bool shard=false;
        Ink c=(i%5==1?sun:tint);
        if(s.type==Cue::Impact||s.type==Cue::LanceHit){
            v+=lift(s.dir)*dice.range(1,4.88f);
            if(i%3==0)c=ice;
        }else if(s.type==Cue::Wall){
            // Fragments rebound into the court instead of disappearing into stone.
            float speed=dot(v.flat(),s.dir);
            if(speed<0)v+=lift(s.dir)*(-2*speed);
            v+=lift(s.dir)*1.61f;
            shard=i%3==0;
            if(shard){size*=3.2f;c={.094f,.046f,.064f,1};}
            dur*=1.33f;v.y+=1.17f;gravity=19.8f;
        }else if(s.type==Cue::Vanquish||s.type==Cue::Smash||s.type==Cue::Crush){
            shard=i%3==0;
            if(shard){size*=2.62f;c={.042f,.019f,.031f,1};}
            dur*=1.62f;v.y+=dice.range(.55f,4.33f);gravity=18.4f;
        }else if(s.type==Cue::Dash){
            p.y=dice.range(.24f,1.59f);
            v+=lift(-s.dir)*dice.range(1.96f,4.21f);gravity=2;
        }else if(s.type==Cue::Clear||s.type==Cue::Win){
            dur*=2.52f;gravity=-1.24f;drag=3.46f;
            if(s.type==Cue::Win){v.y+=1.3f;size*=1.24f;}
        }
        motes.push_back({p,v,0,dur,size,drag,gravity,c,shard});
    }
}
// The combat event identifies a boot. Wait for the skinning pose, so fine
// dust comes from the actual tread even when strafing, turning or braking.
void Effects::groundContact(const P (&boots)[2],int realm,bool mild){
    if(!footfall)return;
    footfall=false;
    const auto& e=pendingStep;
    const bool landing=e.size>1;
    const P sole=boots[e.value?1:0];
    if(sole.y>.145f||e.size<.32f||motes.size()>=900)return;
    particles.contact(sole,realm,landing);
    const int count=landing?9:e.size>.79f?4:2;
    const Ink dust=realm==1?Ink{.17f,.49f,.59f,.24f}:realm==2?Ink{.59f,.38f,.66f,.22f}:
                            Ink{.59f,.32f,.176f,.24f};
    const Ink light=landing?sea:realm==1?ice:realm==2?vio:hot;
    for(int i=0;i<count;i++){
        const bool haze=i%3==0;
        const V v=dir(footDust.unit()*tau);
        const V wake=v*(landing?1.95f:.763f)-e.dir*(landing?.73f:1.02f);
        const P start=lift(sole.flat()+v*footDust.range(.03f,.124f),.048f);
        const float strength=(mild?.56f:1.f)*e.size;
        if(haze){
            motes.push_back({start,lift(wake,footDust.range(.33f,.98f)),0,
                footDust.range(.216f,.395f),.19f+.128f*e.size,4.7f,-.21f,alpha(dust,strength),false,true});
        }else{
            motes.push_back({start,lift(wake*footDust.range(.68f,1.53f),footDust.range(.58f,2.4f)),
                0,footDust.range(.126f,.244f),footDust.range(.009f,.019f),2.72f,10.6f,
                alpha(i%2?light:gleam,strength*.54f),false});
        }
    }
}

void Effects::update(float dt,const Chamber& room){
    fragments.advance(dt,room);
    particles.advance(dt);
    for(auto& m:motes){
        m.age+=dt;
        m.velocity*=std::exp(-m.drag*dt);
        m.velocity.y-=m.gravity*dt;
        m.pos+=m.velocity*dt;
        if(m.pos.y<.024f){
            m.pos.y=.024f;m.velocity.y*=-.42f;
        }
    }
    motes.erase(std::remove_if(motes.begin(),motes.end(),[](auto& m){return m.age>=m.ttl;}),motes.end());
    for(auto& pulse:pulses)pulse.age+=dt;
    pulses.erase(std::remove_if(pulses.begin(),pulses.end(),[](auto& p){return p.age>=p.duration;}),pulses.end());
}

void Effects::draw(const Battle& world,bool mild,bool photo,bool solo,bool floorSeals){
    active=0;
    mild|=photo;
    if(floorSeals)seals(world,mild);
    if(solo){
        // Hide transient lights along with their sources. Leave every pulse
        // and particle at the frozen time so toggling back restores the shot.
        for(auto id:lamps)stage().lights.GetComponent(id)->intensity=0;
        return;
    }
    if(world.finale()>=0)finishGuardian(world,mild);
    else magic(world,mild);
    if(!photo){
        if(world.phase==Phase::Fight)for(const auto& e:world.foes)if(e.alive())tell(e,world.clock,marks[e.id],mild);
        for(const auto& m:world.marks)if(m.active)
            telegraph(lift(m.pos,.047f),m.radius,m.time/m.delay,true);
    }
    for(auto& b:world.bolts)if(b.life>0){
        comet(b);
        if(b.shot==Shot::Lance)light(lift(b.pos,.95f),0xffcf48,6.42f,5.51f);
        else if(!b.ally&&active<5)light(lift(b.pos,.686f),b.solar?0xff391e:0xc53aff,1.1f,2.38f);
    }
    for(auto& p:pulses){
        float u=p.progress(),a=1-u,d=fall(u),power=mild?.41f:1;
        auto& s=p.signal;
        P o=lift(s.pos,.058f);
        switch(s.type){
        case Cue::Wall:{
            float strength=sq(sat(1-u*1.93f))*power;
            if(strength<=0)break;
            float radius=.21f+1.62f*fall(u*2.7f);
            float start=s.dir.angle()-1.36f;
            band(o,radius*.58f,radius,alpha(hot,0),alpha(gleam,.49f*strength),start,2.72f,26);
            band(o,radius-.043f,radius,alpha(gleam,strength),alpha(sun,strength),start,2.72f,26);
            P c=o+Y*.88f+toward*.42f;
            star(c,1.15f*strength,alpha(sun,strength));
            for(int j=-3;j<=3;++j){
                P ray=lift(s.dir.rot(j*.35f))+Y*(.37f+.58f*std::cos(j*3.86f));
                P side=cross(toward,ray).unit()*.043f*strength;
                tri(c-side,c+side,c+ray*radius,alpha(gleam,strength),alpha(sun,strength),alpha(hot,0));
            }
            light(c,0xff9832,9.3f*strength,4.1f);
            break;
        }
        case Cue::Impact:case Cue::LanceHit:case Cue::Hurt:{
            float v=1-sat(u*3.46f);
            if(v<=0)break;
            P center=lift(s.pos,s.kind==Kind::Hound?.94f:s.kind==Kind::Regent?1.87f:1.31f)+toward*.36f;
            const bool hurt=s.type==Cue::Hurt;
            const float clarity=sight.opacity(center,hurt?.68f:.33f);
            const float radius=s.size*v*power*(.56f+.44f*clarity);
            Ink c=hurt?pink:s.type==Cue::Impact?sea:gleam;
            // A short white core with a thin, directional spray. A hit
            // always breaks away from its source, even on a diagonal.
            const P force=lift(s.dir);
            const P axis=(screenRight*dot(force,screenRight)+screenUp*dot(force,screenUp)).unit();
            const P side=cross(toward,axis).unit();
            star(center,radius*.45f,alpha(sun,v*clarity));
            for(int j=-1;j<=1;++j){
                const P ray=axis*std::cos(j*.54f)+side*std::sin(j*.54f);
                const P edge=cross(toward,ray)*radius*(j?.023f:.047f);
                const P base=center+ray*radius*(.07f+.41f*(1-v));
                tri(base-edge,base+edge,base+ray*(radius*(j?.81f:1.29f)),
                    alpha(sun,clarity*v),alpha(c,clarity*v),alpha(c,0));
            }
            flare(center,.74f*radius,alpha(c,.35f*v*clarity));
            light(center,hurt?0xff172c:0xffbd56,(photo?1.57f:4.29f)*v*power,3.8f);
            break;
        }
        case Cue::Dash:{
            V stop=world.room.resolve(s.pos+s.dir*4.06f,heroRadius);
            P end=lift(p.age<dashTime?world.hero.pos:stop,.09f);
            V sd=s.dir.right();
            P side=lift(sd),f=lift(s.dir);
            for(int j=0;j<7;j++){
                float h=.06f+.206f*j;
                P shift=side*(.357f*std::sin(j*3.1f+1.57f)) +Y*h;
                P tail=o+shift+f*(.57f*std::cos(j*4.63f));
                P head=end+shift-f*.12f;
                Ink c=alpha(j%2?sea:ice,a*a*.817f);
                tri(head+Y*.077f,head-Y*.077f,tail,c,c,alpha(c,0));
            }
            quad(o+side*.556f,o-side*.556f,end-side*.416f,end+side*.416f,
                alpha(sea,0),alpha(sea,0),alpha(sea,.336f*a),alpha(sea,.336f*a));
            for(float q:{-1.f,1.f}){
                for(int j=0;j<3;j++){
                    float k=.13f+.205f*j;
                    P center=mix(o,end,fall(k))+Y*(.37f+.13f*j);
                    P root=center+side*(q*.18f);
                    P tip=center+side*(q*(1.12f-.16f*j)*fall(2.4f*u))-f*(.81f+.25f*j)+Y*.67f;
                    P shoulder=mix(root,tip,.38f)+Y*.21f+f*.08f;
                    Ink edge=alpha(sea,sq(a)*.67f);
                    tri(root,shoulder,tip,alpha(ice,a*.8f),edge,alpha(sea,0));
                    tri(root,tip,mix(root,tip,.52f)-Y*.14f,edge,alpha(sea,0),alpha(sea,0));
                }
            }
            circle(o,.57f+d*.377f,.041f*a,alpha(sea,a*.58f));
            break;
        }
        case Cue::Evade:
            band(o,d*1.93f,d*1.93f+a*.161f,alpha(ice,0),alpha(sea,a*.68f));
            break;
        case Cue::Smash:{
            float r=s.size*(.21f+.882f*fall(sat(u*2.21f)));
            float opacity=sq(a)*power;
            Ink c=s.value==1?vio:hot;
            band(o,r*.77f,r,alpha(c,0),alpha(c,.721f*opacity));
            circle(o,r,.064f,alpha(gleam,opacity*.679f));
            glow(o,X*r,Z*r,alpha(c,opacity*.575f));
            for(int j=0;j<13;j++){
                P n=lift(dir(j*tau/13));
                P v=cross(Y,n);
                P c0=o+n*r*.131f,c1=o+n*r*(.91f+.08f*std::cos(float(j)));
                P mid=mix(c0,c1,.591f)+v*r*.079f;
                tri(c0-v*.036f,c0+v*.046f,mid,alpha(gleam,opacity));
                tri(mid-v*.054f,mid+v*.024f,c1,alpha(c,opacity));
                tri(c1+v*.111f,c1-v*.13f,c1+n*.132f+Y*(1.281f*opacity),
                    alpha(c,.69f*opacity),alpha(c,.69f*opacity),alpha(c,0));
            }
            light(o+Y*.83f,s.value==1?0xb524ff:0xff5d12,8.36f*opacity,r+1.46f);
            break;
        }
        case Cue::Vanquish:{
            Ink c=s.kind==Kind::Seer?vio:s.kind==Kind::Oracle?sea:s.kind==Kind::Regent?gleam:hot;
            P p=o+Y*.69f*s.size;
            float r=sat(1-u*2.7f)*s.size;
            glow(o,X*(1.008f*s.size),Z*(.82f*s.size),{.002f,.003f,.014f,.79f*a},24);
            if(r<=0)break;
            glow(p,screenRight*.86f*r,screenUp*1.41f*r,alpha(c,.39f*power));
            star(p,r*.686f,alpha(gleam,.74f*a));
            float rim=fall(sat(u*2.7f))*1.41f*s.size;
            band(o,rim,rim+r*.164f,alpha(c,0),alpha(c,r*.39f));
            for(int j=0;j<12;j++){
                V n=dir(tau*j/12+.537f);
                P root=o+lift(n)*(.48f*s.size)+Y*.31f;
                P tip=root+lift(n)*(.37f*r)+Y*r*(.88f+.35f*std::sin(j*3.48f+2));
                P side=lift(n.right())*.14f*r;
                tri(root+side,root-side,tip,alpha(c,.64f),alpha(gleam,.82f),alpha(c,0));
            }
            break;
        }
        case Cue::Fury:
            band(o,d*8.15f,d*8.15f+a*.32f,alpha(danger,0),alpha(hot,a*.543f));
            break;
        case Cue::Clear:
            circle(o,.46f+d*1.3f,.027f,alpha(sea,a));
            break;
        case Cue::Win:{
            float r=10.4f*fall(u);
            band(o,r*.84f,r,alpha(gleam,0),alpha(gleam,.18f*a*power),0,tau,96);
            circle(o,r,.045f*a,alpha(sun,a*.69f*power),96);
            light(o+Y*2.93f,0xffd989,17*std::sin(pi*u)*power,8.2f);
            break;
        }
        case Cue::Lose:
            glow(o,X*(d*2.24f),Z*(d*1.72f),{.055f,.002f,.023f,.81f});
            break;
        default:break;
        }
    }
    for(size_t i=active;i<lamps.size();i++)stage().lights.GetComponent(lamps[i])->intensity=0;
    for(auto& m:motes){
        float f=1-m.age/m.ttl;
        Ink c=alpha(m.tint,(1-sq(1-f))*sight.opacity(m.pos,m.shard?.76f:.32f));
        P along=m.velocity*.029f+screenUp*.019f;
        P wide=cross(along,toward).unit()*m.width*(.38f+.62f*f)*(photo?.58f:1.f);
        if(m.smoke){
            float radius=m.width*(1-.66f*f*f);
            glow(m.pos,screenRight*radius,screenUp*(radius*.54f),alpha(c,f),9);
        }else if(m.shard){
            P p=m.pos;
            P w=wide*(1.21f+std::sin(12*m.age));
            tri(p+along,p-w,p+w,c,c,fade(c,hot,.45f));
            tri(p-along,p-w,p+w,c);
        }else spark(m.pos,along*.53f,wide,c,alpha(c,0),2.3f);
    }
}
}
