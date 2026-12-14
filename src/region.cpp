#include "temple.hpp"
#include "fx.hpp"

namespace vow {
namespace {
constexpr Hue glow[]={0xff5b16,0x24b6ff,0xd6318d};
constexpr Hue hearth[]={0xff8428,0x24ffe3,0xff5578};
void waterfall(P center,P tangent,float radius,float t,int seed){
    P inward=cross(Y,tangent);
    Dice dice{uint32_t(seed*182738u+7832u)};
    for(int j=0;j<29;j++){
        float x=dice.sym();
        float speed=dice.range(.57f,.87f);
        float q=frac(t*speed+dice.unit());
        float width=radius*dice.range(.017f,.094f);
        float len=dice.range(.046f,.47f);
        auto point=[&](float v){
            return center+tangent*(x*radius)+Y*(6.55f*(1-v))+inward*(.62f*fall(v*4)+.034f*std::sin(v*9+j));
        };
        P a=point(q),b=point(sat(q+len)),off=tangent*width;
        auto ink=color(j%3==0?0x5cffe9:0x30aadd,.42f,1.46f);
        fx::quad(a-off,a+off,b+off,b-off,fx::alpha(ink,.05f),fx::alpha(ink,.05f),ink,ink);
        P foam=point(1)+inward*dice.range(.06f,.53f);
        fx::flare(foam,dice.range(.24f,.62f),{.11f,1.5f,1.62f,.279f});
        fx::spark(foam+Y*(1-q)*.56f,X*.038f,Y*.093f,{.6f,2,2,.61f},{.4f,1.9f,2.1f,0});
    }
    for(int j=0;j<3;j++){
        float q=frac(t*.73f+j/3.f);
        fx::circle(center+inward*.69f+Y*.116f,.37f+q*1.63f,.028f,{.141f,1.54f,1.73f,.39f*(1-q)},28);
    }
}
}
void Temple::change(const Chamber& room){
    auto& sc=stage();
    if(room.realm()!=realm){
        realm=room.realm();realmMaterials(realm);
        for(int i=0;i<3;i++){
            show(props[i],realm==i);
            show(armillary[i],realm==2);
        }
        show(throne,realm==2);show(crown,realm==2);
        show(forge,realm==0);show(bronzeDecor,realm==0);
        for(auto id:lotuses)show(id,realm==1);
        auto& weather=sc.weathers[0];
        auto& moon=*sc.lights.GetComponent(sun);
        if(realm==0){
            weather.horizon={.049f,.082f,.198f};weather.zenith={.018f,.012f,.056f};
            weather.ambient={.124f,.185f,.343f};weather.fogDensity=.041f;
            moon.color={.463f,.748f,1};moon.intensity=3.41f;
        }else if(realm==1){
            weather.horizon={.028f,.144f,.211f};weather.zenith={.016f,.034f,.096f};
            weather.ambient={.129f,.217f,.275f};weather.fogDensity=.052f;
            moon.color={.682f,.851f,1};moon.intensity=3.53f;
        }else{
            weather.horizon={.155f,.064f,.258f};weather.zenith={.052f,.015f,.074f};
            weather.ambient={.229f,.163f,.311f};weather.fogDensity=.049f;
            moon.color={.986f,.697f,.955f};moon.intensity=3.36f;
        }
        for(auto id:lavaLights)sc.lights.GetComponent(id)->color=xyz(linear(glow[realm]));
        sc.lights.GetComponent(gateLight)->color=xyz(linear(glow[realm]));
    }
    roomKey=room.seed;layout=room.layout;
    sc.probes.GetComponent(reflection)->SetDirty();
    auto& ground=*sc.materials.GetComponent(material(Pavement));
    // Place a paired medallion around the twin pools, a smaller tiled inset on
    // long courts, and a broad motif beneath each guardian.
    constexpr float scaleByPlan[]={1,1.43f,2.303f,1.19f,.806f,1.56f,.841f};
    float times=room.haven()?1.f:scaleByPlan[layout];
    float u=.5f-times*.5f;
    ground.texMulAdd={times,times,u+(layout==2&&!room.haven()?.5f:0),u};
    ground.SetDirty();
    for(auto& h:coverHeight)h=1;
    obstacleClock=0;
    for(int i=0;i<7;i++){
        show(courts[i],i==layout);
        show(haze[i],i==layout);
        sc.objects.GetComponent(haze[i])->SetCastShadow(false);
    }
    for(int i=0;i<2;i++){
        show(gate[i],i<room.exits());show(doors[i],i<room.exits());
        V entrance=room.gate(i);
        auto g=move(lift(entrance)+Z*.996f);
        place(gate[i],g);place(doors[i],g);
        place(archLights[i],move(lift(entrance,1.86f)));
        sc.lights.GetComponent(archLights[i])->intensity=0;
    }
    place(store,move(lift(room.well())));
    place(shopLight,move(lift(room.well(),1.89f)));
    place(throne,move({0,-1.69f,room.floor.z+3.44f}));
    for(int i=0;i<maxPillars;i++){
        show(cover[i],i<room.columnCount&&(room.haven()||(!room.pool(i)&&layout!=3&&layout!=4)));
        if(i<room.columnCount)place(cover[i],move(lift(room.columns[i].pos)).scaled(room.columns[i].radius));
    }
    for(int i=0;i<maxUrns;i++){
        show(urns[i],i<room.urnCount);
        if(i<room.urnCount)place(urns[i],move(lift(room.urns[i]))*yaw(i%2?.13f:-.22f));
    }
    for(int i=0;i<8;i++){
        auto& f=fires[i];
        float s=i&2?-1.f:1.f,z=i&1?-1.f:1.f;
        const auto& floor=room.floor;
        V a=i<4?V{s*(floor.x+.827f),z*(floor.z-floor.cut+.07f)}:
            V{s*(floor.x-floor.cut+.123f),z*(floor.z+.958f)};
        if(i>=4&&z>0&&room.exits()==2)a.x=s*std::max(std::abs(a.x),std::abs(room.gate(1).x)+2.19f);
        P base=lift(a,i>=4?-.24f:-.46f);
        place(firebowl[i],move(base));
        f.p=base+Y*(1.234f*f.scale);
        place(f.light,move(base+Y*(1.78f*f.scale)));
        sc.lights.GetComponent(f.light)->color=xyz(linear(hearth[realm]));
    }
    for(int i=0;i<11;i++){
        float s=i<5?-1.f:1.f;
        int k=i%5;
        auto& f=room.floor;
        V p=i==10?V{0,-f.z-.86f}:k<3?V{s*(f.x+.86f),(k-1)*(f.z-f.cut+.53f)}:
            V{s*(f.x-f.cut)*.51f,(k==3?-1:1)*(f.z+.44f)};
        place(lavaLights[i],move(lift(p,.398f)));
    }
}

void Temple::accents(const Battle& world,float t){
    const auto& shape=world.room.floor;
    if(realm==1){
        for(int i=0;i<24;i++){
            float side=i%2==0?1.f:-1.f;
            Dice dice{uint32_t(74638u+i*27449u)};
            float scale=dice.range(.41f,1.07f);
            float x=shape.x+dice.range(1.43f,4.61f),z=dice.range(-11.2f,11.38f);
            if(i%4<2){x=dice.range(.21f,shape.x);z=-(shape.z+dice.range(1.69f,4.94f));}
            P center={side*x+.16f*std::sin(t*.72f+i),-1.22f+.067f*std::sin(t*1.37f+i),z};
            place(lotuses[i],(move(center)*yaw(t*.124f+i)*roll(.057f*std::sin(t*1.54f+i))).scaled(scale));
            fx::flare(center+Y*scale*.72f,scale*.93f,{.42f,1.59f,1.5f,.39f});
            fx::circle(center,1.38f*scale,.014f,{.048f,.486f,.679f,.49f},18);
        }
        for(int i=0;i<3;i++){
            waterfall({-13.84f,-1.21f,-8.4f+i*4.91f},Z,1.26f,t,i);
            waterfall({13.84f,-1.21f,8.4f-i*4.91f},-Z,1.17f,t,i+5);
        }
        for(int i=0;i<5;i++)waterfall({-11.2f+i*5.6f,-1.21f,12.41f},X,1.5f,t,i+9);
    }else if(realm==2){
        P p={0,3.8f+.17f*std::sin(t*1.2f),shape.z+3.37f};
        for(int i=0;i<3;i++){
            float spin=(i%2?.36f:-.38f)*t+i*2.35f;
            Frame f=move(p)*roll(spin)*pitch(.96f+.38f*std::sin(spin+i))*yaw(spin*.63f);
            place(armillary[i],f);
            for(float s:{-1.f,1.f})fx::flare(f(X*((1.5f+i*.57f)*s)),.67f,{2.27f,.243f,.68f,.362f});
        }
        place(crown,move(p)*pitch(.31f)*roll(t*.36f));
        fx::flare(p,3.82f,{1.71f,.196f,.613f,.327f});
        fx::star(p+fx::toward*1.16f,.495f,{3.4f,1.978f,.425f,.89f});
    }
    for(int i=0;i<210;++i){
        Dice r{(i+211u)*1021u};
        float phase=frac(r.unit()+t*r.range(.09f,.258f));
        int side=r.index(8);
        V v=mix(shape.rim(.44f)[side],shape.rim(3.43f)[(side+1)%8],r.unit());
        P pos=lift(v,-1.33f+phase*r.range(2.44f,6.9f))+P{.63f*std::sin(i+5*phase),0,.23f*std::cos(7*phase+i)};
        float sz=r.range(.007f,.033f);
        if(realm==0){
            fx::spark(pos,fx::screenUp*sz*1.6f+fx::screenRight*sz*.45f,fx::screenRight*sz*.63f,{4,1.3f,.04f,1-phase},{2,.17f,.03f,0},2.2f);
        }else if(realm==1){
            fx::star(pos,sz*2.74f,{.096f,1.46f,2.63f,1-phase});
            if(i%7==1)fx::flare(pos,.23f,{.023f,.949f,1.28f,.42f*(1-phase)});
        }else{
            float a=3.7f*t+i;
            if(i%4==0)pos=lift({r.sym()*10,r.sym()*7},5.3f-5.253f*phase);
            P c=pos+P{std::sin(a*.46f)*1.11f,0,std::cos(a*.67f)*.63f};
            P n=fx::screenUp*std::sin(a)+fx::screenRight*std::cos(a);
            P tangent=fx::screenUp*std::cos(a)-fx::screenRight*std::sin(a);
            fx::Ink pink={1.61f,.07f,.216f,std::sin(phase*pi)};
            fx::spark(c,n*sz*3.18f,tangent*sz*1.71f,pink,fx::gain(pink,.45f));
        }
    }
}

void Temple::update(const Battle& world,float t,cast::Company& company,bool solo,bool mild){
    if(roomKey!=world.room.seed||realm!=world.room.realm()||layout!=world.room.layout)change(world.room);
    auto& sc=stage();
    auto& mist=*sc.materials.GetComponent(material(Mist));
    mist.texMulAdd={1,1,.021f*t,-.006f*t};
    mist.SetDirty();
    for(int i=0;i<2;++i){
        auto& m=*sc.materials.GetComponent(material(i==0?Magma:Foam));
        float rate=realm==1?1.28f:realm==2?.29f:1;
        m.texMulAdd={i==0?1.f:1.31f,i==0?1.f:1.23f,t*rate*(i==0?.0061f:-.0096f),t*rate*(i==0?.015f:-.008f)};
        m.SetDirty();
    }
    int j=0;
    for(auto& f:fires){
        float tt=t+2.712f*j;
        float pulse=1+.09f*std::sin(12*tt)+.092f*std::cos(7.81f*tt)+.062f*std::sin(19*tt);
        sc.lights.GetComponent(f.light)->intensity=pulse*f.energy*(realm==1?.74f:1);
        fx::fire(f.p,f.scale,tt,j++,realm);
    }
    for(auto id:lavaLights)sc.lights.GetComponent(id)->intensity=(12.7f+2.1f*std::sin(t*3.2f+1.68f*j++))*(1+.4f*world.rage);
    sc.lights.GetComponent(gateLight)->intensity=(48.f+9*std::sin(t*2.35f))*(1+world.rage*.93f);
    accents(world,t);
    detail(world,t);
    gateFX(world,t);
    haven(world,t,company,solo,mild);
}
}
