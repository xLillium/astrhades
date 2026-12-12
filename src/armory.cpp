#include "actors.hpp"
#include "fx.hpp"

namespace vow {
namespace {
const Paint gilt{0xffb745,Ingot},bright{0xffe994,Ingot},dark{0x23162a,Armor};
const Paint ruby{0xff2e71,Rose},edge{0xffb6c4,Rose},amethyst{0xa36eff,Purple};
void collar(Shape& m,float z,float r,float w){
    m.rod(Z*(z-.5f*w),Z*z,r*.93f,r,gilt,8);
    m.rod(Z*z,Z*(z+.5f*w),r,r*.83f,bright,8);
}
}
Id makeTalons(){
    Shape m;
    m.rod(Z*(-.29f),Z*.18f,.061f,.063f,dark);
    for(int j=0;j<5;++j)collar(m,-.212f+j*.07f,.066f,.024f);
    collar(m,-.251f,.105f,.11f);
    m.gem(Z*(-.27f),Z*(-.443f),X*.079f,Y*.072f,ruby,.24f);
    collar(m,.164f,.12f,.079f);
    for(float side:{-1.f,1.f}){
        m.gem(Z*.168f,X*side*.254f+Z*.137f,Z*.091f,Y*.062f,gilt);
        m.gem(Z*.226f,X*side*.189f+Z*.312f,Z*.068f,Y*.054f,bright);
    }
    m.gem(Z*.02f,Z*.415f,X*.145f,Y*.128f,gilt);
    m.gem(Z*.078f,Z*.335f,X*.09f,Y*.15f,ruby);
    // Convex, stepped cutting edge and a recurved ridge on the spine.
    const float z[]={.215f,.506f,.659f,.872f,1.12f,1.317f};
    const float x[]={0,.024f,.013f,.058f,.035f,-.044f};
    const float w[]={.065f,.145f,.089f,.173f,.078f,.002f};
    for(float k:{-1.f,1.f})for(int i=1;i<6;i++){
        auto point=[&](int j,float u,float y){
            return P{x[j]+u*w[j],k*y*std::min(w[j],.084f),z[j]};};
        auto facet=[&](float a,float b,float f,float g,Paint paint){
            m.quad(point(i-1,a,f),point(i-1,b,g),point(i,b,g),point(i,a,f),paint,Y*k);};
        facet(-1,-.82f,0,.33f,bright);
        facet(-.82f,.06f,.33f,1,{0xb81949,Armor});
        facet(.06f,.79f,1,.28f,ruby);
        facet(.79f,1,.28f,0,edge);
    }
    return m.bake("Rose Talons");
}
Id makeMeridian(){
    Shape m;
    m.rod(Z*(-1.16f),Z*2.19f,.048f,.063f,dark,8);
    for(float z:{-1.11f,-.61f,-.53f,.22f,.95f,1.34f,1.92f,2.025f})collar(m,z,.084f,.09f);
    m.gem(Z*(-1.04f),Z*(-1.52f),X*.103f,Y*.092f,gilt,.32f);
    m.gem(Z*(-1.18f),Z*(-1.47f),X*.062f,Y*.11f,amethyst,.24f);
    m.gem(Z*1.94f,Z*2.61f,X*.118f,Y*.102f,gilt);
    m.gem(Z*2.25f,Z*3.23f,X*.195f,Y*.122f,amethyst,.31f);
    for(float side:{-1.f,1.f}){
        m.rod(Z*2.26f,Z*2.56f+X*(.192f*side),.034f,.024f,gilt);
        m.rod(Z*2.56f+X*(.192f*side),Z*3.23f,.023f,.002f,bright);
        m.rod(Z*2.54f+Y*(.109f*side),Z*3.23f,.021f,.005f,{0xf5c1ff,Purple});
    }
    const P hub=Z*2.306f;
    for(int j=0;j<8;++j){
        float a=j*pi*.25f;
        P d=X*std::cos(a)+Z*std::sin(a);
        P n=Z*std::cos(a)-X*std::sin(a);
        m.gem(hub,hub+d*(j%2?.198f:.326f),n*.067f,Y*.123f,j%2?gilt:bright,.283f);
    }
    m.oval(hub,{.087f,.137f,.103f},{0xffffa7,LightGold},8,4);
    return m.bake("Meridian");
}

void spearGlint(const Frame& world,P heel,P tip,float p){
    using namespace fx;
    float arc=std::sin(pi*sat((p-.119f)/.437f));
    if(arc<=.001f)return;
    const Ink bright{3.71f,2.31f,8.36f,.84f*arc},shade{.37f,.076f,1.61f,0};
    P root=world(heel),end=world(tip);
    const P d=(end-root).unit();
    const P perp=cross(d,toward).unit();
    P mid=mix(root,end,.57f);
    for(float s:{-1.f,1.f}){
        tri(end+d*.41f,mid+perp*(.383f*s),root,bright,shade,shade);
        tri(end+d*.41f,end,mid+perp*(.563f*s),shade,bright,shade);
    }
    glow(mid,d*(end-root).len()*.7f,perp*.32f,bright);
    star(end,.33f*arc,{5.54f,5.51f,7.77f,1});
    for(int j=0;j<6;++j){
        float q=std::fmod(p*2.34f+j*.376f,1.f);
        P center=mix(root,end,q)+perp*((j%2?1.f:-1.f)*(.14f+.098f*j)*(1-q));
        spark(center,d*.36f,perp*.026f,bright,shade);
    }
}
}
