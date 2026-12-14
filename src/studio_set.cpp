#include "studio_render.hpp"
#include "fx.hpp"

namespace vow::studio {
void Lens::preset(int i){
    static constexpr V angles[]={{0,.079f},{.635f,.207f},{pi*.5f,.087f},{pi,.16f},{0,1.43f},{0,.789f}};
    V a=angles[std::clamp(i,0,int(std::size(angles))-1)];
    yaw=a.x;tilt=a.z;spin=false;
}
void Lens::constrain(){
    yaw=wrapAngle(yaw);
    tilt=std::clamp(tilt,.012f,1.538f);
    zoom=std::clamp(zoom,.32f,7.f);
    panX=std::clamp(panX,-15.f,15.f);
    panY=std::clamp(panY,-12.f,12.f);
}
namespace {
void inlay(Shape& m){
    const Paint gold{0x9a7450,Ingot},bronze{0x695745,Ingot},ink{0x121221,Armor};
    const P up=Y*.003f;
    m.shadow=false;
    // Keep an unbroken floor through the full dash and the longest rush.
    m.cylinder(-Y*.155f,80,80,.15f,196,{0x222334,Rock});
    // A continuous cove keeps the horizon outside the frame even on
    // nearly horizontal views and when the court mesh is hidden.
    for(int i=0;i<96;i++){
        P a=lift(dir(tau*i/96)),b=lift(dir(tau*(i+1)/96));
        m.quad(a*28-Y*.04f,b*28-Y*.04f,b*28+Y*38,a*28+Y*38,{0x222334,Rock},-a);
    }
    m.cylinder(-Y*.055f,4.78f,4.78f,.051f,160,{0x2d3041,Rock});
    m.ring(-Y*.003f,2.035f,2.268f,0,180,{0x191c2c,Armor});
    m.cylinder(-Y*.037f,2,2,.036f,144,{0x343646,Rock});
    m.ring({},1.964f,2.017f,0,180,ink);
    for(float radius:{.46f,1.39f,1.83f,1.956f,2.016f,2.245f,2.28f,4.711f,4.77f}){
        float width=radius==2.016f||radius==2.245f?.012f:.006f;
        m.ring(up,radius-width,radius+width,0,180,radius<1.83f?bronze:gold);
    }
    for(int i=0;i<96;i++){
        V dirXZ=dir(i*tau/96);
        P d=lift(dirXZ),side=lift(dirXZ.right());
        if(i%6){
            float len=i%3?.043f:.073f,w=.007f;
            m.quad(up+d*2.235f-side*w,up+d*2.235f+side*w,up+d*(2.235f-len)+side*w,up+d*(2.235f-len)-side*w,
                   i%3?bronze:gold,Y);
        }else{
            float k=i%24?.042f:.06f;
            m.quad(up+d*2.031f,up+d*2.13f+side*k,up+d*2.226f,up+d*2.13f-side*k,gold,Y);
            m.quad(up+Y*.002f+d*2.081f,up+Y*.002f+d*2.13f+side*k*.62f,
                   up+Y*.002f+d*2.179f,up+Y*.002f+d*2.13f-side*k*.62f,ink,Y);
            for(float q:{-1.f,1.f}){
                m.face(up+d*.48f,up+d*(i%12?1.18f:1.75f),up+d*.79f+side*.068f*q,
                       q>0?Paint{0x404052,Armor}:Paint{0x2b2e3f,Armor},Y);
                m.quad(up+d*2.341f,up+d*2.72f+side*.016f*q,up+d*(i%12?3.21f:4.37f),up+d*2.72f,bronze,Y);
            }
        }
    }
}
float rawScale(int role){
    return role==int(Kind::Warden)?1.32f:role==int(Kind::Oracle)?1.49f:role==int(Kind::Regent)?1.36f:
           role==cast::Nema?1.28f:role==cast::Ione?1.31f:1.f;
}
int region(int role){
    return role==cast::Ione||role==3||role==6?2:role==cast::Nema||role==8||role==4||role==5?1:0;
}
}
void Set::build(Presentation& game){
    auto& sc=stage();
    for(size_t i=0;i<sc.objects.GetCount();++i){
        auto& o=sc.objects[i];
        props.push_back({sc.objects.GetEntity(i),o.IsRenderable(),o.IsCastingShadow()});
    }
    for(size_t i=0;i<sc.lights.GetCount();++i)if(sc.lights.GetEntity(i)!=game.temple.sun)
        lamps.push_back({sc.lights.GetEntity(i),sc.lights[i].intensity});
    Shape m;
    inlay(m);
    floor=m.build("Studio / graduated basalt");
    for(auto& id:boxes)id=lamp({},0xffeed9,0,4.7f,.73f);
    key=lamp({},0xffe6c6,0,10,1.04f);
    rim=lamp({},0x72d9ff,0,10,.63f);
    fill=lamp({},0xb5cfff,0,11,.88f);
    pool=lamp({},0x42639b,0,12,1.62f);
}
void Set::frame(Presentation& game,const Desk& d,const Battle& b){
    auto& view=*game.camera;
    if(view.IsOrtho())view.SetOrtho(false);
    const auto& s=d.scene();
    const auto& l=d.lens;
    const auto& r=d.layout;
    const auto& e=b.foes[0];
    const V location=s.playsHero()?b.hero.pos:e.pos;
    const auto& p=bestiary::pages[std::max(0,d.actor-1)];
    float scale=s.single()?rawScale(d.role()):e.size;
    float height=s.playsHero()?1.132f:p.height*scale/p.scale;
    float radius=s.playsHero()?1.46f:p.half*scale/p.scale;
    float extra=0;
    if(s.single()){
        if(!d.actor)radius*=1.13f;
        if(d.role()==int(Kind::Harpy))radius*=.824f;
        if(d.role()==int(Kind::Regent))radius*=.911f;
        if(d.role()==int(Kind::Oracle))radius*=.936f;
        if(d.role()==int(Kind::Seer))radius*=.947f;
        if(s.type==ShotType::Offer)radius*=1.025f;
        if(s.label=="Hammer")radius*=1.16f;
        if(s.label=="Fall"||s.label=="Arrive")radius*=1.13f;
        if(s.label=="Arrive"&&s.role==int(Kind::Regent))radius*=1.21f;
        if(s.label=="Arrive"&&s.role==int(Kind::Titan))radius*=1.13f;
        if(s.label=="Fall"&&s.role==int(Kind::Ward))radius*=1.12f;
    }
    if(s.playsHero()&&!s.source()&&b.arm==Arm::Meridian){radius*=1.16f;extra=.32f;}
    if(!s.single()&&s.shelf!=Shelf::Motion)radius*=1.19f;
    pivot=lift(location,height);
    if(!l.follow&&!s.single()){
        const auto& first=d.tape.at(0);
        const auto& last=d.tape.at(d.tape.last);
        auto a=first.hero.pos,c=last.hero.pos;
        if(!first.waveCount&&s.type!=ShotType::Orbit){
            pivot=lift((a+c)*.5f,height);
            radius+=.475f*(c-a).len();
            if(s.type==ShotType::Brake)radius=6.49f;
        }else{
            pivot=Y*height;
            float reach=(first.foes[0].pos-first.hero.pos).len();
            radius+=.44f*reach;
            if(s.type==ShotType::Chase)radius=7.7f;
            if(s.type==ShotType::Omen||s.type==ShotType::Seal)radius=10.6f;
            if(s.type==ShotType::Orbit)radius=4.96f;
            if(s.type==ShotType::Call||s.type==ShotType::Gift)
                radius=s.gift()==Gift::HighWind?6.28f:4.74f;
            if(s.type==ShotType::Attack){
                if(Move(s.index)==Move::Whirlpool||Move(s.index)==Move::Judgment){
                    pivot=Y*.87f-Z*1.1f;
                    radius=7.47f;
                }
                if(Move(s.index)==Move::Surge||Move(s.index)==Move::Orbit)radius=7.31f;
                if(Move(s.index)==Move::Dash||Move(s.index)==Move::Dive)radius=6.9f;
            }
        }
    }
    const bool fullTake=!l.follow&&!s.single();
    if(fullTake&&s.type!=ShotType::Omen&&s.type!=ShotType::Seal){
        const auto& span=d.tape.ensemble;
        // Don't move the lens in the middle of a strike or a recovery.
        const V mid=(span.lo+span.hi)*.5f;
        const V delta=mid-pivot.flat();
        if(s.type==ShotType::Attack||s.type==ShotType::Call){
            if(delta.len()>1.63f)pivot=pivot+lift(delta*.48f);
        }else pivot=lift(mid,span.top*.49f);
    }
    auto& vp=r.viewport;
    const bool bare=d.clean;
    const float w=bare?r.w:vp.w,h=bare?r.h:vp.h;
    const float margin=bare?0.f:78.f;
    float fit=std::min(h-margin,w/(1+extra));
    if(!s.playsHero()&&(s.role==cast::Nema||s.role==cast::Ione))fit*=.994f;
    P front=lift(dir(pi+l.yaw))*std::cos(l.tilt)+Y*std::sin(l.tilt);
    P right=cross(front,Y).unit(),up=cross(right,front);
    half=radius*r.h/std::max(36.f,fit);
    if(fullTake){
        // Fit the near side in perspective too. Use individual travel boxes
        // instead of the corners of a single, often very loose, group box.
        float xScale=r.h/(w-36.f),yScale=r.h/(h-margin-21.f);
        for(const auto& path:d.tape.travel)if(path.top){
            for(float x:{path.lo.x,path.hi.x})for(float z:{path.lo.z,path.hi.z})for(float y:{0.f,path.top}){
                const P relative=P{x,y,z}-pivot;
                const float extent=std::max(std::abs(dot(relative,right))*xScale,std::abs(dot(relative,up))*yScale);
                const float depth=std::max(0.f,dot(relative,front));
                half=std::max(half,extent+depth/3.55f);
            }
        }
    }
    half/=l.zoom;
    distance=std::max(6.7f,half*3.55f);
    float dx=bare?0.f:vp.cx()-r.w*.5f;
    float dy=bare?0.f:vp.cy()-r.h*.5f+6.f;
    aim=pivot+right*(l.panX-dx*2*half/r.h)+up*(l.panY+dy*2*half/r.h);
    eye=aim+front*distance;
    view.Eye=xyz(eye);view.At=xyz(-front);view.Up={0,1,0};
    view.fov=2*std::atan(half/distance);
    view.zNearP=.09f;view.zFarP=distance+64;view.aperture_size=0;
    view.UpdateCamera();
    fx::cameraAxes(view);
}
V Set::project(P p,const Layout& box)const{
    const P v=p-eye;
    const float z=-dot(v,fx::toward);
    if(z<.091f)return {-1.e5f,-1.e5f};
    const float k=distance*box.h/(2*half*z);
    return {box.w*.5f+dot(v,fx::screenRight)*k,box.h*.5f-dot(v,fx::screenUp)*k};
}

void Set::present(Presentation& g,const Desk& d,const Battle& b,float t){
    auto& sc=stage();
    auto& sky=sc.weathers[0];
    auto& sun=*sc.lights.GetComponent(g.temple.sun);
    const bool court=d.arena&&!d.grid;
    int mode=d.grid?2:int(court);
    if(active!=mode){
        for(auto& obj:props){
            auto& o=*sc.objects.GetComponent(obj.id);
            o.SetRenderable(court&&obj.visible);
            o.SetCastShadow(court&&obj.shadow);
        }
        for(auto lamp:lamps)sc.lights.GetComponent(lamp.id)->intensity=court?lamp.intensity:0;
        show(floor,!court&&!d.grid);
        sc.objects.GetComponent(floor)->SetCastShadow(false);
        sky.fogStart=court?28.6f:distance+1.f;
        if(court){
            g.temple.realm=-1;g.temple.roomKey=0;
            place(g.temple.sun,upAxis({-.714f,1,.645f}));
            sun.cascade_distances={51.f,112.f};
            for(auto id:{key,rim,fill,pool})sc.lights.GetComponent(id)->intensity=0;
        }else{
            sky.ambient={.223f,.243f,.314f};
            sky.horizon={.012f,.026f,.066f};sky.zenith={.002f,.003f,.017f};
            sun.color={.972f,.911f,.816f};sun.intensity=2.58f;
            sun.cascade_distances={22.f,80.f};
            place(g.temple.sun,upAxis({-.91f,1.61f,-.79f}));
        }
        sc.probes.GetComponent(g.temple.reflection)->SetDirty();
        if(!d.grid)for(auto id:boxes)sc.lights.GetComponent(id)->intensity=0;
        active=mode;
    }
    if(d.grid){
        for(auto id:{key,rim,fill,pool})sc.lights.GetComponent(id)->intensity=0;
        sky.fogDensity=.03f;sky.fogStart=25;
        return;
    }
    if(court){
        if(!d.scene().single())g.temple.update(b,t,g.actors.company,false,g.ui.options.mild);
        else{
            Battle display;
            display.clock=t;
            display.phase=Phase::Fight;
            display.room=chamberFor(37031,4+4*region(d.role()));
            display.wave=display.room.depth;
            g.temple.update(display,t,g.actors.company,true,g.ui.options.mild);
        }
        return;
    }
    sky.fogStart=distance+1.23f;
    sky.fogDensity=.186f;
    P o=pivot;
    P f=fx::toward,r=fx::screenRight;
    P lightOrigin=lift(o.flat());
    float k=std::clamp(.65f+.25f*pivot.y,.85f,1.61f);
    auto point=[&](Id id,P at,float energy,Hue tint){
        place(id,move(at));
        auto& lamp=*sc.lights.GetComponent(id);
        lamp.intensity=energy*k*k;
        lamp.color=xyz(linear(tint));
    };
    float broad=d.scene().single()?1.f:.46f;
    point(key,o+(f*2.63f-r*2.21f+Y*1.95f)*k,21*broad,0xffe3c9);
    point(rim,o+(-f*1.83f+r*1.86f+Y*1.61f)*k,26,d.color());
    point(fill,o+(r*2.58f+f*1.49f+Y*.4f)*k,8.65f*broad,0xadcaff);
    point(pool,lightOrigin+Y*2.78f-f*4.38f,27,0x6da9fb);
    if(!d.fx)return;
    // Quiet, camera-independent dust beyond the floor, held by the timeline.
    Dice random{3751754u};
    for(int i=0;i<84;i++){
        float rate=random.range(.032f,.13f),u=frac(random.unit()+t*rate);
        V xz=dir(random.unit()*tau+u*.14f)*random.range(2.44f,6.53f);
        P at=lift(xz,5.48f*u);
        float a=smooth((dot(o-at,f)+.66f)/2.8f)*std::sin(pi*u);
        auto ink=vow::color(i%3?d.color():0xffdda1,.51f*a,2.69f);
        float size=random.range(.0026f,.0144f);
        fx::spark(at,fx::screenUp*size*1.49f,r*size*.61f,ink,fx::alpha(ink,0));
        if(i%4==0)fx::flare(at,size*4.6f,fx::alpha(ink,.19f));
    }
}
}
