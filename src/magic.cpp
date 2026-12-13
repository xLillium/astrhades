#include "effects.hpp"

namespace vow {
namespace {
using namespace fx;
const Ink sky={.27f,2.77f,3.54f,1},ice={2.01f,4.35f,4.98f,1},gold={4.61f,2.17f,.27f,1};
const Ink flicker={3.23f,.128f,.017f,1},petal={2.73f,.08f,.819f,1};
const Ink mystic={1.41f,.317f,3.631f,1},green={.15f,2.17f,.59f,1};

void streak(P a,P b,float width,Ink color){
    P side=cross(b-a,toward).unit()*width;
    quad(a+side,b+side,b-side,a-side,color);
}
void arc(P from,P to,float age,int seed,bool hot,float power){
    Dice rng{uint32_t(seed+1)*555571u};
    Ink c=hot?gold:mystic;
    P side=cross(to-from,toward).unit();
    float width=(.023f+.031f*power)*(1-age);
    int count=int((to-from).len()*2)+5;
    P last=from;
    for(int j=1;j<=count;j++){
        float f=j/float(count);
        P p=mix(from,to,f)+(side*rng.sym()*.295f+screenUp*rng.sym()*.18f)*std::sin(f*pi);
        streak(last,p,width*4.44f,alpha(c,.25f*(1-age)));
        streak(last,p,width,alpha(ice,1-age));
        if(j%3==1){
            P tip=p+(to-from).unit()*.6f+side*(rng.sym()*.68f);
            streak(p,tip,width*.61f,alpha(c,.822f*(1-age)));
        }
        last=p;
    }
    star(to,.667f*(1-age),alpha(ice,1-age));
}
void wave(P o,float radius,Ink tint,float u,float power){
    float s=1-u;
    float r=radius*(.21f+.826f*fall(sat(u*1.6f)));
    band(o,r*(.79f-.15f*s),r,alpha(tint,0),alpha(tint,.37f*s*power));
    circle(o,r,.021f+.044f*s,alpha(tint,.92f*s*power));
    for(int j=0;j<12;j++){
        P n=lift(dir(j*tau/12+u*.44f));
        P v=cross(Y,n);
        P p=o+n*r*.946f;
        spark(p,n*.37f*s,v*.09f*s,alpha(tint,s),alpha(tint,.41f*s));
    }
}

void omenLane(const Battle& world,bool mild,int lane){
    const auto& o=world.omen;
    float t=o.localAge(lane);
    if(t<0||t>=o.tell+o.duration)return;
    const bool live=t>=o.tell;
    const bool surf=o.type==Hazard::Surge,ray=o.type==Hazard::Eclipse;
    float strength=mild?.67f:1;
    auto threat=world.danger(0,lane);
    P a=lift(threat.a,.086f),b=lift(threat.b,.086f),d=(b-a).unit();
    P n=cross(Y,d),side=n*threat.radius;
    Ink edge=surf?sky:ray?petal:flicker;
    Ink fire=surf?ice:gold;
    float q=sat(t/o.tell);
    float fade=smooth((o.duration+o.tell-t)*5.7f);
    quad(a+side,b+side,b-side,a-side,alpha(Ink{.795f,.009f,.019f,1},(.16f+.27f*q)*fade));
    for(float s:{-1.f,1.f}){
        P v=side*s;
        stroke(a+v,b+v,.065f,alpha({.052f,.004f,.02f,1},fade*.91f));
        stroke(a+v,b+v,.033f,alpha({3.85f,.123f,.067f,1},fade));
        if(!live)stroke(a+v*(1-q),b+v*(1-q),.026f,alpha(fire,.68f));
    }
    const int count=int((b-a).len()*3.26f);
    P prev=a,lastCrest=a+Y*.68f;
    for(int i=1;i<=count;i++){
        float f=i/float(count);
        P p=mix(a,b,f);
        float h=std::sin(f*53.47f+t*12)*.5f+.5f;
        float offset=std::sin(i*25.062f+t*.3f);
        P next=p+n*(surf?.12f*h:ray?0:.131f*offset);
        if(!live){
            stroke(prev,next,.052f,alpha(edge,.361f+.53f*q));
            if(i%5==1){
                P travel=ray&&f<.5f?-n:n;
                float r=frac(t*1.713f+f*3);
                P v=p+travel*(.26f+.484f*r);
                float sh=surf?1:ray?.8f:0;
                if(sh>0){
                    for(float k:{-1.f,1.f})stroke(v,v+d*k*.23f-travel*.22f,.038f,alpha(fire,.95f-.26f*r));
                }else spark(v,p-v,d*.123f,fire,edge);
            }
        }else if(surf){
            float surge=sat((t-o.tell)*6.8f)*fade;
            float wavelet=std::sin(f*17.f-t*6.28f)*.136f+h*.19f;
            P top=next+Y*((.602f+wavelet+.105f*offset)*surge)+n*(.143f+.164f*h);
            Ink cold={.032f,.87f,1.73f,.74f*strength},deep={.015f,.074f,.368f,.25f};
            quad(prev-side,next-side,top,lastCrest,deep,deep,cold,cold);
            quad(lastCrest,top,next+side,prev+side,alpha(ice,.77f),alpha(ice,.77f),cold,cold);
            stroke(prev,next,.088f,alpha(ice,.636f*strength));
            streak(top,lastCrest,.065f+.058f*h,alpha(ice,.864f*strength));
            if(i%3==0)glow(top,d*.64f,Y*.424f,alpha(sky,.448f*strength));
            float foam=frac(i*.419f+t*2.7f);
            spark(top+Y*(.46f*foam)+n*(foam*.226f),Y*((1-foam)*.103f),X*.051f,ice,alpha(sky,0));
            lastCrest=top;
        }else{
            float scale=fade*strength;
            stroke(prev,next,ray?.174f:.285f,alpha(edge,.52f*scale));
            stroke(prev,next,ray?.052f:.079f,alpha(fire,.942f*scale));
            P on=next+Y*(ray?.488f:.053f);
            if(ray){
                glow(on,d*.413f,Y*.277f,alpha(petal,.57f*scale),7);
                spark(on,d*.291f,Y*.071f,alpha(ice,scale),alpha(petal,scale));
            }else{
                P tip=on+n*offset*.243f+Y*(h+.17f)*fade;
                tri(on-d*.246f,tip,on+d*.246f,alpha(gold,.523f),alpha(flicker,0),alpha(flicker,scale));
            }
            if(i%2==0){
                float x=frac(t*1.897f+i*.316f);
                P w=on+Y*(x*.786f)+n*(.333f*offset);
                spark(w,Y*(.169f*(1-x)),X*.047f,alpha(fire,1-x),alpha(edge,0));
            }
        }
        prev=next;
    }
    if(ray){
        P hub=Y*.542f;
        if(!lane){
            flare(hub,.91f,alpha(flicker,.65f));
            star(hub,.592f,fire);
        }
        for(float s:{-1.f,1.f})for(int j=0;j<3;j++){
            float r=s*(.863f+9.68f*frac(t*.92f+j/3.f));
            star(hub+d*r,.213f,alpha(fire,.86f));
        }
    }
}

void traces(const Battle& world){
    const auto& h=world.hero;
    const auto t=world.clock;
    if(world.has(Gift::Shoal))for(int j=0;j<2;j++){
        P p=lift(world.fish(j),1.13f+.246f*std::sin(t*4.29f+j*pi));
        koi(p,lift((world.fish(j)-h.pos).right()),t+j,1.071f,{.02f,3.4f,1.87f,1});
    }
    if(world.starfire>0){
        P p=lift(h.pos,.103f);
        for(int j=0;j<9;j++){
            float q=frac(t*1.647f+j*.347f);
            P d=lift(dir(j*tau/9+world.orbit*.74f));
            spark(p+d*(.79f+q*.17f)+Y*(q*1.274f),Y*.37f,X*.072f,alpha(gold,1-q),alpha(flicker,.38f));
        }
    }
    for(auto& m:world.meteors)if(m.delay>0){
        float q=sat(m.delay/.49f);
        P p=lift(m.pos,.097f),d={-.386f,1,.21f};
        P center=p+d*(sq(q)*9.71f);
        circle(p,2.95f,.054f,alpha(gold,.84f*(1-q)));
        band(p,2.95f*q-.11f,2.95f*q,alpha(ice,0),alpha(gold,.5f));
        flare(center,1.58f,alpha(gold,.79f));
        spark(center,d*1.54f,X*.471f,ice,gold,.391f);
        star(center,.846f,ice);
    }
    for(auto& f:world.fires)if(f.life>0){
        auto tint=alpha(flicker,sat(f.life*2.39f));
        bool disc=(f.a-f.b).len()<.02f;
        if(!disc){
            P side=lift((f.b-f.a).unit().right());
            P a=lift(f.a,.046f),b=lift(f.b,.046f);
            for(float s:{-1.f,1.f})
                quad(a,b,b+side*s*.78f,a+side*s*.78f,alpha(tint,.37f),alpha(tint,.37f),alpha(tint,0),alpha(tint,0));
        }else circle(lift(f.a,.065f),2.36f,.044f,alpha(tint,.59f));
        Dice rng{55953};
        for(int i=0;i<34;i++){
            float q=frac(rng.unit()+t*rng.range(1.7f,3.1f));
            V p=disc?f.a+dir(rng.unit()*tau)*rng.range(.31f,2.34f):
                mix(f.a,f.b,rng.unit())+dir(tau*rng.unit())*rng.range(.06f,.64f);
            P root=lift(p,.058f);
            P tip=root+X*(.093f*std::sin(19*t+i))+Y*(.096f+.53f*std::sin(q*pi));
            tri(root-X*.095f,root+X*.095f,tip,alpha(gold,tint.w*.49f),alpha(tint,.83f),alpha(tint,.038f));
        }
    }
    float burn=.5f+.5f*std::sin(t*3.9f);
    if(world.guarded){
        P base=lift(h.pos,.106f);
        for(int j=0;j<6;j++){
            float a=t*1.16f+j*tau/6;
            band(base,.774f,.811f,alpha(sky,.539f),alpha(ice,.69f),a,.71f,9);
            P o=base+lift(dir(a-.169f))*.8f+Y*.133f;
            spark(o,Y*.223f,X*.072f,alpha(sky,.73f),alpha(ice,.19f));
        }
    }
    if(h.phantom>0||world.charge>=100){
        Ink hue=h.phantom>0?petal:color(patron(world.invocation).color,.95f,1.82f);
        P o=lift(h.pos,.045f);
        for(int i=0;i<4;i++){
            float a=-t*1.86f+i*pi*.5f;
            band(o,.718f,.761f,alpha(hue,.8f),alpha(hue,.52f),a,1.04f,14);
            V n=dir(a-.251f);
            spark(o+lift(n*.746f),lift(n)*(.125f+.055f*burn),lift(n.right())*.048f,hue,hue);
        }
    }
    for(int i=0;i<world.satellites();i++){
        P p=lift(world.thorn(i),.706f+.186f*std::sin(4.66f*t+i));
        V n=(p.flat()-h.pos).unit();
        Ink c=world.has(Gift::Afterdark)&&(i>=2||!world.has(Gift::Bramble))?petal:green;
        flare(p,.416f,alpha(c,.653f));
        P point=lift(n.right());
        spark(p,point*.283f+Y*.217f,lift(n)*.117f,c,ice,.832f);
        spark(p,Y*.289f+point*.13f,X*.064f,ice,c);
        P prev=p;
        for(int j=1;j<=8;j++){
            float q=j/8.f;
            P b=lift(h.pos+n.rot(-.794f*q)*1.83f,p.y+.13f*q);
            streak(prev,b,.069f*(1-q),alpha(c,.616f*(1-q)));
            prev=b;
        }
    }
    for(const auto& e:world.foes)if(e.alive()){
        P root=lift(e.pos,.067f);
        if(e.armor>0&&e.targetable()){
            for(int j=0;j<6;j++){
                float a=t*1.07f+j*pi/3;
                P n=lift(dir(a));
                P p=root+n*(e.radius+.12f)+Y*.21f;
                spark(p,Y*.226f,cross(Y,n)*.078f,gold,alpha(flicker,.68f));
            }
        }
        if(e.bound){
            P center=root+Y*1.86f;
            for(const auto& a:world.foes)if(a.alive()&&!a.boss()&&a.time>0){
                P tail=lift(a.pos,1.2f);
                P delta=tail-center,side=cross(delta,toward).unit();
                int count=int(delta.len()*4)+1;
                for(int j=0;j<=count;j++){
                    float q=frac(t*.52f+j/float(count));
                    P o=center+delta*q-Y*(4*q*(1-q)*.86f);
                    spark(o,delta.unit()*.109f,side*.039f,alpha(gold,.89f),alpha(flicker,.39f));
                }
            }
            band(root,1.51f,1.587f,alpha(mystic,.57f),alpha(petal,.83f));
            for(int j=0;j<28;j++){
                P n=lift(dir(-t+j*tau/28)),b=lift(dir(-t+(j+1)*tau/28));
                P a=root+n*1.55f,d=root+b*1.55f;
                P top=root+n*.89f+Y*3.79f,end=root+b*.89f+Y*3.79f;
                quad(a,top,end,d,alpha(mystic,.214f),alpha(petal,.035f),alpha(petal,.035f),alpha(mystic,.214f));
                if(j%4==0)streak(a,top,.026f,alpha(mystic,.49f));
            }
        }
        if(!e.targetable())continue;
        if(e.burn>0){
            for(int j=0;j<11;j++){
                float q=frac(1.84f*t+j*.387f);
                P p=root+lift(dir(j*1.73f+t))*(e.radius+.092f)+Y*(q*1.48f);
                spark(p,screenUp*.268f,screenRight*.082f,alpha(gold,1-q),alpha(flicker,.45f*(1-q)));
                flare(p,.293f,alpha(flicker,.47f*(1-q)));
            }
        }
        if(e.chill>0){
            circle(root,e.radius+.084f,.064f,alpha(sky,.74f));
            for(int j=0;j<9;j++){
                P n=lift(dir(tau*j/9));
                float a=e.frozen>0?.95f+.91f*sq(std::cos(float(j)*1.39f)):.227f+.126f*burn;
                P p=root+n*(e.radius+.083f);
                P top=p+n*.18f+Y*a,side=cross(n,Y)*.166f;
                tri(p-side,p+side,top,alpha(sky,.149f),alpha(sky,.45f),alpha(ice,.638f));
                streak(p-side,top,.013f,alpha(sky,.69f));
            }
        }
    }
    for(const auto& r:world.rings)if(r.live&&r.t>=0){
        float rad=ringRadius(r);
        P p=lift(r.pos,.071f);
        Ink c=r.kind==Kind::Oracle?sky:flicker;
        float alpha1=r.connected?.41f:1;
        band(p,rad-.811f,rad,alpha(c,0),alpha(c,.511f*alpha1),0,tau,104);
        circle(p,rad,.152f,alpha({.067f,.002f,.031f,1},.87f*alpha1),112);
        circle(p,rad,.096f,alpha(flicker,.947f*alpha1),112);
        circle(p,rad-.185f,.035f,alpha(ice,.831f*alpha1),112);
        for(int j=0;j<64;j++){
            P n=lift(dir(j*tau/64));
            P o=p+n*rad;
            float k=.13f+.246f*sq(std::sin(t*10+j*.673f));
            tri(o-cross(n,Y)*.137f,o+cross(n,Y)*.137f,o+Y*k-n*k*.77f,
                 alpha(flicker,.73f*alpha1),alpha(c,.71f*alpha1),alpha(c,0));
        }
    }
}
}
void Effects::magic(const Battle& world,bool mild){
    traces(world);
    if(world.omen.live())for(int i=0;i<world.omen.lanes;i++)omenLane(world,mild,i);
    float power=mild?.52f:1;
    for(auto& pulse:pulses){
        const Signal& s=pulse.signal;
        float u=pulse.progress(),a=1-u;
        P o=lift(s.pos,.078f);
        switch(s.type){
        case Cue::Arc:{
            P p=o+Y*1.18f,q=p+lift(s.dir);
            arc(p,q,u,int(2*u),s.value!=0,power);
            if(s.size>2.6f)arc(q+Y*4.91f,q,u,3+int(2*u),s.value!=0,power);
            light(q,s.value?0xff7022:0xb25aff,3.71f*a*power,3.17f);
            break;
        }
        case Cue::Strike:{
            float side=s.value==2?-1.f:1.f,angle=s.dir.angle();
            float start=angle+cutAngle(s.value,fall(u));
            for(int j=0;j<22;j++){
                float v=j/22.f;
                float alpha1=a*(1-v);
                float r=2.84f+.36f*v;
                P p=o+Y*(.746f+.18f*side*std::cos(v*pi));
                band(p,r-.48f*(1-v),r,alpha(mystic,.035f),alpha(petal,alpha1*power),
                     start+v*side*2.91f,side*.145f,2);
            }
            break;
        }
        case Cue::Vortex:{
            // The ring collapses toward the spear tip with the actual pull.
            float radius=.49f+a*(s.size-.49f);
            band(o,radius*.79f,radius,alpha(mystic,.31f*a*power),alpha(mystic,0));
            circle(o,radius,.06f,alpha(mystic,a*power));
            for(int j=0;j<6;++j){
                P prev=o+lift(dir(tau*j/6+3.1f*u))*radius;
                for(int k=1;k<=15;k++){
                    float f=k/15.f;
                    P n=lift(dir(tau*j/6+3.1f*u-1.42f*f));
                    P q=o+n*(radius*(1-f*.78f))+Y*(.77f*f);
                    streak(prev,q,.026f+.069f*f,alpha(fade(ice,mystic,f),a*power*(1-f*.84f)));
                    prev=q;
                }
            }
            break;
        }
        case Cue::Blossom:{
            wave(o,s.size,petal,u,power);
            for(int j=0;j<15;++j){
                float angle=j*2.4f+.62f*u;
                P n=lift(dir(angle)),side=lift(dir(angle+pi/2));
                float sz=(.16f+.28f*(j%3==0))*a;
                P p=o+n*(s.size*fall(u)*(.67f+.16f*(j%3)))+Y*(1.27f+std::sin(u*pi)*.78f);
                spark(p,(n+Y*.52f)*sz,side*sz*.64f,alpha(petal,power),alpha(gold,power));
            }
            break;
        }
        case Cue::Flourish:
            wave(o,1.66f,sky,u,power);break;
        case Cue::Slice:case Cue::Blink:{
            P d=lift(s.dir),p=o+Y*1.13f;
            Ink c=s.type==Cue::Blink?sky:petal;
            for(int j=-1;j<=1;j++){
                P shift=Y*(j*.38f);
                streak(p+shift,p+d-shift,.069f*a,alpha(c,a*.655f*power));
            }
            flare(p+d,.96f*a,alpha(c,.64f*power));
            break;
        }
        case Cue::Invoke:case Cue::Burst:{
            auto theme=House(s.value);
            Hue rgb=patron(theme).color;Ink c=color(rgb,1,2.17f);
            float r=s.type==Cue::Burst?s.size:4.7f;
            wave(o,r,c,u,power);
            if(s.type==Cue::Invoke||theme==House::Sun){
                float scale=std::sin(pi*u);
                for(int j=0;j<16;j++){
                    P n=lift(dir(tau*j/16+u*.26f));
                    P p=o+n*(r*.66f),x=cross(n,Y)*(r*.081f*scale);
                    float h=r*(j%2?.83f:1.55f)*scale;
                    tri(p-x,p+x,p+Y*h+n*.264f,alpha(c,a*.451f*power),alpha(c,a*.451f*power),alpha(c,0));
                }
                star(o+Y*2.09f,r*.491f*a,alpha(ice,.67f*power*a));
            }
            light(o+Y*1.71f,rgb,11.31f*a*a*power,2+r);
            break;
        }
        case Cue::Frost:wave(o,s.size,sky,u,power);break;
        case Cue::WardBreak:case Cue::Revive:case Cue::Charge:case Cue::Protect:case Cue::Accept:{
            Ink c=s.type==Cue::WardBreak?gold:s.type==Cue::Revive?green:s.type==Cue::Accept?
                color(patron(giftInfo(Gift(s.value)).house).color,1,2):sky;
            wave(o,1.91f,c,u,power);
            flare(o+Y*1.86f,1.53f*a,alpha(c,.61f*a*power));
            break;
        }
        case Cue::Collect:{
            P from=o+Y*.46f,head=lift(world.hero.pos,1.17f);
            float v=std::min(1.f,u*1.313f);
            for(int j=0;j<std::min(5,s.value);j++){
                float q=sat(v*1.24f-j*.047f);
                P p=mix(from,head,smooth(q))+P{std::sin(j*3.836f)*.49f,1.113f+.135f*j,.03f}*std::sin(q*pi);
                if(q<1){
                    spark(p,screenUp*.14f,screenRight*(.05f+.052f*sq(std::cos(q*14))),gold,flicker);
                    flare(p,.245f,alpha(gold,.39f));
                }
            }
            break;
        }
        default:break;
        }
    }
}
}
