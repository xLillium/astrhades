#include "actors.hpp"
#include "fx.hpp"
#include "talons.hpp"

namespace vow {
void Puppet::put(Id mesh,Frame f){
    if(cursor==parts.size()){
        parts.push_back(instance(mesh,{},true,"Joint"));
        stage().layers.GetComponent(parts.back())->layerMask=2;
    }
    const Id id=parts[cursor++];
    auto& o=*stage().objects.GetComponent(id);
    o.meshID=mesh;
    o.SetForeground(false);
    o.SetDynamic(true);o.SetRenderable(true);o.SetCastShadow(true);
    o.color=shade;
    o.rimHighlightColor=rim;
    o.rimHighlightFalloff=rimPower;
    place(id,base*f);
}
void Puppet::segment(Id mesh,P a,P b,P forward){
    float len=(b-a).len();
    if(len<.0005f)return;
    auto f=move(a)*upAxis(b-a,forward);
    f.y*=len;
    put(mesh,f);
}
void Puppet::finish(){
    for(size_t i=cursor;i<parts.size();i++)show(parts[i],false);
    cursor=0;
}

namespace {
void light(Id id,P p,float strength){
    auto& sc=stage();
    sc.lights.GetComponent(id)->intensity=strength;
    sc.transforms.GetComponent(id)->translation_local=xyz(p);
    sc.transforms.GetComponent(id)->SetDirty();
}
void contact(V pos,float rx,float rz,float density=1){
    P o=lift(pos,.016f);
    fx::glow(o,X*rx,Z*rz,{.0005f,.0009f,.004f,.87f*density},24);
    fx::glow(o+Y*.002f,X*rx*.565f,Z*rz*.483f,{.001f,.0005f,.003f,.85f*density},16);
}
// Solve a two-bone chain between moving attachment points and a planted extremity.
P joint(P a,P b,float length,P pole){
    P along=(b-a).unit();
    P ortho=(pole-along*dot(pole,along)).unit();
    return mix(a,b,.5f)+ortho*std::sqrt(std::max(.009f,length*length-(b-a).len2()*.25f));
}
void stride(Puppet& r,const Kit& k,P hips,V motion,float phase,float running,float dash,bool heavy,float kneel=0){
    float reach=heavy?.575f:.442f;
    float width=heavy?.238f:.146f;
    for(float s:{-1.f,1.f}){
        float stride=std::sin(phase)*s;
        float step=std::max(0.f,-std::cos(phase)*s);
        P root=hips+X*(width*s);
        P rest={s*(width+.096f),.092f,-s*(heavy?.16f:.187f)};
        P foot=mix(rest,P{width*s,.092f+step*.245f,0}+lift(motion)*(.41f*stride),running);
        foot=mix(foot,P{s*width,.126f+(s>0?.125f:0),s*.518f-.19f},dash);
        foot=mix(foot,{s*.202f,.097f,s>0?-.44f:.36f},kneel);
        P knee=joint(root,foot,reach,Z+X*s*.29f);
        if(s>0)knee=mix(knee,{.26f,.13f,.051f},kneel);
        r.segment(k.leg,root,knee);
        r.segment(k.shin,knee,foot);
        r.put(k.boot,move(foot)*yaw(s*.188f)*pitch(step*running*.236f));
    }
}
void arm(Puppet& r,const Kit& k,P shoulder,P hand,float s,float swing,bool heavy){
    P elbow=joint(shoulder,hand,heavy?.523f:.379f,{s*.89f,-.5f,-.76f});
    r.segment(k.upper,shoulder,elbow);
    r.segment(k.lower,elbow,hand);
    r.put(k.pauldron,move(shoulder)*roll(s*(swing*.45f-.266f)));
    r.put(k.hand,move(hand));
}

}

bool Actors::build(){
    if(!hero.load())return false;
    scarf.build();
    trail.build();
    secondTrail.build();
    // Two recessed lenses on the animated helmet. Positions are measured in
    // the glTF bind pose and transformed to the head socket used by HeroRig.
    Shape gaze;
    for(float side:{-1.f,1.f}){
        auto point=[&](float x,float y,float z){
            return P{.0035156f-side*x,y-1.44208f,z-.0147562f}*1.285f;
        };
        auto a=point(.018f,1.535f,.151f),b=point(.038f,1.543f,.150f);
        auto c=point(.058f,1.553f,.126f);
        P w=Y*.0063f;
        Paint light{0x69ffdf,Lunar};
        gaze.face(a,b+w,b-w,light,Z);
        gaze.face(c,b-w,b+w,light,Z);
    }
    visor=gaze.bake("Eyes of the oath");
    dawnfire=makeDawnfire();talons=makeTalons();meridian=makeMeridian();
    hound=makeHound();
    seer=makeSeer();
    titan=makeTitan(false);
    regent=makeTitan(true);
    bront=makeWarden(titan);thessa=makeOracle();
    ward=makeWard();harpy=makeHarpy();reaper=makeReaper();
    heroLight=lamp({},0xffe6d2,3.2f,4.2f,.68f);
    swordLight=lamp({},0x2dffdc,2.1f,3.78f,.51f);
    for(auto& id:glow)id=lamp({},0xff5024,0,3.9f,.5f);
    return true;
}

float Actors::attachmentScale(Arm arm){
    return arm==Arm::Meridian?.729f:arm==Arm::Talons?talon::size:.756f;
}
void Actors::drawHero(const Hero& h,Arm armament,float t,bool mild,float loss,bool display,bool photo,bool guide){
    auto& r=avatar;
    bool swing=h.act==Act::Swing,cast=h.act==Act::Cast,dashing=h.act==Act::Dash;
    float p=h.progress(),dash=dashing?std::sin(std::sqrt(p)*pi):0;
    float hit=sat(h.hit*5);
    float wind=swing?std::sin(pi*sat(p/.67f)):0;
    const bool paired=armament==Arm::Talons,spear=armament==Arm::Meridian;
    const bool poke=spear&&swing&&h.combo!=3,leftSwing=paired&&swing&&h.combo==2;
    float release=cast?std::sin(pi*std::sqrt(p)):0;
    auto pose=hero.animate(h,armament,t,loss,display);
    r.base=pose.base;
    std::copy_n(pose.soles,2,boots);
    auto& body=*stage().objects.GetComponent(hero.object());
    body.SetForeground(false);
    body.emissiveColor={1,1,1,(display||photo)?1.f:1.55f};
    float tint=photo?.14f:mild?.33f:1;
    body.color={1.28f+hit*2.36f*tint,1.22f-hit*.72f*tint,1.23f-hit*.69f*tint,1};
    body.rimHighlightColor={.41f,.84f,1,.26f+dash*.81f+hit*.33f*tint};
    body.rimHighlightFalloff=3.7f;
    if(display){
        body.color={1.08f,1.05f,1.08f,1};
        body.rimHighlightColor={1,.72f,.42f,.145f};
    }
    r.shade={1.18f+hit,1.11f,1.12f,1};
    r.rim={.54f,.97f,1,.17f+dash*.68f};
    r.rimPower=3.76f;
    contact(h.pos,.72f,.624f);
    for(auto foot:pose.soles)contact(foot.flat(),.243f,.317f,.84f*(1-smooth(foot.y/.32f)));
    if(loss>.7f)contact(hero.footprint(r.base,0).knee.flat(),.29f,.31f,smooth((loss-.7f)/.3f));
    if(loss<.79f){
        r.put(visor,pose.head);
        auto face=r.base*pose.head;
        float visibility=smooth((dot(face.z,fx::toward)-.36f)*1.8f);
        for(float s:{-1.f,1.f}){
            P eye=face({.0045f+s*.0485f,.129f,.176f});
            float brightness=(.27f+.05f*std::sin(t*3.47f)+.41f*release+.32f*dash)*visibility;
            fx::flare(eye,.061f,{.02f,3.98f,3.52f,brightness*(1-loss)});
        }
    }
    const auto grip=pose.primary,fist=pose.secondary;
    // Keep a single physical size on the dais, in a fight and in photos.
    const float weaponSize=attachmentScale(armament);
    if(display){r.shade={.71f,.72f,.75f,1};r.rim={.9f,.68f,.27f,.044f};}
    auto sword=grip.scaled(weaponSize);
    supportGap=spear?r.base.vec(cross(fist.o-grip.o,grip.z)).len():0;
    auto gleam=paired?fx::Ink{5.54f,.147f,1.2f,.77f}:spear?fx::Ink{2.83f,.65f,6.17f,.8f}:fx::Ink{.076f,1.38f,1.07f,.45f};
    const bool study=display||photo;
    if(study)gleam.w*=.19f+wind*.32f;
    r.put(spear?meridian:paired?talons:dawnfire,sword);
    const P tip=spear?Z*3.23f:paired?talon::tip:Z*1.923f;
    if(paired){
        auto offhand=fist.scaled(weaponSize);
        r.put(talons,offhand);
        otherTip=r.base((leftSwing?sword:offhand)(tip));
        // Light each curved lip independently. A circular flare at the very
        // end hid the direction of the point in profile.
        auto sheen=[&](Frame f,float delay){
            P a=f(talon::lip(.1f)),b=f(talon::lip(.84f));
            const P tangent=b-a;
            const P normal=cross(tangent,fx::toward).unit();
            fx::glow(mix(a,b,.54f),tangent*.64f,normal*(study?.114f:.173f),fx::alpha(gleam,.42f));
            const float u=frac(t*.341f+delay)*3.2f;
            if(display&&!mild&&u<1&&!swing){
                float shine=sq(std::sin(pi*u));
                P point=f(talon::lip(.12f+.84f*u));
                fx::spark(point,tangent*.17f,normal*.012f,{6.2f,2.1f,2.7f,.63f*shine},{3,0,0,0});
                fx::star(point,shine*.047f,{4.3f,2.68f,1.3f,shine*.72f});
            }
        };
        sheen(r.base*sword,0);
        sheen(r.base*offhand,.861f);
        if(leftSwing)sword=offhand;
    }
    bladeBase=r.base(sword({0,0,spear?2.16f:.24f}));
    bladeTip=r.base(sword(tip));
    if(!paired)otherTip=spear?r.base(sword(-Z*1.52f)):bladeTip;
    const V airflow=display?-h.facing.right():-(dashing?h.dashDir*9.f:h.groundSpeed);
    scarf.draw(r.base*move(pose.collar)*yaw(pose.turn),airflow,dash,t,display);
    if(poke)spearGlint(r.base,sword({0,0,study?1.21f:.324f}),sword({0,0,h.riposte?3.56f:3.26f}),p,study||mild);
    trail.sweep(h,armament,r.base.o,bladeTip,mild||photo);
    if(paired&&swing&&h.combo==3)secondTrail.sweep(h,armament,r.base.o,otherTip,true);
    else secondTrail.count=0;
    if(h.precision>0||(swing&&h.counter)){
        float shine=h.precision>0?.81f:.85f*(1-p);
        fx::star(bladeTip,.55f*shine,{6.68f,3.98f,1.53f,1});
        fx::glow(mix(bladeBase,bladeTip,.5f),(bladeTip-bladeBase)*.67f,
                 cross(bladeTip-bladeBase,fx::toward).unit()*.441f,{4.38f,2.17f,.27f,shine});
    }
    if(h.phantom>0){
        fx::glow(mix(bladeBase,bladeTip,.5f),(bladeTip-bladeBase)*.76f,
                 cross(bladeTip-bladeBase,fx::toward).unit()*.329f,{2.97f,.039f,1.19f,.73f});
    }
    if(!paired){
        fx::flare(bladeTip,study?.094f:.166f,gleam);
        fx::glow(mix(bladeBase,bladeTip,.5f),(bladeTip-bladeBase)*.55f,
                 cross(bladeTip-bladeBase,fx::toward).unit()*.22f,fx::alpha(gleam,.5f));
    }
    if(cast){
        const P origin=spear?bladeTip:paired?otherTip:r.base(fist.o);
        float size=release*(photo?.275f:.54f);
        fx::flare(origin,size,{5.3f,2.03f,.17f,.51f});
        fx::star(origin,.78f*size,{3.75f,2.96f,.86f,.86f*release});
    }
    r.finish();

    if(display){
        light(heroLight,lift(h.pos,2.88f)-Z*1.72f,4.76f);
        stage().lights.GetComponent(swordLight)->color=xyz(linear(aspect(armament).color));
        light(swordLight,mix(bladeBase,bladeTip,.53f)+Y*.21f,.186f+wind*1.15f);
        return;
    }
    if(!photo&&guide){
        P anchor=lift(h.pos,.036f);
        fx::band(anchor,.552f,.69f,{.078f,.77f,.496f,.36f},{.021f,.58f,.441f,.0f});
        fx::band(anchor,.526f,.56f,{.082f,1.2f,.81f,.82f},{.04f,1.07f,.77f,.73f});
        const V aim=dashing?h.seek:h.facing;
        P f=lift(aim),side=lift(aim.right());
        fx::tri(anchor+f*.98f,anchor+f*.621f+side*.141f,anchor+f*.621f-side*.141f,{.24f,2.41f,1.81f,1});
        fx::tri(anchor+f*.775f,anchor+f*.61f+side*.107f,anchor+f*.61f-side*.107f,{.004f,.025f,.039f,1});
    }
    P key=photo?lift(h.pos,2.53f)+fx::toward*2.08f-fx::screenRight*1.51f:lift(h.pos,2.91f)-Z*.89f;
    light(heroLight,key,photo?8.21f:4.83f);
    stage().lights.GetComponent(swordLight)->color=xyz(linear(aspect(armament).color));
    light(swordLight,mix(bladeBase,bladeTip,.67f)+Y*.393f,(photo?.255f:1.55f)+(wind*2.72f+dash*2.41f)*(photo?.27f:1));
}

void Actors::drawEnemy(Puppet& r,const Foe& e,float t,bool mild,float death){
    Id id=glow[e.id];
    const bool arriving=e.state==State::Arrival;
    float arrival=arriving?smooth((e.progress()-.17f)/.58f):1.f;
    if(arrival<.02f){
        r.finish();
        light(id,lift(e.pos,.48f),e.time>=0?2.45f:0);
        return;
    }
    const bool houndType=e.kind==Kind::Hound,seerType=e.kind==Kind::Seer;
    const bool winding=e.state==State::Windup, recovering=e.state==State::Recover&&!e.bound,rushing=e.state==State::Rush;
    float wind=winding?smooth(e.progress()*1.34f):0;
    float slam=recovering?1-smooth(e.time/.46f):0;
    float rush=rushing?std::sin(pi*e.progress()):0;
    float walk=e.state==State::Track?sat(e.vel.len()/2.25f):rushing?1.f:0;
    float phase=t*3.06f+e.id*1.63f;
    float hit=e.hit/.15f;
    float flash=sat(e.flash/.097f)*(mild?.28f:1);
    float fracture=death<0?0:smooth(death/breakTime);
    if(death>=0){
        hit=.74f+fracture*.72f;
        flash=(mild?.09f:.42f)*(.38f+fracture*.62f);
    }
    float scale=e.size*arrival;
    r.base=(move(lift(e.pos))*yaw(e.facing.angle())).scaled(scale);
    r.shade={1.42f+flash*6,1.24f+flash*4.86f,1.14f+flash*4.18f,1};
    Hue glowColor=seerType?0xd063ff:e.kind==Kind::Oracle?0x2dfff7:e.kind==Kind::Harpy?0xff4162:
        e.kind==Kind::Ward?0xb329ff:e.kind==Kind::Regent?0xff9023:0xff361b;
    if(e.frozen>0)r.shade={.47f,1.2f,2.89f,1};
    if(e.bound)r.shade={.62f,.386f,.74f,1};
    if(e.armor>0)r.shade={1.96f,1.34f,.78f,1};
    auto& l=*stage().lights.GetComponent(id);
    l.color=xyz(linear(glowColor));
    r.rim=color(glowColor,.27f+.54f*wind+flash*.57f+(e.angry?.35f:0));
    r.rimPower=3.84f-3.59f*flash;
    if(e.chill>0){r.rim={.042f,1.688f,2.169f,e.frozen>0?.94f:.68f};r.rimPower=1.81f;}
    if(e.armor>0){r.rim={1.46f,.58f,.01f,.741f};r.rimPower=2.14f;}
    if(flash>.001f)r.rim={1,.74f,.51f,flash*1.34f};
    if(death>=0){
        auto tint=e.kind==Kind::Oracle?0x53ffed:e.kind==Kind::Regent?0xffaa45:0xff5124;
        r.rim=color(tint,(.42f+.66f*fracture)*(mild?.51f:1.f),2.3f);
        r.rimPower=1.96f-1.42f*fracture;
    }
    contact(e.pos,(e.radius+.37f)*arrival,(e.radius+.31f)*arrival,seerType?.71f:1.f);
    if(houndType){
        const auto& k=hound;
        float leap=rush*.42f;
        P p={0,.709f+walk*.102f*std::sin(e.walk*2)-wind*.238f+leap+.026f*std::sin(phase),-.17f*wind};
        Frame body=move(p)*pitch(.194f*wind-.254f*hit-.17f*rush);
        r.put(k.torso,body);
        r.put(k.head,body.at({0,.206f+.048f*wind,.592f})*pitch(-.13f-.333f*wind+.095f*walk*std::sin(e.walk)));
        r.put(k.waist,body.at({0,-.021f,-.707f})*yaw(.33f*std::sin(phase*1.79f)));
        for(float s:{-1.f,1.f})for(float f:{-1.f,1.f}){
            float g=e.walk+f*1.3f+s*.6f;
            P root=body({s*(.225f+.036f*f),.024f,f*.482f});
            P foot={s*.296f,.105f+std::max(0.f,-std::cos(g))*.234f*walk+leap,
                f*(.55f+rush*.38f)+.306f*std::sin(g)*walk};
            P knee=joint(root,foot,.394f,{s*.124f,0,-f});
            r.segment(k.leg,root,knee);
            r.segment(k.shin,knee,foot);
            r.put(k.boot,move(foot));
        }
        light(id,r.base({0,.568f,.794f}),(.78f+2.35f*wind)*arrival);
    }else if(seerType){
        const auto& k=seer;
        float floatY=.11f*std::sin(phase*1.12f);
        P p={0,1.178f+floatY+wind*.22f-.13f*slam,0};
        auto body=move(p)*pitch(walk*.138f-hit*.28f-wind*.19f);
        r.put(k.torso,body*yaw(.131f*std::sin(phase)));
        r.put(k.head,body.at({0,.601f,.068f})*pitch(-.183f));
        r.put(k.halo,body.at({0,.669f,-.32f})*pitch(pi*.5f+.246f)*yaw(t*.719f));
        for(float s:{-1.f,1.f}){
            P hand=body({s*(.652f+wind*.149f),.097f+wind*.653f+.088f*std::sin(phase+s),.194f+slam*.56f});
            r.put(k.hand,move(hand)*roll(s*.19f));
            fx::flare(r.base(hand+Y*.24f),.407f+.23f*wind,{.663f,.008f,2.1f,.575f});
        }
        light(id,r.base({0,.614f,.318f}),(2.18f+wind*3.96f)*arrival);
        fx::band(lift(e.pos,.06f),.519f,.577f,{.59f,.026f,1.4f,.55f},{.16f,.016f,.81f,.18f},t,4.91f);
    }else if(e.kind==Kind::Ward){
        float pulse=.086f*std::sin(phase)+.27f*wind;
        r.put(ward.torso,{});
        auto core=move({0,1.48f+pulse,0})*yaw(.79f*t);
        r.put(ward.head,core);
        r.put(ward.halo,core*roll(.59f)*yaw(t*2.53f));
        P p=r.base(core.o);
        fx::flare(p,.87f+.22f*wind,{.794f,.016f,1.728f,.6f});
        light(id,p+Y*.597f,(3.51f+wind*3.59f)*arrival);
    }else if(e.kind==Kind::Oracle){
        const auto& k=thessa;
        float bob=.127f*std::sin(phase*.776f);
        P p={0,1.51f+bob+wind*.264f-.174f*slam+.255f*fracture,-.18f*fracture};
        auto body=move(p)*pitch(.139f*walk-.27f*wind-.092f*hit+.315f*slam);
        r.put(k.torso,body*yaw(.22f*std::sin(phase*.81f)));
        r.put(k.head,body.at({0,.833f,.049f})*pitch(-.122f+wind*.212f));
        r.put(k.halo,body.at({0,.881f,-.5f})*pitch(1.862f)*yaw(t*.32f));
        for(int i=0;i<2;++i){
            float s=i?1.f:-1.f;
            P shoulder=body({s*.395f,.529f,0});
            P hand=body({s*(.65f+.211f*wind),.33f+.122f*std::sin(phase+s)+.69f*wind+.42f*fracture,.453f+.32f*slam-.54f*fracture});
            P elbow=joint(shoulder,hand,.39f,{s*.456f,-.671f,-.61f});
            r.segment(k.upper,shoulder,elbow);
            r.segment(k.lower,elbow,hand);
            r.put(k.hand,move(hand));
            r.put(k.wing[i],body.at({s*.312f,.362f,-.23f})*
                yaw(s*(.154f+.242f*std::sin(phase*.714f)))*
                roll(s*(.206f*std::sin(phase)+.418f*wind-.33f*slam)));
            fx::flare(r.base(hand+Y*.272f),.59f,{.14f,2.69f,2.62f,.67f});
        }
        light(id,r.base({0,.82f,.394f}),(3.16f+wind*4.82f)*arrival);
    }else if(e.kind==Kind::Harpy){
        float beat=std::sin(t*(winding?12.61f:8.45f)+e.id*1.41f);
        float tilt=walk*.38f+.519f*rush-wind*.392f+slam*.29f;
        Frame body=move({0,1.432f+.113f*beat+wind*.529f-rush*.564f-.11f*hit,0})*pitch(tilt);
        r.put(harpy.torso,body);
        r.put(harpy.head,body.at({0,.381f,.23f})*pitch(-tilt-.04f));
        for(int i=0;i<2;i++){
            float s=i?1.f:-1.f;
            float liftArm=.576f*beat+wind*.756f-rush*.667f;
            r.put(harpy.wing[i],body.at({s*.284f,.181f,-.027f})*
                 roll(s*liftArm)*yaw(s*(.092f+.59f*rush+.209f*std::cos(phase))));
        }
        light(id,r.base(body({0,.261f,.472f})),(1.16f+wind*2.6f)*arrival);
    }else if(e.kind==Kind::Reaper){
        float release=e.move==Move::Sweep&&recovering?fall(e.time/.251f):0;
        float turn=-.323f-1.42f*wind+(release?-.99f+(tau+.99f)*release:0);
        Frame body=move({0,1.16f+.072f*std::sin(phase*1.416f)+wind*.112f,0})*
            pitch(.164f*walk+rush*.416f-.117f*wind-.091f*hit);
        r.put(reaper.torso,body*yaw(turn*.61f));
        r.put(reaper.head,body.at({0,.715f,.088f})*pitch(-.266f+.04f*std::sin(phase)));
        P grip=body(lift(dir(turn+.93f))*.839f+Y*.141f);
        for(float s:{-1.f,1.f}){
            P shoulder=body({s*.354f,.407f,0});
            P hand=s>0?grip:body({-.58f,.092f+wind*.38f,.51f});
            P elbow=joint(shoulder,hand,.394f,{s*.72f,-.43f,-.53f});
            r.segment(reaper.upper,shoulder,elbow);r.segment(reaper.lower,elbow,hand);
            r.put(reaper.hand,move(hand));
        }
        auto f=move(grip)*yaw(turn+1.021f)*pitch(-.231f*wind+.15f);
        r.put(reaper.weapon,f);
        if(wind>.05f)fx::flare(r.base(f(Z*1.21f)),.57f*wind,{2.76f,.06f,.11f,.63f});
        light(id,r.base({0,.526f,.492f}),(1.2f+3.038f*wind)*arrival);
    }else{
        const Kit& k=e.kind==Kind::Warden?bront:e.kind==Kind::Regent?regent:titan;
        bool overhead=e.move==Move::Hammer||e.move==Move::Quake;
        // Start bringing the hammer down during the final 145 ms of the tell.
        // The lowest pose and the shockwave coincide with the damage frame.
        float drop=winding&&overhead?sq(sat(1-(e.duration-e.time)/.145f)):0;
        float up=overhead?wind*(1-drop):wind*.51f;
        float follow=overhead?slam+drop:slam*.31f;
        float charge=e.move==Move::Dash?(rushing?1-smooth(e.progress()*2):wind):0;
        float bodyY=1.156f+.076f*std::abs(std::cos(e.walk))*walk-.211f*follow-.262f*charge-.23f*fracture;
        P hips={0,bodyY,0};
        Frame body=move(hips)*pitch(.128f+walk*.194f+.487f*follow-.397f*up-.154f*hit+
                                    .481f*charge+.346f*rush)*yaw(.18f+wind*(1-drop)*.322f-.49f*follow);
        r.put(k.torso,body);
        r.put(k.waist,move(hips)*yaw(.12f));
        r.put(k.head,move(body({0,.923f,.229f}))*pitch(-.037f+.075f*std::sin(phase)+.316f*follow-.158f*hit));
        stride(r,k,hips,{0,1},e.walk,walk,rush,true);
        P shoulder=body({.643f,.7f,0}),left=body({-.643f,.7f,0});
        P fist=left+P{-.257f,-.637f+.17f*std::sin(e.walk)*walk,.469f};
        P grip=shoulder+P{.31f,-.534f,.642f+.145f*walk*std::sin(e.walk)};
        P ang={.251f,-.211f,.881f};
        grip=mix(grip,shoulder+P{.14f,.788f,.062f},up);
        ang=mix(ang,{.065f,.765f,-.61f},up);
        grip=mix(grip,shoulder+P{-.079f,-.659f,.66f},follow);
        ang=mix(ang,{-.227f,-.494f,.989f},follow);
        if(e.kind==Kind::Warden){
            fist=mix(fist,left+P{-.439f,.589f,.43f},wind*(1-drop));
            for(float s:{-1.f,1.f}){
                P p=r.base(body({s*.728f,1.066f,-.087f}));
                fx::fire(p,(e.angry?.59f:.438f)*arrival,t+1.61f*s,3+int(s));
            }
        }
        if(e.kind==Kind::Regent){
            fist=mix(fist,left+P{-.329f,.871f,.22f},wind*(1-drop));
            if(!overhead)ang=mix(ang,{.161f,.79f,.171f},wind);
            r.put(k.halo,body.at({0,1.433f,-.58f})*pitch(1.945f)*yaw(t*(e.angry?.586f:.236f)));
            for(int i=0;i<2;++i){
                float s=i?1.f:-1.f;
                float flap=.135f*std::sin(phase*1.3f)+.55f*wind-.32f*follow;
                r.put(k.wing[i],body.at({s*.28f,.811f,-.287f})*yaw(s*(.154f-.46f*flap))*roll(s*flap));
            }
        }
        arm(r,k,shoulder,grip,1,up,true);
        arm(r,k,left,fist,-1,wind,true);
        Frame weapon=move(grip)*forward(ang)*roll(.052f+up*.616f);
        r.put(k.weapon,weapon);
        P head=r.base(weapon(Z*1.32f));
        if(wind>.05f)fx::flare(head,.88f*wind,{3.4f,.211f,.025f,.48f});
        light(id,r.base({0,.91f,1.11f}),(.96f+wind*3.39f)*arrival*e.size);
    }
    r.finish();
}
void Actors::draw(const Battle& world,float t,bool mild,bool photo,bool solo,bool guide){
    drawHero(world.hero,world.arm,t,mild,collapse(world),false,photo,guide);
    // Keep the hero's silhouette readable under tall enemies, especially Avar's wings.
    bool overlap=!photo&&world.obscured();
    auto expose=[&](Id id){
        auto& o=*stage().objects.GetComponent(id);
        o.SetForeground(overlap);
        if(overlap){
            o.rimHighlightColor={.051f,1.56f,1.41f,.956f};
            o.rimHighlightFalloff=2.25f;
        }
    };
    expose(hero.object());
    expose(scarf.object());
    for(auto id:avatar.parts)expose(id);
    for(int i=0;i<maxEnemies;i++){
        auto& e=world.foes[i];
        float death=i==0?world.finale():-1.f;
        if(!solo&&(e.alive()||(death>=0&&death<breakTime))){
            // A bright two-frame hit confirmation would mask the materials
            // indefinitely in a photograph. Keep the flinch and the sparks.
            if(photo){
                auto still=e;
                still.flash*=.036f;
                drawEnemy(monsters[i],still,t,true,death);
            }else drawEnemy(monsters[i],e,t,mild,death);
        }
        else{monsters[i].finish();stage().lights.GetComponent(glow[i])->intensity=0;}
    }
}
}
