#include "ensemble.hpp"

namespace vow::cast {
namespace {
XMFLOAT4 spherical(const XMFLOAT4& a,const XMFLOAT4& b,float t){
    XMFLOAT4 q;
    XMStoreFloat4(&q,XMQuaternionNormalize(XMQuaternionSlerp(XMLoadFloat4(&a),XMLoadFloat4(&b),t)));
    return q;
}
Frame turn(XMFLOAT4 q){
    XMFLOAT4X4 f;
    XMStoreFloat4x4(&f,XMMatrixRotationQuaternion(XMLoadFloat4(&q)));
    return {{},{f._11,f._12,f._13},{f._21,f._22,f._23},{f._31,f._32,f._33}};
}
XMFLOAT4 rotation(const Frame& f){
    XMFLOAT4 q;
    XMStoreFloat4(&q,XMQuaternionRotationMatrix(XMMatrixSet(
        f.x.x,f.x.y,f.x.z,0, f.y.x,f.y.y,f.y.z,0, f.z.x,f.z.y,f.z.z,0, 0,0,0,1)));
    return q;
}
Frame arc(P from,P to){
    P a=from.unit(),b=to.unit(),c=cross(a,b);
    float w=1+dot(a,b);
    if(w<.000001f){c=cross(a,std::abs(a.x)<.8f?X:Z).unit();w=0;}
    XMFLOAT4 q;
    XMStoreFloat4(&q,XMQuaternionNormalize(XMVectorSet(c.x,c.y,c.z,w)));
    return turn(q);
}
float beat(float x,float a,float b,float c){
    return smooth((x-a)/(b-a))*smooth((c-x)/(c-b));
}
float phaseOf(const Foe& e){
    if(e.bound)return 0;
    const float u=e.progress();
    switch(e.state){
        case State::Windup:return u*.5f;
        case State::Rush:return .5f+.25f*u;
        case State::Recover:return travelling(e.move)?.75f+.25f*u:.5f+.5f*u;
        default:return 0;
    }
}

void evaluate(const Rig& rig,const StatePose& src,Pose& pose,V gaze){
    auto& world=pose.world;
    for(size_t i=0;i<rig.bones.size();++i){
        int j=rig.bones[i].parent;
        Frame f=turn(src[i].rotation);
        if(gaze.len2()>.00001f){
            // A visitor acknowledges the player without pivoting the feet.
            const auto& joint=rig.bones[i].name;
            const float weight=joint=="Chest"?.22f:joint=="Neck"?.36f:joint=="Head"?.42f:0;
            if(weight>0)f=yaw(gaze.x*weight)*pitch(gaze.z*weight)*f;
        }
        f.o=src[i].delta+rig.bones[i].bind-(j<0?P{}:rig.bones[j].bind);
        world[i]=j<0?f:world[j]*f;
    }
}
// Solve the limbs after the spine, attacks and directional impacts. The anchors
// are the same fixed-step world contacts used by the pursuit simulation.
float surface(const Frame& joint,const std::vector<P>& samples,float limit){
    const P y{joint.x.y,joint.y.y,joint.z.y};
    for(auto point:samples)limit=std::min(limit,joint.o.y+dot(y,point));
    return limit;
}
struct Contact {
    Frame boot;
    P target,upper,lower;
    float heightCorrection;
};
Contact goal(const Rig& rig,const Pose& pose,const Foe& e,int k,float authored){
    const auto& chain=rig.legs[k];
    const bool animal=chain.hock>=0,fore=animal&&k<2;
    const float s=k%2?1.f:-1.f;
    auto bind=[&](int j){return rig.bones[j].bind;};
    auto& w=pose.world;
    float phase=pose.attack;
    float air=sat(e.reaction.lift/.19f);
    Frame foot=e.feet.local(k,e.size,animal);
    // Offset by the difference between the artist's pivot and the standard
    // contact rig, preserving the original sole height and toe separation.
    const V rest=pursuit::Contacts::socket(k,animal);
    foot.o.y+=bind(chain.foot).y-(animal?.106f:.084f);
    if(e.state==State::Arrival){
        // Airborne entrances are authored in the rig's root, then the
        // standing contact solve takes over as the feet reach the floor.
        foot.o+=w[0].o;
        if(animal){
            const float u=1-smooth((e.progress()-.263f)/.217f);
            foot.o+=P{0,fore?.133f:.094f,fore?.146f:-.151f}*u;
            foot=foot*pitch((fore?-.111f:.066f)*u);
        }
    }
    const bool heavy=e.kind==Kind::Warden;
    V pivot=bind(chain.foot).flat();
    if(animal)pivot.x+=s*(fore?.034f:.004f);
    else pivot+=V{s*(heavy?.09f:.026f),s*(heavy?.139f:.079f)};
    const float heading=foot.z.flat().angle()-s*(animal?.054f:.15f);
    foot.o+=lift((pivot-rest).rot(heading));
    if(animal){
        float reach=beat(phase,fore?.438f:.485f,fore?.563f:.619f,fore?.725f:.798f);
        float tuck=beat(phase,fore?.592f:.619f,.689f,.81f);
        foot.o.z+=(fore?.338f:-.368f)*reach+(fore?-.067f:.215f)*tuck;
        foot.o.y+=.21f*reach+.111f*tuck+.12f*air;
        foot=foot*pitch((fore?-.46f:.72f)*reach-.31f*tuck+.34f*air);
    }else if(authored>0){
        // Use the step and the heel pivot from the strike, preserving
        // live locomotion contacts across the windup and the recovery.
        const auto& boot=w[chain.foot];
        foot=move(mix(foot.o,boot.o,authored))*
             turn(spherical(rotation(foot),rotation(boot),authored));
    }else if(e.move==Move::Dash){
        // Spring from one leg, pass the other in the air, then catch
        // the weight. Keep the pushing foot still during the crouch.
        const float reach=beat(phase,.428f,.524f,.637f);
        const float drive=beat(phase,.489f,.558f,.655f);
        const float flight=beat(phase,.498f,.614f,.744f);
        const float land=beat(phase,.588f,.682f,.803f);
        foot.o.z+=s>0?.287f*reach-.281f*land:-.246f*drive+.267f*land;
        foot.o.y+=.13f*flight+(s>0?.147f*reach+.085f*land:.111f*land);
        foot=foot*pitch(s>0?.27f*(land-reach):.24f*(drive-land));
    }
    // A flat boot can sink too, especially while blending into a step.
    if(foot.o.y<bind(chain.foot).y||std::abs(foot.z.y)+std::abs(foot.x.y)>.00001f)
        foot.o.y-=surface(foot,chain.sole,0);
    auto& hip=w[chain.upper];
    P target=foot.o;
    if(animal){
        const P ankle=bind(chain.hock)-bind(chain.foot);
        const float flex=e.feet.feet[k].lift*(fore?2.45f:-1.39f);
        target+=(yaw(s*.061f)*pitch(flex+air*.45f)).vec(ankle);
    }
    const P a=bind(chain.lower)-bind(chain.upper);
    const P b=bind(animal?chain.hock:chain.foot)-bind(chain.lower);
    // Find the highest pelvis supportable by this planted foot. Keep a
    // small amount of bend even as the stride approaches full extension.
    const P delta=hip.o-target;
    const float vertical=std::sqrt(std::max(0.f,sq(a.len()+b.len()-.004f)-delta.flat().len2()));
    return {foot,target,a,b,delta.y-vertical};
}
void plant(const Rig& rig,Pose& pose,const Contact& c,int k,float authored){
    const auto& chain=rig.legs[k];
    const bool animal=chain.hock>=0,fore=animal&&k<2;
    const float s=k%2?1.f:-1.f;
    auto& w=pose.world;
    auto& hip=w[chain.upper];
    const auto& foot=c.boot;
    const P target=c.target,a=c.upper,b=c.lower;
    const P line=target-hip.o;
    const float h=a.len(),l=b.len();
    float d=std::clamp(line.len(),std::abs(h-l)+.001f,h+l-.0015f);
    P axis=line.unit();
    hip.o=target-axis*d;
    float along=(h*h-l*l+d*d)/(2*d);
    P pole={s*(animal?.131f:.319f),0,fore?-1.f:1.f};
    if(authored>0&&k==0){
        // X is reflected at import. Boot zero is the trailing right-hand
        // side in the solved frame (Foot1 in the Blender hierarchy).
        const float heel=std::asin(std::clamp(-foot.z.y,-1.f,1.f));
        pole.x=mix(pole.x,s*(.33f-.56f*sat((heel-.136f)/1.03f)),authored);
    }
    P knee=hip.o+axis*along+(pole-axis*dot(pole,axis)).unit()*std::sqrt(std::max(0.f,h*h-along*along));
    hip=move(hip.o)*arc(a,knee-hip.o);
    w[chain.lower]=move(knee)*arc(b,target-knee);
    if(rig.type==int(Kind::Titan)){
        // Match the poleyn's half-angle hinge to the planted knee instead
        // of retaining the direction it had before the two-bone solve.
        auto angle=spherical(rotation(hip),rotation(w[chain.lower]),.522f);
        w[rig.index(k?"Patella0":"Patella1")]=move(knee)*turn(angle);
    }
    if(animal)w[chain.hock]=move(target)*arc(rig.bones[chain.foot].bind-rig.bones[chain.hock].bind,foot.o-target);
    w[chain.foot]=foot;
}
}

void Take::blend(StatePose& pose,float phase,float weight)const{
    if(weight<=.0001f)return;
    const float u=sat(phase)*(frames-1);
    const unsigned i=std::min(unsigned(u),frames-2);
    auto a=data.data()+i*stride,b=a+stride;
    for(unsigned k=0;k<stride;k++){
        auto q=spherical(a[k].rotation,b[k].rotation,u-i);
        auto p=mix(a[k].delta,b[k].delta,u-i);
        if(weight>=.9999f)pose[k]={p,q};
        else {
            auto& out=pose[k];
            out={mix(out.delta,p,weight),spherical(out.rotation,q,weight)};
        }
    }
}

int Rig::index(std::string_view name)const{
    for(size_t j=0;j<bones.size();++j)if(bones[j].name==name)return int(j);
    return -1;
}
const Take* Rig::clip(std::string_view name)const{
    for(auto& c:clips)if(c.name==name)return &c;
    return nullptr;
}
Frame Rig::socket(const Pose& pose,std::string_view name)const{
    for(auto& loc:sockets)if(loc.name==name)return pose.world[loc.parent].at(loc.offset);
    int j=index(name);
    return pose.world[j<0?0:j];
}

Marks Rig::marks(const Pose& pose,const Frame& base)const{
    const P face=socket(pose,"Focus").o;
    // Keep the bar centred over the body instead of tracking a bobbing
    // muzzle in X. Leave a little more room for the hound's raised back.
    const float top=std::max(face.y+crownOffset,height*.86f);
    P crown=base(Y*(top+.133f));
    P chest=base(socket(pose,"Breast").o);
    P hands=base(mix(socket(pose,"Hand0").o,socket(pose,"Hand1").o,.5f));
    return {crown,chest,hands,true};
}

// Read the actual animation channels, including the end keys. A book
// preview deliberately eases into and out of idle near the clip edges.
void Rig::keyed(Pose& result,const Take& take,float phase)const{
    StatePose pose{};
    take.blend(pose,phase,1);
    evaluate(*this,pose,result,{});
}

void Rig::preview(Pose& result,const Take* take,float t,float phase,V gaze)const{
    StatePose pose{};
    auto* idle=clip("Idle");
    idle->blend(pose,frac(t/idle->seconds),1);
    result.attack=take&&take->name!="Move"&&take->name!="Guard"?phase:0;
    if(take){
        // Keep the visitor breathing while the player studies the choices.
        // Leave the authored one-shot intact in the bestiary.
        float strength=smooth(phase*9)*smooth((1-phase)*9);
        if(type>=Nema&&gaze.len2()>.00001f){
            const auto ambient=pose;
            const float wait=smooth((phase-.379f)/.117f)*smooth((.624f-phase)/.119f);
            take->blend(pose,phase,strength*(1-.087f*wait));
            // The held offering can last several minutes. Blink independently
            // of the arm motion, retaining the keyed blinks on either side.
            for(size_t i=0;i<bones.size();i++){
                const auto& id=bones[i].name;
                if(id=="Blink"||id=="BlinkOut"||id=="BlinkIn"||id=="Veil")
                    pose[i].delta=mix(pose[i].delta,ambient[i].delta,wait);
            }
        }else take->blend(pose,phase,strength);
    }
    evaluate(*this,pose,result,gaze);
}

void Motion::blend(StatePose& next,const Foe& actor,size_t joints){
    if(!valid||previous.kind!=actor.kind||actor.animClock<previous.animClock){
        span=0;
    }else if(previous.bound!=actor.bound||
             (previous.state!=State::Flinch&&actor.state==State::Flinch)){
        source=last;
        fromAuthored=authored;
        start=previous.animClock;
        span=actor.bound?.217f:previous.bound?.196f:.129f;
    }
    authored=0;
    if(actor.kind==Kind::Titan&&actor.move==Move::Hammer){
        float phase=phaseOf(actor);
        authored=smooth(phase/.128f)*smooth((1-phase)/.146f);
    }
    if(span>0){
        const float u=smooth((actor.animClock-start)/span);
        authored=mix(fromAuthored,authored,u);
        if(u>=1)span=0;
        else for(size_t j=0;j<joints;j++){
            next[j].rotation=spherical(source[j].rotation,next[j].rotation,u);
            next[j].delta=mix(source[j].delta,next[j].delta,u);
        }
    }
    std::copy_n(next.begin(),joints,last.begin());
    previous=actor;
    valid=true;
}

void Rig::sample(Pose& result,const Foe& e,Motion& motion,float death)const{
    StatePose pose{};
    auto& world=result.world;
    const auto& contacts=e.feet;
    const float t=e.animClock+e.id*.6313f;
    const float phase=phaseOf(e);
    const float active=smooth(phase/.128f)*smooth((1-phase)/.146f);
    result.attack=phase;
    auto idle=clip("Idle");
    idle->blend(pose,frac(t/idle->seconds),1);
    // Mirroring glTF X also swaps diagonal support pairs. In a biped
    // take, peak lift is on the half step. On four legs it's a quarter later.
    const float cycle=frac((contacts.pair+contacts.u)*.5f+(type==int(Kind::Hound)?.5f:.75f));
    float gait=contacts.weight*(1-active);
    if(auto stride=clip("Move"))stride->blend(pose,cycle,gait);
    if(phase>0)if(auto attack=clip(moves[int(e.move)]))attack->blend(pose,phase,active);
    if(e.state==State::Arrival)if(auto entry=clip("Arrive"))
        entry->blend(pose,e.progress(),smooth((1-e.progress())/.303f));
    if(e.bound)if(auto guard=clip("Guard"))guard->blend(pose,frac(t/guard->seconds),1);
    if(death<0){
        motion.blend(pose,e,bones.size());
    }else{
        if(motion.valid&&motion.previous.kind==e.kind)pose=motion.last;
        if(auto fall=clip("Fall"))fall->blend(pose,sat(death/breakTime),smooth(death/.108f));
        result.attack=phase*(1-smooth(death/.108f));
    }
    std::array<Frame,maxJoints> local;
    for(size_t i=0;i<bones.size();++i){
        local[i]=turn(pose[i].rotation);
        local[i].o=pose[i].delta;
    }
    auto add=[&](const char* name,Frame turn){
        int j=index(name);
        if(j>=0)local[j]=turn*local[j];
    };
    V travel=contacts.started?contacts.velocity:e.vel;
    float pace=sat(travel.len()/3.9f)*(1-active);
    V direction=travel.rot(-e.heading().angle())*.25f;
    const auto& impulse=e.reaction;
    const Frame reaction=impulse.body(e.heading()),lag=impulse.follow(e.heading());
    float land=impulse.compression;
    const float lead=e.pivot.look*(1-smooth(phase*2.7f)+smooth((phase-.805f)/.195f));
    if(std::abs(lead)>.00001f){
        add("Spine",yaw(lead*.13f));
        add("Chest",yaw(lead*.21f));
        add("Neck",yaw(lead*.37f));
        add("Head",yaw(lead*.29f));
        if(type==int(Kind::Ward))add("Eye",yaw(lead));
        if(type==int(Kind::Hound))add("Tail0",yaw(-lead*.46f));
    }
    if(type==int(Kind::Hound)){
        float sway=contacts.sway();
        add("Pelvis",move({.064f*sway,.052f*contacts.rise()-.71f*land-.016f*gait,0})*
                     pitch(.083f*contacts.rise())*yaw(.59f*sway)*roll(-.41f*sway));
        // Spread recoil between the two ribcage pivots. A full rotation
        // at the waist alone would wrench the shoulders off planted paws.
        add("Spine",impulse.bank(impulse.bend*.31f,e.heading())*
                    yaw(-.69f*sway)*pitch(.203f*contacts.rise()));
        add("Chest",impulse.bank(impulse.bend*.69f,e.heading())*
                    roll(.77f*sway)*pitch(.068f*gait-.34f*contacts.rise()));
        add("Neck",lag*yaw(.134f*direction.x*pace));
        add("Head",lag*pitch(-.084f*gait));
        add("Tail0",lag*yaw(-.365f*direction.x*pace));
    }else if(type<Nema){
        add("Pelvis",move({contacts.sway()*.243f,.071f*contacts.rise()-.85f*land,0}));
        add("Spine",reaction*roll(-.093f*direction.x*pace)*pitch(.091f*direction.z*pace));
        if(type==int(Kind::Ward)){
            // Only the floating seal follows the target. Cancel the root
            // heading on the pedestal and its six articulated spurs.
            add("Stone",yaw(pi-e.heading().angle()));
            add("Eye",reaction);
        }
        add("Neck",lag);add("Head",lag);
    }
    // The lead joint turns into pursuit first. Let mass arrive afterwards,
    // keeping the keyed hands in charge through contact. A rush can end in
    // a single tick, but its secondary motion should run into the recovery.
    if(type!=int(Kind::Ward)&&type<Nema&&e.inertia.started){
        const float live=death<0?1.f:1-smooth(death/.164f);
        const float free=live*(1-.89f*active)*(e.bound?.34f:1.f);
        const auto& inertia=e.inertia;
        const V tilt=inertia.load(e.heading())*free;
        const float twist=(inertia.turn-inertia.trail)*free;
        const float follow=live*(1-.47f*active);
        const V drift=inertia.drift.rot(-e.heading().angle())*follow;
        const float wake=(inertia.turn*.58f+inertia.trail*.42f)*follow;
        const float settle=inertia.load(e.heading()).z*follow;
        const float bank=-.128f*tilt.x-.053f*inertia.turn*free;
        const float pitchIn=.147f*tilt.z;
        add("Chest",roll(bank)*pitch(pitchIn)*yaw(-.126f*twist));
        add("Neck",roll(-.57f*bank)*pitch(-.51f*pitchIn)*yaw(.072f*twist));
        add("Head",roll(-.24f*bank)*pitch(-.29f*pitchIn));
        if(type==int(Kind::Hound)){
            add("Tail1",yaw(-.28f*wake-.13f*drift.x)*pitch(.117f*settle));
            add("Tail2",yaw(-.24f*inertia.trail*follow)*pitch(.088f*settle));
            add("Ribbon",roll(-.26f*wake)*pitch(-.23f*settle));
        }else if(type==int(Kind::Warden)){
            add("Ring",roll(.14f*twist)*pitch(-.27f*settle));
            add("Links",roll(.116f*wake)*pitch(-.116f*settle));
            add("Pennant",yaw(-.26f*wake)*pitch(.14f*settle));
        }else if(type==int(Kind::Titan)){
            add("Plume",roll(.17f*wake)*pitch(-.187f*settle));
            add("Stream",yaw(-.212f*inertia.trail*follow)*pitch(.14f*settle));
        }else if(type==int(Kind::Harpy)||type==int(Kind::Regent)){
            // Outside wing opens slightly into a bank. Let distal feathers
            // lag the shoulder, so the two wings don't pivot as one slab.
            const float fan=type==int(Kind::Harpy)?1.f:.61f;
            for(int i=0;i<2;++i){
                const float side=i?1.f:-1.f;
                add(i?"Carpal1":"Carpal0",roll((.12f*wake+side*.096f*settle)*fan));
                add(i?"Pinion1":"Pinion0",yaw((-.156f*inertia.trail*follow+side*.053f*drift.z)*fan));
            }
            if(type==int(Kind::Harpy))add("Rudder",yaw(-.283f*wake)*roll(.16f*drift.x));
        }else if(type==int(Kind::Oracle)){
            add("Surf",yaw(-.132f*wake)*pitch(.134f*settle));
            add("Wake",roll(-.198f*drift.x)*yaw(-.226f*inertia.trail*follow));
            add("Banner",roll(-.126f*drift.x)*pitch(.119f*settle));
        }else if(type==int(Kind::Reaper)){
            add("Drift0",yaw(-.162f*wake)*pitch(.17f*settle));
            add("Drift1",yaw(-.162f*wake)*pitch(.17f*settle));
        }else if(type==int(Kind::Seer)){
            add("Veil",roll(.129f*wake)*pitch(-.111f*settle));
        }
    }
    for(size_t i=0;i<bones.size();++i){
        int j=bones[i].parent;
        Frame f=local[i];
        f.o+=bones[i].bind-(j<0?P{}:bones[j].bind);
        world[i]=j<0?f:world[j]*f;
    }
    // Airborne and hovering actors keep the leg arcs authored in their clips.
    if(type==int(Kind::Hound)||type==int(Kind::Warden)||type==int(Kind::Titan)||type==int(Kind::Regent)){
        const float authored=motion.authored*(death<0?1.f:1-smooth(death/.108f));
        Contact feet[4];
        float offset=0;
        for(int k=0;k<legCount;k++){
            feet[k]=goal(*this,result,e,k,authored);
            offset=std::max(offset,feet[k].heightCorrection);
        }
        // Move the entire supporting chain together. Independent hip offsets
        // would pull at the weighted seams under the collar or the waist.
        offset=std::min(offset,type==int(Kind::Hound)?.149f:.177f);
        // A hit can tilt the torso while the kiln is planted. Refit the hips
        // and legs against the lowest point of its rim before solving knees.
        if(propJoint>=0&&world[propJoint].o.y-offset<propRadius)
            offset=surface(world[propJoint],propSurface,offset);
        if(offset!=0)for(size_t j=1;j<bones.size();++j)world[j].o.y-=offset;
        for(int k=0;k<legCount;k++)plant(*this,result,feet[k],k,authored);
    }
}

void Company::Actor::enable(bool value){
    if(visible==value)return;
    show(object,value);
    // Wicked's skinning pass iterates the scene meshes even for hidden
    // objects. Keep the allocation alive, but detach its output views while
    // an actor waits in the pool. Reuse is allocation-free.
    auto& m=*stage().meshes.GetComponent(mesh);
    std::swap(dormant,m.streamoutBuffer);
    std::swap(pos,m.so_pos);
    std::swap(previous,m.so_pre);
    std::swap(normal,m.so_nor);
    std::swap(tangent,m.so_tan);
    visible=value;
}

Company::Actor& Company::add(int type,Id firstMesh){
    auto& sc=stage();
    auto& role=roles[type];
    const auto& rig=role.rig;
    Actor actor;
    actor.mesh=firstMesh?firstMesh:sc.Entity_CreateMesh(names[type]);
    actor.object=instance(actor.mesh,{},true,names[type]);
    sc.layers.GetComponent(actor.object)->layerMask=2;
    sc.objects.GetComponent(actor.object)->SetDynamic(true);
    for(auto& joint:rig.bones)actor.joints.push_back(sc.Entity_CreateTransform(joint.name));
    auto& arm=sc.armatures.Create(actor.object);
    for(size_t i=0;i<rig.bones.size();++i){
        P p=rig.bones[i].bind;
        arm.boneCollection.push_back(actor.joints[i]);
        XMFLOAT4X4 ibm;
        XMStoreFloat4x4(&ibm,XMMatrixTranslation(-p.x,-p.y,-p.z));
        arm.inverseBindMatrices.push_back(ibm);
        place(actor.joints[i],move(p));
    }
    auto& mesh=*sc.meshes.GetComponent(actor.mesh);
    if(firstMesh){
        mesh.armatureID=actor.object;
        mesh.CreateRenderData();
    }else{
        mesh=*sc.meshes.GetComponent(role.pool.front().mesh);
        mesh.armatureID=actor.object;
        mesh.CreateStreamoutRenderData();
    }
    actor.enable(false);
    role.pool.push_back(std::move(actor));
    return role.pool.back();
}
Company::Actor& Company::acquire(int type,int owner){
    auto& pool=roles[type].pool;
    for(auto& skin:pool)if(!skin.used&&skin.owner==owner)return skin;
    for(auto& skin:pool)if(!skin.used&&!skin.visible)return skin;
    for(auto& skin:pool)if(!skin.used)return skin;
    return add(type);
}
void Company::draw(int type,int owner,const Pose& pose,const Frame& base,
                   XMFLOAT4 shade,XMFLOAT4 rim,float power){
    auto& skin=acquire(type,owner);
    skin.owner=owner;skin.used=true;
    skin.enable(true);
    auto& obj=*stage().objects.GetComponent(skin.object);
    obj.color=shade;
    obj.rimHighlightColor=rim;
    obj.rimHighlightFalloff=power;
    place(skin.object,base);
    for(size_t i=0;i<skin.joints.size();++i)place(skin.joints[i],base*pose.world[i]);
}
void Company::finish(){
    for(auto& role:roles)for(auto& skin:role.pool){
        if(!skin.used)skin.enable(false);
        skin.used=false;
    }
}
bool Company::visible()const{
    for(auto& role:roles)for(auto& skin:role.pool)
        if(stage().objects.GetComponent(skin.object)->IsRenderable())return true;
    return false;
}
}

namespace vow::cast {
void Company::reset(){
    for(auto& m:motions)m.valid=false;
    for(auto& w:wakes)w.count=0;
    for(auto& r:remnants)r.age=r.span;
}

void Company::vanish(const Signal& cue,const Chamber& room){
    // Guardians already have a longer, authored end to their encounter.
    if(isGuardian(cue.kind)||unsigned(cue.value)>=maxEnemies)return;
    auto& motion=motions[cue.value];
    const auto& actor=motion.previous;
    if(!motion.valid||actor.kind!=cue.kind||!available(int(cue.kind)))return;
    auto& shade=remnants[cue.value];
    shade.age=0;
    shade.span=actor.kind==Kind::Titan?.348f:actor.kind==Kind::Ward?.248f:.291f;
    shade.motion=motion;
    shade.origin=cue.pos;
    const float drift=actor.kind==Kind::Ward?0:actor.kind==Kind::Titan?.142f:.379f;
    shade.offset=room.resolve(cue.pos+cue.dir.unit()*drift,actor.radius)-cue.pos;
    motion.valid=false;
}

void Company::advance(float dt){
    for(auto& shade:remnants)if(shade.age<shade.span){
        shade.age+=dt;
        shade.motion.previous.reaction.advance(dt);
    }
}

void Company::drawFalls(bool mild){
    for(auto& shade:remnants){
        if(shade.age>=shade.span)continue;
        float phase=shade.age/shade.span;
        const float alpha=1-smooth((phase-.186f)/.771f);
        if(alpha<.012f)continue;
        const auto& actor=shade.motion.previous;
        int role=int(actor.kind);
        Pose pose;
        roles[role].rig.sample(pose,actor,shade.motion,phase*breakTime);
        const float drift=fall(phase);
        P origin=lift(shade.origin+shade.offset*drift,
                      (actor.kind==Kind::Ward?0:actor.reaction.lift-.115f*phase*phase)*actor.size);
        Frame base=(move(origin)*yaw(actor.heading().angle())).scaled(actor.size);
        const auto hue=actor.kind==Kind::Seer||actor.kind==Kind::Ward?0xce69ff:
                       actor.kind==Kind::Harpy||actor.kind==Kind::Reaper?0xff405d:0xff8134;
        const auto tint=color(hue,mild?.315f:.644f,1.63f);
        const float light=(mild?.23f:1)*sq(1-phase);
        draw(role,-10-actor.id,pose,base,{.73f+light*4,.51f+light*3,.56f+light*1.9f,alpha},
             tint,1.92f-1.6f*drift);
    }
}
}
