#include "temple.hpp"
#include "fx.hpp"

namespace vow {
namespace {
const Paint stone(0x5c546c,Stone),lightStone(0x827b8a,Stone),black(0x282034,Armor),
    gold(0xebb669,Ingot),brass(0xa96337,Ingot),white(0xffedc4,LightGold),
    foam(0x86fff3,Lunar),blue(0x329cf2,Azure),ruby(0xf33172,Rose);

void gateway(Shape& m){
    for(int k=0;k<6;k++){
        P p={0,.043f+k*.054f,.37f*k-.29f};
        m.box(p-Y*.213f,{3.64f,.43f,.445f},stone,.056f);
        m.box(p-Z*.18f,{3.61f,.032f,.058f},brass);
        m.box(p+Y*.018f,{1.44f,.039f,.381f},{0x852138,Cloth});
        for(float s:{-1.f,1.f})m.box(p+P{s*.646f,.041f,0},{.042f,.014f,.39f},gold);
    }
    m.box({0,-1.03f,.77f},{3.47f,1.52f,2.4f},black,.12f);
    for(float side:{-1.f,1.f}){
        P base={side*1.52f,.03f,1};
        m.box(base+Y*.19f,{1.04f,.47f,1.14f},black,.1f);
        m.box(base+Y*.47f,{1.08f,.106f,1.16f},gold,.042f);
        m.cylinder(base+Y*.52f,.487f,.413f,.39f,10,stone);
        m.cylinder(base+Y*.91f,.446f,.458f,.081f,10,brass);
        m.cylinder(base+Y*.98f,.354f,.32f,2.18f,12,black);
        for(int i=0;i<10;i++){
            P v=lift(dir(i*tau/10));
            m.rod(base+v*.365f+Y,base+v*.32f+Y*3.1f,.061f,.048f,lightStone,5);
        }
        m.cylinder(base+Y*3.07f,.45f,.485f,.16f,10,gold);
        m.box(base+Y*3.33f,{1.03f,.17f,1.03f},black,.043f);
        m.gem(base+Y*3.38f,base+Y*4.74f-X*(side*.29f),X*.296f,Z*.238f,gold,.46f);
        m.gem(base+P{0,3.56f,-.161f},base+P{-side*.19f,4.52f,-.083f},X*.226f,Z*.141f,black,.46f);
    }
    m.local=move({0,2.548f,1.41f})*pitch(-pi/2);
    m.ring(-Y*.24f,1.13f,1.43f,.56f,38,stone,-pi/2,pi);
    m.ring(Y*.31f,1.127f,1.216f,.1f,38,gold,-pi/2,pi);
    for(int i=0;i<13;i++){
        P n=lift(dir((i-6)*pi/13));
        m.gem(Y*.335f+n*1.268f,Y*.351f+n*(i%2?.1f+1.36f:1.55f),cross(n,Y)*.106f,Y*.101f,brass,.55f);
    }
    m.local={};
    m.gem({0,3.38f,.94f},{0,4.64f,1},X*.53f,Z*.235f,gold);
    m.gem({0,3.56f,.76f},{0,4.39f,.81f},X*.29f,Z*.156f,black);
    m.gem({0,3.71f,.622f},{0,4.22f,.704f},X*.128f,Z*.086f,white);
}
void urn(Shape& m){
    m.cylinder({},.31f,.29f,.07f,12,brass);
    m.lathe({},{{.064f,.232f,.232f},{.175f,.236f,.236f},{.52f,.391f,.391f},
        {.651f,.408f,.408f},{.734f,.357f,.357f},{.879f,.169f,.169f},{.996f,.204f,.204f}},12,black);
    m.cylinder(Y*.56f,.409f,.414f,.092f,12,brass);
    m.cylinder(Y*.66f,.42f,.408f,.047f,12,gold);
    m.cylinder(Y*.92f,.216f,.241f,.092f,12,gold);
    m.ring(Y*1.008f,.173f,.257f,.069f,12,brass);
    m.cylinder(Y*1.019f,.164f,.141f,.045f,12,white);
    for(int j=0;j<10;j++){
        P n=lift(dir(tau*j/10)),u=cross(n,Y);
        m.gem(n*.28f+Y*.193f,n*.42f+Y*.54f,u*.068f,n*.033f,j%2?brass:gold);
    }
    for(float s:{-1.f,1.f}){
        m.local=move({s*.31f,.81f,0})*pitch(pi/2);
        m.ring({},.104f,.15f,.073f,11,gold);
    }
    m.local={};
    m.gem({0,.271f,-.344f},{0,.897f,-.243f},X*.23f,Z*.19f,gold,.54f);
    m.gem({0,.445f,-.456f},{0,.776f,-.425f},X*.097f,Z*.062f,white,.49f);
}
void well(Shape& m){
    m.cylinder({},1.056f,.946f,.21f,12,stone);
    m.cylinder(Y*.207f,.984f,.996f,.061f,12,gold);
    m.cylinder(Y*.268f,.924f,.79f,.24f,12,black);
    m.cylinder(Y*.506f,.857f,.95f,.16f,12,brass);
    m.ring(Y*.662f,.725f,.965f,.116f,12,gold);
    m.cylinder(Y*.578f,.701f,.762f,.1f,12,foam);
    for(int j=0;j<12;j++){
        P n=lift(dir(j*tau/12)),u=cross(n,Y);
        m.gem(n*.925f+Y*.221f,n+Y*.831f,u*.125f,n*.105f,black);
        m.gem(n*.991f+Y*.348f,n*1.032f+Y*.754f,u*.065f,n*.062f,gold);
    }
    // A bronze canopy and an open glass disc in the silhouette of a scale.
    for(float s:{-1.f,1.f}){
        P p={s*.841f,0,.412f};
        m.rod(p+Y*.32f,p+Y*1.9f,.074f,.052f,gold);
        m.gem(p+Y*1.81f,p+Y*2.35f,X*.127f,Z*.127f,foam);
        m.rod(p+Y*1.88f,{0,2.425f,.412f},.074f,.046f,brass);
    }
    m.local=move({0,1.59f,.363f})*pitch(-pi/2);
    m.ring({},.467f,.539f,.08f,20,gold);
    m.gem(-Z*.412f,Z*.412f,X*.207f,Y*.195f,white);
}
void pillar(Shape& m){
    m.cylinder({},1.03f,.969f,.159f,8,stone,pi/8);
    m.cylinder(Y*.157f,.94f,.953f,.092f,8,gold,pi/8);
    m.cylinder(Y*.25f,.9f,.755f,.214f,12,black);
    m.cylinder(Y*.464f,.79f,.756f,.113f,12,brass);
    m.cylinder(Y*.577f,.667f,.615f,1.415f,16,stone);
    for(int i=0;i<12;i++){
        P v=lift(dir(i*tau/12)),u=cross(v,Y);
        m.rod(v*.661f+Y*.56f,v*.618f+Y*1.94f,.052f,.05f,lightStone,5);
        if(i%3==0)m.gem(v*.716f+Y*.74f,v*.68f+Y*1.778f,u*.144f,v*.048f,gold,.65f);
    }
    m.cylinder(Y*1.906f,.725f,.775f,.103f,12,gold);
    m.cylinder(Y*2.009f,.741f,.853f,.168f,12,black);
    m.cylinder(Y*2.177f,.896f,.877f,.086f,8,stone,pi/8);
    m.ring(Y*2.263f,.569f,.642f,.02f,16,brass);
    m.gem(Y*2.26f-Z*.498f,Y*2.26f+Z*.498f,X*.28f,Y*.088f,gold);
}

void aura(V loc,Hue hue,float time,float power){
    P o=lift(loc,.084f);
    fx::Ink ink=color(hue,power,2.29f);
    fx::glow(o,X*1.62f,Z*1.62f,fx::alpha(ink,.52f));
    fx::circle(o,1.32f,.043f,ink);
    for(int i=0;i<5;i++){
        float a=time*.78f+tau*i/5;
        fx::band(o,1.108f,1.154f,ink,ink,a,.87f,12);
        P n=lift(dir(a-.205f)),v=cross(n,Y);
        fx::spark(o+n*1.306f,n*.21f,v*.084f,ink,ink);
    }
}
}
void Temple::interiors(){
    travelers();landmarks();
    Shape m;
    gateway(m);
    Id arch=m.bake("Threshold");
    m.panel({-1.21f,2.64f,1.53f},{1.21f,2.64f,1.53f},{1.21f,.242f,1.53f},{-1.21f,.242f,1.53f},
        {0xffffff,Door},-Z);
    m.local=move({0,2.61f,1.535f})*pitch(-pi/2);
    m.cylinder({},1.196f,1.189f,.13f,32,black);
    m.ring(Y*.13f,.64f,.71f,.023f,22,brass);
    m.gem(Y*.14f-Z*.506f,Y*.14f+Z*.506f,X*.235f,Y*.098f,brass);
    Id seal=m.bake("Seal");
    for(int i=0;i<2;i++){
        gate[i]=instance(arch);doors[i]=instance(seal);
        archLights[i]=lamp({},0xffce6c,0,5.4f,.55f);
    }
    urn(m);
    Id vessel=m.bake("Treasure amphora");
    for(auto& id:urns)id=instance(vessel);
    pillar(m);
    Id col=m.bake("Shelter");
    for(auto& id:cover)id=instance(col);
    well(m);store=m.build("Wishing well");
    shopLight=lamp({},0x5affbb,0,4.85f,.44f);
}

void Temple::gateFX(const Battle& world,float t){
    auto& sc=stage();const auto& r=world.room;
    const bool ready=world.phase==Phase::Exits||world.phase==Phase::Crossing||world.phase==Phase::Shop||
        (world.phase==Phase::Gift&&world.source==Source::Merchant);
    for(int i=0;i<maxUrns;i++){
        show(urns[i],world.pots[i].whole);
        if(world.pots[i].whole){
            P p=lift(world.pots[i].pos,1.07f);
            float flicker=std::pow(sat(.48f+.52f*std::sin(3.66f*t+i*24.7f)),6.f);
            fx::flare(p,.353f,{2.22f,.73f,.11f,.34f});
            fx::star(p,.22f*flicker,{2.97f,1.27f,.26f,.89f});
        }
    }
    for(int i=0;i<maxPillars;i++)if(i<r.columnCount){
        auto& c=r.columns[i];
        Frame f=move(lift(c.pos)).scaled(c.radius);
        f.y*=coverHeight[i];place(cover[i],f);
    }
    for(int i=0;i<r.exits();i++){
        auto& light=*sc.lights.GetComponent(archLights[i]);
        show(doors[i],!ready);
        light.intensity=0;
        if(!ready)continue;
        V entrance=r.gate(i);
        Hue tone=contract(world.routes[i].type).color;
        float power=world.phase==Phase::Exits?smooth(world.phaseTime*3.9f):1.f;
        float pulse=.9f+std::sin(3.76f*t+3.1f*i)*.122f;
        bool selected=i==world.walkingTo||world.nearbyTarget()==i;
        light.color=xyz(linear(tone));
        light.intensity=power*pulse*(selected?40:27);
        fx::Ink ink=color(tone,power,1.9f);
        aura(entrance-V{0,.58f},tone,t,power*(selected?1:.69f));
        P p=lift(entrance,1.91f)+Z*1.91f;
        fx::quad(p-X*1.1f-Y*1.513f,p+X*1.1f-Y*1.513f,p+X*1.1f+Y*1.013f,p-X*1.1f+Y*1.013f,
            ink,ink,fx::alpha(ink,.07f),fx::alpha(ink,.07f));
        fx::glow(p,X*1.39f,Y*2.038f,fx::gain(ink,1.4f*pulse),32);
        for(int k=0;k<3;k++){
            float phase=frac(t*.52f+k/3.f);
            float radius=.14f+.86f*phase;
            P last=p+Y*1.49f*radius;
            for(int j=1;j<=32;j++){
                V a=dir(j*tau/32);
                P q=p+P{a.x,1.49f*a.z,0}*radius;
                fx::quad(q,last,last+X*.028f,q+X*.028f,fx::alpha(ink,1-phase));last=q;
            }
        }
        Dice dr{unsigned(637+27*i)};
        for(int j=0;j<45;j++){
            float v=frac(t*dr.range(.36f,.61f)+dr.unit());
            P q=p+P{dr.sym()*1.14f,(v-.48f)*3.764f,dr.range(-.41f,.59f)};
            fx::spark(q,Y*dr.range(.04f,.21f),X*.018f,fx::gain(ink,2),fx::alpha(ink,0));
        }
    }
    show(store,ready&&r.market());
    sc.lights.GetComponent(shopLight)->intensity=0;
    if(ready&&r.market()){
        aura(r.well(),0x76ffc4,-t,.7f);
        P p=lift(r.well(),1.42f);
        sc.lights.GetComponent(shopLight)->intensity=11.4f;
        fx::flare(p,1.31f,{.02f,.918f,.515f,.41f});
        fx::star(p+Y*.236f,.4f,{4.38f,2.93f,.87f,.82f});
    }
}
}
