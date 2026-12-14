#include "studio_render.hpp"
#include "studio_export.hpp"
#include "fx.hpp"

namespace vow::studio {
namespace {
struct Stroke {
    decltype(BladeTrail::path) path{};
    Arm style{};
    int count=0,lastCut=0;
    void read(const BladeTrail& t){path=t.path;style=t.style;count=t.count;lastCut=t.lastCut;}
    void write(BladeTrail& t)const{t.path=path;t.style=style;t.count=count;t.lastCut=lastCut;}
};
}

// Store only the time-dependent part of the hero rig. Material resources,
// imported motion keys, geometry and the skinning pool stay with the renderer.
struct Snapshot {
    steps::Mixer movement;
    motion::Playback playback;
    motion::Facing orientation;
    motion::UpperBody body;
    motion::SpinExit exitTurn;
    decltype(HeroRig::spinPose) spinPose;
    steps::Goal sweep[2]{};
    P position{};
    float lastTime=-1,spinWind=0,time=0;
    Scarf scarf;
    Stroke main,off;
    decltype(cast::Company::motions) motions;
    decltype(cast::Company::wakes) wakes;
    decltype(cast::Company::remnants) remnants;
    Effects effects;
    void save(const Presentation& g,float clock){
        const auto& a=g.actors;
        auto& h=a.hero;
        time=clock;
        movement=h.movement;playback=h.playback;orientation=h.orientation;body=h.body;
        exitTurn=h.exitTurn;spinPose=h.spinPose;spinWind=h.spinWind;
        sweep[0]=h.sweep[0];sweep[1]=h.sweep[1];
        position=h.previousPosition;lastTime=h.lastTime;
        scarf=a.scarf;main.read(a.trail);off.read(a.secondTrail);
        motions=a.company.motions;wakes=a.company.wakes;remnants=a.company.remnants;
        effects=g.effects;
    }
    void restore(Presentation& g,float& clock)const{
        auto& a=g.actors;
        auto& h=a.hero;
        clock=time;
        h.movement=movement;h.playback=playback;h.orientation=orientation;h.body=body;
        h.exitTurn=exitTurn;h.spinPose=spinPose;h.spinWind=spinWind;
        h.sweep[0]=sweep[0];h.sweep[1]=sweep[1];
        h.previousPosition=position;h.lastTime=lastTime;
        a.scarf=scarf;main.write(a.trail);off.write(a.secondTrail);
        a.company.motions=motions;a.company.wakes=wakes;a.company.remnants=remnants;
        auto peak=g.effects.particles.peak;
        g.effects=effects;
        g.effects.particles.peak=peak;
    }
    static void joints(Desk& d,const Actors& a){
        auto& h=a.hero;
        const Frame root=a.avatar.base.scaled(1.285f);
        for(int i=0;i<h.count;i++){
            const auto* name=stage().names.GetComponent(h.bones[i]);
            std::string label=name?name->name:"Joint "+std::to_string(i);
            if(label.find("mixamorig:")==0)label.erase(0,10);
            d.boneNames.push_back(std::move(label));
            d.parent.push_back(i==h.hip?-1:h.parents[i]);
            d.jointScreen.push_back(d.set->project(root(h.world[i].o),d.layout));
        }
    }
};

Projection::Projection()=default;
Projection::~Projection()=default;

Desk::Desk(const wchar_t* args):launch(args),set(std::make_unique<Set>()),projector(std::make_unique<Projection>()){}
Desk::~Desk()=default;
void Desk::build(Presentation& game){set->build(game);}
void Desk::render(Presentation& g,float dt){
    const auto& b=tape.at(tr.frame);
    g.audio.audition(dt,sound?g.ui.options.effects:0);
    projector->display.restore(*this);
    if(grid){
        // A gallery visit must never contribute any pose filter history to a take.
        if(!projector->start)projector->restart(g,tape.last);
        set->present(g,*this,b,groupTime);
        castWall(g);
        projector->inGrid=true;
        return;
    }
    if(projector->inGrid){changed=true;projector->inGrid=false;}
    set->frame(g,*this,b);
    set->present(g,*this,b,tick*tr.frame);
    projector->show(g,*this);
    projector->skeleton(g,*this);
    projector->display.apply(g,*this);
}
void Projection::restart(Presentation& g,int last){
    if(!start){
        start=std::make_unique<Snapshot>();
        start->save(g,0);
        held=std::make_unique<Snapshot>();
    }
    start->restore(g,clock);
    checkpoints.clear();
    checkpoints.resize(1+last/stride);
    next=0;
}
namespace {
void noTransientLights(Presentation& g){
    for(auto id:g.effects.lamps)stage().lights.GetComponent(id)->intensity=0;
}
void isolated(Presentation& g,const Desk& d){
    auto& a=g.actors;
    const auto& s=d.scene();
    const int role=d.role();
    const auto& rig=a.company.roles[role].rig;
    const bool offering=s.type==ShotType::Offer;
    const auto& clip=offering?*rig.clip("Gift"):rig.clips[s.index];
    const float t=d.tr.frame*tick;
    const float phase=offering?sat((t-.285f)/clip.seconds):float(d.tr.frame)/d.tape.last;
    cast::Pose pose{};
    if(offering)rig.preview(pose,&clip,t,phase,{role==cast::Nema?.104f:.163f,role==cast::Nema?-.041f:.047f});
    else rig.keyed(pose,clip,phase);
    const auto& entry=bestiary::pages[d.actor-1];
    float scale=role==7?1.32f:role==8?1.49f:role==3?1.36f:role==cast::Nema?1.28f:role==cast::Ione?1.31f:1.f;
    const Frame body=yaw(pi).scaled(scale);
    a.hideHero();
    for(auto id:a.glow)stage().lights.GetComponent(id)->intensity=0;
    a.company.draw(role,-2,pose,body,{1.14f,1.121f,1.119f,1},color(entry.color,.167f));
    a.marks[0]=rig.marks(pose,body);
    a.company.finish();
    if(!d.effectsOnly())fx::glow(Y*.012f,X*1.1f*scale,Z*.794f*scale,{.001f,.002f,.015f,.81f},28);
    if(d.fx){
        bool active=clip.name!="Idle"&&clip.name!="Move"&&clip.name!="Guard"&&clip.name!="Fall";
        float wind=active?smooth(phase/.41f)*smooth((.69f-phase)/.185f):0;
        cast::accents(rig,pose,body,t,wind,!offering,g.ui.options.gentle);
    }
    noTransientLights(g);
    g.effects.fragments.submit(false);
    g.effects.particles.submit(g.battle.hero,false,false);
}
}
void Projection::show(Presentation& g,Desk& d){
    if(d.changed||!start)restart(g,d.tape.last);
    if(d.scene().source()&&!d.actor){
        auto& a=g.actors;
        a.hideHero();
        a.avatar.base=a.hero.review(d.scene().index,float(d.tr.frame)/d.tape.last);
        a.company.finish();
        for(auto id:a.glow)stage().lights.GetComponent(id)->intensity=0;
        fx::glow(Y*.012f,X*.78f,Z*.68f,{.001f,.002f,.015f,.81f},28);
        noTransientLights(g);
        g.effects.fragments.submit(false);
        g.effects.particles.submit(g.battle.hero,false,false);
        return;
    }
    if(d.scene().single()){isolated(g,d);return;}
    const int n=d.tr.frame;
    const bool repeat=next==n+1;
    const bool seek=n<next-1||n>next+12;
    if(repeat){
        held->restore(g,clock);
        next=n;
    }else if(seek){
        int k=n/stride;
        while(k>0&&!checkpoints[k])--k;
        if(n<next||k*stride>next){
            next=k*stride;
            (checkpoints[k]?checkpoints[k]:start)->restore(g,clock);
        }
    }
    while(next<=n){
        const bool current=next==n;
        if(next%stride==0){
            auto& at=checkpoints[next/stride];
            if(!at){
                at=std::make_unique<Snapshot>();
                at->save(g,clock);
            }
        }
        if(current)held->save(g,clock);
        step(g,d,next,current,!repeat&&!seek&&d.tr.running&&d.tr.direction>0&&d.sound);
        ++next;
    }
    // A repeated frame has the same flake positions, colors and ages.
    // The engine still builds the billboard geometry against the new lens.
    g.effects.particles.presentTick(d.fx);
    g.effects.fragments.submit(d.fx);
}
void Projection::step(Presentation& g,Desk& d,int n,bool present,bool audible){
    const auto& b=d.tape.at(n);
    auto& a=g.actors;
    auto& e=g.effects;
    auto& company=a.company;
    const auto& opt=g.ui.options;
    if(n>0){
        const float delta=tick*(b.freeze>0?.29f:1);
        e.update(delta,b.room);
        company.advance(delta);
        for(auto& q:b.events){
            if(q.type==Cue::Vanquish)company.vanish(q,b.room);
            e.emit(q,opt.gentle);
            if(audible)g.audio.emit(q,b.hero.pos);
        }
        if(b.freeze<=0)clock+=tick;
    }
    fx::submit=present&&d.fx;
    const auto focus=!d.solo?Actors::Focus::Ensemble:d.scene().playsHero()?Actors::Focus::Hero:Actors::Focus::LeadFoe;
    fx::groundShadows=!d.effectsOnly();
    a.draw(b,clock,opt.mild,false,focus,false);
    fx::groundShadows=true;
    e.marks=a.marks;
    e.groundContact(a.boots,b.room.realm(),opt.mild);
    e.particles.recordTick(b.hero,opt.mild);
    if(present){
        if(d.fx)e.draw(b,opt.mild,false,false,d.arena);
        else noTransientLights(g);
    }
    company.finish();
    fx::submit=true;
}

void Projection::skeleton(Presentation& g,Desk& d){
    d.hoveredJoint=-1;
    d.parent.clear();d.jointScreen.clear();d.boneNames.clear();
    if(!d.rig||d.clean)return;
    const auto& a=g.actors;
    if(d.scene().playsHero()){
        Snapshot::joints(d,a);
    }else{
        const auto& part=a.company.roles[d.role()];
        for(auto& skin:part.pool)if(skin.visible&&(skin.owner==0||skin.owner==-2||skin.owner==-10)){
            for(size_t i=0;i<skin.joints.size();++i){
                const auto& b=part.rig.bones[i];
                auto v=stage().transforms.GetComponent(skin.joints[i])->translation_local;
                d.parent.push_back(b.parent);
                d.jointScreen.push_back(d.set->project({v.x,v.y,v.z},d.layout));
                d.boneNames.push_back(b.name);
            }
            break;
        }
    }
    float dist=17;
    if(!d.recording&&d.layout.viewport.contains(d.mouse)&&d.popup==Popup::None)
        for(size_t i=0;i<d.jointScreen.size();++i){
            float delta=(d.jointScreen[i]-d.mouse).len();
            if(delta<dist){dist=delta;d.hoveredJoint=int(i);}
        }
}
}

namespace vow::studio {
void Desk::castWall(Presentation& g){
    // One skin per character, visible together through one orthographic camera.
    // The painter's labels use these very same cell bounds.
    auto cell=layout.card(0);
    const auto& l=layout;
    const float activeHeight=std::min(cell.h,cell.w*.724f);
    const float unit=3.12f/activeHeight;
    const float bottom=cell.cy()+activeHeight*.416f-(cell.h-activeHeight)*.18f;
    const float px=cell.x+cell.w*.588f;
    auto& view=*g.camera;
    if(!view.IsOrtho())view.SetOrtho(true);
    view.ortho_vertical_size=unit*l.h;
    set->eye={(l.w*.5f-px)*unit,(bottom-l.h*.5f)*unit,-16};
    set->half=unit*l.h*.5f;
    view.Eye=xyz(set->eye);view.At={0,0,1};view.Up={0,1,0};
    view.zNearP=.1f;view.zFarP=42;view.UpdateCamera();
    fx::cameraAxes(view);
    auto& a=g.actors;
    auto& c=a.company;
    for(auto id:a.glow)stage().lights.GetComponent(id)->intensity=0;
    for(int i=0;i<12;i++){
        const auto& p=bestiary::pages[std::max(0,i-1)];
        auto b=l.card(i);
        V offset={(b.x-cell.x)*unit,(b.y-cell.y)*unit};
        P origin={offset.x,-offset.z,0};
        const bool active=i==card;
        Hue tint=i?p.color:aspect(arm).color;
        float rot=pi+turn+(!i?-.34f:i==4?.99f:i==3||i==7?.08f:.345f);
        if(!i){
            Hero h;
            h.pos={};h.facing=h.seek=dir(rot);
            a.drawHero(h,arm,groupTime,true,0,true,true,false);
            stage().lights.GetComponent(a.heroLight)->intensity=1.9f;
        }else{
            const auto& r=c.roles[p.role].rig;
            cast::Pose pose;
            r.preview(pose,nullptr,groupTime+float(i)*.397f,0);
            float scale=p.scale*1.593f/p.half;
            if(p.role==int(Kind::Harpy))scale*=1.078f;
            if(p.role==int(Kind::Regent))scale*=1.016f;
            if(p.role==int(Kind::Hound))origin.y+=.083f;
            if(p.role==cast::Nema)scale*=.947f;
            auto base=(move(origin)*yaw(rot)).scaled(scale);
            c.draw(p.role,-4,pose,base,{1.27f,1.21f,1.2f,1},vow::color(tint,.286f));
            if(fx)cast::accents(r,pose,base,groupTime,0,true,true);
        }
        Id lamp=set->boxes[i];
        place(lamp,move(origin+P{-.87f,2.4f,-2.16f}));
        auto& light=*stage().lights.GetComponent(lamp);
        light.intensity=active?12.4f:9.66f;
        const P center=origin+P{0,1.24f,2.61f};
        fx::glow(center,X*1.941f,Y*1.497f,vow::color(tint,active?.236f:.138f,.515f),48);
        fx::glow(origin+P{0,.023f,.083f},X*.95f,Y*.123f,{.001f,.002f,.003f,.85f},22);
    }
    c.finish();
    noTransientLights(g);
    g.effects.fragments.submit(false);
    g.effects.particles.submit(g.battle.hero,false,false);
}
}
