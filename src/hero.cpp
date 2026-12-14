#include "hero.hpp"
#include <algorithm>
#include <memory>

namespace vow {
namespace {
// Wicked's glTF importer changes handedness. Its model faces -Z, combat faces +Z.
constexpr Frame facing={{},{-1,0,0},Y,{0,0,-1}};
constexpr float scale=1.285f,actorScale=steps::actorSize/scale;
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
    ribs=find("Spine1");
    if(hip!=0||spine<0||ribs<0||chest<0||neck<0||head<0)return false;
    for(int i=0;i<2;++i){
        std::string side=i?"Left":"Right";
        thigh[i]=find(side+"UpLeg");
        shin[i]=find(side+"Leg");
        ankle[i]=find(side+"Foot");
        toe[i]=find(side+"ToeBase");
        clavicle[i]=find(side+"Shoulder");
        arm[i]={find(side+"Arm"),find(side+"ForeArm"),find(side+"Hand")};
        if(thigh[i]<0||shin[i]<0||ankle[i]<0||toe[i]<0||
           clavicle[i]<0||arm[i].upper<0||arm[i].lower<0||arm[i].wrist<0)return false;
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
        const bool plate=p.x>0&&p.y>.221f&&p.y<.627f;
        if(p.y>.027f&&!plate)continue;
        const auto& b=mesh.vertex_boneindices[i];
        const auto& w=mesh.vertex_boneweights[i];
        SoleVertex v{{},{w.x,w.y,w.z,w.w},{b.x,b.y,b.z,b.w}};
        v.restZ=p.z;
        for(int j=0;j<4;++j){
            if(v.bone[j]>=count)return false;
            const auto& f=rest[v.bone[j]];
            v.local[j]=inverseAxes(f).vec(p-f.o);
        }
        if(plate)greave.push_back(v);
        else soles[p.x<0].push_back(v);
    }
    if(soles[0].empty()||soles[1].empty()||greave.empty())return false;
    for(int k=0;k<2;k++){
        P heel,ball;
        float low;
        sole(k,heel,ball,low);
        pivotPoint[k][0]=(heel-rest[ankle[k]].o).flat();
        pivotPoint[k][1]=(ball-rest[ankle[k]].o).flat();
    }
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
    if(!read("Idle",idle)||!read("Attack",attack))return false;
    for(int ring=0;ring<2;ring++)for(int i=0;i<8;i++){
        auto& clip=gait[ring][i];
        if(!read(steps::takes[ring][i],clip)||clip.keys.size()!=(ring?19:31))return false;
        // Separate the direction of the take from its changing pelvic
        // twist. Each clip has a different natural facing on a diagonal.
        for(size_t n=0;n+1<clip.keys.size();++n){
            const auto& p=clip.keys[n];
            const P line=p[thigh[0]].position-p[thigh[1]].position;
            clip.midline+=dir(heading((facing*rotation(p[hip].rotation)).vec(line)));
        }
        clip.midline=clip.midline.unit({0,1});
        for(int j=0;j<count;j++){
            const auto& a=clip.keys.front()[j];
            const auto& b=clip.keys.back()[j];
            float dotQ=XMVectorGetX(XMQuaternionDot(XMLoadFloat4(&a.rotation),XMLoadFloat4(&b.rotation)));
            if((a.position-b.position).len2()>.000001f||std::abs(dotQ)<.99999f)return false;
        }
    }
    // The combat mixer ignores three alternates. Read them only for the
    // inspector so the shipped game pays no extra per-run memory cost.
    if(wi::arguments::HasArgument("--studio")){
        if(!read("Walk",alternates[0])||!read("Walk (Alt)",alternates[1])||!read("Run",alternates[2]))return false;
    }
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

const HeroRig::Clip& HeroRig::raw(int i)const{
    if(i<=0)return idle;
    if(i==1)return attack;
    if(i<18)return gait[(i-2)/8][(i-2)%8];
    return alternates[std::min(i-18,2)];
}
const char* HeroRig::sourceName(int i){
    static constexpr const char* stock[]={"Walk","Walk (Alt)","Run"};
    if(i<=0)return "Idle";
    if(i==1)return "Attack";
    if(i<18)return steps::takes[(i-2)/8][(i-2)%8];
    return stock[std::min(i-18,2)];
}
Frame HeroRig::review(int i,float phase){
    Pose pose=bind;
    raw(i).sample(pose,phase,1);
    forwardPose(pose);
    // Keep every original key including root displacement. This is the bare
    // imported take, before combat IK, cloth, contacts and hand attachments.
    const Frame base=yaw(pi).scaled(actorScale);
    place(root,base*facing.scaled(scale));
    for(int j=0;j<count;j++){
        Frame local=rotation(pose[j].rotation);
        local.o=pose[j].position;
        place(bones[j],local);
    }
    show(model,true);
    auto& o=*stage().objects.GetComponent(model);
    o.SetForeground(false);
    o.color={1.081f,1.05f,1.08f,1};o.emissiveColor={1,1,1,1};
    o.rimHighlightColor={.41f,.84f,1,.21f};
    o.rimHighlightFalloff=3.7f;
    return base;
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
float HeroRig::sampleGait(Pose& pose)const{
    if(movement.move<=0)return 0;
    Pose locomotion=bind;
    float sum=0;
    V midline{};
    for(int ring=0;ring<2;ring++){
        float mixSpeed=ring?movement.run:1-movement.run;
        if(mixSpeed<=.0001f)continue;
        for(int i=0;i<8;i++){
            const float w=movement.weight[i]*mixSpeed;
            if(w<.0001f)continue;
            sum+=w;
            midline+=gait[ring][i].midline*w;
            gait[ring][i].sample(locomotion,movement.cycle,w/sum);
        }
    }
    const float w=movement.move;
    for(int i=0;i<count;i++){
        pose[i].position=mix(pose[i].position,locomotion[i].position,w);
        pose[i].rotation=slerp(pose[i].rotation,locomotion[i].rotation,w);
    }
    return midline.angle();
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

// Evaluate the actual skin weights. The shin accounts for up to 17 percent
// of some heel vertices, so an ankle transform alone cannot describe contact.
void HeroRig::sole(int k,P& heel,P& ball,float& low)const{
    heel=ball={};low=10;
    int rear=0,front=0;
    for(auto& v:soles[k]){
        P p{};
        for(int i=0;i<4;i++)if(v.weight[i]>0)p+=world[v.bone[i]](v.local[i])*v.weight[i];
        low=std::min(low,p.y);
        if(v.restZ<0){heel+=p;++rear;}
        if(v.restZ>.14f){ball+=p;++front;}
    }
    heel*=1.f/std::max(1,rear);
    ball*=1.f/std::max(1,front);
}

Footprint HeroRig::footprint(Frame base,int side)const{
    auto point=[&](P v){return base(v*scale);};
    P heel,ball;
    float low;
    sole(side,heel,ball,low);
    return {point(world[thigh[side]].o),point(world[shin[side]].o),point(world[ankle[side]].o),
            point(heel),point(ball),point(Y*low).y};
}

float HeroRig::kneeHeight()const{
    float ground=10;
    for(const auto& v:greave){
        float y=0;
        for(int i=0;i<4;i++)if(v.weight[i]>0)y+=world[v.bone[i]](v.local[i]).y*v.weight[i];
        ground=std::min(ground,y);
    }
    return ground;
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

void HeroRig::plant(Pose& pose,const Hero& h,float loss,float rotation,float pivot,float step,float warp,bool display){
    const float phase=h.progress();
    const float transfer=step*smooth((phase-.048f)/.22f)*(1-smooth((phase-.50f)/.39f));
    const float lead=step*(std::sin(pi*sat(phase/.259f))+
                      .55f*std::sin(pi*sat((phase-.521f)/.371f)));
    const float travel=pivot*std::sin(pi*sat((phase-.12f)/.485f));
    float pitchFoot[2]={.41f*pivot+.293f*transfer,.13f*pivot-.17f*lead};
    steps::Goal goals[2];
    P foot[2],pole[2];
    Frame outward[2],boot[2],tip[2];
    const bool refine=!display;
    for(int k=0;k<2;k++){
        float rise=(k?.021f:.072f)*pivot+(k?.069f*lead:.038f*transfer)+(k?.102f:.046f)*travel;
        float z=k?.245f+.101f*transfer:-.176f-.077f*transfer;
        float x=(k?-.233f:.274f)*(1-.286f*travel);
        steps::Goal guard{{x,z},k?.112f:.244f,pitchFoot[k],rise,k?-.361f:.666f};
        if(!display&&h.act==Act::Swing)guard=steps::ready(k);
        const auto& f=world[ankle[k]];
        const float nod=std::asin(std::clamp(-(axes(f)*inverseAxes(rest[ankle[k]])).z.y,-1.f,1.f));
        auto& g=goals[k];
        g=movement.target(h,k,guard,f.o.flat(),f.o.y-rest[ankle[k]].o.y,nod,warp,
                          scale*actorScale,loss<.001f&&!display);
        if(!display&&h.act==Act::Cast&&exitTurn.active){
            // A cast can take over before the last airborne step lands.
            const auto& previous=sweep[k];
            const float u=sat((h.time+tick)/std::min(.096f,exitTurn.length));
            const float w=smooth(u);
            const float distance=(previous.at-g.at).len();
            g.at=mix(previous.at,g.at,w);
            g.yaw+=wrapAngle(previous.yaw-g.yaw)*(1-w);
            g.knee+=wrapAngle(previous.knee-g.knee)*(1-w);
            g.tilt=mix(previous.tilt,g.tilt,w);
            g.lift=mix(previous.lift,g.lift,w)+.046f*std::sin(pi*u)*smooth(distance/.19f);
        }
        if(!display&&h.act==Act::Swing&&movement.attackSerial==h.serial)
            g=movement.drive(h,k,g,rotation,scale*actorScale,world[thigh[k]].o.flat().rot(-rotation));
        if(!display&&h.act==Act::Swing&&h.combo==3)sweep[k]=g;
        g.at=g.at.rot(rotation);
        g.yaw+=rotation;
        g.knee+=rotation;
        if(loss>0){
            // A planted left boot carries the weight while the other heel
            // rises. Keep the rear toes on the floor as the knee comes down.
            const steps::Goal kneel=k?steps::Goal{{-.211f,.34f},.047f,-.027f,0,-.32f}:
                                      steps::Goal{{.158f,-.399f},.121f,1.12f,0,.01f};
            g.at=mix(g.at,kneel.at,loss);
            g.yaw+=wrapAngle(kneel.yaw-g.yaw)*loss;
            g.knee+=wrapAngle(kneel.knee-g.knee)*loss;
            g.tilt=mix(g.tilt,kneel.tilt,loss);
            g.lift*=1-loss;
        }
        outward[k]=yaw(g.yaw);
        boot[k]=outward[k]*pitch(g.tilt)*axes(rest[ankle[k]]);
        const float tipTilt=g.tilt*smooth(g.lift/.104f)+(k?0.f:.39f*loss);
        tip[k]=outward[k]*pitch(tipTilt)*axes(rest[toe[k]]);
        // The instantaneous pivot moves from heel to forefoot under load.
        float rollHeight=refine?.157f*std::max(0.f,g.tilt)-.043f*std::min(0.f,g.tilt):0;
        foot[k]=lift(g.at,rest[ankle[k]].o.y+g.lift+rollHeight);
        // Keep the knee's recorded deviation from the hip-ankle line. The
        // pole constraint also works at low speed and when blending opposites.
        const P start=world[thigh[k]].o;
        const P limb=(f.o-start).unit();
        const P knee=world[shin[k]].o-start;
        P bend=knee-limb*dot(limb,knee);
        pole[k]=lift(dir(g.knee),0)+lift(bend.flat())*(1.23f*movement.move);
    }
    // Keep the greaves apart during an oblique gather or a rapid retarget.
    // During a pivot use the leg frame. The torso can
    // already be on the other side of a planted pair of feet.
    const V ahead=dir(rotation+movement.pivotOffset());
    const V right=ahead.right();
    const V between=(foot[0]-foot[1]).flat();
    const float depth=std::abs(dot(between,ahead));
    const bool striking=h.act==Act::Swing&&!display;
    const float release=striking?smooth(phase/.093f)*(1-smooth((phase-.866f)/.134f)):0;
    const float close=1-smooth((depth-mix(.223f,.134f,release))/mix(.124f,.348f,release));
    const float space=.155f-dot(between,right);
    if(space>0&&close>0){
        float movable=sat(.5f+7.f*(goals[0].lift-goals[1].lift));
        if(striking){
            // Absorb a correction with the foot that is off the ground.
            // If neither has lifted, share it equally rather than snapping
            // the entire shift from one side to the other.
            const float a=sq(std::max(0.f,goals[0].lift-.009f));
            const float b=sq(std::max(0.f,goals[1].lift-.009f));
            movable=(a+.000003f)/(a+b+.000006f);
        }
        const V correction=right*(space*close);
        for(int k=0;k<2;k++){
            const V shift=correction*(movable-float(k));
            goals[k].at+=shift;
            foot[k]+=lift(shift);
        }
    }
    // A soft reach limit keeps a bent knee through toe-off. If both legs
    // request a correction, settle the single pelvis before either leg.
    auto settle=[&](){
        float drop=0;
        for(int k=0;k<2;k++){
            P start=world[thigh[k]].o;
            V horizontal=foot[k].flat()-start.flat();
            const float length=horizontal.len();
            const float span=bind[shin[k]].position.y+bind[ankle[k]].position.y-.009f;
            const float reach=std::sqrt(std::max(.065f,span*span-sq(foot[k].y-start.y)));
            // The stance leg must be able to stay across the hip during a
            // reversing turn. Absorb the extra reach with a lower pelvis.
            const float pivotRoom=.086f*smooth(std::abs(movement.pivotOffset()));
            const float limit=mix(.437f+pivotRoom,reach-.008f,smooth(goals[k].lift/.044f));
            const float cushion=.027f+.05f*smooth(goals[k].lift/.088f);
            if(length>limit-cushion){
                const float d=length-limit+cushion;
                V safe=horizontal*((limit-cushion+cushion*d/(d+cushion))/length);
                foot[k]=lift(start.flat()+safe,foot[k].y);
            }
            P delta=start-foot[k];
            const float need=delta.y-std::sqrt(std::max(.04f,span*span-delta.flat().len2()));
            drop=std::max(drop,need);
        }
        pose[hip].position.y-=drop;
        for(auto& f:world)f.o.y-=drop;
    };
    auto solve=[&](int k){
        const int a=thigh[k],b=shin[k],c=ankle[k];
        const P start=world[a].o;
        const float upper=bind[b].position.y,lower=bind[c].position.y;
        const P target=foot[k]-start;
        const float d=std::clamp(target.len(),.2f,upper+lower-.001f);
        const float mid=(upper*upper-lower*lower+d*d)/(2*d);
        const P along=target.unit();
        const P bend=(pole[k]-along*dot(pole[k],along)).unit();
        const P knee=start+along*mid+bend*std::sqrt(std::max(0.f,upper*upper-mid*mid));
        auto drive=[&](int joint,Frame orientation){
            turnBranch(joint,orientation*inverseAxes(world[joint]));
        };
        drive(a,aimed(outward[k]*axes(rest[a]),(knee-start).unit()));
        drive(b,aimed(outward[k]*axes(rest[b]),(foot[k]-knee).unit()));
        drive(c,boot[k]);
        drive(toe[k],tip[k]);
    };
    settle();
    for(int k=0;k<2;k++)solve(k);
    if(refine){
        for(int k=0;k<2;k++){
            P heel,ball;
            float low;
            sole(k,heel,ball,low);
            const auto& g=goals[k];
            const float ballWeight=smooth((g.tilt+.051f)/.102f);
            const V offset=mix(pivotPoint[k][0],pivotPoint[k][1],ballWeight).rot(g.yaw);
            const V correction=g.at+offset-mix(heel,ball,ballWeight).flat();
            foot[k]+=lift(correction,.001f+g.lift-low);
        }
        settle();
        for(int k=0;k<2;k++)solve(k);
        // Seat the greave too. The knee joint itself is well above the
        // contact patch, so sample the deformed cuff and retain both toes.
        if(loss>.85f){
            for(int i=0;i<2;++i){
                const float d=std::clamp(kneeHeight()-.002f,-.031f,.031f)*smooth((loss-.85f)/.15f);
                if(std::abs(d)<.00025f)break;
                pose[hip].position.y-=d;
                for(auto& f:world)f.o.y-=d;
                for(int k=0;k<2;k++)solve(k);
            }
        }
    }
}

HeroPose HeroRig::animate(const Hero& h,Arm weapon,float clock,float loss,bool display){
    const bool swing=h.act==Act::Swing,cast=h.act==Act::Cast,paired=weapon==Arm::Talons;
    const bool spear=weapon==Arm::Meridian,poke=spear&&swing&&h.combo!=3;
    const bool spin=swing&&h.combo==3;
    const float p=h.progress();
    const float dash=h.act==Act::Dash?std::sin(pi*std::sqrt(p)):0;
    const float release=cast?std::sin(pi*std::sqrt(p)):0;
    const float wind=swing?smooth(p/.125f)*(1-smooth((p-.58f)/.42f)):0;
    const P anchor=lift(h.pos);
    const bool reset=lastTime<0||clock<lastTime||clock-lastTime>.14f||(previousPosition-anchor).len2()>16;
    float dt=reset?1.f:clock-lastTime;
    const float headingAngle=orientation.advance(h,dt,reset||display);
    const Frame base=(move(anchor)*yaw(headingAngle)).scaled(actorScale);
    movement.advance(h,headingAngle,dt,reset,display);
    lastTime=clock;previousPosition=base.o;
    const auto hit=motion::react(h,headingAngle);
    const V v=movement.travel;
    const V burst=h.dashDir.rot(-headingAngle).unit({0,1});
    const float landing=movement.compression;
    const float moving=movement.move,running=movement.run,cycle=movement.cycle;
    float breath=std::sin(3.2f*clock);

    Pose pose=idle.keys[0];
    idle.sample(pose,frac(clock*.25f),display?.23f:.39f);
    const float midline=sampleGait(pose);
    const auto weight=body.advance(h,weapon,movement,headingAngle,clock,loss,dt,reset,display,midline);
    auto action=playback.advance(h,weapon,weight.carry,weight.run,cycle,breath,loss,dt,reset,weight.direction);
    action.stance=action.stance+weight.arms;
    action.open=sat(action.open+weight.open);
    // Absorb the landing with the pelvis and let the hips rise between
    // supports. Keep some of the recorded asymmetry and lateral transfer.
    const float compression=.5f+.5f*std::cos((cycle-mix(.238f,.134f,running))*2*tau);
    const float height=mix(.844f,.852f,running)-mix(.026f,.044f,running)*compression;
    const float lateral=sq(sq(v.x));
    pose[hip].position.y=mix(pose[hip].position.y,height-.021f*lateral-.016f*sq(std::max(0.f,v.z))*(1-running),moving*.913f);
    pose[hip].position.x*=1-.40f*moving;
    pose[hip].position.z*=1-.49f*moving;
    // Map the lunge and recovery to the actual hit window. Combo speed, cancels
    // and hit-stop are governed by combat, never by wall time or root motion.
    // Keep the source lean small enough to leave room for the authored
    // torso turn. They add up at the fastest point in the imported take.
    const float lunge=(spin?.144f:poke?.259f:paired?.25f:.314f)*wind*(1-.63f*moving);
    const float attackTime=.37f+.73f*smooth(p/.354f)+.91f*smooth((p-.44f)/.48f);
    attack.sample(pose,attackTime/2.8f,lunge);
    if(dash>0)pose[hip].position.y=mix(pose[hip].position.y,.805f+.103f*std::sin(pi*p),dash);
    if(spin&&!display){
        const float air=sat((p-.055f)/.593f);
        pose[hip].position.y+=.078f*4*air*(1-air)-.047f*smooth((p-.597f)/.11f)*(1-smooth((p-.707f)/.2f));
    }
    pose[hip].position.z=std::clamp(pose[hip].position.z,-.124f,.066f);
    const float ground=(1-moving)*(1-dash)*(1-loss);
    pose[hip].position.y-=dash*.026f+landing*.065f+.056f*hit.load+ground*(.031f+.018f*wind);
    pose[hip].position.x-=.019f*hit.torso.x;
    pose[hip].position.z+=.016f*hit.torso.z;
    pose[hip].position.x+=ground*(.027f-.054f*wind);
    if(movement.stepping>=0){
        const float lift=movement.rise[movement.stepping];
        pose[hip].position.y-=lift*.157f;
        pose[hip].position.x+=lift*(movement.stepping?.201f:-.201f);
    }
    pose[hip].position+=facing.vec(weight.shift);
    if(loss>0)pose[hip].position=mix(pose[hip].position,P{-.012f,.52f,-.027f},loss);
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
    // Hand the upper spine and root translation to the next action over
    // the same short interval. Otherwise a mid-air cancel would drop the
    // source posture on the very first frame of a dodge.
    const bool carry=!display&&!reset&&exitTurn.cancel(h.act);
    const float handoff=carry?1-smooth((h.time+tick)/.068f):0.f;
    if((spin&&!display)||handoff>0){
        int slot=0;
        const float amount=1-handoff;
        if(spin)spinWind=wind;
        for(int bone:{hip,spine,ribs,chest,neck,head}){
            auto& current=pose[bone];
            auto& last=spinPose[slot++];
            if(spin)last=current;
            else{
                current.position=mix(last.position,current.position,amount);
                current.rotation=slerp(last.rotation,current.rotation,amount);
            }
        }
    }
    forwardPose(pose);
    // Let the pelvis lead, followed by the ribs and the shoulder blades.
    // The animation can lag the aim without moving the gameplay heading.
    // Do not blend this angle twice on a cancel. The exit owns the turn,
    // while Playback continues to cross-fade the arms and fingers.
    float turn=(carry?playback.targetTurn:action.stance.turn)*pi/180.f+weight.ribs;
    float waist=heading(world[thigh[0]].o-world[thigh[1]].o);
    const float bearing=std::clamp(movement.pivotOffset(),-1.11f,1.11f);
    const float follow=mix(movement.lag*.81f,bearing,ground*.774f);
    const float pelvis=weight.alignment+.23f*wrapAngle(waist-midline)*sq(moving);
    float stance=pelvis+follow+weight.pelvis;
    // Accelerate the pelvis through a single continuous turn. The shoulders
    // can anticipate or trail the hips without throwing both boots sideways.
    const float through=spin?sat((h.time+tick)/h.duration):0;
    const float rotation=spear?-tau*smooth((through-.02f)/.497f):
        .196f*std::sin(pi*sat(through/.203f))-tau*smooth((through-.115f)/.538f);
    float spinAngle=spin?(display?turn-(spear?.38f:paired?.21f:.16f):rotation):0.f;
    if(spin)stance+=spinAngle;
    else stance=mix(stance,turn*.46f,std::max(wind,release));
    stance+=.296f*burst.x*dash;
    // A strafe can oppose the torso turn. Let the hips follow the shoulders
    // before the whole remainder of that rotation reaches the lower spine.
    stance=turn-std::clamp(wrapAngle(turn-stance),-1.09f,1.09f);
    stance+=wrapAngle(.066f-stance)*loss;
    const float look=spin?spinAngle:wrapAngle(turn)*.15f+.038f*std::sin(clock*1.7f)+weight.look;
    motion::SpinExit::Angles angles{turn,stance,spinAngle,turn+std::clamp(wrapAngle(look-turn),-1.14f,1.14f)};
    exitTurn.apply(angles,h.act,headingAngle,dt,spin&&!display,reset||display);
    turn=angles.turn;
    stance=angles.hips;
    spinAngle=angles.feet;
    const float gaze=angles.gaze;
    turnBranch(hip,yaw(wrapAngle(stance-waist)));
    const float pivot=spin?smooth(p/.22f)*smooth((.82f-p)/.27f):0.f;
    plant(pose,h,loss,spinAngle,pivot,
          swing&&!spin?(poke?1.f:paired?.66f:.91f):0.f,1-std::max(wind,release),display);
    supportFeet(pose);
    float sternum=heading(world[arm[0].upper].o-world[arm[1].upper].o);
    float twist=wrapAngle(turn-sternum);
    const float acceleration=std::clamp(movement.brake.z*.0019f,-.062f,.062f);
    const float lean=.083f*ground+(.108f+.066f*v.z)*running+(.164f+.356f*burst.z)*dash+
                     .17f*(wind+spinWind*handoff)+.114f*landing+.247f*hit.torso.z+.56f*loss+acceleration+weight.lean;
    const float bank=-.094f*v.x*moving-.005f*movement.turn-std::clamp(movement.brake.x*.0018f,-.059f,.059f)
                     -.201f*hit.torso.x+.063f*loss-burst.x*(.308f*dash-.105f*landing)+weight.bank;
    turnBranch(spine,roll(bank*.59f)*pitch(lean*.34f)*yaw(twist*.29f));
    turnBranch(ribs,roll(bank*.34f)*pitch(lean*.36f)*yaw(twist*.36f));
    turnBranch(chest,roll(bank*.07f)*pitch(lean*.30f)*yaw(twist*.35f));
    // The retargeted retreats carry a large backward pitch. Balance the
    // seated armor over the hips using the actual shoulder line. Damp the
    // shift in the chest on reversals without delaying a cut or a hit.
    const P center=(world[arm[0].upper].o+world[arm[1].upper].o)*.5f;
    const P axis=center-world[hip].o;
    const P measured{std::atan2(axis.z,axis.y),std::atan2(-axis.x,axis.y),0};
    const float align=body.amount*(1-loss);
    const P correction=P{.107f-.062f*v.z-.033f*running,.047f*v.x,0}*(moving*align);
    P desired=measured+correction;
    if(swing){
        // Keep the weight over the supporting leg during a quick follow-up.
        const float level=wind*(spin?.19f:poke?.31f:paired?.24f:.29f);
        desired=mix(desired,P{poke?.297f:.253f,-.084f*std::sin(turn),0},level);
    }
    const auto target=body.balance.follow(desired,swing?65.f:53.f,dt,
        reset||display||h.hit>0||loss>0);
    const P offset=(target-measured)*(axis.len()/std::max(.1f,(center-world[spine].o).len()));
    turnBranch(spine,roll(offset.y)*pitch(offset.x));
    for(int k=0;k<2;k++){
        const float side=k?-1.f:1.f;
        turnBranch(clavicle[k],yaw(turn)*roll(side*weight.shoulder[k])*
                   yaw(side*weight.reach[k]-turn));
    }
    turnBranch(neck,roll(-bank*.35f)*yaw(wrapAngle(gaze-turn)*.395f)*pitch(-lean*.33f));
    Frame helm=roll(-.204f*hit.gaze.x-.085f*burst.x*dash+weight.tilt)*yaw(gaze+.118f*hit.gaze.x)*
              pitch((display?.023f:-.063f)+(.082f+.083f*burst.z)*dash+.083f*landing+.1f*wind+.234f*hit.gaze.z+
                    .885f*loss+.016f*breath+weight.nod)*axes(rest[head]);
    turnBranch(head,helm*inverseAxes(world[head]));

    // Drive the real shoulder, elbow and glove as one chain. Keep the
    // animated collarbone position, including the weight shift on impact.
    motion::Chain chains[2];
    for(int k=0;k<2;k++){
        auto [upper,lower,wrist]=arm[k];
        chains[k]=motion::build(k?action.stance.left:action.stance.right,k,turn+weight.armLag,world[upper].o,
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
