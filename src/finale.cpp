#include "effects.hpp"

namespace vow {
namespace {
using namespace fx;
const Ink bright={5.53f,4.52f,2.24f,1};
const Ink molten={3.35f,.48f,.05f,1};
const Ink water={.145f,3.8f,3.26f,1};
const Ink dawn={5.43f,2.29f,.19f,1};

P onScreen(float theta){
    return screenRight*std::cos(theta)+screenUp*std::sin(theta);
}

// Each link has two illuminated edges. The alternating axes show the twist
// as both ends of a broken chain fall away from the fracture.
void link(P p,P a,P b,float alpha){
    P last=p+a;
    for(int i=1;i<=16;++i){
        V d=dir(i*tau/16);
        P next=p+a*d.z+b*d.x;
        Ink c=fx::alpha(i<=8?dawn:molten,alpha);
        quad(last,next,mix(p,next,.697f),mix(p,last,.697f),c);
        last=next;
    }
}

void chainbreak(P p,float t,float fadeOut){
    float launch=fall(t*2.15f);
    for(int line=0;line<4;line++){
        float theta=.64f+line*pi*.5f;
        P arm=onScreen(theta);
        for(int i=0;i<6;i++){
            float extent=.493f+launch*(2.64f+i*.173f)+.398f*i;
            P center=p+arm*extent+Y*(t*(2.69f+.45f*i)-10.88f*t*t);
            if(center.y<0)continue;
            float spin=theta+t*(3+i*1.41f)*(i%2?1.f:-1.f);
            float width=.131f*(.71f+.29f*std::cos(16*t+i*pi));
            link(center,onScreen(spin)*.264f,onScreen(spin+pi*.5f)*width,fadeOut);
        }
    }
}

void undertow(P base,float t,float amount){
    // Curl sheets of water up from the base. The ripples continue outwards
    // while the crest breaks up and the spray falls under gravity.
    for(int wave=0;wave<3;wave++){
        float u=t-wave*.091f;
        if(u<=0)continue;
        float r=.63f+5.33f*fall(u*1.38f);
        float a=amount*sat(1-u*1.55f);
        band(base,r-.198f,r+.08f,alpha(water,0),alpha(water,.49f*a));
        circle(base,r,.051f,alpha({2.54f,4.68f,5.99f,1},.68f*a));
    }
    for(int j=0;j<12;j++){
        float spin=j*tau/12+t*1.81f;
        P prev{},edge{};
        for(int i=0;i<=12;++i){
            float q=i/12.f;
            float arc=spin+q*(.46f+.66f*t);
            float r=.67f+q*(.83f+4.64f*fall(t*2.02f))+t*1.66f;
            float y=std::max(.014f,.12f+q*(1.46f+t*(8.66f+1.56f*std::sin(7.71f*j))-17.64f*t*t));
            P p=base+lift(dir(arc))*r+Y*y;
            P v=lift(dir(arc+pi*.5f));
            P side=p+v*((1-q)*.256f)+Y*((1-q)*.39f);
            if(i){
                auto c=alpha(water,(.18f+.3f*q)*amount);
                auto rim=alpha({1.79f,4.36f,4.91f,1},amount*(.47f+.44f*q));
                quad(prev,p,side,edge,c,c,rim,rim);
            }
            if(i==12)star(p,.226f*amount,alpha(bright,amount));
            prev=p;edge=side;
        }
    }
}

void sunbreak(P p,float t,float amount){
    // The occluding disc shrinks from the center of Avar's crown to a point.
    P core=p+toward*.97f;
    float start=smooth(t/.142f);
    float radius=(.56f+start*.89f)*(1-smooth((t-.155f)/.46f));
    float glowAmount=amount*(.63f+.37f*start);
    flare(core,2.92f,alpha(dawn,.43f*glowAmount));
    for(int j=0;j<36;j++){
        float phase=j*tau/36.f+t*.44f;
        P a=onScreen(phase),b=onScreen(phase+pi*.5f);
        float reach=(j%3==0?4.56f:2.41f+.42f*std::sin(21.3f*j))*fall(t*3.4f);
        P root=core+a*radius;
        auto edge=alpha(dawn,.61f*amount);
        tri(root-b*.075f,root+b*.075f,root+a*reach,edge,edge,alpha(molten,0));
    }
    if(radius>.01f){
        Ink inner={.008f,.002f,.03f,.98f*sat(amount*1.76f)};
        for(int i=0;i<64;i++){
            P a=onScreen(i*tau/64),b=onScreen((i+1)*tau/64);
            P left=core+a*radius,right=core+b*radius;
            tri(core,left,right,inner);
            quad(left,right,right+b*.075f,left+a*.075f,alpha(bright,amount),alpha(bright,amount),
                alpha(dawn,amount),alpha(dawn,amount));
        }
        star(core+onScreen(1.98f-t*3.61f)*radius,.71f*glowAmount,alpha(bright,amount));
    }else{
        star(core,amount*1.68f,alpha(bright,amount));
    }
}
}

void Effects::finishGuardian(const Battle& world,bool mild){
    float time=world.finale();
    if(time<0||time>1.17f)return;
    const auto& enemy=world.foes[0];
    int realm=world.room.realm();
    P base=lift(enemy.pos,.066f);
    P heart=base+Y*(realm==0?2.16f:realm==1?1.99f:2.07f);
    Ink color=realm==0?molten:realm==1?water:dawn;
    float strength=mild?.39f:1.f;
    float open=smooth(time/.115f);
    float slash=open*(1-smooth((time-.206f)/.189f))*strength;
    if(slash>.01f){
        P center=heart+toward*2.1f;
        float angle=world.hero.facing.x<0?2.649f:.492f;
        P axis=onScreen(angle)*(.46f+3.89f*open);
        P across=onScreen(angle+pi*.5f);
        glow(center,axis,across*.79f,alpha(color,slash*.51f));
        spark(center,axis,across*.058f,alpha(bright,slash),alpha(color,.64f*slash));
        star(center,slash*1.08f,alpha(bright,slash));
    }
    light(heart+toward,realm==0?0xff6419:realm==1?0x48fff6:0xffbb39,
          strength*(14*open+24*smooth((time-.213f)/.089f))*smooth((1.05f-time)/.71f),8.56f);
    if(time<breakTime)return;
    float t=time-breakTime;
    float a=smooth((.882f-t)/.52f)*strength;
    float r=fall(t*1.19f)*7.5f+.18f;
    band(base,r*.73f,r,alpha(color,0),alpha(color,.23f*a),0,tau,86);
    circle(base,r,.047f,alpha(color,a*.79f),86);
    if(realm==0)chainbreak(heart,t,a);
    else if(realm==1)undertow(base,t,a);
    else sunbreak(heart,t,a);
}
}
