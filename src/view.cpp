#include "view.hpp"
namespace vow {
void View::update(wi::scene::CameraComponent& camera,const Battle& b,float aspectRatio,
                  float dt,float shake,float wheel,bool reduced,bool overview,V response){
    aspect=std::max(.45f,aspectRatio);
    const auto& h=b.hero;
    const bool floor=b.phase==Phase::Practice;
    desired=std::clamp(desired-wheel*.048f,.795f,1.31f);
    zoom=mix(zoom,desired,approach(8,dt));
    V target={h.pos.x*(reduced?.257f:.435f),h.pos.z*(reduced?.54f:.636f)};
    if(!reduced){
        // Predict from resolved motion, including a short look towards the
        // end of a dash. Pushing against the rim cannot drag the camera.
        target+=h.groundSpeed*.068f;
        if(h.act==Act::Dash)target+=h.dashDir*(.62f*(1-smooth(h.progress())));
        target+=h.seek*.318f;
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
    if(floor)target=h.pos+(reduced?V{}:h.groundSpeed*.041f);
    if(overview)target={0,.51f};
    // Closed-form critically damped tracking. Preserve velocity through
    // direction changes without oscillating when the player releases input.
    const float omega=floor?31.f:reduced?10.3f:17.2f;
    const V error=focus-target;
    const V c=velocity+error*omega;
    const float decay=std::exp(-omega*dt);
    focus=target+(error+c*dt)*decay;
    velocity=(velocity-c*(omega*dt))*decay;
    jitter={};
    if(!reduced&&!overview&&shake>0){
        const float kick=sq(b.trauma);
        V vibration{.158f*std::sin(b.clock*84)+.072f*std::sin(b.clock*147),
                    .133f*std::sin(b.clock*107)+.084f*std::cos(b.clock*132)};
        jitter=(vibration*kick+response)*shake;
    }
    V look=overview?target:focus+jitter;
    // Keep a dash in the close frame even at the nearest zoom. Match the
    // projection used for both cursor picking and the right stick.
    if(floor){
        const V lag=focus-h.pos;
        if(lag.len2()>sq(.96f))focus=h.pos+lag.unit()*.96f;
        look=focus+jitter*.46f;
        jitter*=.46f;
    }
    front=(floor?P{0,-.478f,.878f}:P{0,-.738f,.675f}).unit();
    up={0,front.z,-front.y};
    eye=lift(look,floor?1.18f:.564f)-front*(floor?12.4f:29.12f);
    float size=std::max(b.room.floor.z/8.32f,b.room.floor.x/11.2f);
    float playZoom=(.231f+.063f*(size-1)+smooth((b.waveAge-1)*.79f)*(b.room.boss()?.019f:0))*zoom;
    playZoom*=1-.215f*closeup;
    if(b.room.haven())playZoom*=.858f;
    float width=mix(playZoom*(reduced?1.092f:1),.334f*std::max(1.f,size),exitZoom);
    scale=(overview?.283f:width)*std::max(1.f,1.59f/aspect);
    if(floor)scale=.208f*zoom*std::max(1.f,1.31f/aspect);
    camera.Eye=xyz(eye);camera.At=xyz(front);camera.Up=xyz(up);
    camera.fov=2*std::atan(scale);
    camera.zNearP=.1f;camera.zFarP=110;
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
    // A hit can nudge the picture, never the player’s next aim ray.
    V target=(eye+ray*t).flat()-jitter-hero;
    return target.len2()<sq(.26f)?V{}:target.unit();
}
void PhotoView::show(wi::scene::CameraComponent& camera,const Battle& b,const Device& input,
                     float aspect,float dt,int lens){
    if(!active||input.press['R']||(input.edges&XINPUT_GAMEPAD_X)){
        active=true;
        angle=b.hero.facing.angle()+.648f;
        elevation=.325f;distance=desired=6.54f;shift={};
        last=input.mouse;
    }
    V drag=input.mouse-last;
    last=input.mouse;
    if(input.down[VK_LBUTTON]&&!input.press[VK_LBUTTON]){
        angle-=drag.x*tau;
        elevation+=drag.z*2.7f;
    }
    angle+=dt*2.35f*(input.right.x+int(input.down[VK_RIGHT])-int(input.down[VK_LEFT]));
    elevation+=dt*1.49f*(input.right.z+int(input.down[VK_UP])-int(input.down[VK_DOWN]));
    elevation=std::clamp(elevation,.186f,1.43f);
    const float trigger=(int(input.trigger)-int(input.leftTrigger))/255.f;
    desired=std::clamp(desired*std::exp(-.142f*input.wheel-1.6f*trigger*dt),2.06f,21.f);
    distance=mix(distance,desired,approach(16,dt));
    V pan=input.stick+V{float(int(input.down['D'])-int(input.down['A']||input.down['Q'])),
                        float(int(input.down['W']||input.down['Z'])-int(input.down['S']))};
    shift+=pan*(dt*.41f*distance);
    shift.x=std::clamp(shift.x,-3.41f,3.41f);
    shift.z=std::clamp(shift.z,-.92f,2.52f);
    const P direction=lift(dir(angle)*std::cos(elevation),std::sin(elevation));
    const P right=cross(direction,Y).unit();
    const P up=cross(right,direction);
    float portrait=smooth((5.56f-distance)/3.34f);
    const P center=lift(b.hero.pos,1.268f+portrait*.707f)+right*shift.x+Y*shift.z;
    camera.Eye=xyz(center+direction*distance);
    camera.At=xyz(-direction);camera.Up=xyz(up);
    camera.fov=2*std::atan(.286f*std::max(1.f,1.42f/aspect));
    camera.zNearP=.1f;camera.zFarP=90;
    camera.focal_length=distance-.129f;
    camera.aperture_size=lens==0?0.f:lens==1?.76f:1.75f;
    camera.UpdateCamera();
}
}
