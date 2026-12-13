#include "hero.hpp"
#include <algorithm>
#include <memory>

namespace vow {
namespace {
// Wicked's glTF importer changes handedness. Its model faces -Z, combat faces +Z.
constexpr Frame facing={{},{-1,0,0},Y,{0,0,-1}};
constexpr float scale=1.285f;
P point(XMFLOAT3 v){return {v.x,v.y,v.z};}
Frame rotation(XMFLOAT4 q){
    XMFLOAT4X4 m;
    XMStoreFloat4x4(&m,XMMatrixRotationQuaternion(XMLoadFloat4(&q)));
    return {{},{m._11,m._12,m._13},{m._21,m._22,m._23},{m._31,m._32,m._33}};
}
Frame axes(Frame m){m.o={};return m;}
Frame inverseAxes(const Frame& f){
    return {{},{f.x.x,f.y.x,f.z.x},{f.x.y,f.y.y,f.z.y},{f.x.z,f.y.z,f.z.z}};
}
Frame aimed(Frame reference,P direction){
    // Swing the limb's long axis into place and retain its bind-pose roll.
    P axis=cross(reference.y,direction);
    XMFLOAT4 q;
    XMStoreFloat4(&q,XMQuaternionNormalize(XMVectorSet(axis.x,axis.y,axis.z,1+dot(reference.y,direction))));
    return rotation(q)*reference;
}
Frame weighted(Frame f,float amount){
    if(amount>.9999f)return f;
    XMMATRIX m(f.x.x,f.x.y,f.x.z,0, f.y.x,f.y.y,f.y.z,0, f.z.x,f.z.y,f.z.z,0, 0,0,0,1);
    XMFLOAT4 q;
    XMStoreFloat4(&q,XMQuaternionSlerp(XMQuaternionIdentity(),XMQuaternionNormalize(XMQuaternionRotationMatrix(m)),amount));
    return rotation(q);
}
XMFLOAT4 slerp(XMFLOAT4 a,XMFLOAT4 b,float t){
    XMFLOAT4 out;
    XMStoreFloat4(&out,XMQuaternionNormalize(XMQuaternionSlerp(XMLoadFloat4(&a),XMLoadFloat4(&b),sat(t))));
    return out;
}
float heading(P x){
    // Local right projected onto the ground, rotated into the forward axis.
    return std::atan2(-x.z,x.x);
}
}

bool HeroRig::load(){
    using namespace wi::scene;
    auto asset=std::make_unique<Scene>();
    wi::Archive archive("../assets/characters/hero/AshenVow.wiscene",true,false);
    if(!archive.IsOpen())return false;
    auto& sc=*asset;
    sc.Serialize(archive);
    if(sc.armatures.GetCount()!=1||sc.objects.GetCount()!=1||sc.materials.GetCount()!=1||
        sc.meshes.GetCount()!=1||sc.armatures[0].boneCollection.size()!=count)return false;
    const Id rig=sc.Entity_FindByName("Ashen Vow");
    if(!rig||sc.meshes[0].vertex_tangents.empty())return false;
    for(int i=0;i<3;i++)if(!sc.materials[0].textures[i].GetGPUResource())return false;
    auto index=[&](Id id){
        auto it=std::find(bones.begin(),bones.end(),id);
        return it==bones.end()?-1:int(it-bones.begin());
    };
    std::copy_n(sc.armatures[0].boneCollection.begin(),count,bones.begin());
    auto find=[&](std::string name){return index(sc.Entity_FindByName("mixamorig:"+name));};
    hip=find("Hips");spine=find("Spine");chest=find("Spine2");neck=find("Neck");head=find("Head");
    if(hip!=0||spine<0||chest<0||neck<0||head<0)return false;
    for(int i=0;i<2;++i){
        std::string side=i?"Left":"Right";
        thigh[i]=find(side+"UpLeg");
        shin[i]=find(side+"Leg");
        ankle[i]=find(side+"Foot");
        toe[i]=find(side+"ToeBase");
        arm[i]={find(side+"Arm"),find(side+"ForeArm"),find(side+"Hand")};
        if(thigh[i]<0||shin[i]<0||ankle[i]<0||toe[i]<0||
           arm[i].upper<0||arm[i].lower<0||arm[i].wrist<0)return false;
    }
    for(int i=0;i<count;++i){
        const auto* t=sc.transforms.GetComponent(bones[i]);
        const auto* h=sc.hierarchy.GetComponent(bones[i]);
        if(!t||!h)return false;
        parents[i]=index(h->parentID);
        if(parents[i]>=i||(i!=hip&&parents[i]<0))return false;
        bind[i]={point(t->translation_local),t->rotation_local};
    }
    forwardPose(bind);
    rest=world;
    // Store just the tread of the two boots in joint space. The sculpted boots
    // are asymmetric and some vertices straddle both the foot and toe joints.
    // Reusing the mesh weights works at any foot angle, including a pivot.
    const auto& mesh=sc.meshes[0];
    if(mesh.vertex_boneindices.size()!=mesh.vertex_positions.size()||
       mesh.vertex_boneweights.size()!=mesh.vertex_positions.size())return false;
    for(size_t i=0;i<mesh.vertex_positions.size();++i){
        P p=facing.vec(point(mesh.vertex_positions[i]));
        if(p.y>.027f)continue;
        const auto& b=mesh.vertex_boneindices[i];
        const auto& w=mesh.vertex_boneweights[i];
        SoleVertex v{{},{w.x,w.y,w.z,w.w},{b.x,b.y,b.z,b.w}};
        for(int j=0;j<4;++j){
            if(v.bone[j]>=count)return false;
            const auto& f=rest[v.bone[j]];
            v.local[j]=inverseAxes(f).vec(p-f.o);
        }
        soles[p.x<0].push_back(v);
    }
    if(soles[0].empty()||soles[1].empty())return false;
    // The animation tracks in this asset are sampled on a common 30 Hz grid.
    // Pre-bind them once. Runtime interpolation costs no heap or ECS searches.
    auto read=[&](const char* name,Clip& clip){
        auto* a=sc.animations.GetComponent(sc.Entity_FindByName(name));
        if(!a||a->end<=0)return false;
        clip.keys.assign(size_t(std::lround(30*a->end))+1,bind);
        for(auto& c:a->channels){
            using Path=AnimationComponent::AnimationChannel::Path;
            if(c.path==Path::SCALE)continue; // unit scale on the exported rig
            int j=index(c.target);
            if(j<0||size_t(c.samplerIndex)>=a->samplers.size())return false;
            auto& s=a->samplers[c.samplerIndex];
            auto* data=sc.animation_datas.GetComponent(s.data);
            size_t stride=c.path==Path::ROTATION?4:3;
            if(!data||s.mode!=AnimationComponent::AnimationSampler::LINEAR||
                data->keyframe_times.size()!=clip.keys.size()||data->keyframe_data.size()!=stride*clip.keys.size())return false;
            for(size_t n=0;n<clip.keys.size();++n){
                if(std::abs(data->keyframe_times[n]-n/30.f)>.0005f)return false;
                const float* p=data->keyframe_data.data()+stride*n;
                auto& key=clip.keys[n][j];
                if(c.path==Path::ROTATION)key.rotation={p[0],p[1],p[2],p[3]};
                else if(c.path==Path::TRANSLATION)key.position={p[0],p[1],p[2]};
            }
        }
        a->Stop();
        return true;
    };
    if(!read("Idle",idle)||!read("Walk (Alt)",walk)||!read("Run",run)||!read("Attack",attack))return false;
    // The source attack closes both hands completely. Fit the Rose pose once,
    // in the local axes of the finger tracks, against the weighted glove mesh.
    // The two hands are asymmetric. Each triple is a rotation vector in degrees.
    struct Curl {const char* digit;P right[3],left[3];};
    constexpr Curl curls[]={
        {"Thumb", {{6,-1,3},{-3,1,8},{-2,0,-6}},     {{-1,13,-8},{7,11,-10},{5,0,10}}},
        {"Index", {{-17,7,28},{24,8,-14},{19,4,-13}}, {{-4,2,-30},{-3,-16,-1},{19,-15,1}}},
        {"Middle",{{-7,-6,24},{21,-5,1},{9,0,-1}},    {{-2,9,-26},{5,2,1},{5,-3,4}}},
        {"Ring",  {{-2,-4,25},{30,8,2},{19,4,2}},     {{-10,-18,-19},{23,-9,2},{27,-9,0}}},
        {"Pinky", {{3,-15,28},{30,22,23},{13,6,-2}},  {{-13,2,-30},{30,-18,-14},{12,-5,2}}}
    };
    for(int i=0;i<count;++i)talonCurl[i]=attack.keys.front()[i].rotation;
    for(int k=0;k<2;k++){
        const std::string prefix=k?"LeftHand":"RightHand";
        for(const auto& digit:curls)for(int j=0;j<3;j++){
            const int id=find(prefix+digit.digit+std::to_string(j+1));
            if(id<0)return false;
            const auto v=(k?digit.left:digit.right)[j];
            const auto delta=XMQuaternionRotationAxis(XMVectorSet(v.x,v.y,v.z,0),v.len()*pi/180.f);
            const auto q=XMQuaternionMultiply(delta,XMLoadFloat4(&talonCurl[id]));
            XMStoreFloat4(&talonCurl[id],XMQuaternionNormalize(q));
        }
    }
    // The editor can play every source take. Only this mixer advances the live
    // character, including while paused, in hit-stop and in the Armory.
    for(size_t i=0;i<sc.animations.GetCount();++i)sc.animations[i].Stop();
    for(size_t i=0;i<sc.humanoids.GetCount();++i){
        sc.humanoids[i].SetLookAtEnabled(false);
        sc.humanoids[i].SetRagdollDisabled(true);
    }
    auto& m=sc.materials[0];
    m.metalness=.35f;m.roughness=1.14f;m.normalMapStrength=.73f;
    // A little painted bounce preserves the red scarf and ivory plates in deep
    // shadow without flattening the specular response of the gold.
    m.textures[MaterialComponent::EMISSIVEMAP]=m.textures[MaterialComponent::BASECOLORMAP];
    m.SetEmissiveColor({1,.94f,.83f,.32f});
    m.SetCastShadow(true);m.SetDirty();
    model=sc.objects.GetEntity(0);root=rig;
    sc.objects[0].SetCastShadow(true);
    sc.objects[0].SetDynamic(true);
    if(!sc.layers.Contains(model))sc.layers.Create(model);
    sc.layers.GetComponent(model)->layerMask=2;
    stage().Merge(sc);
    return true;
}

void HeroRig::Clip::sample(Pose& dst,float phase,float weight)const{
    if(weight<=.00001f)return;
    const float key=sat(phase)*float(keys.size()-1);
    size_t i=std::min(size_t(key),keys.size()-2);
    float f=key-float(i);
    for(int j=0;j<count;++j){
        auto& a=keys[i][j];auto& b=keys[i+1][j];
        auto& p=dst[j];
        const XMFLOAT4 q=slerp(a.rotation,b.rotation,f);
        p.position=mix(p.position,mix(a.position,b.position,f),weight);
        p.rotation=weight>=1?q:slerp(p.rotation,q,weight);
    }
}
void HeroRig::forwardPose(const Pose& pose){
    for(int i=0;i<count;++i){
        Frame local=rotation(pose[i].rotation);
        local.o=pose[i].position;
        world[i]=(i==hip?facing:world[parents[i]])*local;
    }
}
void HeroRig::turnBranch(int bone,Frame delta){
    const P pivot=world[bone].o;
    delta.o=pivot-delta.vec(pivot);
    bool child[count]{};
    for(int i=bone;i<count;++i){
        child[i]=i==bone||child[parents[i]];
        if(child[i])world[i]=delta*world[i];
    }
}

void HeroRig::measure(RigMetrics& metrics)const{
    for(auto& chain:arm){
        float c=dot(world[chain.lower].y,world[chain.wrist].y);
        metrics.alignment=std::min(metrics.alignment,c);
    }
    metrics.soleHeight=std::min({metrics.soleHeight,floorHeight[0],floorHeight[1]});
    ++metrics.samples;
}

void HeroRig::supportFeet(Pose& pose){
    for(int k=0;k<2;k++){
        float low=10;
        for(const auto& v:soles[k]){
            float y=0;
            for(int j=0;j<4;j++)if(v.weight[j]>0){
                const auto& joint=world[v.bone[j]];
                y+=joint(v.local[j]).y*v.weight[j];
            }
            low=std::min(low,y);
        }
        floorHeight[k]=low;
    }
    // Keep the flight phase of the run. Only remove penetration, before
    // sampling the collar, shoulders and sockets so no attachment can lag.
    float rise=std::max(0.f,.001f-std::min(floorHeight[0],floorHeight[1]));
    if(rise>0){
        pose[hip].position.y+=rise;
        for(auto& f:world)f.o.y+=rise;
        for(auto& y:floorHeight)y+=rise;
    }
}

void HeroRig::plant(Pose& pose,float weight,float rotation,float pivot,float step,float phase){
    if(weight<.0001f)return;
    // Stagger the boots. Pin the soles throughout a standing cut and put
    // its weight into the knees. Release that constraint for the running take.
    P foot[2];
    // Lift the lead boot on anticipation and set it down at contact. Bring
    // the rear heel up as the weight moves forward, then recover in reverse.
    const float transfer=step*smooth((phase-.048f)/.22f)*(1-smooth((phase-.50f)/.39f));
    const float lead=step*(std::sin(pi*sat(phase/.259f))+
                      .55f*std::sin(pi*sat((phase-.521f)/.371f)));
    const float travel=pivot*std::sin(pi*sat((phase-.12f)/.485f));
    float pitchFoot[2]={.41f*pivot+.293f*transfer,.13f*pivot-.17f*lead};
    float drop=0;
    for(int k=0;k<2;k++){
        float rise=(k?.021f:.072f)*pivot+(k?.069f*lead:.038f*transfer)+(k?.102f:.046f)*travel;
        float z=k?.245f+.101f*transfer:-.176f-.077f*transfer;
        float x=(k?-.233f:.274f)*(1-.286f*travel);
        foot[k]=yaw(rotation).vec({x,rest[ankle[k]].o.y+rise,z});
        P delta=world[thigh[k]].o-foot[k];
        float span=bind[shin[k]].position.y+bind[ankle[k]].position.y-.009f;
        drop=std::max(drop,delta.y-std::sqrt(std::max(.04f,span*span-delta.flat().len2())));
    }
    pose[hip].position.y-=drop*weight;
    for(auto& f:world)f.o.y-=drop*weight;
    for(int k=0;k<2;k++){
        int a=thigh[k],b=shin[k],c=ankle[k];
        P start=world[a].o;
        float upper=bind[b].position.y,lower=bind[c].position.y;
        P target=foot[k]-start;
        float d=std::clamp(target.len(),.2f,upper+lower-.001f);
        float mid=(upper*upper-lower*lower+d*d)/(2*d);
        P along=target.unit();
        P pole=lift(dir(rotation+(k?-.361f:.666f)));
        P bend=(pole-along*dot(pole,along)).unit();
        P knee=start+along*mid+bend*std::sqrt(std::max(0.f,upper*upper-mid*mid));
        Frame outward=yaw(rotation+(k?.112f:.244f));
        auto drive=[&](int joint,Frame orientation){
            turnBranch(joint,weighted(orientation*inverseAxes(world[joint]),weight));
        };
        drive(a,aimed(outward*axes(rest[a]),(knee-start).unit()));
        drive(b,aimed(outward*axes(rest[b]),(foot[k]-knee).unit()));
        drive(c,outward*pitch(pitchFoot[k])*axes(rest[c]));
        drive(toe[k],outward*axes(rest[toe[k]]));
    }
}

HeroPose HeroRig::animate(const Hero& h,Arm weapon,float clock,float loss,bool display){
    const bool swing=h.act==Act::Swing,cast=h.act==Act::Cast,paired=weapon==Arm::Talons;
    const bool spear=weapon==Arm::Meridian,poke=spear&&swing&&h.combo!=3;
    const bool spin=swing&&h.combo==3;
    const float p=h.progress(),hit=sat(h.hit*5);
    const float dash=h.act==Act::Dash?std::sin(pi*std::sqrt(p)):0;
    const float release=cast?std::sin(pi*std::sqrt(p)):0;
    const float wind=swing?smooth(p/.125f)*(1-smooth((p-.58f)/.42f)):0;
    const P anchor=lift(h.pos);
    const bool reset=lastTime<0||clock<lastTime||clock-lastTime>.14f||(previousPosition-anchor).len2()>16;
    float dt=reset?1.f:clock-lastTime;
    const float headingAngle=orientation.advance(h,dt,reset||display);
    const Frame base=(move(anchor)*yaw(headingAngle)).scaled(1.055f);
    const V v=h.velocity.unit().rot(-headingAngle);
    float speed=h.velocity.len();
    if(!reset&&dt>.0001f)speed=std::min(speed,(previousPosition-base.o).flat().len()/dt);
    locomotion=mix(locomotion,speed,approach(28,dt));
    const float moving=smooth(locomotion/2.01f),running=runBlend(locomotion);
    lastTime=clock;previousPosition=base.o;
    if(v.z<-.23f||v.z>.23f||reset)reverse=v.z<0;
    float bearing=wrapAngle(v.angle()-(reverse?pi:0));
    footYaw=mix(footYaw,std::clamp(bearing,-1.47f,1.47f)*moving,approach(25.f,dt));
    // Both clips plant the lead foot at about frame 5/16. Integrate signed
    // phase so a mouse turn through 90 degrees doesn't swap feet mid-step.
    float delta=h.walk-previousWalk;
    if(reset||delta<0||delta>pi)stride=frac(h.walk/tau);
    else stride=frac(stride+(reverse?-delta:delta)/tau);
    previousWalk=h.walk;
    const float cycle=frac(stride+.3125f);
    float breath=std::sin(3.2f*clock);

    auto action=playback.advance(h,weapon,moving,running,cycle,breath,loss,dt,reset);
    Pose pose=idle.keys[0];
    idle.sample(pose,frac(clock*.25f),display?.23f:.39f);
    walk.sample(pose,cycle,moving);
    run.sample(pose,cycle,running);
    pose[hip].position.y-=moving*mix(.023f,.013f,running);
    // Map the lunge and recovery to the actual hit window. Combo speed, cancels
    // and hit-stop are governed by combat, never by wall time or root motion.
    float lunge=(spin?.18f:poke?.55f:paired?.35f:.44f)*wind*(1-.63f*moving);
    float attackTime=.37f+.73f*smooth(p/.354f)+.91f*smooth((p-.44f)/.48f);
    attack.sample(pose,attackTime/2.8f,lunge);
    if(dash>0)run.sample(pose,.345f+.22f*p,dash);
    if(loss>0)attack.sample(pose,1.55f/2.8f,loss);
    pose[hip].position.z=std::clamp(pose[hip].position.z,-.124f,.066f);
    const float ground=(1-moving)*(1-dash)*(1-loss);
    pose[hip].position.y-=dash*.026f+loss*.071f+ground*(.031f+.018f*wind);
    pose[hip].position.x+=ground*(.027f-.054f*wind);
    // Use the fitted curl for both Talons through every pose and interruption.
    for(int k=0;k<2;k++){
        float closed=k?1-action.open:1;
        int hand=arm[k].wrist;
        for(int i=hand+1;i<count;i++){
            int ancestor=parents[i];
            while(ancestor>hand)ancestor=parents[ancestor];
            if(ancestor==hand)pose[i].rotation=paired?talonCurl[i]:
                slerp(pose[i].rotation,attack.keys[0][i].rotation,closed);
        }
    }
    forwardPose(pose);
    // Stabilize the shoulder line against cursor changes while the hips follow
    // the direction of travel. A finisher turns through a complete revolution.
    const float turn=action.stance.turn*pi/180.f;
    float waist=heading(world[thigh[0]].o-world[thigh[1]].o);
    float stance=mix(.286f,footYaw,moving);
    const float spinAngle=spin?turn-(spear?.38f:paired?.21f:.16f):0.f;
    if(spin)stance+=spinAngle;
    else stance=mix(stance,turn*.46f,std::max(wind,release));
    // A strafe can oppose the torso turn. Let the hips follow the shoulders
    // before the whole remainder of that rotation reaches the lower spine.
    stance=turn-std::clamp(wrapAngle(turn-stance),-1.09f,1.09f);
    turnBranch(hip,yaw(wrapAngle(stance-waist)));
    plant(pose,ground,spinAngle,spin?smooth(p/.22f)*smooth((.82f-p)/.27f):0.f,
          swing&&!spin?(poke?1.f:paired?.66f:.91f):0.f,p);
    supportFeet(pose);
    float sternum=heading(world[arm[0].upper].o-world[arm[1].upper].o);
    float twist=wrapAngle(turn-sternum);
    const float lean=.083f*ground+.13f*running+.52f*dash+.17f*wind-.215f*hit+.59f*loss;
    turnBranch(spine,roll(-.10f*v.x*moving)*pitch(lean*.53f)*yaw(twist*.52f));
    turnBranch(chest,pitch(lean*.47f)*yaw(twist*.48f));
    float look=spin?spinAngle:wrapAngle(turn)*.15f+.038f*std::sin(clock*1.7f);
    float gaze=turn+std::clamp(wrapAngle(look-turn),-1.14f,1.14f);
    Frame helm=yaw(gaze)*pitch((display?.023f:-.063f)+.165f*dash+.1f*wind-.138f*hit+
              .64f*loss+.016f*breath)*axes(rest[head]);
    turnBranch(head,helm*inverseAxes(world[head]));

    // Drive the real shoulder, elbow and glove as one chain. Keep the
    // animated collarbone position, including the weight shift on impact.
    motion::Chain chains[2];
    for(int k=0;k<2;k++){
        auto [upper,lower,wrist]=arm[k];
        chains[k]=motion::build(k?action.stance.left:action.stance.right,k,turn,world[upper].o,
              (rest[lower].o-rest[upper].o).len(),(rest[wrist].o-rest[lower].o).len(),weapon);
    }
    motion::connect(chains[0],chains[1],action.support);
    Frame sockets[2];
    for(int k=0;k<2;k++){
        auto [upper,lower,wrist]=arm[k];
        auto& chain=chains[k];
        turnBranch(upper,axes(chain.upper)*inverseAxes(world[upper]));
        turnBranch(lower,axes(chain.forearm)*inverseAxes(world[lower]));
        turnBranch(wrist,axes(chain.hand)*inverseAxes(world[wrist]));
        sockets[k]=world[wrist]*chain.socket;
        sockets[k].o*=scale;
    }
    place(root,base*facing.scaled(scale));
    for(int i=0;i<count;++i){
        Frame parent=i==hip?facing:world[parents[i]];
        Frame local=inverseAxes(parent)*world[i];
        local.o=pose[i].position;
        place(bones[i],local);
    }
    Frame face=axes(world[head])*inverseAxes(rest[head]);
    face.o=world[head].o*scale;
    HeroPose result{base,sockets[0],sockets[1],world[neck].o*scale,face,turn};
    for(int k=0;k<2;k++){
        P foot=mix(world[ankle[k]].o,world[toe[k]].o,.59f);
        foot.y=floorHeight[k];
        result.soles[k]=base(foot*scale);
    }
    return result;
}
}
