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
    bool travel=b.phase==Phase::Exits||b.phase==Phase::Crossing||b.phase==Phase::Shop||
         (b.phase==Phase::Gift&&b.source!=Source::First&&b.source!=Source::Haven);
    exitZoom=mix(exitZoom,travel?1.f:0.f,approach(travel?6.2f:8.1f,dt));
    target=mix(target,V{h.pos.x*.156f,2.29f+h.pos.z*.219f},exitZoom);
    // The impact takes the camera only after combat has ended. Return to the
    // regular framing before any decisions, and leave reduced-motion play still.
    float death=b.finale();
    float closeup=death>=0&&!reduced?smooth(death/.16f)*smooth((1.12f-death)/.56f):0;
    if(closeup>0){
        V pivot=b.foes[0].pos+V{0,.74f};
        target=mix(target,mix(h.pos,pivot,.75f),closeup);
    }
    if(b.phase==Phase::Intro)target={0,1.2f};
    if(b.room.haven())target=mix(target,V{0,1.2f},.56f);
    if(overview)target={0,.51f};
    focus=mix(focus,target,approach(reduced?4.7f:7.8f,dt));
    V look=focus;
    float kick=sq(b.trauma)*shake;
    look.x+=(.21f*std::sin(b.clock*84)+.092f*std::sin(b.clock*147))*kick;
    look.z+=(.179f*std::sin(b.clock*107)+.119f*std::cos(b.clock*132))*kick;
    if(overview)look=target;
    front=front.unit();up=up.unit();
    eye=lift(look,.564f)-front*29.12f;
    float size=std::max(b.room.floor.z/8.32f,b.room.floor.x/11.2f);
    float playZoom=(.247f+.056f*(size-1)+smooth((b.waveAge-1)*.79f)*(b.room.boss()?.012f:0))*zoom;
    playZoom*=1-.215f*closeup;
    if(b.room.haven())playZoom*=.858f;
    float width=mix(playZoom*(reduced?1.092f:1),.334f*std::max(1.f,size),exitZoom);
    scale=(overview?.283f:width)*std::max(1.f,1.59f/aspect);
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
