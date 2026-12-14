#pragma once
#include "geometry.hpp"

namespace vow::fx {
using Ink=XMFLOAT4;
inline Ink alpha(Ink c,float a){c.w*=a;return c;}
inline Ink gain(Ink c,float g){c.x*=g;c.y*=g;c.z*=g;return c;}
inline Ink fade(Ink a,Ink b,float t){return {mix(a.x,b.x,t),mix(a.y,b.y,t),mix(a.z,b.z,t),mix(a.w,b.w,t)};}
// The studio can advance solver history without submitting intermediate frames.
inline bool submit=true;
inline bool groundShadows=true;
inline void tri(P a,P b,P c,Ink ca,Ink cb,Ink cc){
    if(!submit)return;
    wi::renderer::DrawTriangle({xyz(a),ca,xyz(b),cb,xyz(c),cc});
}
inline void tri(P a,P b,P c,Ink paint){tri(a,b,c,paint,paint,paint);}
inline void quad(P a,P b,P c,P d,Ink ca,Ink cb,Ink cc,Ink cd){
    tri(a,b,c,ca,cb,cc);tri(a,c,d,ca,cc,cd);
}
inline void quad(P a,P b,P c,P d,Ink f){quad(a,b,c,d,f,f,f,f);}
inline void stroke(P a,P b,float width,Ink ink){
    P t=(b-a).unit();
    P v={t.z,0,-t.x};
    quad(a+v*width,b+v*width,b-v*width,a-v*width,ink);
}
inline P screenUp={0,.675f,.738f},screenRight=X,toward={0,.738f,-.675f};
inline void cameraAxes(const wi::scene::CameraComponent& camera){
    toward=-P{camera.At.x,camera.At.y,camera.At.z}.unit();
    screenRight=cross(toward,Y).unit();
    screenUp=cross(screenRight,toward);
}
inline void spark(P c,P a,P b,Ink f,Ink tip,float bias=1){
    tri(c-a*bias,c+b,c-b,tip,f,f);
    tri(c+a,c+b,c-b,f,f,f);
}
inline void star(P p,float r,Ink c){
    spark(p,screenRight*r,screenUp*(r*.095f),c,c);
    spark(p,screenUp*r*.85f,screenRight*r*.105f,c,c);
}
inline void glow(P p,P x,P y,Ink c,int n=12){
    Ink edge=alpha(c,0);
    P prev=p+y;
    for(int i=1;i<=n;++i){
        V d=dir(tau*i/n);
        P next=p+x*d.x+y*d.z;
        tri(p,prev,next,c,edge,edge);
        prev=next;
    }
}
inline void flare(P p,float r,Ink c){glow(p,screenRight*r,screenUp*r,c);}
inline void disc(P p,float r,Ink c,int n=36){
    P a=p+Z*r;
    for(int i=1;i<=n;i++){
        P b=p+lift(dir(i*tau/n))*r;
        tri(p,a,b,c);
        a=b;
    }
}
inline void band(P p,float inner,float outer,Ink in,Ink out,float start=0,float arc=tau,int n=48){
    P a=lift(dir(start));
    for(int i=1;i<=n;i++){
        P b=lift(dir(start+arc*i/n));
        quad(p+a*inner,p+b*inner,p+b*outer,p+a*outer,in,in,out,out);
        a=b;
    }
}
inline void circle(P p,float r,float w,Ink c,int n=48){
    band(p,r-w*.5f,r+w*.5f,c,c,0,tau,n);
}
void koi(P p,P dir,float time,float scale,Ink tint);
void fire(P p,float s,float t,int seed,int realm=0);
}
