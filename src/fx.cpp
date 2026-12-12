#include "fx.hpp"

namespace vow::fx {
void fire(P p,float s,float t,int seed){
    const Ink red{3.2f,.064f,.006f,.8f};
    const Ink gold{4.25f,.89f,.014f,1};
    const Ink core{6.9f,2.88f,.296f,1};
    float pulse=1+.09f*std::sin(t*12+seed)+.12f*std::sin(t*8.6f+seed*3);
    P anchor=p+Y*.42f*s;
    flare(anchor,1.41f*s*pulse,{2.4f,.28f,.018f,.22f});
    Dice r{uint32_t(seed+131)*298315u};
    for(int i=0;i<12;i++){
        float phase=t*r.range(6,10)+r.range(0,tau);
        float shift=r.sym();
        float k=i>6?.63f:1;
        float h=s*k*(1.33f-std::abs(shift)*.61f+.236f*std::sin(phase)+.139f*std::cos(1.7f*phase));
        float w=s*k*r.range(.105f,.205f);
        P base=p+P{shift*.351f*k,-.044f,.122f*r.sym()}*s+toward*(.019f*i*s);
        Ink a=i<7?gold:core,b=i<7?red:gold;
        P left=base-X*w*.75f,right=base+X*w*.75f;
        Ink prev=a;
        for(int j=1;j<=7;++j){
            float v=j/7.f;
            float curl=s*(.084f*std::sin(phase-6.57f*v)+.127f*std::sin(phase*.51f-2*v));
            P c=base+Y*(h*v)+X*(curl*v+v*v*s*.125f);
            float radius=w*(.76f+.34f*std::sin(v*4.7f+phase*.47f))*(1-sq(v));
            P width=X*radius;
            Ink shade=alpha(fade(a,b,smooth(v*1.14f)),1-.84f*v*v*v);
            quad(left,right,c+width,c-width,prev,prev,shade,shade);
            left=c-width;right=c+width;prev=shade;
        }
    }
    for(int i=0;i<19;++i){
        float v=frac(t*r.range(.48f,1.27f)+r.unit()),a=r.unit()*tau;
        P loc=p+P{r.sym()*.46f+.22f*std::sin(v*4+a),.43f+1.85f*v,r.sym()*.28f}*s;
        float sz=s*r.range(.014f,.044f)*(1-v*.74f);
        spark(loc,(screenUp+X*std::cos(a+v*3)*.65f)*sz*1.6f,X*sz*.48f,
              alpha(gold,1-v*v),alpha(red,1-v),1);
    }
}
}
