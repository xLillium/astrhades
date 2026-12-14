#include "temple.hpp"
#include "fx.hpp"
#include "ensemble.hpp"

namespace vow {
namespace {
const Paint gilt{0xffb536,Ingot},filigree{0xffeb93,Ingot},brass{0x9d5424,Armor};
const Paint azure{0x4abbd1,Cloth},sea{0x4effd5,Cyan};
const Paint rose{0xff5348,Scarlet},blaze{0xffb332,LightGold},coal{0x1d182d,Armor};
}
void Temple::travelers(){
    Shape m;
    for(int k=0;k<2;k++){
        m.cylinder({},1.44f,1.371f,.102f,24,coal);
        m.ring(Y*.097f,1.201f,1.345f,.019f,32,brass);
        m.ring(Y*.113f,1.236f,1.273f,.023f,32,k?blaze:sea);
        for(int i=0;i<24;i++){
            P d=lift(dir(i*tau/24));
            m.gem(Y*.11f+d*.85f,Y*.11f+d*1.168f,cross(Y,d)*.11f,Y*.039f,i%2?gilt:brass);
        }
        // The large, upright astrolabe provides a silhouette behind each traveler.
        m.local=move({0,1.83f,1.02f})*pitch(-pi*.5f);
        m.ring({},1.916f,2.053f,.093f,48,gilt);
        m.ring({},1.629f,1.694f,.077f,48,brass);
        m.ring({},1.775f,1.799f,.032f,48,k?blaze:sea);
        for(int i=0;i<32;i++){
            P d=lift(dir(i*tau/32));
            m.gem(d*1.684f,d*(i%4?1.912f:2.396f),cross(Y,d)*.097f,Y*.096f,i%4?brass:filigree);
        }
        m.local={};
        for(float side:{-1.f,1.f}){
            m.local=move({side*4.68f,0,1.6f});
            m.cylinder(Y*1.711f,.51f,.555f,.683f,8,brass);
            m.cylinder(Y*2.347f,.811f,.628f,.206f,9,coal);
            m.cylinder(Y*2.51f,.636f,.658f,.132f,9,gilt);
            if(!k){
                for(int j=0;j<7;j++){
                    P n=lift(dir(j*tau/7));
                    m.gem(Y*2.531f,Y*3.383f+n*.692f,cross(n,Y)*.31f,n*.143f,j%2?azure:sea);
                }
                m.gem(Y*2.68f,Y*3.916f,X*.342f,Z*.342f,sea);
            }else{
                m.cylinder(Y*2.567f,.426f,.816f,.464f,12,brass);
                m.ring(Y*2.953f,.713f,.883f,.125f,12,gilt);
                m.cylinder(Y*3.01f,.782f,.762f,.038f,12,rose);
            }
            m.local={};
        }
        dais[k]=m.build(k?"The Star Forge":"Lantern Quay");
    }
    visitorLight=lamp({},0x66ffde,0,6.8f,.75f);
    visitorKey=lamp({},0xffeee0,0,5.4f,1.3f);
}

void Temple::haven(const Battle& world,float t,cast::Company& company,bool solo,bool mild){
    const Chamber& room=world.room;
    const bool present=room.haven(),smith=room.realm()==2;
    const int role=smith?cast::Ione:cast::Nema;
    for(int i=0;i<2;i++)show(dais[i],present&&int(smith)==i);
    auto& light=*stage().lights.GetComponent(visitorLight);
    auto& fill=*stage().lights.GetComponent(visitorKey);
    light.intensity=fill.intensity=0;
    if(!present)return;
    V pos=room.host();
    P o=lift(pos);
    place(dais[smith],move(o));
    if(solo||!company.available(role))return;
    const auto& rig=company.roles[role].rig;
    auto* gift=rig.clip("Gift");
    // Hold halfway if the player is still reading. A quick choice lets the
    // first gesture finish instead of snapping the hand to the apex.
    const bool offering=world.phase==Phase::Gift;
    if(world.phase==Phase::Visit)offerStart=-1;
    if(offering&&gift)offerStart=std::max(0.f,world.clock-std::min(gift->seconds*.5f,world.phaseTime));
    const float u=gift&&offerStart>=0?sat((world.clock-offerStart)/gift->seconds):0;
    const float interest=offering?1.f:world.phase==Phase::Exits?1-smooth(world.phaseTime/.42f):0.f;
    const V guestPos=pos-world.hero.pos;
    const V toward=guestPos.unit({0,1});
    const float turn=mix(.86f*toward.x*smooth(toward.z+.68f),smith?.163f:.104f,interest);
    const float downward=mix(.25f*smooth((7.3f-guestPos.len())/5.5f),smith?.047f:-.041f,interest);
    cast::Pose pose;
    rig.preview(pose,gift,t,u,{turn,downward});
    Frame actor=(move(o+Y*.102f)*yaw(pi-.157f*interest)).scaled(smith?1.31f:1.28f);
    const auto aura=smith?0xff9d46:0x58ffef;
    company.draw(role,-3,pose,actor,{1.27f,1.17f,1.13f,1},color(aura,.24f),3.7f);
    cast::accents(rig,pose,actor,t,smooth(u*2)*smooth((1-u)*2),false,mild);
    const P focus=actor(rig.socket(pose,"Light").o);
    const auto face=actor(rig.socket(pose,"Focus").o);
    place(visitorKey,move(face+Y*.577f-Z*1.65f-X*.89f));
    fill.intensity=6.47f;
    using namespace fx;
    Ink ink=smith?Ink{4.41f,.574f,.083f,1}:Ink{.176f,2.72f,2.143f,1};
    place(visitorLight,move(focus-Z*.397f+Y*.23f));
    light.color=xyz(linear(smith?0xff7c28:0x42ffdb));
    light.intensity=(smith?4.7f:5.31f)+(mild?0.f:.74f*std::sin(t*4.7f));
    if(offering){
        // Keep the large navigation motes out of the faces at portrait
        // distance. Only the small sparks and fish follow the animated hands.
        place(visitorKey,move(face+Y*.321f-Z*1.52f-X*.863f));
        fill.color=xyz(linear(smith?0xfffaff:0xffe6c4));
        fill.intensity=smith?7.34f:9.78f;
        light.intensity=smith?.576f:.767f;
        return;
    }
    fill.color=xyz(linear(0xffeee0));
    if(!smith){
        flare(focus,.46f,alpha(ink,.46f));
        star(focus,.157f+.031f*std::sin(t*2.345f),{3.73f,2.775f,1.644f,1});
    }
    if(smith)for(float side:{-1.f,1.f})fire(o+P{4.68f*side,3.079f,1.6f},.84f,t,int(4+side),2);
    Dice dice{93642};
    for(int j=0;j<(mild?14:52);j++){
        float q=frac(t*dice.range(.27f,.636f)+dice.unit());
        V offset=dir(dice.unit()*tau+q)*dice.range(.27f,1.78f);
        P p=focus+lift(offset)*q+Y*(q*(1.744f+dice.sym()*.54f)-1.049f*q*q);
        flare(p,.118f,alpha(ink,.26f*(1-q)));
        spark(p,X*.039f,Y*.074f,alpha(ink,1-q),alpha(ink,0));
    }
    for(int i=0;i<8;i++){
        float a=t*.98f+i*tau/8;
        P p=o+lift(dir(a)*2.12f,.121f*std::sin(.97f*t+3.16f*i)+.57f+.14f*i);
        if(!smith)fx::koi(p,lift(dir(a).right()),t+float(i),.87f,ink);
        else star(p,.152f+.048f*std::sin(i+t*2.661f),ink);
    }
    if(world.phase==Phase::Visit){
        float pulse=.5f+.5f*std::sin(t*3.21f);
        band(o+Y*.041f,2.46f,2.65f,alpha(ink,0),alpha(ink,.24f+.19f*pulse));
        for(int i=0;i<4;i++)band(o+Y*.041f,2.57f,2.627f,ink,ink,i*pi*.5f+t,.417f,12);
    }
}
}
