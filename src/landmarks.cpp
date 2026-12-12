#include "temple.hpp"
#include "fx.hpp"

namespace vow {
namespace {
const Paint stone(0x514b68,Stone),onyx(0x28223b,Armor),jade(0x376377,Stone),pearl(0x8dbec8,Stone),
    gold(0xecac54,Ingot),brass(0xa0663d,Ingot),white(0xffedc4,LightGold),
    foam(0x8cfff3,Lunar),blue(0x329cf2,Azure),ruby(0xf33172,Rose),aubergine(0x392745,Rock);

void lotus(Shape& m){
    // Wide, overlapping petals. Four planes per petal pick up the rippling light.
    m.cylinder({},1.16f,1.3f,.077f,13,{0x205d60,Cloth});
    for(int k=0;k<3;k++){
        int n=10-k*2;
        for(int i=0;i<n;++i){
            float a=tau*i/n+k*.43f;
            P along=lift(dir(a)),across=lift(dir(a+pi/2));
            P p=along*.19f+Y*.077f,spine=along*(.73f-k*.18f)+Y*(.16f+.15f*k);
            P tip=along*(1.16f-k*.356f)+Y*(.42f+.23f*k);
            P l=spine-across*(.32f-.06f*k)+Y*.11f,r=spine+across*(.32f-.06f*k)+Y*.11f;
            auto shade=k==0?Paint(0x6abdd3,Armor):k==1?Paint(0xa0e7e0,Armor):Paint(0x98ffef,Cyan);
            m.face(p,l,spine,shade,Y);m.face(p,spine,r,shade.shaded(.76f),Y);
            m.face(spine,l,tip,shade.shaded(1.16f),Y);m.face(spine,tip,r,shade,Y);
            m.face(p,tip,l,shade.shaded(.74f),-Y);m.face(p,r,tip,shade.shaded(.7f),-Y);
            m.rod(spine,tip,.023f,.006f,k==0?gold:foam,4);
        }
    }
    m.oval(Y*.627f,{.25f,.31f,.25f},white,7,5);
}

void aqueduct(Shape& m,Frame origin,int count,float spacing){
    const float r=spacing*.5f;
    for(int i=0;i<=count;i++){
        m.local=origin.at({spacing*i,0,0});
        m.cylinder({},1.08f,.896f,1.38f,8,jade,pi/8);
        m.cylinder(Y*1.38f,.89f,.86f,.112f,8,gold,pi/8);
        m.cylinder(Y*1.49f,.65f,.57f,3.55f,12,jade);
        for(int j=0;j<12;j++){
            P n=lift(dir(tau*j/12));
            m.rod(n*.626f+Y*1.49f,n*.551f+Y*4.97f,.066f,.055f,pearl,4);
        }
        m.cylinder(Y*4.792f,.7f,.73f,.12f,12,brass);
        m.box(Y*5.13f,{1.71f,.46f,1.62f},pearl,.11f);
        m.box(Y*5.424f,{1.86f,.076f,1.68f},gold,.042f);
        m.oval(Y*5.17f-Z*.85f,{.18f,.18f,.069f},blue,8,4);
        if(i==count)break;
        m.local=origin.at({spacing*i+r,5.32f,0})*pitch(-pi*.5f);
        for(int j=0;j<15;j++){
            float a=j*pi/15-pi/2;
            m.ring(-Y*.56f,r-.62f,r+.14f,1.15f,3,j==7?gold:j%2?jade:pearl,a+.004f,pi/15-.01f);
        }
        m.ring(-Y*.66f,r-.69f,r-.65f,1.3f,40,blue,-pi*.5f,pi);
        m.local=origin.at({spacing*i+r,5.32f+r,0});
        m.box(Y*.25f,{spacing+.04f,.58f,1.89f},jade,.065f);
        // A broken channel of moonlit water across each arcade, with inset rim tiles.
        m.box(Y*.56f,{spacing+.034f,.096f,1.282f},{0x2d8196,Ingot},.031f);
        for(float side:{-1.f,1.f}){
            m.box(Y*.573f+Z*side*.685f,{spacing+.04f,.131f,.074f},gold,.025f);
            for(int j=0;j<4;j++)m.box({spacing*((j+.5f)*.25f-.5f),.599f,.849f*side},
                {spacing*.248f,.197f,.314f},j%2?jade:pearl.shaded(.57f),.039f);
        }
        m.cylinder({r,.642f,0},.766f,.742f,.132f,8,jade,pi/8);
        m.ring({r,.78f,0},.388f,.531f,.046f,12,brass);
        m.gem({r,.694f,0},{r,1.245f,0},X*.256f,Z*.274f,blue);
        for(int j=0;j<7;j++){
            float z=.436f*std::sin(float(j)+i);
            m.gem({.406f*j-1.42f,.619f,z},{.403f*j-1.05f,.621f,z},Z*.017f,Y*.006f,foam);
        }
    }
    m.local={};
}

void petals(Shape& m,Dice& dice,P p,float scale,int hue){
    // Deliberately broken silhouettes. The warm upper crests are thin, folded leaves.
    constexpr Hue paint[]={0x6b173d,0x972144,0xbe2550,0xdf3e56,0xf06063,0xff8673};
    auto base=Paint(paint[hue],Cloth);
    m.oval(p,{scale,scale*.456f,scale*.81f},base,8,4,dice.unit());
    for(int j=0;j<26;j++){
        P n=lift(dir(tau*dice.unit())),side=cross(n,Y);
        P center=p+(n*dice.range(.28f,.91f)+Y*dice.range(.07f,.42f))*scale;
        float len=scale*dice.range(.15f,.44f);
        float h=dice.sym()*.62f;
        Paint tone(paint[std::clamp(hue-1+dice.index(4),0,5)],Cloth);
        m.gem(center-n*len*.46f,center+(n+Y*h)*len,side*len*.42f,Y*len*.22f,tone);
    }
}
void tree(Shape& m,Frame base,int seed){
    Dice d{uint32_t(seed*77839)};
    m.local=base;
    Paint bark(0x4c263f,Stone),edge(0x94504a,Rock);
    P p0={0,-1.27f,0},p1={.12f,.58f,.05f},p2={-.31f,1.75f,-.21f},p3={.25f,3.03f,.25f},p4={-.24f,4.14f,.38f};
    m.rod(p0,p1,.89f,.55f,bark,9);
    m.rod(p1,p2,.59f,.46f,bark,9);
    m.rod(p2,p3,.48f,.345f,bark,9);
    m.rod(p3,p4,.39f,.17f,bark,9);
    for(int i=0;i<8;i++){
        V q=dir(i*pi/4);
        m.rod(p1+Y*d.unit(),lift(q)*d.range(.9f,1.8f)-Y*.14f,.31f,.079f,bark,7);
        m.rod(p2+lift(q)*.445f,p3+lift(q)*.33f,.039f,.026f,edge,4);
    }
    for(int j=0;j<11;j++){
        P n=lift(dir(j*tau/11+d.sym()*.16f)),side=cross(n,Y);
        P basePoint=j%3==0?p2:j%3==1?p3:p4;
        P joint=basePoint+n*d.range(.78f,1.22f)+Y*d.range(.08f,.69f)+side*d.sym()*.62f;
        P tip=joint+n*d.range(.42f,1.02f)+Y*d.range(.49f,1.13f);
        m.rod(basePoint,joint,.224f,.115f,bark,7);
        m.rod(joint,tip,.136f,.054f,bark,6);
        for(float s:{-1.f,1.f}){
            P twig=tip+n*d.range(.18f,.79f)+side*s*d.range(.35f,.83f)+Y*d.sym()*.35f;
            m.rod(tip,twig,.078f,.027f,bark,5);
            petals(m,d,twig,d.range(.67f,1.28f),j%3+d.index(2)+1);
            if(d.index(6)==0){
                P low=twig-Y*d.range(1.09f,1.71f);
                m.rod(twig,low,.014f,.02f,gold,5);
                m.gem(low+Y*.08f,low-Y*.49f,X*.142f,Z*.142f,white);
                m.cylinder(low-Y*.45f,.13f,.106f,.092f,6,gold);
                m.rod(low-Y*.45f,low-Y*.89f,.037f,.014f,{0xe7314d,Cloth},6);
            }
        }
    }
    m.local={};
}

void sundial(Shape& m){
    m.cylinder({},2.84f,2.4f,1.28f,12,onyx);
    m.cylinder(Y*1.27f,2.56f,2.65f,.14f,12,gold);
    m.cylinder(Y*1.41f,2.43f,2.09f,.48f,12,aubergine);
    m.cylinder(Y*1.89f,1.96f,1.82f,.16f,12,brass);
    m.cylinder(Y*2.05f,1.82f,1.86f,.034f,12,ruby);
    for(float side:{-1.f,1.f}){
        for(int j=0;j<7;j++){
            float x=side*(1.31f+j*.52f);
            float h=2.3f+j*.67f;
            P p={x,.17f,.27f*std::sin(float(j))};
            m.gem(p,p+Y*h,X*.39f,Z*.44f,onyx,.6f);
            m.gem(p-Z*.35f+Y*.66f,p-Z*.091f+Y*(h-.17f),X*.106f,Z*.092f,gold,.52f);
        }
    }
}
}

void Temple::scenery(){
    Shape m;
    Dice dice{935038};
    // Region II, the sunken channels.
    for(float s:{-1.f,1.f}){
        aqueduct(m,move({s*13.88f,-2.14f,s*10.86f})*yaw(s*pi/2),5,4.91f);
        for(int i=0;i<13;++i){
            m.local=move({s*dice.range(11.9f,16.3f),-2.37f,dice.range(-13,15)})*yaw(dice.unit()*pi)*roll(dice.sym()*.54f);
            float h=dice.range(1.47f,3.53f),r=dice.range(.32f,.92f);
            m.cylinder({},r,r*.83f,h,9,jade);
            m.cylinder(Y*(h-.23f),r*.914f,r*.934f,.097f,9,brass);
            m.cylinder(Y*h,r*.83f,r*.77f,.05f,9,pearl);
        }
    }
    aqueduct(m,move({-14,-2.31f,12.41f}),5,5.6f);
    props[1]=m.build("Sapphire aqueducts");
    lotus(m);
    Id lily=m.bake("Floating lotus");
    for(auto& id:lotuses)id=instance(lily);

    // Region III, dawn trapped at the horizon.
    for(float s:{-1.f,1.f}){
        for(int i=0;i<4;i++){
            P p={s*(i==0?9.72f:12.86f),-1.11f,i==0?9.84f:i==1?4.25f:i==2?-3.12f:-9.29f};
            m.cylinder(p-Y*1.87f,1.72f,2.05f,2.45f,9,stone);
            m.cylinder(p+Y*.56f,2.08f,2.09f,.09f,9,brass);
            m.cylinder(p+Y*.65f,2.14f,2.02f,.22f,9,onyx);
            tree(m,(move(p+Y*.97f)*yaw(s*1.126f+i)).scaled(i==3?.76f:i==2?.91f:1.12f),i+int(4+s)*2);
        }
        for(int i=0;i<33;i++){
            m.local=move({s*dice.range(11.8f,16.8f),-1.58f,dice.range(-14,17)})*yaw(dice.unit()*pi)*roll(dice.sym()*.41f);
            float h=dice.range(.68f,3.46f);
            m.gem({},Y*h,X*.48f,Z*.53f,i%5==1?brass:aubergine);
            m.gem(Y*(h+.13f),Y*(h+.48f),X*.08f,Z*.08f,i%4==0?ruby:gold);
        }
        m.local={};
    }
    props[2]=m.build("Grove of the veiled sun");
    sundial(m);
    throne=m.build("Orrery pedestal");
    for(int k=0;k<3;k++){
        float radius=1.48f+k*.57f;
        m.ring({},radius-.138f,radius,.16f,64,gold);
        m.ring({},radius-.239f,radius-.219f,.059f,64,k==1?ruby:white);
        for(int j=0;j<32;j++){
            P n=lift(dir(tau*j/32)),u=cross(n,Y);
            float tip=j%4==0?.42f:.161f;
            m.gem(n*(radius-.06f),n*(radius+tip),u*.084f,Y*.105f,j%4==0?white:brass);
            if(j%8==0)m.oval(n*(radius-.28f),{.123f,.13f,.153f},ruby,8,4);
        }
        armillary[k]=m.build("The ecliptic");
    }
    m.oval({},{1.07f,1.07f,1.07f},onyx,20,16);
    m.local=pitch(-pi/2);
    m.ring({},1.05f,1.14f,.12f,48,white);
    m.ring(Y*.96f,.46f,.49f,.021f,32,ruby);
    crown=m.build("Eclipsed heart");
}
}
