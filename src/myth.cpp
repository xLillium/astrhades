#include "actors.hpp"
namespace vow {
namespace {
const Paint coal(0x282039,Rock),black(0x20182a,Armor),slate(0x464059,Armor),bone(0xe4c89e,Armor),
    bronze(0xa85932,Ingot),gold(0xe7a352,Ingot),sun(0xffc14b,LightGold),
    ember(0xff5020,Cinder),flame(0xff7617,Fire),blood(0x942138,Cloth),garnet(0xff1837,Scarlet),
    azure(0x4ea2ff,Azure),silk(0x5499bf,Cloth),navy(0x153961,Armor),teal(0x277985,Armor),
    pearl(0x93d9ee,Armor),ice(0x7afffa,Lunar),mint(0x19cca9,Cyan),purple(0x681b89,Cloth),
    violet(0xb347ff,Purple),pink(0xfa2375,Rose);

void curved(Shape& m,P a,P b,P c,P d,float thick,Paint stripe){
    auto f=[&](float u){float t=1-u;return a*(t*t*t)+b*(3*u*t*t)+c*(3*u*u*t)+d*(u*u*u);};
    for(int k=0;k<8;k++){
        float x=k/8.f,y=(k+1)/8.f;
        m.rod(f(x),f(y),thick*(1-x),thick*(1-y),k==0||k==2?gold:k==3?bronze:stripe,8);
    }
}
}
Kit makeWarden(Kit k){
    Shape m;
    m.lathe({},{{-.21f,.31f,.281f},{.16f,.41f,.332f},{.654f,.821f,.438f},
        {.892f,.776f,.424f},{1.09f,.497f,.37f}},12,black);
    for(int i=0;i<5;i++){
        float h=.221f*i;
        m.lathe(Y*h,{{0,.391f+h*.42f,.344f+h*.168f},{.112f,.468f+h*.46f,.371f+h*.175f}},11,slate);
        m.lathe(Y*(h+.117f),{{0,.47f+h*.46f,.376f+h*.174f},{.043f,.431f+h*.468f,.36f+h*.162f}},11,ember);
    }
    for(float s:{-1.f,1.f}){
        m.oval({s*.348f,.742f,.319f},{.46f,.302f,.269f},coal,8,4);
        for(int i=0;i<7;i++){
            float v=i/6.f;
            P p={s*(.816f-v*.77f),1.052f-.775f*fall(v),.405f+std::sin(v*pi)*.258f};
            m.local=move(p)*roll(-s*.65f)*pitch(pi*.5f+i*pi*.5f+.31f);
            m.local.x*=1.53f;
            m.ring({},.076f,.139f,.064f,10,i%2?bronze:gold);
        }
        m.local={};
        m.gem({s*.684f,.934f,.538f},{s*.082f,.394f,.534f},Y*.121f,Z*.089f,ember);
    }
    m.gem({0,.566f,.624f},{0,-.076f,.539f},X*.227f,Z*.136f,bronze);
    m.gem({0,.434f,.748f},{0,.061f,.673f},X*.117f,Z*.094f,flame);
    k.torso=m.bake("Furnace heart");

    m.oval({0,.284f,.105f},{.512f,.525f,.431f},black,12,7);
    m.lathe({0,.049f,.424f},{{-.111f,.26f,.26f},{-.014f,.348f,.358f},
        {.16f,.346f,.373f},{.41f,.301f,.229f,-.076f}},10,slate);
    for(float s:{-1.f,1.f}){
        curved(m,{s*.355f,.423f,.097f},{s*.883f,.132f,-.093f},{s*1.333f,.431f,.016f},
            {s*1.079f,1.255f,.555f},.254f,coal);
        m.gem({s*.076f,.249f,.678f},{s*.476f,.375f,.382f},Y*.09f,Z*.084f,flame);
        m.gem({s*.033f,.35f,.655f},{s*.561f,.528f,.282f},Y*.127f,Z*.16f,bronze);
        m.gem({s*.249f,.42f,.36f},{s*.79f,-.22f,-.078f},X*.198f,Z*.14f,coal);
        m.oval({s*.149f,.083f,.759f},{.075f,.061f,.053f},black,7,5);
        for(int i=0;i<3;i++)m.gem({s*(.095f+i*.12f),.418f,.13f},
            {s*(.045f+i*.17f),1.08f-.098f*i,-.387f},X*.106f,Z*.188f,i%2?ember:bronze);
        m.gem({s*.264f,-.032f,.547f},{s*.348f,.261f,.926f},X*.073f,Z*.062f,bone);
    }
    m.gem({0,.878f,.041f},{0,.163f,.701f},X*.184f,Z*.133f,gold);
    m.local=move({0,-.021f,.799f})*pitch(-pi/2);
    m.ring({},.117f,.164f,.058f,16,gold);
    k.head=m.bake("Bront, lord of chains");
    m.cylinder(-Y*.19f,.43f,.481f,.42f,10,black);
    m.cylinder(-Y*.016f,.504f,.505f,.08f,10,ember);
    m.cylinder(Y*.148f,.511f,.396f,.162f,10,bronze);
    m.cylinder(Y*.316f,.422f,.359f,.08f,10,gold);
    for(int i=0;i<6;i++){
        P n=lift(dir(i*tau/6));
        m.gem(n*.201f+Y*.23f,n*.629f+Y*.739f,cross(n,Y)*.162f,n*.166f,slate);
        m.gem(n*.336f+Y*.278f,n*.62f+Y*.64f,cross(n,Y)*.071f,n*.061f,ember);
    }
    k.pauldron=m.bake("Chain keep");
    m.rod(Z*-.47f,Z*1.398f,.08f,.116f,bronze,10);
    for(int i=0;i<4;i++)m.rod(Z*(i*.28f),Z*(i*.28f+.087f),.137f,.137f,gold,9);
    m.oval(Z*1.253f,{.469f,.497f,.501f},black,9,6);
    for(int i=0;i<9;i++){
        P n={std::sin(i*tau/9),std::cos(i*tau/9),0};
        m.gem(Z*1.32f+n*.279f,Z*1.53f+n*.829f,cross(n,Z)*.166f,Z*.242f,bronze);
        m.gem(Z*1.165f+n*.363f,Z*1.382f+n*.697f,cross(n,Z)*.083f,Z*.101f,flame);
    }
    m.rod(Z*1.608f,Z*1.834f,.38f,.278f,ember,10);
    m.rod(Z*1.828f,Z*2.166f,.263f,.012f,black,10);
    k.weapon=m.bake("Bront's morning star");
    return k;
}

Kit makeOracle(){
    Kit k;
    Shape m;
    m.lathe({},{{-.842f,.646f,.532f},{-.441f,.398f,.374f},{.023f,.231f,.203f},
        {.38f,.377f,.28f},{.61f,.341f,.239f},{.72f,.123f,.113f}},12,navy);
    for(int i=0;i<14;i++){
        m.local=yaw(tau*i/14);
        float offset=std::cos(float(i)*pi);
        m.gem(Z*.214f+Y*.17f,Z*(.71f+.123f*offset)-Y*(.932f+.203f*offset),
            X*.237f,Z*.102f,i%2?silk:teal,.68f);
        m.gem(Z*.281f-Y*.066f,Z*(.774f+.084f*offset)-Y*(.932f+.203f*offset),
            X*.041f,Z*.046f,i%2?gold:azure,.61f);
        m.gem(Z*.209f+Y*.261f,Z*.62f+Y*.75f,X*.168f,Z*.097f,i%2?gold:pearl);
    }
    m.local={};
    m.cylinder(Y*.117f,.31f,.322f,.087f,12,gold);
    m.gem({0,.687f,.344f},{0,-.192f,.296f},X*.194f,Z*.143f,gold);
    m.gem({0,.56f,.439f},{0,.032f,.393f},X*.091f,Z*.099f,ice);
    k.torso=m.bake("Thessa's train");
    m.lathe({},{{-.192f,.116f,.186f,.031f},{.019f,.253f,.248f,.024f},{.246f,.232f,.25f},
        {.355f,.162f,.174f}},10,{0x7fb7ca,Armor});
    for(float s:{-1.f,1.f}){
        m.gem({s*.03f,.061f,.266f},{s*.181f,.114f,.218f},Y*.039f,Z*.048f,ice);
        m.gem({s*.062f,.164f,.253f},{s*.23f,.222f,.111f},Y*.048f,Z*.061f,navy);
        for(int j=0;j<4;j++){
            P top={s*(.136f+j*.059f),.138f-.058f*j,-.21f};
            P tip={s*(.233f+.14f*j),-.558f-.08f*j,-.51f-.099f*j};
            m.gem(top,tip,X*.172f,Z*.184f,j%2?silk:pearl,.56f);
        }
        m.gem({s*.211f,.104f,.176f},{s*.293f,-.279f,.187f},X*.058f,Z*.054f,gold);
    }
    for(int j=0;j<11;j++){
        m.local=yaw((j-5)*.352f);
        float v=.56f+.26f*std::cos(float(j)*pi)+.08f*(1-std::abs(j-5));
        m.gem(Z*.198f+Y*.151f,Z*.518f+Y*v,X*.093f,Z*.107f,j%2?pearl:gold);
        m.gem(Z*.26f+Y*.24f,Z*.538f+Y*v,X*.041f,Z*.046f,ice);
    }
    k.head=m.bake("Queen of the drowned");
    m.ring({},.78f,.84f,.069f,42,gold);
    m.ring({},.94f,.967f,.06f,48,azure);
    for(int j=0;j<16;j++){
        P n=lift(dir(tau*j/16));
        m.gem(n*.912f,n*(j%2?1.14f:1.26f),cross(n,Y)*.067f,Y*.069f,j%2?ice:gold);
    }
    k.halo=m.bake("Crown of the tide");
    m.rod({},Y,.138f,.091f,pearl,8);
    m.cylinder(Y*.336f,.146f,.128f,.163f,9,bronze);
    k.upper=k.lower=m.bake("Opal sleeve");
    m.oval({}, {.106f,.12f,.101f},navy);
    m.ring(Y*.254f,.191f,.221f,.035f,16,gold);
    m.oval(Y*.261f,{.141f,.162f,.141f},ice,8,5);
    k.hand=m.bake("Tidal pearl");
    for(int i=0;i<2;++i){
        float s=i?1.f:-1.f;
        for(int j=0;j<6;j++){
            P base={s*.039f,.32f-.173f*j,0},tip={s*(1.412f-.105f*j),1.11f-.357f*j,-.37f-.032f*j};
            m.gem(base,tip,P{.137f*s,-.144f,0},Z*.063f,j%2?navy:silk,.69f);
            m.gem(base+Z*.048f,tip+Z*.039f,Y*.027f,Z*.034f,j%2?gold:ice);
        }
        k.wing[i]=m.bake("Coral fin");
    }
    return k;
}

Kit makeWard(){
    Kit k;
    Shape m;
    m.cylinder({},.79f,.69f,.153f,8,coal);
    m.cylinder(Y*.153f,.659f,.693f,.077f,8,gold);
    m.cylinder(Y*.23f,.619f,.418f,.39f,8,slate);
    m.cylinder(Y*.62f,.499f,.578f,.112f,8,purple);
    m.cylinder(Y*.731f,.58f,.571f,.054f,8,pink);
    for(int j=0;j<6;j++){
        P n=lift(dir(tau*j/6));
        m.gem(n*.551f+Y*.113f,n*.689f+Y*1.47f,cross(n,Y)*.141f,n*.134f,black);
        m.gem(n*.69f+Y*.41f,n*.764f+Y*1.271f,cross(n,Y)*.052f,n*.066f,gold);
    }
    k.torso=m.bake("Soul reliquary");
    m.gem(-Y*.65f,Y*.74f,X*.407f,Z*.407f,violet);
    for(int i=0;i<4;i++){
        P n=lift(dir(pi/4+i*pi/2));
        m.gem(n*.063f-Y*.585f,n*.114f+Y*.589f,cross(n,Y)*.179f,n*.266f,black);
        m.gem(n*.239f-Y*.313f,n*.216f+Y*.35f,cross(n,Y)*.082f,n*.141f,pink);
    }
    k.head=m.bake("Captive soul");
    m.ring({},.618f,.67f,.06f,28,gold);
    m.ring({},.723f,.755f,.05f,28,violet);
    for(int i=0;i<6;i++){
        P n=lift(dir(tau*i/6));
        m.gem(n*.689f,n*.949f,cross(n,Y)*.086f,Y*.102f,pink);
    }
    k.halo=m.bake("Binding rune");
    return k;
}

Kit makeHarpy(){
    Kit k;
    Shape m;
    m.lathe({},{{-.392f,.116f,.111f,-.176f},{-.131f,.233f,.226f},
        {.131f,.409f,.34f,.076f},{.4f,.288f,.199f}},9,slate);
    m.gem({0,.087f,.381f},{0,-.415f,-.029f},X*.186f,Z*.091f,gold);
    for(int i=-2;i<=2;++i){
        m.gem(-Z*.141f,{i*.222f,-.416f,-.988f+.139f*std::abs(i)},X*.103f,Y*.136f,i%2?purple:blood);
        m.gem({i*.089f,.192f,.331f},{i*.129f,-.195f,.191f},X*.053f,Z*.113f,i%2?bronze:pink);
    }
    for(float s:{-1.f,1.f}){
        m.rod({s*.136f,-.141f,.017f},{s*.241f,-.413f,.239f},.093f,.076f,bronze);
        for(int i=-1;i<=1;i++)m.gem({s*.234f,-.381f,.197f},{s*.252f+i*.091f,-.619f,.442f},
            X*.041f,Z*.051f,gold);
    }
    k.torso=m.bake("Black wing");
    m.oval({}, {.246f,.266f,.231f},blood,8,6);
    m.gem({0,.19f,.113f},{0,-.147f,.542f},X*.154f,Y*.129f,gold);
    for(float s:{-1.f,1.f}){
        m.gem({s*.016f,.038f,.241f},{s*.23f,.128f,.21f},Y*.061f,Z*.061f,pink);
        m.gem({s*.021f,.112f,.261f},{s*.35f,.392f,-.176f},Y*.089f,Z*.136f,black);
        m.gem({s*.046f,.178f,.23f},{s*.239f,.572f,-.309f},X*.093f,Z*.133f,garnet);
    }
    k.head=m.bake("Red shrike");
    for(int i=0;i<2;++i){
        float s=i?1.f:-1.f;
        m.rod({},{s*.81f,.23f,.213f},.133f,.074f,bronze);
        for(int j=0;j<7;j++){
            P a={s*(.143f+.101f*j),.045f+j*.027f,.174f};
            P tip={s*(.48f+j*.18f),-.021f+.054f*j,-.971f+.161f*j};
            m.gem(a,tip,P{.143f*s,0,.088f},Y*.069f,j%2?purple:blood,.38f);
            m.gem(a+Y*.061f,tip+Y*.023f,X*.063f,Y*.038f,j==6?pink:bronze,.486f);
        }
        k.wing[i]=m.bake("Shrike pinions");
    }
    return k;
}

Kit makeReaper(){
    Kit k;
    Shape m;
    m.lathe({},{{-.701f,.307f,.361f,-.246f},{-.192f,.233f,.24f},
        {.242f,.41f,.319f},{.566f,.439f,.292f}},9,black);
    for(int j=0;j<14;j++){
        m.local=yaw(tau*j/14);
        float q=std::cos(j*pi);
        m.gem({0,.531f,.241f},{0,-.936f+.102f*q,.707f},X*.176f,Z*.081f,j%2?coal:blood,.356f);
        m.gem({0,.511f,.299f},{0,-.68f,.716f},X*.042f,Z*.071f,j%2?garnet:bronze);
    }
    m.local={};
    m.gem({0,.464f,.325f},{0,-.312f,.45f},X*.169f,Z*.154f,bronze);
    m.gem({0,.326f,.475f},{0,-.166f,.534f},X*.077f,Z*.077f,garnet);
    k.torso=m.bake("Reaper's shroud");
    m.lathe({},{{-.266f,.36f,.293f},{.027f,.389f,.298f},{.271f,.292f,.275f},
        {.484f,.146f,.117f,-.16f},{.611f,0,0,-.321f}},10,blood);
    m.oval(Z*.212f,{.261f,.296f,.132f},black,9,6);
    m.oval(Z*.307f+Y*.016f,{.193f,.182f,.087f},bone,8,6);
    m.box({0,-.14f,.317f},{.209f,.122f,.137f},bone,.035f);
    for(float s:{-1.f,1.f}){
        m.gem({s*.032f,.001f,.409f},{s*.187f,.049f,.342f},Y*.065f,Z*.067f,black);
        m.gem({s*.041f,.021f,.444f},{s*.141f,.031f,.411f},Y*.038f,Z*.044f,garnet);
        m.gem({s*.173f,.189f,.19f},{s*.391f,.631f,-.015f},X*.086f,Z*.114f,bronze);
    }
    k.head=m.bake("Pale face");
    m.rod({},Y,.103f,.061f,slate,8);k.upper=k.lower=m.bake("Hollow arm");
    m.oval({},{.12f,.117f,.14f},bone,7,5);k.hand=m.bake("Bone glove");
    m.rod(-Z*.72f,Z*1.418f,.045f,.058f,bronze);
    m.gem(-Z*.67f,-Z*1.031f,X*.087f,Y*.077f,gold);
    m.oval(Z*1.217f,{.176f,.156f,.163f},garnet,7,5);
    m.local=move(Z*.48f-X*.163f);
    m.ring(-Y*.045f,.65f,.821f,.092f,22,bone,-2.36f,3.04f);
    m.ring(Y*.051f,.69f,.787f,.027f,22,garnet,-2.36f,3.04f);
    m.gem({-.555f,0,-.46f},{-.201f,0,-.976f},P{.096f,0,.07f},Y*.054f,bone);
    k.weapon=m.bake("Crescent hook");
    return k;
}
}
