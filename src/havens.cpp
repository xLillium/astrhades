#include "temple.hpp"
#include "fx.hpp"

namespace vow {
namespace {
const Paint gilt{0xffb536,Ingot},filigree{0xffeb93,Ingot},brass{0x9d5424,Armor},leather{0x361b32,Cloth};
const Paint azure{0x4abbd1,Cloth},blue{0x11375f,Cloth},night{0x15152d,Cloth},skin{0x985139,Cloth};
const Paint bronze{0xcd6742,Cloth},hair{0xffe6c6,Cloth},curls{0x92223a,Cloth},sea{0x4effd5,Cyan};
const Paint rose{0xff5348,Scarlet},blaze{0xffb332,LightGold},coal{0x1d182d,Armor};
void face(Shape& m,P root,bool smith){
    const Paint skinTone=smith?bronze:skin;
    m.rod(root-Y*.37f,root,.107f,.125f,skinTone);
    m.lathe(root,{{-.28f,.071f,.076f,.115f},{-.13f,.209f,.196f,.056f},
                  {.016f,.239f,.235f,.031f},{.192f,.221f,.201f},{.254f,.115f,.14f}},10,skinTone);
    for(float s:{-1.f,1.f}){
        P eye=root+X*(s*.095f)+Z*.249f;
        m.gem(eye-X*s*.085f,eye+X*s*.092f+Y*.04f,Y*.049f,Z*.032f,night);
        m.gem(eye-X*s*.067f,eye+X*s*.065f+Y*.029f,Y*.024f,Z*.034f,smith?blaze:sea);
        m.oval(root+X*(s*.221f)-Y*.14f,{.041f,.076f,.036f},gilt,7,5);
    }
    m.gem(root-Y*.08f+Z*.238f,root+Y*.027f+Z*.239f,X*.033f,Z*.078f,skinTone,.183f);
    m.rod(root-Y*.164f+Z*.245f-X*.063f,root-Y*.148f+Z*.245f+X*.069f,.012f,.018f,leather);
}
void hand(Shape& m,P a,P b,P h,bool smith){
    Paint p=smith?bronze:blue;
    m.rod(a,b,.173f,.108f,p,9);
    m.oval(b,{.107f,.124f,.107f},p);
    m.rod(b,h,.12f,.081f,p,9);
    m.rod(mix(b,h,.14f),mix(b,h,.84f),.154f,.105f,brass,9);
    for(float f:{.153f,.34f,.78f})m.rod(mix(b,h,f),mix(b,h,f+.11f),.153f-.036f*f,.153f-.036f*f,gilt,9);
    m.oval(h,{.114f,.127f,.103f},smith?bronze:skin);
}
void ferrier(Shape& m){
    // Pleated cloak and long, floating outer train.
    m.lathe({},{{.087f,.561f,.431f},{.28f,.598f,.376f},{1.31f,.281f,.217f},
        {1.647f,.428f,.276f,.055f},{1.816f,.381f,.206f},{1.922f,.21f,.164f}},14,blue);
    for(int i=0;i<16;++i){
        V d=dir(tau*i/16),n=d.right();
        P base=lift(d,.0f)*.69f+Y*(.05f+.07f*std::sin(float(i*2)));
        base.z*=.77f;
        m.gem(lift(d*.26f,1.39f),base,lift(n)*.119f,lift(d)*.081f,i%2?azure.shaded(.64f):night,.76f);
        if(i%2==0)m.gem(base,base+Y*.293f,lift(n)*.065f,lift(d)*.038f,gilt);
        P shoulder={d.x*.462f,1.84f,d.z*.314f};
        m.gem(Y*1.973f,shoulder+lift(d)*.213f-Y*(.11f+.06f*std::cos(i*4.f)),
              lift(n)*.135f,Y*.064f,i%3?azure:gilt,.65f);
    }
    m.lathe({},{{1.196f,.369f,.265f},{1.264f,.321f,.254f},{1.314f,.33f,.26f}},14,gilt);
    m.rod({0,1.67f,.382f},{0,1.925f,.266f},.069f,.144f,filigree);
    face(m,{0,2.184f,.043f},false);
    for(float s:{-1.f,1.f})for(int j=0;j<3;j++){
        P prev={s*.179f,2.34f,-.044f+j*.094f};
        for(int i=1;i<=13;++i){
            float q=i/13.f;
            P p={s*(.249f+.226f*q+.061f*std::sin(j*3.f+q*7)),2.32f-q*(1.16f+.15f*j),
                 -.18f+j*.126f+std::sin(q*3.1f)*.175f+(j==2?.243f:0)};
            float r=.063f-q*.023f;
            m.rod(prev,p,r,r,i%6?hair:gilt,7);prev=p;
        }
    }
    hand(m,{.365f,1.695f,.01f},{.632f,1.414f,.182f},{.751f,1.815f,.577f},false);
    hand(m,{-.36f,1.69f,0},{-.594f,1.373f,.049f},{-.368f,1.288f,.431f},false);
    m.local=move({0,2.483f,-.176f})*roll(.104f)*pitch(-.636f);
    m.lathe({},{{-.024f,1.092f,.958f},{.054f,1.042f,.919f},{.481f,.183f,.162f},{.51f,.051f,.042f}},26,night);
    m.lathe({},{{-.038f,1.111f,.967f},{.014f,1.11f,.974f},{.047f,1.067f,.947f}},26,gilt);
    for(int j=0;j<20;j++){
        V d=dir(j*tau/20);
        P edge={d.x*1.068f,.022f,d.z*.93f};
        m.gem(Y*.48f,edge,lift(d.right())*.048f,Y*.02f,j%4?blue:filigree,.86f);
        if(std::abs(d.x)<.61f)continue;
        P coin=edge-Y*(.18f+.278f*sq(std::cos(float(j)*1.3f)));
        m.rod(edge,coin,.009f,.009f,gilt,5);
        m.oval(coin,{.044f,.058f,.024f},filigree,6,4);
    }
    m.local={};
}
void smith(Shape& m){
    for(float s:{-1.f,1.f}){
        P a={s*.286f,.149f,s*.124f},b={s*.257f,.682f,s*.119f+.092f};
        m.oval(a+Z*.083f,{.163f,.157f,.274f},leather);
        m.rod(a,b,.141f,.202f,brass,9);
        m.rod(b-Y*.113f,b,.218f,.23f,gilt,9);
        m.rod(b,{s*.171f,1.25f,0},.178f,.249f,night);
    }
    m.lathe({},{{1.012f,.421f,.257f},{1.332f,.336f,.214f},{1.745f,.534f,.325f,.051f},
        {1.987f,.481f,.237f},{2.048f,.238f,.217f}},12,night);
    m.lathe({},{{.635f,.46f,.376f},{1.31f,.362f,.294f},{1.59f,.434f,.348f,.046f}},12,leather);
    m.lathe({},{{1.143f,.397f,.337f},{1.243f,.399f,.33f}},12,gilt);
    for(float s:{-1.f,1.f})m.rod({s*.251f,1.43f,.324f},{s*.341f,2.008f,.137f},.054f,.072f,brass);
    m.gem({0,.91f,.38f},{0,1.444f,.38f},X*.208f,Z*.064f,gilt);
    m.gem({0,1.02f,.426f},{0,1.334f,.426f},X*.114f,Z*.072f,rose);
    hand(m,{.481f,1.83f,.001f},{.639f,1.486f,.135f},{.666f,1.928f,.48f},true);
    hand(m,{-.481f,1.83f,.001f},{-.645f,1.393f,.013f},{-.914f,1.496f,.458f},true);
    face(m,{0,2.284f,.046f},true);
    Dice dice{86293};
    for(int j=0;j<68;++j){
        V n=dir(dice.range(.846f,tau-.846f));
        float r=dice.range(.083f,.239f);
        float q=dice.unit();
        P p=lift(n*(.288f+.146f*q),2.048f+q*.568f)-Z*.124f;
        m.oval(p,{r,r,r},j%3?curls:curls.shaded(1.34f),7,4);
    }
    for(int j=0;j<24;++j){
        P p=lift(dir(j*tau/24)*.287f,2.646f+.093f*std::sin(j*1.26f))-Z*.08f;
        m.oval(p,{.161f,.245f,.157f},j%3?curls:curls.shaded(1.28f),7,4);
    }
    m.cylinder(Y*2.39f,.344f,.339f,.092f,14,gilt);
    for(int i=-2;i<=2;i++)m.gem(Y*2.43f+Z*.33f,Y*2.754f+Z*.42f+X*(i*.164f)-Y*(std::abs(i)*.068f),
        X*.059f,Z*.048f,filigree);
    m.local=move({.666f,1.928f,.48f})*yaw(-.205f)*pitch(-.92f);
    m.rod(-Z*.76f,Z*.841f,.059f,.068f,leather);
    for(float z:{-.76f,-.19f,.173f,.46f})m.rod(Z*z,Z*(z+.079f),.081f,.082f,gilt);
    m.box(Z*.815f,{.94f,.475f,.481f},coal,.054f);
    for(float s:{-1.f,1.f}){
        m.box({s*.358f,0,.815f},{.118f,.518f,.527f},gilt,.037f);
        m.box({s*.47f,0,.815f},{.121f,.415f,.398f},brass,.037f);
    }
    m.gem({0,.25f,.48f},{0,.25f,1.134f},X*.214f,Y*.046f,blaze);
    m.local={};
}

void lantern(Shape& m){
    m.rod({},-Y*.356f,.011f,.011f,gilt,6);
    m.gem(-Y*.245f,-Y*.923f,X*.219f,Z*.197f,sea,.392f);
    m.cylinder(-Y*.556f,.246f,.136f,.197f,6,gilt);
    m.cylinder(-Y*.958f,.039f,.139f,.196f,6,gilt);
    for(int i=0;i<6;i++)m.rod(lift(dir(i*tau/6)*.233f,-.542f),Y*(-.91f),.024f,.013f,gilt);
}
}
void Temple::travelers(){
    Shape m;
    ferrier(m);guest[0]=m.build("Nema");
    smith(m);guest[1]=m.build("Ione");
    lantern(m);charm=m.build("Ferryman's light");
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
}

void Temple::haven(const Battle& world,float t){
    const Chamber& room=world.room;
    const bool present=room.haven(),smith=room.realm()==2;
    for(int i=0;i<2;i++){
        bool visible=present&&int(smith)==i;
        show(guest[i],visible);show(dais[i],visible);
    }
    show(charm,present&&!smith);
    auto& light=*stage().lights.GetComponent(visitorLight);
    light.intensity=0;
    if(!present)return;
    V pos=room.host();
    P o=lift(pos);
    Frame actor=move(o+Y*(smith?.101f:.172f+std::sin(2.35f*t)*.073f))*yaw(pi-.138f+.068f*std::sin(t));
    actor.y*=1+.011f*std::cos(t*3);
    place(guest[smith],actor);
    place(dais[smith],move(o));
    P focus=actor(smith?P{-.914f,1.546f,.457f}:P{.751f,1.81f,.577f});
    if(!smith){
        Frame lantern=move(focus)*roll(.112f*std::sin(t*2.35f))*pitch(.076f*std::cos(t*3));
        place(charm,lantern);
        focus=lantern(-Y*.603f);
    }
    using namespace fx;
    Ink ink=smith?Ink{4.41f,.574f,.083f,1}:Ink{.176f,2.72f,2.143f,1};
    place(visitorLight,move(focus-Z*.397f+Y*.23f));
    light.color=xyz(linear(smith?0xff7c28:0x42ffdb));
    light.intensity=8.076f+1.23f*std::sin(t*4.7f);
    flare(focus,.87f,alpha(ink,.55f));
    star(focus,.289f+.06f*std::sin(t*2.345f),{3.73f,2.775f,1.644f,1});
    if(smith)for(float side:{-1.f,1.f})fire(o+P{4.68f*side,3.079f,1.6f},.84f,t,int(4+side),2);
    Dice dice{93642};
    for(int j=0;j<52;j++){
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
