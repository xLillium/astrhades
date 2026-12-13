#include "actors.hpp"
#include "fx.hpp"

namespace vow {
namespace {
const Paint gilt{0xe49839,Ingot},bright{0xffdf8d,Ingot},old{0x905023,Ingot};
const Paint seal{0x472121,Armor},leather{0x241326,Cloth},steel{0xfff4ce,Armor};
const Paint green{0x06604d,Armor},rose{0x911536,Armor},night{0x2a1540,Armor};
const Paint jade{0x34ecc3,Cyan},ruby{0xde1c57,Rose},amethyst{0x8841f8,Purple};

void collar(Shape& m,float z,float r,float w){
    const P a=Z*(z-w*.5f),b=Z*(z+w*.5f);
    m.rod(a,b,r*.9f,r*.9f,gilt,16);
    for(P p:{a,b})m.rod(p-Z*(w*.1f),p+Z*(w*.1f),r,r,bright,16);
    for(int i=0;i<12;++i){
        P d=roll(i*tau/12).x;
        m.gem(a+d*(r*.901f),b+d*(r*.901f),cross(Z,d)*(.163f*r),d*(.023f*r),old);
    }
}
void grip(Shape& m,Paint enamel,Paint jewel,float radius,float end=1.f){
    m.rod(-Z*(.256f*end),Z*.218f,radius,radius*.92f,leather,16);
    // Spiral binding and the raised seam on each turn.
    P previous{};
    for(int j=0;j<=96;++j){
        float u=j/96.f;
        P p=Z*mix(-.22f*end,.18f,u)+roll(u*4.25f*tau).x*radius;
        if(j)m.rod(previous,p,.004f,.004f,j%48<24?enamel:gilt,5);
        previous=p;
    }
    collar(m,-.217f*end,radius*1.45f,.053f);
    collar(m,.164f,radius*1.44f,.039f);
    m.rod(-Z*(.28f*end),-Z*(.249f*end),radius*1.65f,radius*1.04f,old,12);
    m.gem(-Z*(.242f*end),-Z*(.416f*end),X*.079f,Y*.072f,gilt,.318f);
    for(float side:{-1.f,1.f})
        m.gem(-Z*(.258f*end),-Z*(.39f*end),X*.039f,Y*(.084f*side),jewel,.31f);
}
struct Section {float z,x,w,thickness;};
// Nested bevels let the tip catch the key light. Only the ridge and cutting
// edge emit light so the dark inner faces retain the color of the stones.
void facetBlade(Shape& m,std::initializer_list<Section> sections,Paint core,Paint vein,Paint edge){
    for(auto next=sections.begin()+1;next!=sections.end();++next){
        auto a=*(next-1),b=*next;
        for(float face:{-1.f,1.f})for(float s:{-1.f,1.f}){
            auto point=[&](Section p,float u,float v){return P{p.x+p.w*u*s,p.thickness*v*face,p.z};};
            auto strip=[&](float a0,float a1,float b0,float b1,Paint shade){
                m.quad(point(a,a0,a1),point(a,b0,b1),point(b,b0,b1),point(b,a0,a1),shade,Y*face);
            };
            strip(0,1,.071f,.959f,vein);
            strip(.071f,.959f,.144f,.834f,core.shaded(.62f));
            strip(.144f,.834f,.505f,.659f,core.shaded(s>0?1.26f:.894f));
            strip(.505f,.659f,.664f,.532f,core.shaded(s>0?1.82f:1.28f));
            strip(.664f,.532f,.718f,.463f,core.shaded(.83f));
            strip(.718f,.463f,.894f,.24f,steel);
            strip(.894f,.24f,1,0,edge);
        }
    }
}
// An open-backed setting with a metal lip and an inset, cut stone. Build the
// side walls too so the bezel reads when the guard turns edge-on in a strike.
void socket(Shape& m,P center,P right,P high,Paint jewel){
    const P outline[]={high,right,-high,-right};
    const Paint stone=jewel.m==Cyan?green:rose;
    for(float side:{-1.f,1.f}){
        const P d=Y*side;
        for(int i=0;i<4;i++){
            P a=outline[i],b=outline[(i+1)%4];
            auto panel=[&](float lo,float h,float hi,float depth,Paint tint){
                P p=center+d*h,q=center+d*depth;
                m.quad(p+a*lo,p+b*lo,q+b*hi,q+a*hi,tint,
                       d*(lo-hi)+(a+b)*((depth-h)*7));
            };
            panel(.90f,.0f,1,.041f,old);
            panel(1,.041f,.888f,.062f,gilt);
            panel(.888f,.062f,.832f,.064f,bright);
            panel(.832f,.064f,.77f,.058f,seal);
            panel(.77f,.058f,.624f,.086f,i%2==0?gilt:bright);
            panel(.624f,.086f,.556f,.081f,old);
            panel(.556f,.081f,.49f,.096f,stone);
            P tip=center+d*.136f,mid=center+(a+b)*.163f+d*.122f;
            P u=center+a*.49f+d*.096f,v=center+b*.49f+d*.096f;
            m.face(u,v,mid,stone.shaded(i%2==0?1.35f:.89f),d);
            m.face(u,mid,tip,i==0?steel:jewel,d);
            m.face(v,mid,tip,i==2?jewel:stone.shaded(1.7f),d);
            m.oval(center+a*.741f+d*.076f,{.009f,.009f,.009f},bright,6,4);
        }
    }
}

void feather(Shape& m,P start,P tip,float width){
    const P side=cross(tip-start,Y).unit();
    const float sweep=side.z>0?1.f:-1.f;
    struct Rib {P edge,lip,ridge,lead,back;};
    auto section=[&](float u){
        float arc=4*u*(1-u);
        P p=mix(start,tip,u)-side*(sweep*width*.72f*arc);
        float w=width*std::sin(pi*std::pow(u,.81f));
        return Rib{p-side*w,p-side*w*.77f+Y*w*.27f,p+Y*w*.736f,p+side*w,p-Y*w*.576f};
    };
    Rib a=section(0);
    for(int i=1;i<=7;i++){
        Rib b=section(i/7.f);
        auto fold=[&](P v,P w,P x,P y,Paint color,P n){
            if(i==1)m.face(v,x,y,color,n);
            else if(i==7)m.face(v,w,x,color,n);
            else m.quad(v,w,x,y,color,n);
        };
        fold(a.edge,a.lip,b.lip,b.edge,bright,Y);
        fold(a.lip,a.ridge,b.ridge,b.lip,i<3?old:gilt,Y);
        fold(a.ridge,a.lead,b.lead,b.ridge,bright,Y);
        fold(a.edge,a.back,b.back,b.edge,gilt,-Y);
        fold(a.back,a.lead,b.lead,b.back,i<3?old:bright,-Y);
        a=b;
    }
}
}

Id makeDawnfire(){
    Shape m;
    grip(m,{0x8e1824,Cloth},jade,.028f);
    facetBlade(m,{{.209f,0,.074f,.041f},{.418f,0,.143f,.062f},{.556f,0,.134f,.053f},
        {1.526f,0,.106f,.038f},{1.923f,0,.0001f,.0001f}},green,jade,{0x77ffdf,Lunar});
    for(float side:{-1.f,1.f}){
        P radial=X*side;
        m.rod(Z*.154f,Z*.346f+radial*.129f,.058f,.042f,old,12);
        m.rod(Z*.346f+radial*.129f,Z*.615f,.041f,.002f,gilt,10);
        for(int i=0;i<4;i++){
            P start=radial*(.047f+.026f*i)+Z*(.205f+.028f*i);
            P end=radial*(.272f+.055f*i)+Z*(.206f+.048f*i+.013f*i*i);
            feather(m,start,end,.047f);
        }
        m.gem(radial*.03f+Z*.144f,radial*.23f+Z*.201f,Y*.029f,Z*.042f,gilt);
        P d=Y*side;
        for(float s:{-1.f,1.f}){
            P r=X*s;
            P inset=Z*.446f+d*.062f+r*.064f;
            m.rod(inset,d*.052f+Z*.727f,.009f,.002f,bright,6);
            for(int j=0;j<3;j++){
                P p=inset+Z*(.035f+.048f*j)-d*(.008f+.002f*j)-r*(.006f+.009f*j);
                m.gem(p,p+r*(.03f-.004f*j)+Z*.073f,r*.009f,d*.008f,j%2?gilt:bright);
            }
        }
    }
    socket(m,Z*.307f,X*.144f,Z*.184f,jade);
    return m.bake("Dawnfire");
}

Id makeTalons(){
    Shape m;
    grip(m,seal,ruby,.027f,.741f);
    facetBlade(m,{{.18f,0,.058f,.061f},{.398f,.048f,.097f,.067f},{.566f,.095f,.143f,.066f},
        {.647f,.116f,.11f,.058f},{.831f,.151f,.174f,.064f},{.956f,.135f,.123f,.049f},
        {1.062f,.098f,.088f,.039f},{1.187f,.032f,.037f,.021f},{1.311f,-.069f,.0001f,.0001f}},
        rose,ruby,{0xff82be,Rose});
    for(float side:{-1.f,1.f}){
        m.gem(Z*.168f,X*side*.227f+Z*.181f,Z*.074f,Y*.057f,gilt);
        m.gem(Z*.191f+X*side*.178f,X*side*.227f+Z*.089f,X*.044f,Y*.039f,bright);
        m.gem(Z*.228f,X*side*.167f+Z*.351f,Z*.061f,Y*.043f,bright);
        m.rod(Z*.316f+Y*.071f*side,X*.075f+Z*.488f+Y*.065f*side,.019f,.004f,gilt,6);
    }
    socket(m,Z*.221f,X*.109f,Z*.128f,ruby);
    return m.bake("Rose Talon");
}

Id makeMeridian(){
    Shape m;
    m.rod(-Z*1.166f,Z*2.311f,.031f,.033f,night,16);
    // Both palm paths need an uninterrupted surface, including when changing
    // the distance between hands on a lunge.
    for(float z:{-1.11f,-.61f,-.544f,.241f,.462f,1.47f,1.95f,2.025f})collar(m,z,.058f,.048f);
    m.rod(Z*.478f,Z*1.438f,.033f,.033f,leather,16);
    for(int j=0;j<22;j++){
        const P p=Z*(.501f+.0434f*j);
        m.rod(p,p+Z*.005f,.034f,.034f,j%4==0?gilt:night,14);
    }
    for(float side:{-1.f,1.f}){
        P s=X*side;
        for(float z:{-1.07f,-.499f,1.49f}){
            m.gem(Z*z+s*.031f,Z*(z+.43f)+s*.032f,Y*.011f,s*.006f,gilt,.123f);
        }
        m.rod(Z*2.211f,Z*2.574f+s*.215f,.037f,.012f,bright,10);
        m.rod(Z*2.574f+s*.215f,Z*3.23f,.017f,.001f,gilt,10);
    }
    m.gem(-Z*1.04f,-Z*1.52f,X*.103f,Y*.092f,gilt,.32f);
    m.gem(-Z*1.18f,-Z*1.47f,X*.062f,Y*.11f,amethyst,.24f);
    facetBlade(m,{{2.212f,0,.03f,.06f},{2.568f,0,.19f,.104f},{3.23f,0,.0001f,.0001f}},
        {0x5d1f99,Armor},amethyst,{0xf5c1ff,Purple});
    const P hub=Z*2.298f;
    for(int j=0;j<8;++j){
        float a=j*pi*.25f;
        P d=X*std::cos(a)+Z*std::sin(a);
        P n=Z*std::cos(a)-X*std::sin(a);
        m.gem(hub,hub+d*(j%2?.198f:.326f),n*.067f,Y*.123f,j%2?gilt:bright,.283f);
    }
    for(float side:{-1.f,1.f}){
        P branch=hub;
        for(int i=0;i<6;i++){
            float f=(i+1)/6.f;
            P next=hub+X*(side*std::sin(f*1.31f)*.398f)+Z*(.345f*f*f);
            m.rod(branch,next,.009f,.007f,gilt,6);
            P d=(next-branch).unit(),n={-side*d.z,0,side*d.x};
            for(float q:{-1.f,1.f}){
                m.gem(next,next+d*.071f+n*.061f*q,n*.023f,Y*.018f,q>0?gilt:bright);
            }
            branch=next;
        }
    }
    m.oval(hub,{.087f,.137f,.103f},{0xffffa7,LightGold},12,8);
    return m.bake("Meridian");
}

void spearGlint(const Frame& world,P heel,P tip,float p,bool soft){
    using namespace fx;
    float arc=std::sin(pi*sat((p-.119f)/.437f));
    if(arc<=.001f)return;
    const Ink bright{3.71f,2.31f,8.36f,(soft?.31f:.79f)*arc},shade{.37f,.076f,1.61f,0};
    P root=world(heel),end=world(tip);
    const P d=(end-root).unit();
    const P perp=cross(d,toward).unit();
    P mid=mix(root,end,.57f);
    for(float s:{-1.f,1.f}){
        tri(end+d*.41f,mid+perp*(.383f*s),root,bright,shade,shade);
        tri(end+d*.41f,end,mid+perp*(.563f*s),shade,bright,shade);
    }
    glow(mid,d*(end-root).len()*.56f,perp*(soft?.16f:.3f),alpha(bright,.53f));
    star(end,(soft?.168f:.33f)*arc,{5.54f,5.51f,7.77f,1});
    for(int j=0;j<6;++j){
        float q=std::fmod(p*2.34f+j*.376f,1.f);
        P center=mix(root,end,q)+perp*((j%2?1.f:-1.f)*(.14f+.098f*j)*(1-q));
        spark(center,d*.36f,perp*.026f,bright,shade);
    }
}
}
