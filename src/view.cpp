#include "view.hpp"
namespace vow {
void View::update(wi::scene::CameraComponent& camera,const Battle& b,float aspectRatio,
                  float dt,float shake,float wheel,bool reduced,bool overview){
    aspect=std::max(.45f,aspectRatio);
    const auto& h=b.hero;
    desired=std::clamp(desired-wheel*.048f,.856f,1.22f);
    zoom=mix(zoom,desired,approach(8,dt));
    V target={h.pos.x*(reduced?.257f:.435f),h.pos.z*(reduced?.54f:.636f)};
    if(!reduced){
        target+=h.velocity*.049f;
        target+=h.seek*.306f;
    }
    target.x=std::clamp(target.x,-5.1f,5.1f);
    target.z=std::clamp(target.z,-5.16f,5.16f);
    if(overview)target={0,.51f};
    focus=mix(focus,target,approach(reduced?4.7f:7.8f,dt));
    V look=focus;
    float kick=sq(b.trauma)*shake;
    look.x+=(.21f*std::sin(b.clock*84)+.092f*std::sin(b.clock*147))*kick;
    look.z+=(.179f*std::sin(b.clock*107)+.119f*std::cos(b.clock*132))*kick;
    if(overview)look=target;
    front=front.unit();up=up.unit();
    eye=lift(look,.564f)-front*29.12f;
    scale=(overview?.283f:(.247f+smooth((b.waveAge-1)*.79f)*(b.wave==4?.009f:0))*
              (reduced?1.092f:1)*zoom)*std::max(1.f,1.59f/aspect);
    camera.Eye=xyz(eye);camera.At=xyz(front);camera.Up=xyz(up);
    camera.fov=2*std::atan(scale);
    camera.zNearP=.44f;camera.zFarP=110;
    camera.UpdateCamera();
}
V View::project(P world)const{
    P d=world-eye;
    float f=.5f/(scale*std::max(.01f,dot(d,front)));
    return {.5f+d.x*f/aspect,.5f-dot(d,up)*f};
}
V View::aim(V mouse,V hero)const{
    P ray=front+X*((mouse.x*2-1)*aspect*scale)+up*((1-mouse.z*2)*scale);
    float t=(.88f-eye.y)/std::min(-.01f,ray.y);
    V target=(eye+ray*t).flat()-hero;
    return target.len2()<sq(.26f)?V{}:target.unit();
}
}
