#include "fx.hpp"

namespace vow::fx {
void koi(P p,P d,float t,float size,Ink c){
    // Kite-like fins, a luminous spine and a flexible ribbon tail.
    d=d.unit();P n=cross(d,toward).unit();
    float throb=std::sin(t*8.46f);
    P face=p+d*(size*.312f),tail=p-d*.32f*size+n*(throb*.101f*size);
    P tip=p-d*.656f*size+n*(std::sin(t*8.46f-1.6f)*.146f*size);
    Ink shine={3.601f,4.611f,3.55f,.91f};
    glow(p,d*.718f*size,n*.324f*size,alpha(c,.621f));
    for(float side:{-1.f,1.f}){
        P fin=p+n*(.119f*side*size);
        tri(face,fin,p,shine,c,shine);
        tri(tail,fin,p,alpha(c,.63f),c,shine);
        tri(fin,p,p+(-d*.22f+n*(.212f*side))*size,shine,c,alpha(c,.09f));
        tri(tail,tip+n*side*.17f*size,tip+d*size*.14f,shine,alpha(c,.3f),alpha(c,.73f));
    }
}
void fire(P p,float s,float t,int seed,int realm){
    const Ink red=realm==3?Ink{.241f,.009f,1.418f,.848f}:realm==1?Ink{.02f,.91f,2,.81f}:realm==2?Ink{2.72f,.022f,.183f,.74f}:Ink{3.2f,.064f,.006f,.8f};
    const Ink gold=realm==3?Ink{1.295f,.263f,3.519f,1}:realm==1?Ink{.03f,2.39f,2.7f,1}:realm==2?Ink{3.43f,.27f,.87f,1}:Ink{4.25f,.89f,.014f,1};
    const Ink core=realm==3?Ink{2.96f,1.734f,4.81f,1}:realm==1?Ink{.8f,3.4f,5.1f,1}:realm==2?Ink{4.9f,1.59f,.86f,1}:Ink{6.9f,2.88f,.296f,1};
    float pulse=1+.09f*std::sin(t*12+seed)+.12f*std::sin(t*8.6f+seed*3);
    P anchor=p+Y*.42f*s;
    flare(anchor,1.41f*s*pulse,alpha(gold,.12f));
    Dice r{uint32_t(seed+131)*298315u};
    for(int i=0;i<12;i++){
        float phase=t*r.range(6,10)+r.range(0,tau);
        float shift=r.sym();
        float k=i>6?.63f:1;
        float h=s*k*(1.33f-std::abs(shift)*.61f+.236f*std::sin(phase)+.139f*std::cos(1.7f*phase));
        float w=s*k*r.range(.105f,.205f);
        P base=p+P{shift*.351f*k,-.044f,.122f*r.sym()}*s+toward*(.019f*i*s);
        Ink a=i<7?gold:core,b=i<7?red:gold;
        P left=base-screenRight*w*.75f,right=base+screenRight*w*.75f;
        Ink prev=a;
        for(int j=1;j<=7;++j){
            float v=j/7.f;
            float curl=s*(.084f*std::sin(phase-6.57f*v)+.127f*std::sin(phase*.51f-2*v));
            P c=base+Y*(h*v)+screenRight*(curl*v+v*v*s*.125f);
            float radius=w*(.76f+.34f*std::sin(v*4.7f+phase*.47f))*(1-sq(v));
            P width=screenRight*radius;
            Ink shade=alpha(fade(a,b,smooth(v*1.14f)),1-.84f*v*v*v);
            quad(left,right,c+width,c-width,prev,prev,shade,shade);
            left=c-width;right=c+width;prev=shade;
        }
    }
    for(int i=0;i<19;++i){
        float v=frac(t*r.range(.48f,1.27f)+r.unit()),a=r.unit()*tau;
        P loc=p+P{r.sym()*.46f+.22f*std::sin(v*4+a),.43f+1.85f*v,r.sym()*.28f}*s;
        float sz=s*r.range(.014f,.044f)*(1-v*.74f);
        spark(loc,(screenUp+screenRight*std::cos(a+v*3)*.65f)*sz*1.6f,screenRight*sz*.48f,
              alpha(gold,1-v*v),alpha(red,1-v),1);
    }
}
}
