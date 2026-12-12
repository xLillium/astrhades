#include "temple.hpp"
#include "arena.hpp"
#include "fx.hpp"

namespace vow {
namespace {
const Paint stone(0x5b586b,Stone),lightStone(0x878092,Stone),darkStone(0x363347,Stone);
const Paint black(0x242032,Rock), bronze(0xbc7641,Ingot),gold(0xf3b754,Ingot),darkGold(0x91512e,Ingot);
const Paint hot(0xff5d20,Cinder),flame(0xffaa29,Fire),lampGold(0xffd359,LightGold);

void court(){
    Shape m;
    Dice dice{72391};
    const auto border=rim();
    for(int i=0;i<8;i++){
        V a=border[i],b=border[(i+1)%8];
        m.face({},lift(a),lift(b),{0xffffff,Pavement},Y);
        V along=(b-a).unit(),outward=-along.right();
        float len=(b-a).len();
        Frame basis{lift(a),lift(along),Y,lift(outward)};
        int count=int(std::round(len/1.49f));
        for(auto ab:{std::pair<float,float>{-.035f,.43f},{.43f,.58f},{.58f,.95f}}){
            const auto inner=rim(ab.first),outer=rim(ab.second);
            bool line=ab.first==.43f;
            float top=ab.first<0?.035f:line?.11f:.19f;
            for(int j=0;j<count;j++){
                float l=(j+.008f)/count,r=(j+.992f)/count;
                auto edge=[&](const std::array<V,8>& rr,float u){
                    return lift(mix(rr[i],rr[(i+1)%8],u),-.56f);
                };
                Paint col=line?bronze:ab.first<0?stone:darkStone;
                m.slab({edge(inner,l),edge(inner,r),edge(outer,r),edge(outer,l)},Y*(top+.56f),
                        col.shaded(dice.range(.85f,1.1f)),line?.02f:.052f);
            }
        }
        m.local=basis;
        m.box({len*.5f,-1.31f,.07f},{len+.16f,1.67f,1.18f},darkStone);
        m.box({len*.5f,-.5f,.77f},{len+.2f,.16f,.33f},gold);
        m.box({len*.5f,-.82f,.655f},{len+.29f,.07f,.13f},hot);
        for(int j=0;j<count;j++){
            float x=len*(j+.5f)/count;
            m.gem({x,.027f,.036f},{x,.036f,.409f},X*.23f,Y*.043f,bronze,.54f);
            m.box({x,-1.28f,.8f},{.64f,1.42f,.19f},stone,.06f);
            for(float q:{-.44f,.44f})m.cylinder({x+q,.035f,.23f},.046f,.04f,.035f,6,gold);
        }
        m.local={};
        P corner=lift(rim(.59f)[i],.17f);
        m.cylinder(corner,.42f,.38f,.06f,8,bronze);
        m.cylinder(corner+Y*.06f,.34f,.34f,.024f,8,black);
        m.ring(corner+Y*.086f,.26f,.29f,.01f,12,gold);
        m.gem(corner-Z*.29f+Y*.09f,corner+Z*.29f+Y*.09f,X*.16f,Y*.067f,lampGold);
    }
    // Scatter chipped slate and dry vermilion leaves, biased to the edges.
    for(int i=0;i<490;++i){
        int e=dice.index(8);
        V q=mix(border[e],border[(e+1)%8],dice.unit());
        q=q*(1-.23f*sq(dice.unit()));
        if(i<330 && std::abs(q.x)<6.65f && q.z>7)continue;
        float size=dice.range(.021f,.1f);
        P pos=lift(q,.016f);
        if(i%4==0)m.oval(pos,{size,.34f*size,size*.65f},darkStone.shaded(dice.range(.75f,1.42f)),5,3);
        else{
            V d=dir(dice.range(0,tau));
            m.gem(pos-lift(d)*size,pos+lift(d)*size,lift(d.right())*size*.48f,Y*size*.23f,
                Paint(i%3==0?0xcf7132:0xb12c28,Cloth).shaded(dice.range(.6f,1.25f)));
        }
    }
    m.build("The eclipse court");
}

void pillar(Shape& m,P p,float h,float r,float rot,bool broken){
    m.local=move(p)*yaw(rot);
    m.box({0,.16f,0},{r*3.1f,.32f,r*3.1f},darkStone,.12f);
    m.box({0,.39f,0},{r*2.88f,.16f,r*2.88f},lightStone,.1f);
    m.cylinder(Y*.47f,r*1.52f,r*1.52f,.09f,8,bronze,pi/8);
    m.cylinder(Y*.56f,r*1.43f,r*1.26f,.24f,12,stone);
    m.cylinder(Y*.8f,r*1.22f,r*1.22f,.13f,16,gold);
    m.cylinder(Y*.93f,r*1.16f,r*1.06f,.17f,20,darkStone);
    m.cylinder(Y*1.08f,r*.96f,r*.82f,h-1.09f,24,darkStone);
    for(int j=0;j<16;++j){
        V d=dir(j*tau/16);
        P n=lift(d),t=lift(d.right());
        P a=Y*1.06f+n*(r*.986f),b=Y*h+n*(r*.872f);
        if(broken)b.y+=r*.48f*(d.x+.25f*std::cos(j*3.1f));
        for(float u:{-1.f,1.f}){
            m.quad(a+n*.032f,a+t*(r*.158f*u)-n*.021f,b+t*(r*.14f*u)-n*.021f,b+n*.027f,
                stone.shaded(.94f+.08f*std::sin(j*3.6f)),n);
        }
        if(broken)m.face(b-t*r*.15f,b+t*r*.15f,Y*h,lightStone,Y);
    }
    if(!broken){
        for(float y:{1.23f,h-.49f,h-.29f}){
            float rad=y<1.6f?1.06f:.957f;
            m.cylinder(Y*y,r*rad,r*rad,.086f,20,bronze);
        }
        m.cylinder(Y*(h-.15f),r*.948f,r*1.27f,.25f,16,gold);
        m.cylinder(Y*(h+.10f),r*1.28f,r*1.38f,.21f,16,stone);
        m.box(Y*(h+.41f),{r*2.96f,.24f,2.96f*r},darkStone,.09f);
        m.box(Y*(h+.58f),{r*3.05f,.09f,3.05f*r},bronze,.04f);
        m.box(Y*(h+.76f),{r*3.18f,.31f,3.18f*r},stone,.08f);
        for(int i=0;i<12;++i){
            P n=lift(dir(i*tau/12)),v=lift(dir(i*tau/12+pi*.5f));
            m.gem(Y*(h-.98f)+n*(r*.94f),Y*(h-.15f)+n*(r*.977f),v*r*.145f,n*r*.064f,bronze,.76f);
        }
    }
    m.local={};
}

// Twisted, interlocking links sag between the column collars.
void chain(Shape& m,P a,P b,float sag){
    P delta=b-a;
    int count=int((delta.len()+sag*.92f)/.368f);
    P normal=cross(delta,Y).unit();
    auto curve=[&](float t){return a+delta*t-Y*(4*sag*t*(1-t));};
    for(int i=0;i<count;i++){
        float u=(i+.5f)/count;
        P d=(curve(u+.01f)-curve(u-.01f)).unit();
        Frame link=move(curve(u))*forward(d,normal)*roll(.59f+i*.5f*pi);
        m.local=link;
        m.local.z*=1.68f;
        m.ring(-Y*.035f,.101f,.165f,.07f,12,i%5==1?bronze:darkGold,pi/12);
        if(i==count/2){
            P p=curve(u);
            m.local=move(p);
            m.cylinder(-Y*.39f,.082f,.067f,.28f,8,bronze);
            m.gem(-Y*.23f,-Y*1.17f,X*.292f,Z*.235f,gold,.46f);
            m.gem(-Y*.336f-Z*.127f,-Y*1.06f-Z*.136f,X*.204f,Z*.174f,hot,.45f);
        }
    }
    m.local={};
}

void haze(){
    // Let the smoke thin out as it crosses the lip of the court.
    Shape m;
    m.shadow=false;
    const float offset[]={-1.42f,-.21f,1.28f,3.55f,7.62f};
    const float alpha[]={0,.115f,.423f,.544f,0};
    for(int pass=0;pass<2;pass++){
        for(int i=0;i<8;i++){
            auto at=[&](int row,float u){
                auto rr=rim(offset[row]);
                return lift(mix(rr[i],rr[(i+1)%8],u),.127f+.44f*pass+.18f*row+
                       .39f*std::sin((i+u)*pi*2+pass*2.7f));
            };
            for(int j=0;j<12;j++)for(int k=0;k<4;k++){
                float a=j/12.f,b=(j+1)/12.f;
                P pts[]={at(k,a),at(k,b),at(k+1,b),at(k+1,a)};
                V uv[4];
                for(int l=0;l<4;l++)uv[l]=pts[l].flat().rot(.87f*pass)*(.096f+.024f*pass)+V{.51f*pass,0};
                auto first=m.vertices.size();
                m.polygon(pts,4,{pass?0x9ca6c8u:0xef8991u,Mist},Y,uv);
                for(size_t n=first;n<m.vertices.size();n++){
                    auto& color=m.vertices[n].rgba;
                    color=(color&0xffffffu)|(uint32_t(255*alpha[k+(n-first>1)])<<24);
                }
            }
        }
    }
    m.build("Rising ash");
}

void banner(Shape& m,P p,float w,float h,float rotation){
    m.local=move(p)*yaw(rotation);
    m.rod(-X*(w*.73f),X*(w*.73f),.048f,.048f,bronze);
    for(float s:{-1.f,1.f})m.oval(X*(w*.74f*s),{.10f,.10f,.10f},gold,7,4);
    for(int i=0;i<12;++i){
        float u=float(i)/12,v=float(i+1)/12;
        auto at=[&](float a,float t){
            return P{w*(a-.5f)+std::sin(5*t)*.055f,-h*t+t*t*(std::abs(a-.5f)*w*.68f),
                .09f*std::sin(a*tau*2.4f+t*2)+.087f*std::sin(t*3)-.076f*t};
        };
        for(int j=0;j<6;++j){
            float a=float(j)/6,b=float(j+1)/6;
            P quad[]={at(u,a),at(v,a),at(v,b),at(u,b)};
            V uv[]={{u,a},{v,a},{v,b},{u,b}};
            m.polygon(quad,4,Paint(0xffffff,Drapery),-Z,uv);
        }
    }
    m.local={};
}

// Seated guardians, with carved flanks, separate muzzle planes, pierced ears and gilded collars.
void jackal(Shape& m,Frame base){
    m.local=base;
    Paint obs(0x312c44,Armor),edge(0x514961,Armor);
    m.box({0,.21f,-.22f},{2.04f,.42f,2.82f},darkStone,.13f);
    m.box({0,.47f,-.22f},{2.14f,.095f,2.92f},bronze,.11f);
    m.box({0,.615f,-.22f},{1.95f,.2f,2.78f},stone,.09f);
    m.lathe({},{{.69f,.67f,.83f,-.48f},{1.22f,.69f,.89f,-.36f},{1.64f,.58f,.72f,-.12f},
        {2.08f,.6f,.63f,.17f},{2.57f,.44f,.42f,.28f},{2.94f,.38f,.38f,.35f}},10,obs);
    for(float s:{-1.f,1.f}){
        m.oval({s*.5f,1.13f,-.72f},{.38f,.58f,.69f},obs,9,6);
        m.rod({s*.39f,.79f,.67f},{s*.44f,2.05f,.37f},.145f,.238f,obs,8);
        m.rod({s*.39f,.9f,.65f},{s*.39f,1.03f,.62f},.17f,.163f,bronze,8);
        m.oval({s*.39f,.807f,.79f},{.213f,.129f,.336f},edge,8,5);
        for(int i=-1;i<=1;i++)m.gem({s*.39f+i*.095f,.8f,.924f},{s*.39f+i*.095f,.729f,1.153f},X*.038f,Y*.05f,gold);
    }
    for(int k=0;k<4;k++){
        float r=.615f-k*.032f;
        m.lathe({0,2.04f+k*.117f,.215f},{{0,r+.04f,r+.016f},{.103f,r,r}},14,k%2?bronze:gold);
    }
    m.gem({0,2.42f,.85f},{0,1.74f,.945f},X*.23f,Z*.09f,gold);
    m.gem({0,2.29f,.945f},{0,1.95f,1.01f},X*.086f,Z*.049f,hot);
    m.lathe({0,2.59f,.42f},{{0,.31f,.32f},{.23f,.47f,.45f,.08f},{.56f,.5f,.43f,.05f},
        {.79f,.402f,.35f},{.91f,.19f,.17f}},10,obs);
    m.lathe({0,2.76f,.89f},{{0,.18f,.45f,.05f},{.12f,.278f,.52f},{.279f,.211f,.49f,-.04f},{.4f,.213f,.28f,-.213f}},8,edge);
    m.oval({0,2.994f,1.326f},{.173f,.108f,.13f},black,7,4);
    for(float s:{-1.f,1.f}){
        m.gem({s*.26f,3.135f,.39f},{s*.597f,4.36f,.063f},X*.178f,Z*.159f,obs,.295f);
        m.face({s*.202f,3.427f,.535f},{s*.455f,3.48f,.513f},{s*.556f,4.21f,.164f},bronze,Z);
        m.gem({s*.12f,3.051f,.943f},{s*.457f,3.196f,.697f},Y*.075f,Z*.052f,flame,.51f);
        m.rod({s*.113f,3.145f,.926f},{s*.491f,3.306f,.567f},.064f,.028f,gold,5);
        m.gem({s*.19f,3.289f,.793f},{s*.537f,2.521f,.397f},X*.131f,Z*.069f,bronze,.39f);
    }
    m.gem({0,3.11f,.954f},{0,3.688f,.6f},X*.16f,Z*.091f,gold,.48f);
    m.local={};
}

void gate(){
    Shape m;
    for(int i=0;i<9;i++){
        float z=8.68f+.4f*i,y=.11f*i;
        m.box({0,y-.274f,z},{6.76f,.52f,.43f},stone.shaded(1.09f),.039f);
        m.box({0,y-.074f,z-.189f},{6.75f,.036f,.072f},bronze);
        m.box({0,y,z},{2.08f,.036f,.395f},{0x8e1e32,Cloth});
        for(float s:{-1.f,1.f})m.box({s*.956f,y+.014f,z},{.045f,.017f,.4f},gold);
    }
    m.box({0,4.28f,13.07f},{10.24f,8.15f,1.43f},darkStone,.26f);
    m.panel({-3.32f,7.44f,12.284f},{3.32f,7.44f,12.284f},{3.32f,.92f,12.284f},
            {-3.32f,.92f,12.284f},{0xffffff,Door},-Z);
    m.box({0,4.1f,12.247f},{.076f,6.45f,.073f},flame);
    m.box({0,.941f,12.223f},{6.47f,.07f,.13f},flame);
    for(float s:{-1.f,1.f}){
        m.box({s*3.42f,4.06f,12.15f},{.43f,6.5f,.58f},bronze,.075f);
        pillar(m,{s*3.91f,-.45f,11.44f},7.98f,.725f,0,false);
        pillar(m,{s*7.58f,-1.63f,12.26f},9.16f,.8f,.22f,false);
        m.box({s*5.84f,4.42f,12.8f},{3.4f,10.26f,2.25f},darkStone,.18f);
        banner(m,{s*5.78f,7.26f,11.38f},1.82f,5.08f,0);
        m.box({s*5.34f,-.94f,9.72f},{3.64f,2.22f,3.48f},darkStone,.13f);
        m.box({s*5.34f,.24f,9.72f},{3.65f,.14f,3.42f},bronze,.14f);
        jackal(m,move({s*5.34f,.29f,9.87f})*yaw(pi+s*.38f));
    }
    m.box({0,8.52f,12.19f},{11.f,.47f,2.42f},stone,.12f);
    m.box({0,8.82f,12.19f},{11.1f,.14f,2.51f},gold);
    m.slab({{-5.58f,8.9f,10.96f},{5.58f,8.9f,10.96f},{0,11.f,10.96f}},Z*2.2f,darkStone);
    m.local=move({0,4.21f,12.14f})*pitch(-pi*.5f);
    m.ring({},1.38f,1.45f,.042f,64,gold);
    m.ring({},1.53f,1.56f,.035f,64,hot);
    m.ring({},.75f,.81f,.065f,48,flame);
    m.build("The sealed gate");
}
}

void Temple::brazier(Shape& m,P p,float s){
    m.local=move(p).scaled(s);
    m.cylinder({},.67f,.72f,.16f,8,darkStone,pi/8);
    m.cylinder(Y*.16f,.64f,.56f,.12f,8,bronze,pi/8);
    m.cylinder(Y*.28f,.54f,.41f,.34f,10,black);
    m.cylinder(Y*.62f,.44f,.44f,.13f,10,gold);
    m.cylinder(Y*.75f,.36f,.65f,.36f,10,darkGold);
    m.cylinder(Y*1.11f,.69f,.67f,.10f,10,gold);
    m.cylinder(Y*1.21f,.57f,.49f,.026f,10,flame);
    for(int i=0;i<10;++i){
        P a=lift(dir(i*tau/10));
        m.rod(a*.364f+Y*.74f,a*.69f+Y*1.19f,.057f,.058f,bronze,5);
        m.gem(a*.65f+Y*1.105f,a*.79f+Y*1.62f,a*.09f,cross(Y,a)*.114f,gold,.32f);
    }
    m.local={};
    float energy=21.5f*s*s;
    fires.push_back({p+Y*1.234f*s,s,lamp(p+Y*1.78f*s,0xff8428,energy,6.5f*s,.48f*s),energy});
    auto& light=*stage().lights.GetComponent(fires.back().light);
    light.SetVolumetricsEnabled(true);
    light.volumetric_boost=.24f;
}

void Temple::build(){
    auto& sc=stage();
    auto& sky=sc.weathers.Create(wi::ecs::CreateEntity());
    sky.horizon={.049f,.082f,.198f};
    sky.zenith={.018f,.012f,.056f};
    sky.ambient={.124f,.185f,.343f};
    sky.fogStart=28.6f;
    sky.fogDensity=.041f;
    sky.SetHeightFog(false);

    sun=sc.Entity_CreateLight("Moonlight",{}, {.463f,.748f,1},3.41f,100,wi::scene::LightComponent::DIRECTIONAL);
    auto& l=*sc.lights.GetComponent(sun);
    l.SetCastShadow(true);
    l.SetVolumetricsEnabled(true);
    l.volumetric_boost=.055f;
    l.cascade_distances={51.f,112.f};
    l.forced_shadow_resolution=2048;
    l.radius=.162f;
    place(sun,upAxis({-.714f,1,.645f}));
    wi::renderer::SetShadowProps2D(2048);
    materials();
    court();
    gate();
    Shape m;
    Dice dice{67901};
    for(float s:{-1.f,1.f}){
        for(float z:{-5.22f,4.38f}){
            P p={s*11.41f,-.45f,z};
            m.box(p-Y*.72f,{2.32f,1.52f,2.4f},darkStone,.16f);
            brazier(m,p,1.14f);
        }
        for(float z:{-8.64f,8.52f}){
            P p={s*7.23f,-.32f,z};
            m.cylinder(p-Y*1.42f,1.45f,1.37f,1.43f,8,darkStone,pi/8);
            brazier(m,p,z<0?.91f:1.04f);
        }
        brazier(m,{s*3.48f,.05f,8.73f},.84f);
        for(int i=0;i<6;i++){
            float z=-7.65f+i*4.67f;
            P p={s*(i==1?14.38f:14.11f),-1.63f,z};
            pillar(m,p,i==0?3.5f:7.13f+.28f*(i%3),.846f,s*.18f,i==0);
            if(i%2==0 && i>0)banner(m,p+P{-s*.86f,6.82f,-.43f},1.42f,3.8f,-s*1.11f);
        }
        pillar(m,{s*10.08f,-1.62f,8.93f},7.24f,.806f,s*.22f,false);
        pillar(m,{s*11.25f,-1.57f,-8.25f},3.12f,1.03f,s*.24f,true);
        pillar(m,{s*7.03f,-1.6f,-11.04f},3.55f,.867f,s*.26f,true);
        chain(m,{s*13.4f,3.33f,5.91f},{s*10.03f,2.77f,8.37f},1.72f);
        chain(m,{s*13.58f,2.89f,-3.36f},{s*13.27f,2.01f,1.94f},1.57f);
        chain(m,{s*13.63f,2.89f,.92f},{s*13.44f,3.41f,6.37f},2.07f);
        chain(m,{s*13.78f,2.61f,-2.97f},{s*11.41f,1.47f,-8.32f},1.84f);
        chain(m,{s*11.21f,1.38f,-8.31f},{s*7.18f,1.74f,-11.03f},1.78f);
        for(int i=0;i<4;i++){
            float z=5.56f+4.05f*i;
            pillar(m,{s*(16.8f+i*.17f),-1.9f,z},8.16f,1.2f,s*.43f,false);
        }
        for(float z:{-6.64f,.22f,6.55f}){
            lavaLights.push_back(lamp({s*(z==.22f?11.33f:9.51f),.32f,z},0xff460d,15,5.61f,.85f));
        }
        for(float z:{-8.31f,8.76f})
            lavaLights.push_back(lamp({s*3.9f,.11f,z},0xff420d,11.8f,5.97f,.81f));
    }
    m.build("The colonnade");
    gateLight=lamp({0,2.42f,10.36f},0xff550e,46,8,.95f);
    lamp({0,6,-3.35f},0x9aafff,27,13,3);
    lavaLights.push_back(lamp({0,.11f,-8.89f},0xff4c12,17,5.25f,1));
    for(int i=0;i<350;i++){
        V v={dice.range(-20,20),dice.range(-16,21)};
        if((v-inside(v,-1.03f)).len()<.05f) continue;
        float rise=sat((std::abs(v.x)-13)*.32f)+sat((v.z-10.5f)*.2f);
        float h=dice.range(.27f,.87f)+rise*dice.range(.67f,4.7f);
        float r=dice.range(.22f,.86f)+rise*.58f;
        m.local=move(lift(v,-1.9f))*yaw(dice.unit()*tau)*roll(dice.sym()*.34f);
        Paint basalt=darkStone.shaded(dice.range(.52f,1.23f));
        m.lathe({},{{-.28f,r,r*.79f},{h*.67f,r*.88f,r*.8f,.07f},{h,r*.44f,r*.36f,-.16f}},6,basalt);
    }
    m.build("Basalt");
    m.shadow=false;
    for(int layer=0;layer<2;layer++){
        P p=Y*(-1.356f+layer*.024f);
        m.quad(p-X*52-Z*44,p-X*52+Z*44,p+X*52+Z*44,p+X*52-Z*44,
               {0x15101a,layer==0?Magma:Foam},Y);
        m.build(layer==0?"Phlegethon":"Lava eddies");
    }
    haze();
}
void Temple::update(float t,float rage){
    auto& sc=stage();
    auto& mist=*sc.materials.GetComponent(material(Mist));
    mist.texMulAdd={1,1,.021f*t,-.006f*t};
    mist.SetDirty();
    for(int i=0;i<2;++i){
        auto& m=*sc.materials.GetComponent(material(i==0?Magma:Foam));
        m.texMulAdd={i==0?1.f:1.31f,i==0?1.f:1.23f,t*(i==0?.0061f:-.0096f),t*(i==0?.015f:-.008f)};
        m.SetDirty();
    }
    int j=0;
    for(auto& f:fires){
        float tt=t+2.712f*j;
        float pulse=1+.09f*std::sin(12*tt)+.092f*std::cos(7.81f*tt)+.062f*std::sin(19*tt);
        sc.lights.GetComponent(f.light)->intensity=pulse*f.energy;
        fx::fire(f.p,f.scale,tt,j++);
    }
    for(auto id:lavaLights)sc.lights.GetComponent(id)->intensity=(12.7f+2.1f*std::sin(t*3.2f+1.68f*j++))*(1+.4f*rage);
    sc.lights.GetComponent(gateLight)->intensity=(48.f+9*std::sin(t*2.35f))*(1+rage*.93f);
    for(int i=0;i<210;++i){
        Dice r{(i+211u)*1021u};
        float phase=frac(r.unit()+t*r.range(.09f,.258f));
        int side=r.index(8);
        V v=mix(rim(.44f)[side],rim(3.43f)[(side+1)%8],r.unit());
        P pos=lift(v,-1.33f+phase*r.range(2.44f,6.9f))+P{.63f*std::sin(i+5*phase),0,.23f*std::cos(7*phase+i)};
        float sz=r.range(.007f,.033f);
        fx::spark(pos,fx::screenUp*sz*1.6f+X*sz*.45f,X*sz*.63f,{4,1.3f,.04f,1-phase},{2,.17f,.03f,0},2.2f);
    }
}
}
