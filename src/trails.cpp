#include "actors.hpp"
#include "fx.hpp"

namespace vow {
void BladeTrail::build(){
    // A silk brush with a fine hot rim and striations that close up at the tip.
    constexpr int width=192,height=128;
    std::array<wi::Color,width*height> brush;
    for(int y=0;y<height;++y)for(int x=0;x<width;++x){
        float u=float(x)/(width-1),v=float(y)/(height-1);
        auto line=[&](float a,float w){return std::exp(-sq((v-a)/w));};
        float edge=line(.064f,.028f);
        float fibre=line(.14f+.26f*sq(1-u),.014f)+line(.062f+.749f*(1-u),.009f);
        float body=std::exp(-v*4.85f)*smooth(v*33);
        float fade=(.78f+.15f*std::cos(v*77+u*7))*(1-sq(v));
        float a=sat(.71f*edge+.84f*body+.268f*fibre*fade);
        brush[y*width+x]=wi::Color(255,255,255,uint8_t(255*a));
    }
    wi::texturehelper::CreateTexture(veil.texture,brush.data(),width,height);
    for(auto* t:{&veil,&thread}){
        t->points.reserve(36);
        t->subdivision=4;
        t->depth_soften=.095f;
        t->blendMode=wi::enums::BLENDMODE_ADDITIVE;
    }
}

void BladeTrail::sweep(const Hero& h,Arm weapon,P center,P tip,bool mild){
    const int combo=h.combo;
    const float p=h.progress();
    const bool spin=combo==3,backhand=combo==2;
    if(h.act!=Act::Swing||p>.804f||p<.056f||(weapon==Arm::Meridian&&!spin)){
        count=0;return;
    }
    if(lastCut!=combo||style!=weapon||(count&&(path[count-1].phase>p||
       (center-path[count-1].center).len2()>9)))count=0;
    lastCut=combo;style=weapon;

    // Record the actual blade tip after the wrist solve. Hit-stop and pause
    // must not add duplicates to the centripetal spline.
    const float end=spin?.514f:.478f;
    if(!count&&p>.119f){
        // A low frame rate can skip the first sample. Reconstruct the missing
        // wind-up relative to the live weapon, then switch to captured positions.
        float angle=cutAngle(combo,cutProgress(combo,p));
        for(int i=0;i<8;i++){
            float phase=mix(.085f,std::min(p,end),i/8.f);
            float delta=cutAngle(combo,cutProgress(combo,phase))-angle;
            path[count++]={center+yaw(delta).vec(tip-center),center,phase};
        }
    }
    if(count==0||(p-path[count-1].phase>.003f&&path[count-1].phase<end)){
        if(count==int(path.size())){
            std::move(path.begin()+1,path.end(),path.begin());--count;
        }
        path[count++]={tip,center,p};
    }
    if(count<2)return;
    const float tail=std::max(.084f,p-(spin?.264f:.303f));
    const float head=path[count-1].phase;
    if(head<=tail+.009f)return;
    const fx::Ink tint=weapon==Arm::Meridian?fx::Ink{2.56f,.74f,6.24f,1}:
                       weapon==Arm::Talons?fx::Ink{6.62f,.161f,1.36f,1}:fx::Ink{.17f,3.98f,3.42f,1};
    float intensity=sat((.765f-p)*4.5f)*(mild?.58f:1);
    veil.Clear();thread.Clear();
    veil.texMulAdd=backhand?XMFLOAT4{1,-1,0,1}:XMFLOAT4{1,1,0,0};
    int j=1;
    P previous{};
    for(int i=0;i<=26;i++){
        float f=i/26.f,phase=mix(tail,head,f);
        while(j<count-1&&path[j].phase<phase)++j;
        const auto& a=path[j-1];const auto& b=path[j];
        const float u=sat((phase-a.phase)/(b.phase-a.phase));
        const P dir1=a.tip-a.center,dir2=b.tip-b.center;
        // Interpolate around the fighter so a fast finisher never cuts a
        // chord across the body even at 30 Hz.
        const float angle=dir1.flat().angle()+wrapAngle(dir2.flat().angle()-dir1.flat().angle())*u;
        P radial=lift(dir(angle));
        float radius=mix(dir1.flat().len(),dir2.flat().len(),u);
        P point=mix(a.center,b.center,u)+radial*radius;
        point.y=mix(a.tip.y,b.tip.y,u);
        if(i&&(point-previous).len2()<.000023f)continue;
        float brightness=std::sqrt(f)*intensity;
        float size=radius*(.022f+.182f*f)*sat(2.42f*(1-tail));
        veil.AddPoint(xyz(point-radial*(size*.854f)),size,fx::alpha(tint,brightness),{0,0,0,1});
        thread.AddPoint(xyz(point),.006f+.025f*f,{2.07f,1.56f,.75f,brightness*.76f});
        previous=point;
    }
    if(fx::submit&&veil.points.size()>=3){
        wi::renderer::DrawTrail(&veil);
        wi::renderer::DrawTrail(&thread);
    }
}
}
