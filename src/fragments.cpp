#include "fragments.hpp"

namespace vow {
void Fragments::build(){
    const Paint black(0x282034,Armor),gold(0xebb669,Ingot),brass(0xa96337,Ingot);
    const Paint plate(0x443347,Armor),rim(0xe28838,Ingot),basalt(0x564653,Rock);
    for(int i=0;i<int(forms.size());i++){
        auto& form=forms[i];
        Shape m;
        // A section of a jar's gilded belt, a broken rim, a black-glazed
        // lower panel and a sliver of lamellar armour, respectively.
        switch(i){
        case 0:
            m.slab({{-.15f,-.068f,-.022f},{-.081f,.136f,-.022f},{.104f,.105f,-.022f},
                    {.137f,-.072f,-.022f},{.037f,-.159f,-.022f}},Z*.046f,black,.009f);
            m.slab({{-.138f,-.053f,.023f},{-.113f,.021f,.023f},{.113f,.021f,.023f},
                    {.121f,-.053f,.023f}},Z*.017f,brass,.005f);
            m.slab({{-.11f,.039f,.023f},{-.097f,.074f,.023f},{.104f,.074f,.023f},
                    {.109f,.039f,.023f}},Z*.015f,gold,.004f);
            break;
        case 1:
            m.slab({{-.159f,-.026f,-.035f},{-.106f,.05f,-.035f},{.112f,.05f,-.035f},
                    {.169f,.019f,-.035f},{.082f,-.05f,-.035f}},Z*.07f,brass,.009f);
            m.slab({{-.119f,.007f,.033f},{-.101f,.041f,.033f},{.107f,.041f,.033f},
                    {.14f,.007f,.033f}},Z*.011f,gold,.004f);
            break;
        case 2:
            m.slab({{-.124f,-.091f,-.024f},{-.099f,.047f,-.024f},{.042f,.151f,-.024f},
                    {.117f,-.026f,-.024f},{.06f,-.139f,-.024f}},Z*.048f,black,.009f);
            m.gem({-.039f,-.082f,.025f},{.021f,.112f,.025f},X*.04f,Z*.017f,brass,.56f);
            break;
        default:
            m.slab({{-.125f,-.082f,-.032f},{-.079f,.088f,-.032f},{.013f,.135f,-.032f},
                    {.101f,.105f,-.032f},{.119f,-.032f,-.032f},{.027f,-.129f,-.032f}},Z*.059f,basalt,.017f);
            m.slab({{-.117f,-.056f,.025f},{-.079f,.077f,.025f},{.011f,.12f,.025f},
                    {.089f,.103f,.025f},{.108f,-.01f,.025f}},Z*.02f,plate,.007f);
            m.gem({-.112f,-.05f,.046f},{.099f,-.008f,.046f},Y*.022f,Z*.017f,rim,.663f);
            break;
        }
        for(const auto& v:m.vertices){
            if(std::none_of(form.points.begin(),form.points.end(),[&](P p){return (v.p-p).len2()<1.e-10f;}))
                form.points.push_back(v.p);
            form.radius=std::max(form.radius,v.p.len());
        }
        form.mesh=m.bake("Fired clay and bronze");
    }
    for(auto& id:objects){
        id=instance(forms[0].mesh,{},false,"Fragment");
        stage().objects.GetComponent(id)->SetDynamic(true);
        stage().layers.GetComponent(id)->layerMask=2;
        show(id,false);
    }
}
void Fragments::reset(){
    for(auto& p:pool)p.remaining=0;
    cursor=0;
}

void Fragments::burst(const Signal& e,bool reduced){
    bool jar=e.type==Cue::Crush,ward=e.type==Cue::WardBreak;
    if(!jar&&!ward&&e.type!=Cue::Vanquish)return;
    const bool giant=e.kind==Kind::Titan||isGuardian(e.kind);
    int count=jar?10:ward?7:giant?6:3;
    if(reduced)count=jar?4:ward?2:1;
    float phase=dice.unit()*tau;
    for(int i=0;i<count;++i){
        auto& p=pool[cursor];
        cursor=(cursor+1)%int(pool.size());
        p={};
        p.form=jar?i%3:ward&&i%2?1:3;
        float a=phase+tau*i/count+dice.sym()*.116f;
        V n=dir(a);
        float height=jar?(p.form==1?.964f:p.form==2?.29f:.616f):
            dice.range(.51f,1.31f)*(e.kind==Kind::Hound?.715f:giant?1.43f:1.f);
        float radius=jar?(p.form==1?.21f:.343f):giant?.594f:.291f;
        p.center=lift(e.pos+n*radius,height);
        p.axes=yaw(a)*pitch(.36f*dice.sym())*roll(.263f*dice.sym());
        p.size=dice.range(.71f,1.02f)*(jar?1:giant?1.41f:ward?.94f:.82f);
        p.velocity=lift(n*dice.range(.82f,2.52f)+e.dir*dice.range(.31f,1.84f),dice.range(1.33f,3.8f));
        p.spin={dice.sym()*16.f,dice.sym()*22.f,dice.sym()*11.f};
        if(reduced){p.velocity*=.62f;p.spin*=.48f;}
        p.remaining=dice.range(.94f,1.32f);
        ++stats.count;
    }
}

// Evaluate the support mapping of the *actual* beveled mesh, including trim.
P Fragments::Piece::support(const Form& shape)const{
    const P down{-axes.x.y,-axes.y.y,-axes.z.y};
    auto it=std::max_element(shape.points.begin(),shape.points.end(),
        [&](P a,P b){return dot(a,down)<dot(b,down);});
    return axes.vec(*it)*scale();
}
void Fragments::advance(float dt,const Chamber& room){
    for(auto& p:pool){
        if(p.remaining<=0)continue;
        p.remaining-=dt;
        if(p.remaining<=0)continue;
        const auto& form=forms[p.form];
        if(p.sleeping){
            if(p.remaining<.236f)p.center.y=.005f-p.support(form).y;
            continue;
        }
        p.velocity.y-=17.9f*dt;
        p.velocity*=std::exp(-.51f*dt);
        p.center+=p.velocity*dt;
        p.axes=yaw(p.spin.y*dt)*pitch(p.spin.x*dt)*roll(p.spin.z*dt)*p.axes;
        p.spin*=std::exp(-.642f*dt);
        const float radius=form.radius*p.scale();
        V delta=room.resolve(p.center.flat(),radius)-p.center.flat();
        if(delta.len2()>1.e-10f){
            P n=lift(delta.unit());
            p.center+=lift(delta);
            p.velocity+=n*(-1.32f*std::min(0.f,dot(n,p.velocity)));
        }
        if(p.center.y>radius+.005f)continue;
        P contact=p.support(form);
        if(p.center.y+contact.y>.005f)continue;
        p.center.y=.005f-contact.y;
        // Resolve normal velocity at the contact, including angular motion.
        // Unit mass and a scalar inertia approximate these small tumbling chips.
        P lever=cross(contact,Y);
        float vn=p.velocity.y+dot(p.spin,lever);
        if(vn<0){
            float inertia=std::max(.00036f,radius*radius*.32f);
            float impulse=-(vn<-.75f?1.32f:1.f)*vn/(1+lever.len2()/inertia);
            p.velocity.y+=impulse;
            p.spin+=lever*(impulse/inertia);
            if(vn<-.75f)++stats.bounces;
        }
        p.spin*=.662f;p.velocity.x*=.723f;p.velocity.z*=.723f;
        if(p.velocity.len2()<.047f&&p.spin.len2()<.77f){
            p.sleeping=true;
            ++stats.slept;
        }
    }
}
void Fragments::submit(bool visible){
    int active=0;
    for(int i=0;i<int(pool.size());i++){
        auto& p=pool[i];
        auto& o=*stage().objects.GetComponent(objects[i]);
        bool draw=visible&&p.remaining>.002f;
        if(draw!=o.IsRenderable())show(objects[i],draw);
        if(!draw)continue;
        active++;
        o.meshID=forms[p.form].mesh;
        place(objects[i],move(p.center)*p.axes.scaled(p.scale()));
    }
    stats.peak=std::max(active,stats.peak);
}
bool Fragments::valid(bool visible)const{
    for(int i=0;i<int(pool.size());i++){
        const auto& p=pool[i];
        if(stage().objects.GetComponent(objects[i])->IsRenderable()!=(visible&&p.remaining>.002f))return false;
        if(p.remaining<=0)continue;
        if(!std::isfinite(p.center.len2())||!std::isfinite(p.spin.len2()))return false;
        if(p.center.y+p.support(forms[p.form]).y<.004f)return false;
        if(std::abs(dot(p.axes.x,cross(p.axes.y,p.axes.z))-1)>.0005f)return false;
    }
    return true;
}
}
