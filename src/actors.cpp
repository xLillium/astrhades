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
    if(!fx::groundShadows)return;
    P o=lift(pos,.016f);
    fx::glow(o,X*rx,Z*rz,{.0005f,.0009f,.004f,.87f*density},24);
    fx::glow(o+Y*.002f,X*rx*.565f,Z*rz*.483f,{.001f,.0005f,.003f,.85f*density},16);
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
    heroLight=lamp({},0xffe6d2,3.2f,4.2f,.68f);
    swordLight=lamp({},0x2dffdc,2.1f,3.78f,.51f);
    for(auto& id:glow)id=lamp({},0xff5024,0,3.9f,.5f);
    return true;
}

void Actors::hideHero(){
    show(hero.object(),false);
    show(scarf.object(),false);
    avatar.finish();
    stage().lights.GetComponent(heroLight)->intensity=0;
    stage().lights.GetComponent(swordLight)->intensity=0;
}

float Actors::attachmentScale(Arm arm){
    return arm==Arm::Meridian?.729f:arm==Arm::Talons?talon::size:.756f;
}
void Actors::drawHero(const Hero& h,Arm armament,float t,bool mild,float loss,bool display,bool photo,bool guide){
    auto& r=avatar;
    show(hero.object(),true);show(scarf.object(),true);
    bool swing=h.act==Act::Swing,cast=h.act==Act::Cast,dashing=h.act==Act::Dash;
    float p=h.progress(),dash=dashing?std::sin(std::sqrt(p)*pi):0;
    float hit=sat(h.hit*5);
    float wind=swing?std::sin(pi*sat(p/.67f)):0;
    const bool paired=armament==Arm::Talons,spear=armament==Arm::Meridian;
    const bool poke=spear&&swing&&h.combo!=3,leftSwing=paired&&swing&&h.combo==2;
    float release=cast?std::sin(pi*std::sqrt(p)):0;
    auto pose=hero.animate(h,armament,t,loss,display);
    r.base=pose.base;
    helmet=(r.base*pose.head)({0,.165f,.034f});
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

void Actors::drawEnemy(const Foe& e,bool mild,float death,bool photo){
    Id id=glow[e.id];
    const bool arriving=e.state==State::Arrival;
    const float arrival=arriving?smooth((e.progress()-.163f)/.363f):1.f;
    if(arrival<.02f){
        light(id,lift(e.pos,.48f),e.time>=0?2.45f:0);
        return;
    }
    const bool houndType=e.kind==Kind::Hound,seerType=e.kind==Kind::Seer;
    const float wind=e.state==State::Windup?smooth(e.progress()*1.34f):0;
    const auto& reaction=e.reaction;
    const float airborne=sat(reaction.lift/.194f);
    // Let the first contact read through hit stop without washing out a
    // guardian's entire costume. The edge outlasts the short colour pulse.
    const float flash=sat(e.flash/.095f)*(mild?.28f:1);
    const float fracture=death<0?0:smooth(death/breakTime);
    const float scale=e.size*(.939f+.061f*arrival);
    const Frame base=(move(lift(e.pos,e.kind==Kind::Ward?0.f:reaction.lift*scale))*yaw(e.heading().angle())).scaled(scale);
    XMFLOAT4 shade={1.42f,1.24f,1.14f,1};
    Hue glowColor=seerType?0xd063ff:e.kind==Kind::Oracle?0x2dfff7:e.kind==Kind::Harpy?0xff4162:
        e.kind==Kind::Ward?0xb329ff:e.kind==Kind::Regent?0xff9023:0xff361b;
    if(e.frozen>0)shade={.47f,1.2f,2.89f,1};
    if(e.bound)shade={.62f,.386f,.74f,1};
    if(e.armor>0)shade={1.96f,1.34f,.78f,1};
    auto& l=*stage().lights.GetComponent(id);
    l.color=xyz(linear(glowColor));
    XMFLOAT4 rim=color(glowColor,.27f+.54f*wind+(e.angry?.35f:0));
    float rimPower=3.84f;
    if(e.chill>0){rim={.042f,1.688f,2.169f,e.frozen>0?.94f:.68f};rimPower=1.81f;}
    if(e.armor>0){rim={1.46f,.58f,.01f,.741f};rimPower=2.14f;}
    if(death>=0){
        auto tint=e.kind==Kind::Oracle?0x53ffed:e.kind==Kind::Regent?0xffaa45:0xff5124;
        rim=color(tint,(.42f+.66f*fracture)*(mild?.51f:1.f),2.3f);
        rimPower=1.96f-1.42f*fracture;
    }
    contact(e.pos,(e.radius+.37f)*arrival,(e.radius+.31f)*arrival,(seerType?.71f:1.f)*(1-.59f*airborne));
    const int type=int(e.kind);
    auto& rig=company.roles[type].rig;
    cast::Pose pose;
    rig.sample(pose,e,company.motions[e.id],death);
    marks[e.id]=rig.marks(pose,base);
    // Dark silhouettes get a broader edge at the distant arena camera.
    // Leave the palette changes for frost, armour and impacts intact.
    const bool soot=houndType||e.kind==Kind::Warden||e.kind==Kind::Reaper;
    if(!photo&&!e.bound&&!e.armor&&e.chill<=0&&death<0){
        float lift=soot?1.64f:seerType?1.37f:1.04f;
        shade={lift*1.38f,lift*1.26f,lift*1.2f,1};
        rim=color(soot?0xff8041:seerType?0xd467ff:glowColor,
                    (soot?.628f:seerType?.48f:.301f)+.414f*wind+(e.angry?.267f:0));
        rimPower=(soot?2.36f:seerType?2.276f:3.244f)-.71f*wind;
    }
    if(e.kind==Kind::Oracle&&e.move==Move::Whirlpool&&pose.attack>0&&death<0&&!e.bound&&
       e.chill<=0&&!e.armor){
        const float dip=smooth((pose.attack-.398f)/.102f)*smooth((.738f-pose.attack)/.238f)*(mild?.48f:1.f);
        shade.w=1-.56f*dip;
        rim=color(0x74ffec,rim.w+1.37f*dip,1+1.42f*dip);
        rimPower=mix(rimPower,.56f,dip);
    }
    if(flash>0&&death<0){
        const float pulse=sq(flash)*(e.boss()?.58f:1.f)*(e.bound?.32f:1.f);
        shade.x+=2.29f*pulse;shade.y+=1.36f*pulse;shade.z+=.88f*pulse;
        rim=fx::fade(rim,{1.71f,.79f,.34f,1.13f},flash);
        rimPower=mix(rimPower,e.boss()?1.86f:1.26f,flash);
    }
    if(arriving){
        const float edge=1-arrival;
        shade.w=arrival;
        rim=color(glowColor,.32f+edge*(mild?.57f:1.75f));
        rimPower=3.1f-2.85f*edge;
    }
    if(rig.legCount>0&&(houndType||e.kind==Kind::Warden||e.kind==Kind::Regent||e.kind==Kind::Titan)){
        for(int k=0;k<rig.legCount;k++){
            const auto foot=rig.legs[k].foot;
            const auto& boot=pose.world[foot];
            const auto point=base(boot.o+boot.z*(houndType?.04f:.061f));
            const float f=1-smooth((point.y/scale-rig.bones[foot].bind.y)*4.7f);
            if(f>.01f)contact(point.flat(),scale*(houndType?.166f:.251f),scale*(houndType?.268f:.366f),.71f*f);
        }
    }
    company.draw(type,e.id,pose,base,shade,rim,rimPower);
    if(arrival>.53f&&death<0){
        cast::accents(rig,pose,base,e.animClock+e.id*.6313f,wind,false,mild);
        company.wakes[e.id].draw(rig,pose,base,e,mild&&!photo);
    }
    // A broad key on the armoured face. The emphatic saturated colour
    // stays on the telegraph so the metal in shadow retains its hue.
    const P head=rig.socket(pose,"Focus").o;
    l.color=xyz(mix(P{1,.922f,.834f},linear(glowColor),.08f+.19f*wind));
    l.range=4.47f*e.size;
    P key=base(mix(Y*head.y,head,.51f)+Y*.259f)+(fx::toward*1.576f-fx::screenRight*.657f)*e.size;
    light(id,key,(e.boss()?9.22f:5.82f+wind*.87f)*arrival*e.size*e.size);
}
void Actors::draw(const Battle& world,float t,bool mild,bool photo,Focus focus,bool guide){
    // Solve the whole cast in Studio even if only one performer is on screen.
    // Contacts, glints and trails are submitted immediately, before the skin
    // pool is finished. Mask them here so a hidden performer leaves no shadow.
    const bool submit=fx::submit;
    fx::submit=submit&&focus!=Focus::LeadFoe;
    drawHero(world.hero,world.arm,t,mild,collapse(world),false,photo,guide);
    fx::submit=submit;
    // Keep the hero's silhouette readable under tall enemies, especially Avar's wings.
    bool overlap=!photo&&focus==Focus::Ensemble&&world.obscured();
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
    marks={};
    const bool solo=photo&&focus==Focus::Hero;
    if(!solo)company.drawFalls(mild||photo);
    for(int i=0;i<maxEnemies;i++){
        auto& e=world.foes[i];
        float death=i==0?world.finale():-1.f;
        if(!solo&&(e.alive()||(death>=0&&death<breakTime))){
            fx::submit=submit&&(focus==Focus::Ensemble||(focus==Focus::LeadFoe&&i==0));
            // A bright two-frame hit confirmation would mask the materials
            // indefinitely in a photograph. Keep the flinch and the sparks.
            if(photo){
                auto still=e;
                still.flash*=.036f;
                drawEnemy(still,true,death,true);
            }else drawEnemy(e,mild,death);
            fx::submit=submit;
        }
        else stage().lights.GetComponent(glow[i])->intensity=0;
    }
    if(focus!=Focus::Ensemble&&!photo){
        if(focus==Focus::LeadFoe)hideHero();
        for(auto& role:company.roles)for(auto& skin:role.pool)
            if(focus==Focus::Hero||(skin.owner!=0&&skin.owner!=-10))skin.used=false;
        for(int i=0;i<maxEnemies;i++)if(i||focus==Focus::Hero)stage().lights.GetComponent(glow[i])->intensity=0;
    }
}
}
