// Opt-in numerical regression on the rigs the game actually loaded.
// Run with --qa --verify-cast, then compare the emitted poses to Blender.
#include "presentation.hpp"
#include "bestiary.hpp"
#include <iomanip>
#include <sstream>

namespace vow {
namespace {
using namespace cast;
bool rigid(const Frame& f){
    const float e=std::abs(f.x.len2()-1)+std::abs(f.y.len2()-1)+std::abs(f.z.len2()-1)
                 +std::abs(dot(f.x,f.y))+std::abs(dot(f.y,f.z))+std::abs(dot(f.z,f.x));
    return f.o.len2()<121&&e<.0005f&&dot(cross(f.x,f.y),f.z)>.999f;
}
float angle(const Frame& a,const Frame& b){
    return std::acos(std::clamp(.5f*(dot(a.x,b.x)+dot(a.y,b.y)+dot(a.z,b.z)-1),-1.f,1.f))*180/pi;
}
void testGait(Presentation& game,const Rig& rig,std::ostringstream& log){
    const bool animal=rig.type==int(Kind::Hound);
    const int count=animal?4:2;
    if(rig.legCount!=count){game.check(false,"missing lower limb joints");return;}
    Motion motion;
    Foe e;
    e.kind=Kind(rig.type);
    e.state=State::Track;
    e.size=e.boss()?1.33f:1;
    const float speed=e.boss()?4.25f:animal?3.89f:1.96f;
    Pose pose,previous;
    P oldFeet[4]{};
    bool down[4]{};
    int contacts=0,air=0;
    float slide=0,stretch=0,change=0,anglePeak=0,minGap=10;
    std::string worst;
    for(int i=0;i<960;++i){
        const float turn=i<278?0:std::min(3.12f,1.29f*(i-278)*tick);
        e.animClock+=tick;
        e.facing=dir(turn);
        e.vel=e.facing.rot(i<599?0.f:i<701?.784f:1.52f)*(i<815?speed:0);
        e.pos+=e.vel*tick;
        e.feet.advance(e.pos,e.facing,e.size,animal,false,tick);
        rig.sample(pose,e,motion);
        const auto base=(move(lift(e.pos))*yaw(turn)).scaled(e.size);
        int supports=0;
        for(int k=0;k<count;k++){
            const auto leg=rig.legs[k];
            const auto& w=pose.world;
            const auto& root=w[leg.upper];
            const auto& bone=rig.bones[leg.upper];
            const auto r=w[bone.parent](bone.bind-rig.bones[bone.parent].bind);
            stretch=std::max(stretch,(r-root.o).len());
            const auto& foot=w[leg.foot];
            const auto boot=base(foot.o+foot.z*.078f);
            float clearance=foot.o.y-rig.bones[leg.foot].bind.y;
            bool plant=std::abs(clearance)<.00001f;
            if(plant){
                ++supports;
                if(down[k]&&i>45&&i<275){
                    ++contacts;
                    slide=std::max(slide,(boot-oldFeet[k]).len());
                }
            }
            if(k&1)minGap=std::min(minGap,(boot-oldFeet[k-1]).len());
            oldFeet[k]=boot;down[k]=plant;
        }
        if(!supports)++air;
        for(size_t j=0;j<rig.bones.size();++j){
            const auto& f=pose.world[j];
            if(!rigid(f)){game.check(false,"non-rigid contact transform");return;}
            if(i==0)continue;
            const auto& old=previous.world[j];
            float dw=angle(f,old);
            change=std::max(change,(f.o-old.o).len());
            if(dw>anglePeak)anglePeak=dw,worst=rig.bones[j].name+"@"+std::to_string(i);
        }
        previous=pose;
    }
    game.check(contacts>100&&air==0&&minGap>.122f,"support and leg separation");
    game.check(slide<.0005f,"planted toe drift");
    log<<"  Gait "<<contacts<<" consecutive plants, "<<air<<" unsupported, "<<minGap<<" m gap, "<<slide*1000<<" mm slip, "
       <<stretch*1000<<" mm root correction, "<<change*1000<<" mm peak tick, "
       <<anglePeak<<" deg at "<<worst<<"\n";
}

void testSkinning(Presentation& game,int type){
    auto& company=game.actors.company;
    auto& role=company.roles[type];
    Pose pose;
    role.rig.preview(pose,nullptr,.22f,0);
    // Duplicate the smallest pack member to check that vertex streams
    // are distinct, then return both skins to the pool in reverse order.
    int count=type==int(Kind::Hound)?2:1;
    auto verify=[&](int enabled){
        int visible=0,stream=-1;
        for(auto& actor:role.pool){
            auto& m=*stage().meshes.GetComponent(actor.mesh);
            bool live=actor.visible;
            game.check(stage().objects.GetComponent(actor.object)->IsRenderable()==live&&
                       m.streamoutBuffer.IsValid()==live&&m.so_pos.IsValid()==live&&
                       m.so_pre.IsValid()==live&&m.so_nor.IsValid()==live&&
                       m.so_tan.IsValid()==live&&actor.dormant.IsValid()!=live,"skin buffer lifetime");
            if(live){
                ++visible;
                game.check(stream!=m.so_pos.descriptor_srv,"independent skinned positions");
                stream=m.so_pos.descriptor_srv;
            }
        }
        game.check(visible==enabled,"visible skin count");
    };
    verify(0);
    for(int i=0;i<count;++i)company.draw(type,i,pose,{});
    company.finish();
    verify(count);
    company.draw(type,0,pose,{});
    company.finish();verify(1);
    company.finish();verify(0);
    for(int i=count;i-->0;)company.draw(type,i,pose,{});
    company.finish();verify(count);
    company.finish();verify(0);
    game.check(role.pool.size()==size_t(count),"reused idle skins");
}

// Check the surface, including asymmetric hooves and trailing cloth, at
// render time. Skin only Y here. This is equivalent to applying the bind
// inverse and the four weighted joint matrices followed by actor scale.
struct Ground {
    float low=100,sole=100;
    int bone=0;
};
Ground clearance(const Company::Part& role,const Foe& e,const Pose& pose){
    const auto& rig=role.rig;
    const auto& m=*stage().meshes.GetComponent(role.pool.front().mesh);
    struct Row {P normal;float origin;};
    Row skin[maxJoints];
    for(size_t j=0;j<rig.bones.size();++j){
        auto& f=pose.world[j];
        const P y{f.x.y,f.y.y,f.z.y};
        skin[j]={y,f.o.y-dot(y,rig.bones[j].bind)+e.reaction.lift};
    }
    Ground result;
    for(size_t i=0;i<m.vertex_positions.size();++i){
        auto& v=m.vertex_positions[i];
        auto& b=m.vertex_boneindices[i];
        auto& w=m.vertex_boneweights[i];
        auto sample=[&](unsigned j){
            return dot(skin[j].normal,{v.x,v.y,v.z})+skin[j].origin;
        };
        float y=w.x*sample(b.x);
        if(w.y>0)y+=w.y*sample(b.y);
        if(w.z>0)y+=w.z*sample(b.z);
        if(w.w>0)y+=w.w*sample(b.w);
        if(y<result.low)result.low=y,result.bone=b.x;
        if(v.y<.031f)result.sole=std::min(result.sole,y);
    }
    result.low*=e.size;result.sole*=e.size;
    return result;
}

void testMotion(Presentation& game,const Rig& rig,std::ostringstream& log){
    Foe e;
    e.kind=Kind(rig.type);
    e.state=State::Track;
    e.size=e.boss()?1.33f:1;
    e.facing={0,1};
    Motion m;
    Pose previous,pose;
    float delta=0,peak=0;
    std::string worst;
    int actions=0;
    float ground=100;
    std::string where;
    for(size_t num=0;num<std::size(moves);num++){
        if(!rig.clip(moves[num]))continue;
        ++actions;
        e.move=Move(num);
        for(int interrupt:{0,1}){
            const bool rush=travelling(e.move);
            m.valid=false;
            for(int i=0;i<256;i++){
                e.animClock+=tick;
                e.bound=interrupt&&e.boss()&&i>=70&&i<172;
                e.state=i<30?State::Track:i<120?State::Windup:rush&&i<154?State::Rush:i<235?State::Recover:State::Track;
                if(interrupt){
                    if(i>=70)e.state=i<172?(e.boss()?State::Recover:State::Flinch):State::Track;
                }
                int onset=e.state==State::Windup?30:e.state==State::Rush?120:e.state==State::Recover?(rush?154:120):0;
                int end=e.state==State::Windup?120:e.state==State::Rush?154:235;
                e.time=(i-onset)*tick;
                e.duration=(end-onset)*tick;
                e.feet.advance(e.pos,e.facing,e.size,e.kind==Kind::Hound,e.state==State::Rush,tick);
                rig.sample(pose,e,m);
                if(i%4==0||(i>=116&&i<=123)){
                    auto floor=clearance(game.actors.company.roles[rig.type],e,pose);
                    if(floor.low<ground){
                        ground=floor.low;
                        where=std::string(moves[num])+"/"+rig.bones[floor.bone].name+"@"+std::to_string(i);
                    }
                }
                if(!interrupt&&i==120)game.check(std::abs(pose.attack-.5f)<.0001f,"release pose synchronization");
                for(size_t j=0;j<rig.bones.size();++j){
                    auto& f=pose.world[j];
                    if(!rigid(f)){game.check(false,"non-rigid strike transform");return;}
                    if(i==0)continue;
                    const auto& old=previous.world[j];
                    float dw=angle(f,old);
                    if(dw>peak)peak=dw,worst=std::string(moves[num])+"/"+rig.bones[j].name+"@"+std::to_string(i);
                    delta=std::max(delta,(f.o-old.o).len());
                }
                previous=pose;
            }
        }
    }
    log<<"  Ground "<<ground*1000<<" mm at "<<where<<"\n";
    game.check(ground>-.0001f&&ground<10,"surface clearance during attacks");
    log<<"  Actions "<<actions<<" releases and interruptions, "<<delta*1000<<" mm peak tick, "
       <<peak<<" deg at "<<worst<<"\n";
}

// The isolated takes above deliberately avoid obstacles, damage reactions
// and rapid direction changes. Exercise those combinations at the actual
// combat timestep and log the frames that deserve a closer look.
void stressCast(Presentation& game,std::ostringstream& log){
    struct Record {
        int count=0,snaps=0;
        float speed=0,rotation=0,offset=0,lowest=100;
        std::string worst;
    } results[cast::Nema];
    struct Sample {Motion motion;Pose pose;};
    std::vector<Sample> samples(maxEnemies);
    std::ofstream ground("cast-ground.tsv");
    ground<<"actor\tarm\ttick\troom\tslot\tstate\tmove\tphase\tground\tsole\tbone\tair\tbound\tstrike\n";
    std::ofstream framing("cast-framing.tsv");
    framing<<"actor\tarm\ttick\tstate\tbound\tstartZ\tfoeZ\tcenterZ\tX\tcrown\tring\tbase\tplayer\tfeet\tscale\n";
    std::ofstream out("cast-transitions.tsv");
    out<<"actor\tarm\ttick\troom\tslot\tstate0\tstate1\tmove\tprogress\tdistance\tjoint\tangle\tpeak\tdegreesPerStep\troot\tlaunch\tflash\tstride\tweight\tstep\torientation\n";
    for(Arm arm:{Arm::Dawnfire,Arm::Talons,Arm::Meridian}){
        auto run=std::make_unique<Battle>();
        auto& b=*run;
        b.start(37031,House::Sun,1,true);
        b.arm=arm;
        qa::Pilot pilot;
        View view;wi::scene::CameraComponent camera;
        for(int i=0;i<120*440&&b.result==Result::Active;++i){
            int room=b.wave;
            pilot.visit(b);
            b.advance(pilot.decide(b));
            b.events.clear();
            if(room!=b.wave)view.reset();
            if(b.room.boss())view.update(camera,b,16.f/9,tick,0,0,false,false);
            if(room!=b.wave||b.phase!=Phase::Fight){
                for(auto& d:samples)d.motion.valid=false;
                continue;
            }
            for(const auto& e:b.foes){
                const int id=int(e.kind);
                auto& d=samples[&e-b.foes.data()];
                if(!e.alive()||!game.actors.company.available(id)){
                    d.motion.valid=false;
                    continue;
                }
                const auto& rig=game.actors.company.roles[id].rig;
                const auto& old=d.motion.previous;
                const bool valid=d.motion.valid&&old.kind==e.kind&&e.animClock>=old.animClock;
                if(valid&&e.animClock==old.animClock&&e.flash==old.flash&&e.state==old.state)continue;
                const auto from=old.state;
                const float turn=valid?std::abs(wrapAngle(e.heading().angle()-old.heading().angle()))*180/pi:0;
                Pose pose;
                rig.sample(pose,e,d.motion);
                if(i%4==0||(pose.attack>.48f&&pose.attack<.52f)){
                    auto floor=clearance(game.actors.company.roles[id],e,pose);
                    results[id].lowest=std::min(results[id].lowest,floor.low);
                    ground<<names[id]<<'\t'<<int(arm)<<'\t'<<i<<'\t'<<b.wave<<'\t'<<e.id<<'\t'<<int(e.state)
                          <<'\t'<<moves[int(e.move)]<<'\t'<<e.progress()<<'\t'<<floor.low<<'\t'<<floor.sole
                          <<'\t'<<rig.bones[floor.bone].name<<'\t'<<e.reaction.lift<<'\t'<<e.bound
                          <<'\t'<<pose.attack<<'\n';
                }
                if(e.boss()&&e.state!=State::Arrival){
                    const auto base=(move(lift(e.pos))*yaw(e.heading().angle())).scaled(e.size);
                    const auto crown=rig.marks(pose,base).crown;
                    const float radius=e.kind==Kind::Oracle?.816f:e.kind==Kind::Warden?1.125f:1.08f;
                    auto p=view.project(crown);
                    framing<<names[id]<<'\t'<<int(arm)<<'\t'<<i<<'\t'<<int(e.state)<<'\t'<<e.bound
                           <<'\t'<<b.hero.pos.z<<'\t'<<e.pos.z<<'\t'<<view.focus.z<<'\t'<<p.x<<'\t'<<p.z
                           <<'\t'<<view.project(crown+Y*.114f+Z*radius).z<<'\t'<<view.project(lift(e.pos)).z
                           <<'\t'<<view.project(lift(b.hero.pos,2.f)).z<<'\t'<<view.project(lift(b.hero.pos)).z
                           <<'\t'<<view.scale<<'\n';
                }
                if(valid){
                    float distance=0,rate=0,offset=0;
                    size_t location=0,joint=0;
                    for(size_t k=0;k<rig.bones.size();++k){
                        const auto& a=pose.world[k];
                        const auto& c=d.pose.world[k];
                        if(!rigid(a)){game.check(false,"non-rigid joint in descent");return;}
                        const float delta=(c.o-a.o).len();
                        const float w=angle(a,c);
                        if(w>rate)rate=w,joint=k;
                        if(delta>distance)distance=delta,location=k;
                    }
                    if(rig.clip("Move"))for(int k=0;k<rig.legCount;k++){
                        int j=rig.legs[k].upper;
                        int parent=rig.bones[j].parent;
                        const P p=pose.world[parent](rig.bones[j].bind-rig.bones[parent].bind);
                        offset=std::max(offset,(p-pose.world[j].o).len());
                    }
                    auto& r=results[id];r.count++;
                    r.offset=std::max(r.offset,offset);
                    if(rate>r.rotation){
                        r.rotation=rate;
                        r.worst=rig.bones[joint].name+"@"+std::to_string(int(arm))+"/"+std::to_string(i);
                    }
                    r.speed=std::max(r.speed,distance);
                    if(rate>25||distance>.25f)r.snaps++;
                    if(rate>9||distance>.078f||offset>.002f){
                        out<<names[id]<<'\t'<<int(arm)<<'\t'<<i<<'\t'<<b.wave<<'\t'<<e.id<<'\t'
                           <<int(from)<<'\t'<<int(e.state)<<'\t'<<moves[int(e.move)]<<'\t'<<e.progress()<<'\t'
                           <<distance<<'\t'<<rig.bones[location].name<<'\t'<<rate<<'\t'<<rig.bones[joint].name
                           <<'\t'<<turn<<'\t'<<offset<<'\t'<<e.reaction.lift<<'\t'<<e.flash<<'\t'
                           <<e.feet.u<<'\t'<<e.feet.weight<<'\t'<<e.feet.pair<<'\t'<<e.heading().angle()<<'\n';
                    }
                }
                d.pose=pose;
            }
        }
    }
    for(int i=0;i<Nema;i++){
        const auto& r=results[i];
        game.check(r.count>0,"all combat rigs sampled during the descent");
        game.check(!r.snaps&&r.offset<.002f,"continuous joints and supported hips in combat");
        game.check(r.lowest>-.0001f&&r.lowest<10,"surface clearance in combat");
        log<<"Transitions "<<names[i]<<": "<<r.count<<" sampled, "<<r.snaps<<" large, "
           <<r.lowest*1000<<" mm floor, "<<r.offset*1000<<" mm offset, "<<r.speed*1000<<" mm peak tick, "<<r.rotation<<" deg at "<<r.worst<<"\n";
    }
    game.check(out.good()&&ground.good()&&framing.good(),"wrote cast transition logs");
}
}

void verifyCast(Presentation& game){
    std::ofstream out("cast-poses.tsv");
    out<<std::setprecision(9);
    std::ostringstream log;
    log<<std::fixed<<std::setprecision(3);
    int checked=0;
    for(const auto& page:bestiary::pages){
        auto& company=game.actors.company;
        if(!company.available(page.role))continue;
        ++checked;
        auto& rig=company.roles[page.role].rig;
        auto id=cast::names[page.role];
        log<<"Cast "<<id<<", "<<rig.bones.size()<<" joints, "<<rig.clips.size()<<" actions\n";
        for(int i=0;i<page.count();i++)game.check(rig.clip(page.moves[i].clip)!=nullptr,"unbound cast action");
        bool valid=true;
        for(auto& c:rig.clips){
            const unsigned steps=wi::arguments::HasArgument("--all-keys")?c.frames-1:8u;
            for(unsigned j=0;j<=steps;++j){
                const unsigned k=unsigned(std::round(float(c.frames-1)*j/steps));
                float phase=float(k)/(c.frames-1);
                cast::Pose p;
                rig.keyed(p,c,phase);
                auto emit=[&](const std::string& name,const Frame& f){
                    valid=valid&&rigid(f);
                    out<<id<<'\t'<<c.name<<'\t'<<k<<'\t'<<c.frames-1<<'\t'<<name;
                    for(P v:{f.o,f.y,f.z})out<<'\t'<<-v.x<<'\t'<<v.y<<'\t'<<v.z;
                    out<<'\n';
                };
                for(size_t b=0;b<rig.bones.size();++b)emit(rig.bones[b].name,p.world[b]);
                for(const auto& s:rig.sockets)emit("SOCKET_"+s.name,rig.socket(p,s.name));
            }
        }
        game.check(valid,"finite joint and attachment frames");
        testSkinning(game,page.role);
        if(rig.clip("Move"))testGait(game,rig,log);
        if(page.role<cast::Nema)testMotion(game,rig,log);
    }
    game.check(checked==cast::count&&out.good(),"loaded complete cast and pose output");
    if(wi::arguments::HasArgument("--cast-stress"))stressCast(game,log);
    game.report+=log.str();
}
}
