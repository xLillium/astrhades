#include "armory_view.hpp"
#include "fx.hpp"
#include "bestiary.hpp"

namespace vow {
namespace {
constexpr P center={132,0,0};
constexpr P eclipse={-.62f,1.856f,3.04f};
const Paint brass{0xc38843,Ingot},gilt{0xffda88,Ingot},dark{0x28213d,Stone};
const Paint basalt{0x141329,Stone},ruby{0xb92623,Cloth},fire{0xff7c28,Fire},spark{0xffc963,LightGold};

// The Bestiary keeps the original forge as its stage. A different seal,
// pair of lamps and particle palette carry the colours of each entry.
enum Seal { Furnace, Tides, Veil, Garnet, Sun };
constexpr int sigil[]={Furnace,Veil,Furnace,Sun,Garnet,Veil,Garnet,Furnace,Tides,Tides,Sun};
static_assert(std::size(sigil)==cast::count);
struct Enamel {
    Hue face,core,rim,dust;
    Surface glow;
    int spokes,fire;
};
constexpr Enamel enamel[]={
    {0x1e101e,0xff7840,0xff642c,0xffaa4c,Cinder,12,0},
    {0x0e2532,0x2defdf,0x15c8ec,0x69fcf7,Cyan,16,1},
    {0x201438,0xaf66ff,0x8154f9,0xf5c1ff,Purple,8,3},
    {0x260d22,0xff3653,0xf8265d,0xff9368,Scarlet,10,2},
    {0x19152b,0xffbe55,0xee7d36,0xffec8b,LightGold,24,0}
};

Id makeSeal(int motif){
    const auto& d=enamel[motif];
    const Paint ink={d.face,Armor},light={d.core,d.glow};
    Shape m;
    m.shadow=false;
    m.local=pitch(-pi*.5f);
    m.cylinder(-Y*.141f,1.256f,1.26f,.148f,160,ink);
    for(float a:{1.039f,1.18f,1.358f,1.402f,1.674f,1.973f})
        m.ring(Y*.018f,a,a+.009f,.009f,192,brass);
    m.ring(Y*.031f,1.232f,1.259f,.008f,192,light);
    const float step=tau/d.spokes;
    for(int k=0;k<d.spokes;++k){
        float a=k*step;
        P v=lift(dir(a)),n=cross(Y,v);
        auto p=[&](float x,float z){return v*z+n*x+Y*.037f;};
        m.gem(p(0,1.144f),p(0,k%2?1.713f:1.961f),n*.067f,Y*.043f,gilt,.56f);
        m.gem(p(0,1.368f)+Y*.038f,p(0,1.683f)+Y*.038f,n*.036f,Y*.021f,light,.53f);
        m.ring(Y*.016f,1.528f,1.546f,.011f,16,k%2?light:brass,a+.046f,step-.092f);
        for(float s:{-1.f,1.f}){
            float len=(k%2?1.718f:1.934f);
            float width=.456f*step;
            if(motif==Tides){
                P prev=p(0,1.278f);
                for(int j=1;j<=9;j++){
                    float f=j/9.f;
                    P next=p(s*width*std::sin(f*pi),mix(1.278f,len,f));
                    m.rod(prev,next,.009f,.009f,j==9?light:brass,5);
                    prev=next;
                }
            }else if(motif==Sun||motif==Furnace){
                auto tip=p(s*width*.42f,len+.251f);
                m.gem(p(s*width*.32f,1.476f),tip,n*.027f,Y*.009f,k%2?brass:light,.261f);
            }else{
                P corner=p(s*width,1.513f);
                m.rod(p(0,1.24f),corner,.007f,.012f,brass,5);
                m.rod(corner,p(0,len),.012f,.008f,light,5);
            }
        }
        m.oval(p(0,k%2?1.78f:2.037f),{.026f,.037f,.026f},light,8,4);
        for(int j=1;j<8;++j){
            P axis=lift(dir(a+step*j/8));
            m.rod(axis*1.617f,axis*(j==4?1.728f:1.658f),.006f,.006f,j==4?light:gilt,5);
        }
    }
    Id id=m.build("Seal of the court");
    stage().objects.GetComponent(id)->SetRenderable(false);
    return id;
}

void colonnade(Shape& m){
    // Fluted basalt, bronze collars, inset crimson standards and mosaic stairs.
    for(float side:{-1.f,1.f}){
        for(int i=0;i<5;++i){
            float x=side*(2.61f+.258f*i)-.24f*i-.24f;
            P base={x,-.65f-i*.24f,1.22f+2.42f*i};
            m.local=move(base);
            m.box({0,.15f,0},{1.34f,.3f,1.34f},basalt,.044f);
            m.lathe({},{{.3f,.714f,.714f},{.4f,.619f,.619f},{.58f,.571f,.571f},{.73f,.435f,.435f},{6,.412f,.412f}},24,dark);
            for(float y:{.34f,.636f,.79f,3.51f})m.cylinder(Y*y,y<.5f?.719f:.486f,y<.5f?.69f:.476f,.042f,24,brass);
            for(int j=0;j<20;++j){
                P d=lift(dir(j*tau/20));
                m.rod(Y*.82f+d*.42f,Y*6+d*.4f,.048f,.041f,basalt,6);
                if(j%2)m.gem(Y*.69f+d*.449f,Y*1.225f+d*.453f,cross(Y,d)*.054f,d*.02f,brass);
            }
            if(i%2==1){
                m.local=move(base+X*.57f*side+Y*1.15f)*yaw(-side*.65f);
                m.panel({-.52f,4.3f,0},{.52f,4.3f,0},{.52f,0,0},{-.52f,0,0},{0x8c182d,Drapery},-Z);
                for(float s:{-1.f,1.f})m.rod(X*s*.483f,X*s*.483f+Y*4,.014f,.014f,brass);
            }
        }
        m.local={};
        P p={side*1.94f-.43f,-.5f,2.14f};
        m.lathe(p,{{0,.59f,.59f},{.15f,.47f,.47f},{.31f,.406f,.406f},{.6f,.306f,.306f},{.75f,.447f,.447f}},12,basalt);
        m.cylinder(p+Y*.74f,.447f,.473f,.063f,12,brass);
        m.cylinder(p+Y*.8f,.39f,.48f,.18f,12,brass);
        m.cylinder(p+Y*.97f,.46f,.43f,.04f,12,fire);
        for(int i=0;i<12;++i){
            P d=lift(dir(i*tau/12));
            m.gem(p+Y*.82f+d*.381f,p+Y*1.23f+d*.586f,cross(Y,d)*.092f,d*.066f,gilt);
        }
    }
    m.local={};
    for(int i=0;i<10;i++){
        P p={-1.f,-.87f+i*.119f,2.15f+i*.452f};
        m.box(p,{9.3f,.18f,.51f},dark,.03f);
        m.box(p+Y*.066f-Z*.247f,{9.24f,.024f,.02f},brass);
    }
    m.box({-1.f,1.9f,10.1f},{29,13,.4f},basalt);
}
void dais(Shape& m){
    m.lathe({},{{-.61f,2.75f,2.75f},{-.26f,2.47f,2.47f},{-.188f,2.12f,2.12f},{-.07f,1.96f,1.96f},{-.018f,1.93f,1.93f}},80,dark);
    m.cylinder(-Y*.022f,1.869f,1.869f,.018f,96,{0x353048,Armor});
    for(float r:{.62f,.674f,1.228f,1.285f,1.535f,1.721f,1.83f})
        m.ring(-Y*.001f,r,r+.012f,.004f,96,r>1.8f?spark:brass);
    m.ring(-Y*.053f,1.926f,1.977f,.038f,96,brass);
    m.ring(-Y*.232f,2.136f,2.21f,.028f,96,brass);
    for(int i=0;i<48;i++){
        P d=lift(dir(tau*i/48)),n=cross(Y,d);
        P p=d*1.409f+Y*.003f;
        m.gem(p-n*.078f,p+n*.078f,d*.089f,Y*.006f,i%4==0?gilt:brass);
        if(i%3==0){
            m.gem(d*.686f,d*1.197f,n*.076f,Y*.012f,brass,.715f);
            m.gem(d*.767f+Y*.008f,d*1.13f+Y*.008f,n*.044f,Y*.007f,basalt,.69f);
        }
    }
}
}
void ArmoryView::build(){
    Shape m;
    colonnade(m);dais(m);
    place(m.build("The solar forge"),move(center));
    m.local=pitch(-pi*.5f);
    m.cylinder(-Y*.18f,1.249f,1.249f,.18f,128,basalt);
    m.ring({},1.244f,1.267f,.014f,160,fire);
    m.ring({},1.298f,1.305f,.014f,160,spark);
    m.ring({},1.507f,1.522f,.014f,160,brass);
    m.ring({},1.669f,1.676f,.014f,160,brass);
    for(int k=0;k<12;k++){
        m.ring({},1.401f,1.416f,.018f,14,k%3?brass:spark,k*tau/12+.065f,tau/12-.128f);
        P d=lift(dir(k*tau/12)),n=cross(Y,d);
        m.gem(d*1.333f,d*(k%3==0?1.965f:1.662f),n*.079f,Y*.056f,gilt,.266f);
    }
    for(int k=0;k<96;k++){
        P d=lift(dir(k*tau/96)),n=cross(Y,d);
        m.gem(d*1.529f,d*(k%4==0?1.789f:1.608f),n*.017f,Y*.022f,brass);
    }
    m.shadow=false;
    dial=m.build("Orrery of the oath");
    m.local={};
    place(dial,move(center+eclipse));
    lamp(center+P{-2.15f,3.38f,-2.14f},0xffebd8,16.3f,6,.72f);
    lamp(center+P{2.14f,1.81f,-1.3f},0x9bd5ff,6.53f,5,.64f);
    rim=lamp(center+P{.022f,2.57f,1.77f},0xff7838,19.5f,5,.39f);
    weaponLight=lamp(center+P{-1.46f,1.18f,-.45f},0x5bffd5,.84f,3.85f,.61f);
    for(int k=0;k<5;k++)seals[k]=makeSeal(k);
    for(int k=0;k<2;k++)
        bowl[k]=lamp(center+P{(k?1.94f:-1.94f)-.43f,.875f,2.14f},0xff6623,7.31f,4.56f,.417f);
}

void ArmoryView::show(wi::scene::CameraComponent& camera,Actors& actors,const GameUI& ui,
                       const Device& input,float dt){
    using namespace fx;
    int chosen=ui.previewArm;
    if(!active||chosen!=arm){
        if(!active){
            yawOffset=zoom=desiredZoom=0;
            poseTime=ui.clock;
        }
        arm=chosen;wide=0;
        lastX=input.mouse.x;drag=playing=false;elapsed=0;
    }
    const auto weapon=Arm(arm);
    const auto& spec=aspect(weapon);
    if(input.press[VK_LBUTTON]&&ui.turningHero)drag=true;
    if(!input.down[VK_LBUTTON])drag=false;
    if(drag&&!input.press[VK_LBUTTON])yawOffset-=(input.mouse.x-lastX)*7.f;
    lastX=input.mouse.x;
    yawOffset-=input.right.x*dt*3.4f;
    if(input.press[VK_RBUTTON]||(input.edges&XINPUT_GAMEPAD_RIGHT_THUMB))yawOffset=desiredZoom=0;
    desiredZoom=sat(desiredZoom+input.wheel*.126f+input.right.z*dt*.93f);
    if(input.press[VK_SPACE]||input.press['J']||(input.edges&XINPUT_GAMEPAD_X)){
        // Give the camera a few frames to clear the blade before the wind-up.
        playing=true;elapsed=-.060f;desiredZoom=0;
    }
    if(playing&&!ui.previewFrozen)desiredZoom=0;
    zoom=mix(zoom,desiredZoom,approach(12,dt));
    Hero hero;
    hero.pos=center.flat();
    // Keep camera and UI controls at full speed when inspecting a strike.
    // The scarf and all socket transforms use the same time as the body.
    const float advance=ui.previewFrozen?0.f:dt;
    const float rate=playing?(ui.previewSlow?.25f:.72f):1.f;
    poseTime+=advance*rate;
    const float t=poseTime;
    const float poised=ui.options.gentle?0:.056f*std::sin(t*.72f);
    if(playing){
        elapsed+=advance*(elapsed<0?.72f:rate);
        float age=std::max(0.f,elapsed);
        for(int i=0;i<3;i++){
            if(age<spec.timing[i]){
                hero.act=Act::Swing;hero.combo=i+1;hero.time=age;hero.duration=spec.timing[i];
                break;
            }
            age-=spec.timing[i];
        }
        // Carry the same combo clock as combat through the crossed finish.
        // Shift and the trigger continue to slow the return to guard.
        if(hero.act!=Act::Swing){
            playing=weapon==Arm::Talons&&age<motion::returnTime;
            if(playing){
                hero.combo=3;
                hero.comboTime=Hero::comboWindow-age;
            }
        }
    }
    const bool striking=hero.act==Act::Swing;
    wide=mix(wide,striking?1.f:0.f,approach(striking?20.f:6.7f,advance));
    // Let the viewer see the length of a spear thrust in profile. The manual
    // rotation remains additive, and survives the return to the ready stance.
    const float facing=pi-.18f+yawOffset+poised-(arm==2?.752f:0.f)*wide;
    hero.facing=dir(facing);
    // The scarf and both trails keep history in world space. A viewer
    // rotation moves that history with the model, even on a frozen frame.
    const float delta=wrapAngle(facing-previousYaw);
    if(active&&std::abs(delta)>.000001f){
        const auto rotation=yaw(delta);
        actors.scarf.turn(delta);
        for(auto* trail:{&actors.trail,&actors.secondTrail})for(int i=0;i<trail->count;i++){
            auto& at=trail->path[i];
            at.tip=at.center+rotation.vec(at.tip-at.center);
        }
    }
    previousYaw=facing;
    active=true;
    float ease=smooth(zoom);
    float aspectRatio=ui.layout.w/ui.layout.h;
    const float fraction=ui.armorySolo?1.f:2*ui.layout.heroX()/ui.layout.w;
    const float full=arm==2?1.83f:arm==0?1.584f:1.518f;
    const float normal=(arm==0?1.68f:1.829f)*std::max(1.f,1.703f/aspectRatio);
    const float idle=mix(ui.armorySolo?full:normal,.637f,ease);
    // Pull back along the optical axis so the blade's whole cutting circle
    // fits in the space beside the cards, even in a 4:3 window.
    const float reach=arm==2?3.387f:arm==0?2.637f:2.22f;
    float pullback=ui.options.gentle?float(playing):wide;
    if(ui.previewFrozen)pullback*=1-ease;
    float half=mix(idle,std::max(idle,reach/(aspectRatio*fraction)),pullback);
    const float distance=6.7f*half/idle*std::max(1.f,aspectRatio/1.778f);
    float centerY=mix(1.175f,1.837f,ease);
    // In full view the optical axis goes through the hero and the eclipse.
    // The diorama stays put, so yaw, lighting and the current take survive.
    const float pan=ui.armorySolo?0:half*aspectRatio*(1-fraction-.031f*pullback);
    const P axis=ui.armorySolo?lift(eclipse.flat().unit()):Z;
    camera.Eye=xyz(center+P{pan,centerY+.693f,0}-axis*distance);
    camera.At=xyz((axis*distance-Y*.693f).unit());
    camera.Up={0,1,0};
    camera.fov=2*std::atan(half/distance);
    camera.zNearP=.1f;camera.zFarP=distance+18;
    camera.aperture_size=mix(.73f,1.14f,ease);camera.focal_length=distance-.184f;
    camera.UpdateCamera();
    cameraAxes(camera);

    lighting(spec.color,t,ui.options.gentle);
    cut=striking?hero.combo:0;
    actors.drawHero(hero,weapon,poseTime,ui.options.mild,0,true);
}

void ArmoryView::lighting(Hue hue,float t,bool still){
    using namespace fx;
    const bool book=page>=0;
    int sign=book?sigil[bestiary::pages[page].role]:-1;
    const auto& d=enamel[book?sign:Furnace];
    if(sign!=illuminated){
        auto use=[&](int k,bool enable){
            stage().objects.GetComponent(k<0?dial:seals[k])->SetRenderable(enable);
        };
        use(illuminated,false);
        use(sign,true);
        illuminated=sign;
        stage().lights.GetComponent(rim)->color=xyz(linear(book?d.rim:0xff7838));
        for(auto id:bowl){
            auto& light=*stage().lights.GetComponent(id);
            light.color=xyz(linear(book?d.rim:0xff6623));
            light.intensity=book?5.74f:7.31f;
        }
    }
    stage().lights.GetComponent(weaponLight)->color=xyz(linear(hue));
    stage().lights.GetComponent(rim)->intensity=17.5f+1.66f*std::sin(t*2.35f);
    float spin=still?0:t*.045f;
    P crown=center+eclipse;
    place(book?seals[sign]:dial,move(crown)*roll(spin));
    for(float side:{-1.f,1.f}){
        P base=center+P{1.94f*side-.43f,.51f,2.14f};
        fx::fire(base,book?.518f:.647f,t,side<0?6:11,book?d.fire:0);
    }
    const Ink core=book?color(d.core,.681f,1.77f):Ink{3.61f,.48f,.103f,.83f};
    const Ink haze=book?color(d.rim,0,1.14f):Ink{1.96f,.116f,.023f,0};
    const Frame vertical=move(crown-Z*.055f)*pitch(pi*.5f);
    P prev{};
    for(int i=0;i<=144;++i){
        P d=vertical.vec(lift(dir(tau*i/144.f)));
        if(i){
            const auto o=vertical.o;
            quad(o+prev*1.246f,o+prev*1.79f,o+d*1.79f,o+d*1.246f,core,haze,haze,core);
            quad(o+prev*1.246f,o+prev*.873f,o+d*.873f,o+d*1.246f,core,haze,haze,core);
        }
        prev=d;
    }
    if(sign==Tides){
        // A pair of motes swims just beyond the eclipse. Keep both paths
        // behind the actor, even in the closest framing.
        for(int i=0;i<2;++i){
            auto a=t*.228f+pi*i;
            P dir=lift(vow::dir(a)),side=cross(Y,dir);
            float r=1.838f+.131f*std::sin(3*a);
            koi(vertical(dir*r+Y*.099f),vertical.vec(side),t,.323f,color(d.dust,.811f,1.412f));
        }
    }
    Dice rnd{846371};
    for(int i=0;i<112;++i){
        float age=frac(rnd.unit()+t*rnd.range(.081f,.264f));
        P p=center+P{rnd.range(-3,3)+.162f*std::sin(i+5.73f*age),-.071f+age*3.76f,rnd.range(.06f,4.72f)};
        float r=rnd.range(.0026f,.0123f);
        Ink c=book?color(d.dust,.881f*std::sin(pi*age),2.1f):Ink{3.568f,1.2f,.15f,std::sin(pi*age)};
        fx::spark(p,(Y+X*.51f)*r*1.6f,X*r,c,alpha(c,0),2.33f);
        if(i%3==0)glow(p,X*r*5,Y*r*5,alpha(c,.25f));
    }
}
}

namespace vow {
void ArmoryView::exhibit(wi::scene::CameraComponent& camera,Actors& actors,GameUI& ui,
                         const Device& input,float dt){
    const auto& entry=bestiary::pages[ui.subject];
    const auto& rig=actors.company.roles[entry.role].rig;
    auto* take=rig.clip(entry.moves[ui.action].clip);
    if(page!=ui.subject){
        if(page==-1)actors.hideHero();
        page=ui.subject;
        lastX=input.mouse.x;
        drag=false;playing=ui.previewLoop;
        elapsed=0;poseTime=entry.role==cast::Nema?.87f:.54f;
        yawOffset=zoom=desiredZoom=0;
        request=ui.playbackRequest;
    }
    if(input.press[VK_LBUTTON]&&ui.turningHero)drag=true;
    if(!input.down[VK_LBUTTON])drag=false;
    if(drag&&!input.press[VK_LBUTTON])yawOffset-=(input.mouse.x-lastX)*7.f;
    lastX=input.mouse.x;
    yawOffset-=input.right.x*dt*3.4f;
    if(input.press[VK_RBUTTON]||(input.edges&XINPUT_GAMEPAD_RIGHT_THUMB))yawOffset=desiredZoom=0;
    desiredZoom=sat(desiredZoom+input.wheel*.115f+input.right.z*dt*.93f);
    zoom=mix(zoom,desiredZoom,approach(14,dt));
    if(request!=ui.playbackRequest){
        playing=true;
        elapsed=0;
        request=ui.playbackRequest;
    }
    const float advance=ui.previewFrozen?0.f:dt*(ui.previewSlow?.25f:1.f);
    poseTime+=advance;
    if(!take)playing=false;
    if(playing){
        elapsed+=advance;
        if(elapsed>=take->seconds){
            if(ui.previewLoop)elapsed-=take->seconds;
            else playing=false;
        }
    }
    ui.previewPlaying=playing;
    ui.playback=playing?elapsed/take->seconds:0;
    const float face=pi+(entry.role==0?-.92f:-.39f)+yawOffset;
    Frame world=(move(center)*yaw(face)).scaled(entry.scale);
    cast::Pose pose;
    float focus=entry.height;
    if(rig.type>=0){
        rig.preview(pose,playing?take:nullptr,poseTime,ui.playback);
        actors.company.draw(entry.role,-2,pose,world,{1.14f,1.121f,1.119f,1},color(entry.color,.167f));
        focus=rig.socket(pose,"Focus").o.y*entry.scale;
        fx::glow(center+Y*.018f,X*1.03f,Z*.82f,{.001f,.002f,.015f,.8f},28);
    }
    float ratio=ui.layout.w/ui.layout.h;
    const float ease=smooth(zoom);
    const float fraction=ui.armorySolo?1.f:2.f*ui.layout.heroX()/ui.layout.w;
    const float framing=std::max(1.f,(ui.armorySolo?1.f:1.689f)/ratio);
    // The Titan steps a half metre toward the camera. Open the frame
    // during the lift and let the view settle as the rear heel comes down.
    const float lunge=playing&&take->name=="Hammer"?
        smooth((ui.playback-.069f)*3.76f)*smooth((.918f-ui.playback)*3.69f):0;
    float half=mix(entry.half*framing*(ui.armorySolo?1.f:1.04f)*(1+.126f*lunge),.674f,ease);
    float distance=6.85f*std::max(1.f,ratio/1.7778f);
    float pan=half*ratio*(1-fraction);
    float centerY=mix(entry.height-(ui.armorySolo?0:.094f)-.104f*lunge*smooth((ui.playback-.329f)*6),focus,ease);
    const P axis=ui.armorySolo?lift(eclipse.flat().unit()):Z;
    camera.Eye=xyz(center+P{pan,centerY+.752f,0}-axis*distance);
    camera.At=xyz((axis*distance-Y*.752f).unit());
    camera.Up={0,1,0};
    camera.fov=2*std::atan(half/distance);
    camera.zNearP=.1f;camera.zFarP=distance+18;
    camera.aperture_size=.73f;camera.focal_length=distance-.241f;
    camera.UpdateCamera();
    fx::cameraAxes(camera);
    lighting(entry.color,poseTime,ui.options.gentle);
    const float wind=playing&&take->name!="Move"&&take->name!="Guard"?
        smooth(ui.playback/.41f)*smooth((.69f-ui.playback)/.185f):0.f;
    if(rig.type>=0)cast::accents(rig,pose,world,poseTime,wind,true,ui.options.gentle);
}
}
