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
    front=(floor?P{0,-.478f,.878f}:P{0,-.738f,.675f}).unit();
    up={0,front.z,-front.y};
    float size=std::max(b.room.floor.z/8.32f,b.room.floor.x/11.2f);
    float playZoom=(.231f+.063f*(size-1)+smooth((b.waveAge-1)*.79f)*(b.room.boss()?.019f:0))*zoom;
    playZoom*=1-.215f*closeup;
    if(b.room.haven())playZoom*=.858f;
    float width=mix(playZoom*(reduced?1.092f:1),.334f*std::max(1.f,size),exitZoom);
    scale=(overview?.283f:width)*std::max(1.f,1.59f/aspect);
    if(floor)scale=.208f*zoom*std::max(1.f,1.31f/aspect);

    // Fit the near actor's feet and the far actor's crown together.
    // Invert the projection at their different heights. A small lens
    // adjustment is needed only if no camera pivot can contain both.
    const auto& g=b.foes[0];
    if(!overview&&b.phase==Phase::Fight&&b.room.boss()&&g.boss()&&g.alive()){
        const bool forge=g.kind==Kind::Warden,tide=g.kind==Kind::Oracle;
        const float ring=g.bound?(forge?1.125f:tide?.816f:1.08f):0;
        const float top=g.size*(forge?3.27f:tide?3.52f:3.58f)+(g.bound?.118f:0.f);
        auto pivot=[&](float z,float height,float row,float field){
            const float y=height-.564f,k=(1-2*row)*field;
            return z-((29.12f+y*front.y)*k-y*up.y)/(up.z-k*front.z);
        };
        auto bounds=[&](float field,float predict){
            float nearHero=pivot(h.pos.z+std::min(predict,0.f),0,.814f,field);
            float nearBoss=pivot(g.pos.z-.46f,0,.881f,field);
            float farHero=pivot(h.pos.z+std::max(predict,0.f),2.18f,.19f,field);
            float farBoss=pivot(g.pos.z+ring,top,.169f,field);
            return V{std::max(farHero,farBoss),std::min(nearHero,nearBoss)};
        };
        // Ease the lens out before a sprint reaches the frame edge and
        // linger on the wider shot briefly as the actors close the gap.
        float extra=0;
        float predict=reduced?0.f:std::clamp(h.groundSpeed.z*.117f,-1.23f,1.23f);
        for(int i=0;i<2;++i){
            auto limits=bounds(scale+extra,predict);
            extra=std::clamp(extra+(limits.x-limits.z+.287f)/49.f,0.f,.097f*zoom);
        }
        margin=mix(margin,extra,approach(extra>margin?10.f:3.36f,dt));
        scale+=margin;
        V limits=bounds(scale,0);
        float center=std::min(std::max(target.z,limits.x),limits.z);
        // Keep the player clear of the HUD at extreme separations and
        // at the tightest manual zoom where the guardian may have to crop.
        center=std::clamp(center,pivot(h.pos.z,2.18f,.177f,scale),pivot(h.pos.z,0,.818f,scale));
        float shift=center-target.z;
        target.z+=shift*smooth(std::abs(shift)/.326f);
    }else{
        margin=overview?0:margin*std::exp(-5.71f*dt);
        scale+=margin;
    }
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
    eye=lift(look,floor?1.18f:.564f)-front*(floor?12.4f:29.12f);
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
