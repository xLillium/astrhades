#include "actors.hpp"
#include "fx.hpp"

namespace vow {
void Puppet::put(Id mesh,Frame f){
    if(cursor==parts.size())parts.push_back(instance(mesh,{},true,"Joint"));
    const Id id=parts[cursor++];
    auto& o=*stage().objects.GetComponent(id);
    o.meshID=mesh;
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

void silk(const Frame& root,P start,float t,V velocity,float run,float dash,float turn){
    using namespace fx;
    V behind=mix(V{0,-1},-velocity,run*.88f+dash*.11f).unit({0,-1});
    for(int k=0;k<2;k++){
        P prev[4]{};
        for(int i=0;i<=14;++i){
            float f=i/14.f;
            float a=turn*(1.f-f)*1.1f+std::sin(5.8f*t-f*6.9f+k*.52f)*.265f;
            V d=behind.rot(a+(k==0?.23f:-.242f));
            float length=(1.34f+run*.48f+dash*.78f)*(1-.18f*k);
            P c=start+lift(d)*(f*length)+Y*(f*(-.44f+.52f*run+.57f*dash-.254f*k)+
                  f*.211f*std::sin(4.66f*t-f*5+2.35f*k));
            float width=(.174f+.054f*std::sin(f*pi))*(1-sq(f)*.838f)*(k==1?.66f:1);
            P side=(lift(d.right())+Y*(.71f*std::sin(5*t-6*f)+.46f)).unit()*width;
            P p[4]={root(c+side),root(c+side*.64f+Y*.022f),root(c-side*.47f+Y*.028f),root(c-side)};
            if(i>0){
                Ink cols[]={{1.03f,.025f,.012f,1},{.55f,.009f,.018f,1},{.272f,.001f,.009f,1}};
                for(int j=0;j<3;j++)
                    quad(prev[j],prev[j+1],p[j+1],p[j],gain(cols[j],k==0?1.24f:.69f));
                if(i==11)quad(prev[0],prev[3],p[3],p[0],{1.15f,.34f,.038f,.85f});
            }
            std::copy(std::begin(p),std::end(p),std::begin(prev));
        }
    }
}

float arcAngle(int combo,float p){
    float windup=(combo==2?-1.f:1.f)*.277f*std::sin(pi*sat(p/.123f));
    return cutAngle(combo,cutProgress(combo,p))+windup;
}
void slash(const Frame& base,int combo,float p,float handY,float reach){
    using namespace fx;
    const bool spin=combo==3;
    float head=cutProgress(combo,p);
    float tail=cutProgress(combo,p-(spin?.246f:.28f));
    if(head<=tail || head==0)return;
    const P center=Y*(handY+.07f);
    for(int track=0;track<3;track++){
        float len=track==0?reach:track==1?reach+.127f:reach*.727f;
        P prevA{},prevB{};
        Ink c1{},c2{};
        for(int i=0;i<=26;i++){
            float u=i/26.f;
            float q=mix(tail,head,u);
            float a=cutAngle(combo,q);
            P d=lift(dir(a));
            float y=spin?.27f*std::sin(a):(.5f-smooth(q))*(combo==1?.77f:-.63f);
            float radius=len*(.96f+.056f*std::sin(pi*q));
            float width=track==0?(.11f+1.01f*u)*std::min(1.f,(1-tail)*2.f):
                (.012f+.056f*u)*std::sin(pi*u);
            P a1=base(center+d*radius+Y*y),b1=base(center+d*(radius-width)+Y*(y*.896f));
            float alpha0=std::sqrt(u)*sat((.753f-p)*4.55f);
            Ink t1=track==2?Ink{3.4f,1.77f,.211f,.88f*alpha0}:Ink{.48f,5.01f,3.98f,alpha0};
            Ink t2=track==0?Ink{.012f,.75f,.91f,0}:t1;
            if(i>0)quad(prevA,a1,b1,prevB,c1,t1,t2,c2);
            prevA=a1;prevB=b1;c1=t1;c2=t2;
        }
    }
}
}

void Actors::build(){
    knight=makeKnight();
    hound=makeHound();
    seer=makeSeer();
    titan=makeTitan(false);
    regent=makeTitan(true);
    heroLight=lamp({},0xffe6d2,3.2f,4.2f,.68f);
    swordLight=lamp({},0x2dffdc,2.1f,3.78f,.51f);
    for(auto& id:glow)id=lamp({},0xff5024,0,3.9f,.5f);
}

void Actors::drawHero(const Hero& h,float t,bool mild,float loss){
    auto& r=avatar;
    const Kit& k=knight;
    bool swing=h.act==Act::Swing,cast=h.act==Act::Cast,dashing=h.act==Act::Dash;
    float p=h.progress(),dash=dashing?std::sin(std::sqrt(p)*pi):0;
    float hit=sat(h.hit*5);
    float run=sat(h.velocity.len()/5.66f);
    float stridePhase=h.walk;
    V v=h.velocity.unit().rot(-h.facing.angle());
    float wind=swing?std::sin(pi*sat(p/.67f)):0;
    float release=cast?std::sin(pi*std::sqrt(p)):0;
    float a=1.09f;
    if(swing){
        float amount=smooth(p/.114f)*(1-smooth((p-.61f)/.39f));
        a=mix(1.09f,arcAngle(h.combo,p),amount);
        // Keep the finisher moving in the same direction as it unwinds.
        if(h.combo==3&&p>.6f)a=mix(-pi,1.09f-tau,smooth((p-.6f)/.4f));
    }
    float twist=swing?(h.combo==3?a-.67f:.55f*a-.36f):-.31f;
    float crouch=wind*.127f+dash*.32f+.353f*loss;
    P hips={.054f*run*std::sin(stridePhase),.89f-crouch+.058f*run*std::abs(std::cos(stridePhase)),0};
    Frame body=move(hips)*roll(-v.x*run*.132f)*pitch(.119f+v.z*run*.211f+dash*.61f-hit*.133f+loss*.4f)*yaw(twist);
    r.base=move(lift(h.pos))*yaw(h.facing.angle());
    r.base=r.base.scaled(1.055f);
    r.shade={1.31f+hit*2.7f,1.27f-hit*.65f,1.24f-hit*.61f,1};
    r.rim={.54f,.97f,1,.338f+dash*.85f+(mild?0:hit*.23f)};
    r.rimPower=3.76f;
    contact(h.pos,.89f,.758f);
    r.put(k.waist,move(hips)*yaw(twist*.52f));
    r.put(k.torso,body);
    P neck=body({0,.749f,.055f});
    r.put(k.head,move(neck)*yaw(twist*(h.combo==3&&swing?.63f:.16f))*pitch(-.117f+dash*.31f+.038f*std::sin(t*3)+.38f*loss));
    stride(r,k,hips,v,stridePhase,run,dash,false,loss);
    P right=body({.371f,.564f,0}),left=body({-.371f,.564f,0});
    P grip={.566f,1.038f,.377f};
    P fist={-.536f,1.246f,.47f+run*.253f*std::sin(stridePhase)};
    P blade={.76f,.021f,.629f};
    if(swing){
        float amp=smooth(p/.122f)*(1-smooth((p-.63f)/.37f));
        P dirSword=lift(dir(a));
        float angleY=h.combo==3?.27f*std::sin(a):(.5f-smooth(cutProgress(h.combo,p)))*(h.combo==1?.77f:-.63f);
        grip=mix(grip,dirSword*.895f+Y*(1.15f+.26f*angleY),amp);
        blade=mix(blade,dirSword+Y*(angleY*.38f),amp).unit();
        fist=mix(fist,left+body.vec({-.205f,-.307f,-.437f}),amp);
    }else if(cast){
        fist=mix(fist,{-.147f,1.454f,1.057f},release);
        blade=mix(blade,{.74f,.415f,-.482f},release);
    }
    grip=mix(grip,{.573f,.694f,-.135f},dash);
    fist=mix(fist,{-.476f,.63f,.967f},dash);
    blade=mix(blade,{.248f,-.194f,-.968f},dash);
    grip=mix(grip,{.47f,.39f,.66f},loss);
    fist=mix(fist,{-.39f,.51f,.528f},loss);
    blade=mix(blade,{.9f,-.187f,.38f},loss);
    arm(r,k,right,grip,1,wind,false);
    arm(r,k,left,fist,-1,release,false);
    auto sword=move(grip)*forward(blade)*roll(.376f+.179f*std::cos(t*3)+wind*.99f);
    r.put(k.weapon,sword);
    bladeBase=r.base(sword({0,0,.24f}));
    bladeTip=r.base(sword({0,0,1.924f}));
    silk(r.base,neck+body.vec({0,.012f,-.177f}),t,v,run,dash,twist);
    if(swing)slash(r.base,h.combo,p,1.08f,2.791f);
    fx::flare(bladeTip,.13f,{.076f,1.38f,1.07f,.45f});
    fx::glow(mix(bladeBase,bladeTip,.5f),(bladeTip-bladeBase)*.55f,
             cross(bladeTip-bladeBase,fx::toward).unit()*.22f,{.03f,2.3f,1.27f,.25f});
    if(cast)fx::flare(r.base(fist),.62f*release,{5.3f,2.03f,.17f,.74f});
    r.finish();

    P anchor=lift(h.pos,.036f);
    fx::band(anchor,.552f,.69f,{.078f,.77f,.496f,.36f},{.021f,.58f,.441f,.0f});
    fx::band(anchor,.526f,.56f,{.082f,1.2f,.81f,.82f},{.04f,1.07f,.77f,.73f});
    P f=lift(h.facing),side=lift(h.facing.right());
    fx::tri(anchor+f*.98f,anchor+f*.621f+side*.141f,anchor+f*.621f-side*.141f,{.24f,2.41f,1.81f,1});
    fx::tri(anchor+f*.775f,anchor+f*.61f+side*.107f,anchor+f*.61f-side*.107f,{.004f,.025f,.039f,1});
    light(heroLight,lift(h.pos,2.91f)-Z*.89f,3.51f);
    light(swordLight,mix(bladeBase,bladeTip,.67f)+Y*.25f,1.78f+wind*3.97f+dash*2.77f);
}

void Actors::drawEnemy(Puppet& r,const Foe& e,float t,bool mild){
    Id id=glow[e.id];
    const bool arriving=e.state==State::Arrival;
    float arrival=arriving?smooth((e.progress()-.17f)/.58f):1.f;
    if(arrival<.02f){
        r.finish();
        light(id,lift(e.pos,.48f),e.time>=0?2.45f:0);
        return;
    }
    const bool houndType=e.kind==Kind::Hound,seerType=e.kind==Kind::Seer;
    const bool winding=e.state==State::Windup, recovering=e.state==State::Recover,rushing=e.state==State::Rush;
    float wind=winding?smooth(e.progress()*1.34f):0;
    float slam=recovering?1-smooth(e.time/.46f):0;
    float rush=rushing?std::sin(pi*e.progress()):0;
    float walk=e.state==State::Track?sat(e.vel.len()/2.25f):rushing?1.f:0;
    float phase=t*3.06f+e.id*1.63f;
    float hit=e.hit/.15f;
    float flash=sat(e.flash/.097f)*(mild?.28f:1);
    float scale=e.size*arrival;
    r.base=(move(lift(e.pos))*yaw(e.facing.angle())).scaled(scale);
    r.shade={1.42f+flash*6,1.24f+flash*4.86f,1.14f+flash*4.18f,1};
    Hue glowColor=seerType?0xd063ff:e.boss()?0xff9023:0xff361b;
    auto& l=*stage().lights.GetComponent(id);
    l.color=xyz(linear(glowColor));
    r.rim=color(glowColor,.27f+.54f*wind+flash*.57f+(e.angry?.35f:0));
    r.rimPower=3.84f-3.59f*flash;
    if(flash>.001f)r.rim={1,.74f,.51f,flash*1.34f};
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
    }else{
        const Kit& k=e.boss()?regent:titan;
        bool overhead=e.move==Move::Hammer||e.move==Move::Quake;
        // Start bringing the hammer down during the final 145 ms of the tell.
        // The lowest pose and the shockwave coincide with the damage frame.
        float drop=winding&&overhead?sq(sat(1-(e.duration-e.time)/.145f)):0;
        float up=overhead?wind*(1-drop):wind*.51f;
        float follow=overhead?slam+drop:slam*.31f;
        float charge=e.move==Move::Dash?(rushing?1-smooth(e.progress()*2):wind):0;
        float bodyY=1.156f+.076f*std::abs(std::cos(e.walk))*walk-.211f*follow-.262f*charge;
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
        if(e.boss()){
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
void Actors::draw(const Battle& world,float t,bool mild){
    drawHero(world.hero,t,mild,world.result==Result::Defeat?smooth(world.ending*2):0);
    // Keep the hero's silhouette readable under tall enemies, especially Avar's wings.
    bool overlap=false;
    for(const auto& e:world.foes) if(e.targetable()){
        V d=world.hero.pos-e.pos;
        if(d.z>0 && d.z<(e.boss()?4.6f:e.kind==Kind::Hound?1.26f:2.55f)
           && std::abs(d.x)<(e.boss()?2.8f:1.04f))overlap=true;
    }
    for(auto id:avatar.parts){
        auto& o=*stage().objects.GetComponent(id);
        o.SetForeground(overlap);
        if(overlap){
            o.rimHighlightColor={.096f,1,.91f,.8f};
            o.rimHighlightFalloff=2.8f;
        }
    }
    for(int i=0;i<maxEnemies;i++){
        auto& e=world.foes[i];
        if(e.alive())drawEnemy(monsters[i],e,t,mild);
        else{monsters[i].finish();stage().lights.GetComponent(glow[i])->intensity=0;}
    }
}
}
