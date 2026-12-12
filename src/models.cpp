#include "actors.hpp"
namespace vow {
namespace {
const Paint coal(0x171427,Rock),mail(0x282739,Armor),leather(0x593132,Rock),dark(0x111222,Cloth);
const Paint black(0x28202f,Armor),edge(0x605262,Armor),blood(0xad1126,Cloth),red(0xff2932,Cloth);
const Paint ochre(0xb46728,Ingot),brass(0xf3a345,Ingot),gold(0xffd779,Ingot),pale(0xfff0b0,Armor);
const Paint ivory(0xfff6df,Armor),bone(0xe4ccaa,Armor),shadow(0xafa3a1,Armor),midnight(0x484767,Armor);
const Paint cyan(0x25ffde,Cyan),white(0xffffff,Lunar),ember(0xff431d,Cinder),flame(0xff9318,Fire);
const Paint ruby(0xff1a41,Scarlet),amethyst(0xaf54ff,Purple),glint(0xffce42,LightGold);
const Paint violet(0x702697,Cloth),plum(0x39194e,Armor),lilac(0xb88adc,Armor);

void sunbadge(Shape& m,P p,P axis,float scale,Paint color){
    auto old=m.local;
    m.local=old*move(p)*upAxis(axis);
    m.local=m.local.scaled(scale);
    m.cylinder({},.78f,.7f,.28f,12,ochre);
    m.cylinder(Y*.27f,.67f,.48f,.27f,12,color);
    m.cylinder(Y*.54f,.48f,0,.15f,12,gold);
    for(int i=0;i<12;i++){
        P d=lift(dir(i*tau/12));
        m.gem(d*.59f+Y*.19f,d*1.14f+Y*.16f,cross(Y,d)*.174f,Y*.09f,color,.29f);
    }
    m.local=old;
}
void horn(Shape& m,std::initializer_list<P> p,float radius,Paint color,Paint tip){
    int n=int(p.size())-1;
    auto r=[&](int i){return radius*(1-std::pow(float(i)/n,1.3f));};
    for(int i=0;i<n;++i){
        P a=p.begin()[i],b=p.begin()[i+1];
        m.rod(a,b,r(i),r(i+1),i==n-1?tip:color,7);
        if(i>0)m.oval(a,{r(i),r(i),r(i)},color,7,4);
    }
}
void wings(Shape& m,P root,float s,float size){
    for(int i=0;i<5;i++){
        float f=i/4.f;
        P a=root+P{.033f*s,-.17f*f,-.04f*f}*size;
        P b=root+P{(.32f-.114f*f)*s,.42f-.41f*f,-.464f+.111f*f}*size;
        P mid=mix(a,b,.43f);
        P wide={0,.078f*size,.047f*size};
        m.gem(a,b,wide,X*(s*.052f*size),i%2?brass:gold,.48f);
        m.rod(a+X*(s*.03f*size),b,.018f*size,0,ochre,4);
    }
}
void boots(Kit& k,bool heavy,bool boss){
    Shape m;
    float w=heavy?.199f:.122f;
    m.cylinder({},w*1.35f,w*.9f,1,8,mail,pi/8);
    m.cylinder(Y*.25f,w*1.35f,w*1.09f,.12f,8,leather,pi/8);
    m.cylinder(Y*.67f,w*1.08f,w*.99f,.07f,8,ochre,pi/8);
    k.leg=m.bake("Cuisses");
    m.lathe({},{{0,w,w},{.18f,w*1.15f,w*1.16f},{.9f,w*.78f,w*.82f},{1,w*.93f,w}},8,heavy?edge:bone,pi/8);
    m.cylinder(Y*.18f,w*1.21f,w*1.15f,.09f,8,brass,pi/8);
    m.cylinder(Y*.82f,w*.92f,w*.96f,.105f,8,ochre,pi/8);
    m.gem({0,-.196f,w*.82f},{0,.83f,w*.81f},X*w*.83f,Z*w*.58f,heavy?brass:ivory,.282f);
    if(boss)m.gem({0,.02f,w*1.39f},{0,.45f,w*1.23f},X*w*.32f,Z*w*.15f,flame);
    k.shin=m.bake("Greaves");
    m.lathe({},{{-.08f,w*1.1f,w*1.52f,w*.49f},{-.032f,w*1.14f,w*1.66f,w*.46f},
        {.072f,w*.93f,w*1.4f,w*.41f},{.117f,w*.8f,w}},8,leather,pi/8);
    m.lathe({},{{-.023f,w*1.11f,w*1.1f,w*1.12f},{.04f,w,w*1.12f,w},{.113f,w*.76f,w*.78f,w*.86f}},8,
        heavy?brass:bone,pi/8);
    k.boot=m.bake("Sabatons");
}
}
Kit makeKnight(){
    Kit k;
    Shape m;
    boots(k,false,false);
    // Head is locally centred on the neck joint. Its black T-shaped visor remains readable at distance.
    m.lathe({},{{.02f,.156f,.18f},{.12f,.248f,.255f},{.355f,.265f,.264f},{.44f,.241f,.244f},
        {.535f,.156f,.157f},{.578f,.058f,.058f}},14,dark);
    m.lathe({},{{.31f,.281f,.286f},{.413f,.269f,.265f},{.522f,.198f,.206f},
        {.594f,.104f,.109f},{.61f,.014f,.016f}},14,ivory);
    m.lathe({},{{.296f,.283f,.286f},{.332f,.288f,.29f},{.351f,.279f,.286f}},14,brass);
    m.gem({0,.097f,.298f},{0,.436f,.251f},X*.078f,Z*.068f,gold,.61f);
    m.gem({0,.307f,.28f},{0,.608f,-.046f},X*.067f,P{0,.052f,.044f},gold);
    m.gem({0,.397f,.294f},{0,.57f,.157f},X*.045f,P{0,.029f,.039f},cyan);
    for(float s:{-1.f,1.f}){
        m.gem({s*.038f,.219f,.292f},{s*.228f,.287f,.202f},Y*.03f,Z*.028f,cyan,.56f);
        m.quad({s*.045f,.17f,.278f},{s*.239f,.221f,.182f},{s*.208f,.029f,.149f},{s*.076f,-.034f,.268f},
                ivory,P{s,0,1});
        m.quad({s*.235f,.315f,.178f},{s*.241f,.305f,-.177f},{s*.212f,.034f,-.204f},
               {s*.193f,-.011f,.159f},bone,X*s);
        m.rod({s*.05f,.186f,.27f},{s*.258f,.231f,.128f},.018f,.03f,gold,5);
        m.rod({s*.038f,.278f,.291f},{s*.239f,.332f,.172f},.037f,.021f,ivory,6);
        wings(m,{s*.221f,.338f,.014f},s,1.04f);
        sunbadge(m,{s*.251f,.28f,.021f},X*s,.088f,gold);
    }
    m.quad({-.22f,.33f,-.186f},{.22f,.33f,-.186f},{.245f,.07f,-.201f},{-.245f,.07f,-.201f},ivory,-Z);
    m.rod({0,.593f,.112f},{0,.631f,-.069f},.046f,.059f,gold,6);
    m.rod({0,.631f,-.069f},{0,.535f,-.212f},.059f,.043f,brass,6);
    m.gem({0,.52f,-.198f},{0,.398f,-.275f},X*.073f,Z*.043f,brass);
    for(float s:{-1.f,1.f}){
        m.rod({s*.016f,.489f,-.24f},{s*.237f,.363f,-.171f},.024f,.018f,gold,5);
        m.rod({s*.036f,.426f,-.255f},{s*.232f,.324f,-.175f},.022f,.016f,ochre,5);
    }
    k.head=m.bake("Ivory winged helm");

    m.lathe({},{{-.1f,.209f,.159f},{.28f,.265f,.203f},{.534f,.359f,.226f},
        {.684f,.32f,.18f},{.78f,.164f,.139f}},10,mail);
    for(int i=0;i<3;i++){
        m.lathe(Y*(.10f+i*.108f),{{0,.235f+i*.022f,.194f},{.104f,.243f+i*.023f,.206f}},10,
            i%2?midnight:edge);
    }
    m.rod({-.249f,.16f,.134f},{.28f,.697f,.141f},.059f,.086f,leather,6);
    m.rod({.25f,.19f,-.145f},{-.28f,.674f,-.182f},.056f,.083f,leather,6);
    for(float s:{-1.f,1.f}){
        m.gem({s*.292f,.69f,.036f},{s*.028f,.358f,.238f},P{s*.071f,.082f,.039f},Z*.059f,brass);
        sunbadge(m,{s*.23f,.626f,.183f},{s*.27f,.34f,.78f},.117f,gold);
    }
    m.oval({0,.721f,0},{.346f,.121f,.277f},red,10,5);
    m.lathe({},{{.705f,.342f,.263f},{.817f,.318f,.237f},{.842f,.255f,.207f}},12,blood);
    m.rod({-.26f,.812f,.111f},{.24f,.715f,.211f},.055f,.064f,red,8);
    k.torso=m.bake("Oathkeeper's mantle");
    m.lathe({},{{-.275f,.367f,.284f},{-.031f,.268f,.231f},{.11f,.22f,.179f}},10,blood);
    for(int i=0;i<10;i++){
        m.local=yaw(i*tau/10);
        m.slab({{-.083f,.01f,.22f},{.083f,.01f,.22f},{.115f,-.29f,.348f},
            {0,-.368f,.376f},{-.115f,-.29f,.348f}},Z*.027f,i%2?bone:ivory);
        m.rod({-.105f,-.252f,.363f},{.105f,-.252f,.363f},.021f,.017f,brass,4);
    }
    m.local={};
    m.lathe({},{{-.033f,.304f,.266f},{.119f,.26f,.209f}},12,ochre);
    m.lathe({},{{.01f,.308f,.266f},{.081f,.285f,.246f}},12,leather);
    sunbadge(m,{0,.056f,.265f},Z,.1f,gold);
    k.waist=m.bake("Lamellar falds");

    m.oval({}, {.247f,.189f,.246f},bone,9,5);
    m.lathe({},{{-.076f,.251f,.23f},{.017f,.274f,.26f},{.139f,.205f,.191f},
        {.198f,.09f,.09f}},10,ivory);
    m.cylinder(-Y*.091f,.246f,.268f,.046f,10,brass);
    m.cylinder(Y*.012f,.28f,.263f,.032f,10,gold);
    // Radial trim keeps the rounded pauldrons distinct from the white helmet overhead.
    m.cylinder(Y*.14f,.211f,.174f,.026f,10,ochre);
    sunbadge(m,Y*.164f,Y,.132f,brass);
    for(int j=0;j<6;j++){
        P n=lift(dir(j*tau/6));
        m.gem(n*.11f+Y*.195f,n*.269f+Y*.05f,cross(Y,n)*.028f,n*.019f,brass);
    }
    k.pauldron=m.bake("Sun plate");
    m.cylinder({},.137f,.096f,1,8,midnight);
    m.cylinder(Y*.5f,.128f,.117f,.15f,8,brass);
    k.upper=m.bake("Sleeve");
    m.lathe({},{{0,.106f,.106f},{.18f,.144f,.141f},{.945f,.088f,.094f},{1,.103f,.103f}},8,brass);
    m.cylinder(Y*.209f,.143f,.125f,.116f,8,gold);
    m.cylinder(Y*.81f,.113f,.102f,.086f,8,gold);
    m.gem({0,-.04f,.131f},{0,.92f,.093f},X*.081f,Z*.061f,ivory,.31f);
    k.lower=m.bake("Vambrace");
    m.oval({}, {.115f,.114f,.129f},leather,8,5);
    m.rod({-.064f,.056f,.02f},{.064f,.056f,.02f},.081f,.081f,ochre,6);
    k.hand=m.bake("Glove");

    // Blade local Z runs from the grip through the diamond tip.
    m.rod(-Z*.328f,Z*.281f,.045f,.042f,leather,8);
    m.oval(-Z*.316f,{.073f,.073f,.109f},brass,8,5);
    for(int i=0;i<6;i++)m.rod(Z*(-.263f+.075f*i),Z*(-.245f+.075f*i),.048f,.048f,gold,8);
    m.gem(Z*.168f,Z*1.922f,X*.132f,Y*.056f,cyan,.236f);
    for(float s:{-1.f,1.f}){
        m.rod({s*.111f,0,.355f},{s*.132f,0,.629f},.024f,.023f,white,5);
        m.rod({s*.132f,0,.624f},{0,0,1.921f},.023f,.006f,white,5);
        m.gem({0,s*.052f,.26f},{0,s*.018f,1.57f},X*.033f,Y*.016f,gold,.26f);
        for(int i=0;i<3;++i)
            m.gem({s*.039f,0,.193f+i*.068f},{s*(.405f-i*.068f),0,.543f-i*.022f},
                  P{-.059f*s,0,.041f},Y*.069f,i==0?gold:brass,.55f);
    }
    sunbadge(m,{0,.027f,.249f},Y,.146f,brass);
    sunbadge(m,{0,-.027f,.249f},-Y,.146f,brass);
    k.weapon=m.bake("Dawnfire");
    return k;
}

Kit makeHound(){
    Kit k;
    Shape m;
    // Low, forward-heavy silhouettes with fissures between basalt scales.
    m.oval({0,.028f,.23f},{.408f,.402f,.733f},black,9,6);
    m.oval({0,-.044f,-.46f},{.284f,.282f,.438f},mail,8,5);
    for(int i=0;i<5;i++){
        float f=i/4.f;
        P p={0,.18f-.137f*f,.44f-.956f*f};
        m.gem(p+P{0,-.114f,.184f},p+P{0,.433f-.115f*f,-.315f},
            X*(.402f-.141f*f),P{0,.151f,.093f},i==0?ochre:edge,.44f);
        m.gem(p+P{0,.14f,.108f},p+P{0,.448f-.115f*f,-.31f},X*.076f,Y*.044f,ember,.26f);
        for(float s:{-1.f,1.f}){
            m.gem(p+P{s*(.414f-.123f*f),-.28f,.012f},p+P{s*(.22f-.056f*f),.196f,-.089f},
                Z*.117f,X*.047f,i%2?ruby:ochre);
        }
    }
    k.torso=m.bake("Ash hound");
    m.oval({0,.028f,.08f},{.344f,.322f,.373f},edge,8,5);
    m.lathe({},{{-.216f,.16f,.264f,.26f},{-.12f,.248f,.32f,.28f},{.039f,.257f,.31f,.293f},
        {.22f,.231f,.273f,.128f}},8,black);
    m.gem({0,.273f,-.12f},{0,.09f,.64f},X*.119f,Y*.116f,ochre);
    m.oval({0,-.072f,.567f},{.17f,.11f,.149f},coal,7,5);
    for(float s:{-1.f,1.f}){
        m.gem({s*.064f,.044f,.571f},{s*.366f,.181f,.129f},Y*.07f,Z*.05f,flame,.59f);
        m.rod({s*.083f,.097f,.504f},{s*.396f,.226f,.239f},.069f,.081f,brass,5);
        m.gem({s*.119f,.111f,.081f},{s*.441f,.562f,-.27f},X*.129f,Z*.123f,edge,.41f);
        m.gem({s*.166f,.172f,.179f},{s*.411f,.525f,-.212f},X*.069f,Z*.072f,ember,.39f);
        horn(m,{{s*.189f,.13f,.032f},{s*.375f,.257f,-.161f},
            {s*.465f,.355f,-.507f},{s*.455f,.575f,-.758f}},.127f,brass,gold);
        m.rod({s*.21f,-.104f,.43f},{s*.164f,-.343f,.544f},.057f,0,bone,5);
        m.rod({s*.277f,-.061f,.347f},{s*.129f,-.122f,.626f},.04f,.012f,ruby,5);
        m.gem({s*.32f,.06f,.258f},{s*.514f,-.271f,-.28f},X*.136f,Y*.22f,ochre,.49f);
    }
    m.gem({0,-.24f,.069f},{0,-.277f,.59f},X*.207f,Y*.08f,edge,.64f);
    k.head=m.bake("Horned muzzle");
    m.oval(Y*.251f,{.169f,.48f,.19f},edge,8,5);
    m.cylinder(Y*.41f,.137f,.091f,.594f,8,black);
    k.leg=m.bake("Hound haunch");
    m.cylinder({},.107f,.067f,1,7,black);
    m.cylinder(Y*.52f,.101f,.092f,.19f,8,ember);
    m.cylinder(Y*.74f,.098f,.088f,.1f,8,gold);
    k.shin=m.bake("Hound leg");
    m.oval(Z*.052f,{.126f,.103f,.177f},edge,8,4);
    for(int i=-1;i<=1;i++)m.rod({i*.07f,0,.165f},{i*.085f,-.052f,.298f},.03f,0,bone,5);
    k.boot=m.bake("Claws");
    m.rod({},{0,-.11f,-.37f},.112f,.086f,edge,7);
    m.rod({0,-.11f,-.37f},{0,.077f,-.68f},.095f,.053f,ochre,6);
    m.gem({0,-.019f,-.523f},{0,.377f,-.819f},X*.072f,Y*.096f,ruby);
    k.waist=m.bake("Burning tail");
    return k;
}

Kit makeSeer(){
    Shape m;
    Kit k;
    // A hollow, inverted bell with detached hands and a violet astrolabe.
    m.lathe({},{{-.37f,.196f,.173f},{.012f,.28f,.21f},
        {.38f,.381f,.256f},{.522f,.305f,.216f}},9,plum);
    for(int i=0;i<10;i++){
        m.local=yaw(i*tau/10);
        float end=-.63f-.24f*std::cos(i*pi);
        m.gem({0,.19f,.184f},{0,end,.513f},X*.211f,Z*.113f,i%2?violet:plum,.67f);
        m.gem({0,.081f,.27f},{0,end,.545f},X*.029f,Z*.026f,i%2?amethyst:brass,.58f);
        m.gem({0,.101f,.19f},{0,.64f,.454f},X*.173f,Z*.126f,i%2?lilac:brass,.57f);
    }
    m.local={};
    m.cylinder(-Y*.124f,.277f,.298f,.113f,9,brass);
    m.gem({0,.46f,.321f},{0,-.158f,.337f},X*.15f,Z*.09f,gold);
    m.gem({0,.393f,.392f},{0,.027f,.399f},X*.077f,Z*.078f,amethyst);
    k.torso=m.bake("Oracle robes");
    m.lathe({},{{-.22f,.235f,.206f},{-.094f,.325f,.302f},{.169f,.309f,.253f},
        {.372f,.195f,.19f,-.073f},{.638f,0,0,-.258f}},10,violet);
    m.oval({0,.039f,.176f},{.25f,.307f,.181f},dark,9,6);
    for(float s:{-1.f,1.f}){
        m.gem({s*.016f,.105f,.361f},{s*.23f,.186f,.285f},Y*.032f,Z*.032f,amethyst);
        m.gem({s*.11f,.292f,.268f},{s*.194f,-.319f,.287f},X*.099f,Z*.061f,gold,.5f);
        m.gem({s*.132f,.145f,.334f},{s*.35f,.671f,-.13f},X*.078f,Z*.055f,brass);
    }
    m.gem({0,.428f,.245f},{0,-.227f,.353f},X*.071f,Z*.079f,lilac,.45f);
    m.gem({0,.392f,.291f},{0,.151f,.349f},X*.046f,Z*.036f,amethyst);
    k.head=m.bake("Oracle mask");
    m.gem({0,-.236f,0},{0,.155f,0},X*.122f,Z*.122f,gold);
    m.cylinder(Y*.067f,.144f,.177f,.047f,8,plum);
    m.oval(Y*.257f,{.132f,.158f,.132f},amethyst,7,5);
    m.ring(Y*.254f,.202f,.224f,.041f,9,gold);
    k.hand=m.bake("Wisp focus");
    m.ring({},.55f,.591f,.05f,32,brass);
    m.ring({},.64f,.658f,.04f,32,amethyst);
    for(int i=0;i<8;i++){
        V d=dir(tau*i/8);
        m.gem(lift(d*.5f),lift(d*.864f),lift(d.right()*.079f),Y*.084f,lilac);
    }
    k.halo=m.bake("Oracle astrolabe");
    return k;
}

Kit makeTitan(bool boss){
    Shape m;
    Kit k;
    const Paint plate=boss?brass:edge, trim=boss?gold:brass, heart=boss?flame:ember;
    boots(k,true,boss);
    m.lathe({},{{-.19f,.32f,.242f},{.21f,.382f,.283f},{.551f,.635f,.38f},
                {.881f,.526f,.364f},{1.04f,.261f,.234f}},10,boss?mail:black);
    for(int i=0;i<4;i++){
        float y=i*.161f;
        m.lathe({0,y,0},{{0,.412f+y*.38f,.294f+y*.2f},{.125f,.44f+y*.41f,.317f+y*.2f}},10,i==0?ochre:plate);
        m.lathe({0,y+.122f,0},{{0,.445f+y*.398f,.315f+y*.2f},{.027f,.455f+y*.402f,.32f+y*.203f}},10,heart);
    }
    for(float s:{-1.f,1.f}){
        m.gem({s*.638f,.886f,.139f},{0,.269f,.439f},P{.125f*s,-.136f,0},Z*.166f,trim,.44f);
        m.gem({s*.556f,.845f,-.187f},{0,.026f,-.327f},P{.121f*s,-.128f,0},Z*.11f,plate,.41f);
    }
    sunbadge(m,{0,.546f,.434f},Z,.226f,trim);
    m.gem({0,.819f,.542f},{0,.223f,.52f},X*.104f,Z*.102f,heart,.52f);
    m.cylinder(Y*.853f,.46f,.438f,.095f,12,trim);
    m.cylinder(Y*.95f,.379f,.357f,.135f,12,dark);
    k.torso=m.bake(boss?"Sun eater":"Gate guard");
    m.lathe({},{{-.363f,.566f,.444f},{.048f,.412f,.31f}},10,blood);
    for(int i=0;i<8;i++){
        m.local=yaw(i*tau/8);
        m.gem({0,.083f,.335f},{0,-.518f,.543f},X*.211f,Z*.096f,plate,.42f);
        m.gem({0,.015f,.37f},{0,-.51f,.566f},X*.042f,Z*.075f,trim,.43f);
    }
    m.local={};
    m.lathe({},{{-.04f,.458f,.365f},{.12f,.437f,.333f}},12,trim);
    k.waist=m.bake("Heavy kilt");

    if(!boss){
        m.oval({0,.248f,.054f},{.395f,.398f,.334f},edge,10,7);
        m.cylinder(Y*.268f,.419f,.387f,.117f,12,ochre);
        m.lathe({},{{-.06f,.261f,.286f,.13f},{.184f,.386f,.367f,.08f},{.342f,.343f,.33f,.068f}},10,coal);
        for(float s:{-1.f,1.f}){
            horn(m,{{s*.24f,.32f,.03f},{s*.572f,.366f,.1f},{s*.744f,.582f,.194f},
                    {s*.764f,.923f,.236f}},.153f,brass,bone);
            m.gem({s*.047f,.159f,.464f},{s*.343f,.296f,.317f},Y*.073f,Z*.061f,flame,.62f);
            m.gem({s*.038f,.245f,.468f},{s*.46f,.421f,.218f},Y*.111f,Z*.119f,brass,.415f);
            m.gem({s*.109f,-.104f,.381f},{s*.39f,.154f,.319f},X*.146f,Z*.08f,ochre);
        }
        m.gem({0,.713f,.099f},{0,.164f,.453f},X*.128f,Z*.104f,brass);
        m.oval({0,.035f,.441f},{.251f,.178f,.154f},edge,9,5);
        m.local=move({0,-.063f,.596f})*pitch(-pi/2);
        m.ring({},.079f,.111f,.032f,12,gold);
    }else{
        m.oval({0,.336f,.019f},{.362f,.494f,.339f},mail,10,6);
        m.lathe({},{{-.074f,.191f,.338f,.294f},{.129f,.334f,.434f,.298f},{.318f,.29f,.348f,.166f}},10,black);
        for(float s:{-1.f,1.f}){
            m.gem({s*.157f,.457f,.031f},{s*.471f,1.228f,-.261f},X*.154f,Z*.164f,trim,.244f);
            m.gem({s*.19f,.513f,.169f},{s*.464f,1.214f,-.237f},X*.117f,Z*.127f,black,.24f);
            m.gem({s*.099f,.309f,.51f},{s*.351f,.451f,.207f},Y*.056f,Z*.053f,flame,.494f);
            m.rod({s*.086f,.389f,.524f},{s*.389f,.52f,.161f},.069f,.032f,gold,6);
            for(int i=0;i<4;i++){
                m.gem({s*.31f,.546f,.147f-i*.073f},{s*(.582f-i*.031f),-.373f,-i*.175f},
                    X*.121f,Z*.114f,i%2?brass:midnight,.543f);
            }
            m.rod({s*.275f,.06f,.477f},{s*.091f,.091f,.69f},.023f,.015f,heart,5);
        }
        m.gem({0,.172f,.74f},{0,.85f,.09f},X*.106f,P{0,.052f,.065f},brass,.642f);
        m.gem({0,.423f,.553f},{0,.928f,.219f},X*.093f,Z*.071f,glint,.573f);
        m.oval({0,.116f,.675f},{.152f,.095f,.119f},coal,8,4);
    }
    k.head=m.bake(boss?"Mask of Avar":"Brazen bull");
    m.oval({}, {.371f,.33f,.396f},plate,9,5);
    m.lathe({},{{-.127f,.365f,.402f},{.092f,.437f,.443f},{.284f,.261f,.237f}},9,plate);
    m.cylinder(Y*.012f,.428f,.449f,.073f,9,trim);
    m.cylinder(Y*.101f,.407f,.381f,.03f,9,heart);
    for(int i=0;i<5;i++){
        P v=lift(dir(tau*i/5));
        m.rod(v*.224f+Y*.136f,v*.391f+Y*(boss?.475f:.41f),.084f,0,trim,6);
    }
    sunbadge(m,{0,0,.4f},Z,.133f,trim);
    k.pauldron=m.bake("Spiked pauldrons");
    m.cylinder({},.227f,.164f,1,8,mail);
    m.cylinder(Y*.444f,.222f,.21f,.151f,8,ochre);
    k.upper=m.bake("Upper arm");
    m.lathe({},{{0,.174f,.169f},{.24f,.282f,.276f},{.842f,.217f,.218f},{1,.159f,.151f}},8,plate);
    m.cylinder(Y*.247f,.291f,.274f,.128f,8,trim);
    m.cylinder(Y*.48f,.265f,.267f,.071f,8,heart);
    m.cylinder(Y*.771f,.236f,.226f,.148f,8,trim);
    k.lower=m.bake("Cuffs");
    m.oval({},{.209f,.196f,.231f},black,8,5);
    m.box({0,.056f,.083f},{.397f,.199f,.23f},plate,.042f);
    k.hand=m.bake("Iron fist");
    m.rod(-Z*.617f,Z*1.526f,.068f,.085f,black,8);
    m.rod(-Z*.54f,-Z*.417f,.109f,.109f,gold,8);
    m.rod(Z*.254f,Z*.383f,.108f,.105f,brass,8);
    if(boss){
        for(float s:{-1.f,1.f}){
            m.gem({s*.056f,0,.938f},{s*.69f,0,2.184f},X*.277f,Y*.153f,trim,.57f);
            m.gem({s*.168f,0,1.04f},{s*.687f,0,2.17f},X*.136f,Y*.171f,heart,.583f);
        }
        m.gem(Z*1.036f,Z*2.621f,X*.194f,Y*.134f,gold,.34f);
        m.gem(Z*1.185f,Z*2.424f,X*.077f,Y*.157f,flame,.246f);
        m.ring(Z*1.483f,.284f,.369f,.125f,16,brass);
    }else{
        m.box(Z*1.301f,{1.27f,.685f,.761f},edge,.106f);
        for(float s:{-1.f,1.f}){
            m.box({s*.43f,0,1.287f},{.147f,.743f,.791f},brass,.042f);
            m.box({s*.548f,0,1.287f},{.064f,.705f,.777f},ember,.012f);
            m.box({s*.65f,0,1.287f},{.157f,.8f,.852f},ochre,.05f);
            sunbadge(m,{0,s*.341f,1.271f},Y*s,.239f,trim);
        }
    }
    k.weapon=m.bake(boss?"Solar trident":"Toll of ruin");
    if(boss){
        m.ring({},.811f,.862f,.063f,56,glint);
        m.ring({},.949f,.976f,.056f,56,heart);
        for(int i=0;i<24;i++){
            P v=lift(dir(tau*i/24));
            m.gem(v*.82f,v*(i%3?1.089f:1.291f),cross(Y,v)*.084f,Y*.072f,trim);
        }
        k.halo=m.bake("Broken sun");
        for(int i=0;i<2;i++){
            float s=i?1.f:-1.f;
            for(int j=0;j<8;++j){
                float f=float(j)/7;
                P a={s*(.207f+.241f*f),.27f-.38f*f,-.143f*f};
                P b={s*(1.331f+std::sin(f*3)*.361f),1.295f-2.116f*f,-.808f+f*.132f};
                m.gem(a,b,Y*.17f,Z*.122f,j%2?black:midnight,.532f);
                m.gem(a+Z*.032f,b+Z*.031f,Y*.046f,Z*.15f,j%2?brass:gold,.48f);
                m.gem(a-Z*.031f,b-Z*.046f,Y*.059f,Z*.146f,ember,.46f);
            }
            m.rod({},{s*.677f,.91f,-.431f},.155f,.031f,brass,6);
            k.wing[i]=m.bake("Solar pinions");
        }
    }
    return k;
}
}
