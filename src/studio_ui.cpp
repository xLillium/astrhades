#include "studio_render.hpp"
#include <cstdio>
#include <sstream>
#include <cctype>

namespace vow::studio {
namespace {
using U=Tool;
using Art=GameUI::Art;
using namespace wi::font;
constexpr auto leftAlign=WIFALIGN_LEFT,rightAlign=WIFALIGN_RIGHT;
constexpr Hue ink=0x080b12, panel=0x10141f, plate=0x171d29, divider=0x303743;
constexpr Hue paper=0xfff2d6,white=0xf8f8fb,faint=0x929eaf,light=0xc4cdd9;
constexpr Hue bronze=0x997348,gold=0xf2c178,gilt=0xffdfa0,mint=0x72eacb,rose=0xff8370;
constexpr const char* tabs[]={"Motion","Actions","Skills","Source"};
constexpr const char* views[]={"Front","3/4","Side","Back","Top"};
constexpr const char* rates[]={"0.1x","0.25x","0.5x","1x","1.5x","2x"};
constexpr const char* groups[]={"All powers","Invocations","Flame","Rime","Storm","Grove","Dusk",
                                "Sun","Bonds","Keepsakes","Masteries"};
std::string caps(std::string s){
    for(auto& c:s)c=char(std::toupper(static_cast<unsigned char>(c)));
    return s;
}
std::string digits(float n,int places=2){
    char label[32];std::snprintf(label,sizeof label,"%.*f",places,n);
    return label;
}
std::string number(int n,int width=2){
    char label[24];std::snprintf(label,sizeof label,"%0*d",width,n);
    return label;
}
wi::Color paint(Hue hue,float a=1.f){
    return {uint8_t(hue>>16),uint8_t(hue>>8),uint8_t(hue),uint8_t(255*sat(a))};
}
Hue beatColor(Beat b){
    return b==Beat::Power?0xc0adff:b==Beat::Finish?0xff9273:b==Beat::Release?gold:
        b==Beat::Contact?rose:b==Beat::Recovery?mint:b==Beat::Motion?0xb5c9e6:paper;
}
struct Canvas {
    const Desk& d;
    const GameUI& ui;
    wi::graphics::CommandList cmd;
    const Layout& l;
    float w,h,s,L,R,B,mx,my;
    bool pad;
    Canvas(const Desk& desk,const Presentation& game,wi::graphics::CommandList list)
        :d(desk),ui(game.ui),cmd(list),l(d.layout),w(l.w),h(l.h),s(l.s),L(l.left),R(l.right),B(l.base),
        mx(w*.5f),my(h*.5f),pad(game.device.usePad){}
    void rect(float x,float y,float a,float b,Hue c,float alpha=1,float angle=0,float rounding=0)const{
        if(a<=.01f||b<=.01f||alpha<=.001f)return;
        wi::image::Params p;
        p.pos={x*s,y*s,0};p.pivot={.5f,.5f};p.siz={a*s,b*s};p.color=paint(c,alpha);
        p.rotation=angle;
        if(rounding>0){
            p.enableCornerRounding();
            for(auto& pt:p.corners_rounding){pt.radius=rounding*s;pt.segments=7;}
        }
        wi::image::Draw(nullptr,p,cmd);
    }
    void fill(Box a,Hue c,float alpha=1,float radius=0)const{rect(a.cx(),a.cy(),a.w,a.h,c,alpha,0,radius);}
    void rim(Box a,Hue c,float alpha=1,float b=1)const{
        rect(a.cx(),a.y+b*.5f,a.w,b,c,alpha);
        rect(a.cx(),a.bottom()-b*.5f,a.w,b,c,alpha);
        rect(a.x+b*.5f,a.cy(),b,a.h,c,alpha);
        rect(a.right()-b*.5f,a.cy(),b,a.h,c,alpha);
    }
    void grad(Box a,Hue c,float start,float end=0.f,bool down=false)const{
        if(a.w<.01f||a.h<.01f)return;
        wi::image::Params p;
        // Wicked's image gradient changes RGB, but leaves texture alpha alone.
        // Fade with the game's white-to-transparent opacity ramp.
        p.pos={a.cx()*s,a.cy()*s,0};p.pivot={.5f,.5f};
        p.siz=down?XMFLOAT2{a.w*s,a.h*s}:XMFLOAT2{a.h*s,a.w*s};
        p.rotation=(down?0.f:-pi*.5f)+(end>start?pi:0.f);
        p.color=paint(c,std::max(start,end));p.sampleFlag=wi::image::SAMPLEMODE_CLAMP;
        wi::image::Draw(ui.texture(Art::Shade),p,cmd);
    }
    void diamond(float x,float y,float size,Hue c,float a=1)const{rect(x,y,size,size,c,a,pi/4);}
    void line(float x,float y,float x2,float y2,Hue c,float width=1.6f,float alpha=1)const{
        float a=x2-x,b=y2-y;
        rect((x+x2)*.5f,(y+y2)*.5f,std::sqrt(a*a+b*b)+width*.45f,width,c,alpha,std::atan2(b,a));
    }
    void tip(float x,float y,float k,Hue c,bool vertical=false)const{
        if(vertical){
            line(x-std::abs(k),y-k*.5f,x,y+k*.5f,c,2);
            line(x,y+k*.5f,x+std::abs(k),y-k*.5f,c,2);
        }else{
            line(x-k*.5f,y-std::abs(k),x+k*.5f,y,c,2);
            line(x+k*.5f,y,x-k*.5f,y+std::abs(k),c,2);
        }
    }
    void playIcon(float x,float y,float depth,Hue c)const{
        wi::image::Params p;
        p.pos={(x-depth*.42f)*s,(y-depth*.56f)*s,0};
        p.siz={depth*s,depth*1.12f*s};
        p.corners[1].y=.482f;p.corners[3].y=.518f;
        p.color=paint(c);wi::image::Draw(nullptr,p,cmd);
    }
    void art(Art id,Box a,float alpha=1,Hue c=0xffffff,XMFLOAT4 crop={})const{
        if(!ui.art[id].IsValid())return;
        wi::image::Params p;
        p.pos={a.x*s,a.y*s,0};p.pivot={0,0};p.siz={a.w*s,a.h*s};
        p.color=paint(c,alpha);
        p.sampleFlag=wi::image::SAMPLEMODE_CLAMP;
        if(crop.z>0)p.enableDrawRect(crop);
        wi::image::Draw(ui.texture(id),p,cmd);
    }
    void aura(float x,float y,float size,Hue c,float opacity)const{
        art(Art::Aura,{x-size*.5f,y-size*.5f,size,size},opacity,c);
    }
    void text(const std::string& str,float x,float y,float size,Hue c,Alignment align=WIFALIGN_CENTER,
              float tracking=0,bool serif=false,float opacity=1)const{
        if(str.empty())return;
        Params p(std::round(x*s),std::round(y*s),int(std::round(size*s*(serif?1.01f:1.115f))),align,WIFALIGN_CENTER,paint(c,opacity),paint(0x04040d,.68f*opacity));
        p.style=serif?ui.display:ui.body;p.spacingX=tracking*s;p.shadow_offset_y=c==ink?0.f:1.f*s;
        if(c==ink)p.shadowColor=paint(ink,0);
        p.shadow_softness=.139f;p.shadow_bolden=.13f;
        wi::font::Draw(str,p,cmd);
    }
    float width(const std::string& str,float size,bool serif=false,float tracking=0)const{
        Params p;
        p.style=serif?ui.display:ui.body;p.size=int(std::round(size*s*(serif?1.01f:1.115f)));p.spacingX=tracking*s;
        return wi::font::TextWidth(str,p)/s;
    }
    std::string fit(std::string str,float size,float limit)const{
        if(width(str,size)<=limit)return str;
        while(str.size()&&width(str+"...",size)>limit){
            while(!str.empty()&&(str.back()&0xc0)==0x80)str.pop_back();
            if(!str.empty())str.pop_back();
        }
        return str+"...";
    }
    // Measure the exact lines used for the note plate and the editor. A long
    // bone name, pasted identifier or unspaced language can break at glyphs.
    std::vector<std::string> wrap(const std::string& str,float size,float limit)const{
        std::istringstream input(str);
        std::string word,line;
        std::vector<std::string> lines;
        auto flush=[&](){if(!line.empty())lines.push_back(line);line.clear();};
        while(input>>word){
            if(!line.empty()&&width(line+" "+word,size)>limit)flush();
            if(width(word,size)<=limit){
                if(!line.empty())line+=' ';
                line+=word;
                continue;
            }
            for(size_t start=0,end;start<word.size();start=end){
                end=start+1;
                while(end<word.size()&&(word[end]&0xc0)==0x80)++end;
                auto next=word.substr(start,end-start);
                if(width(line+next,size)>limit)flush();
                line+=next;
            }
        }
        flush();
        return lines;
    }
    void paragraph(const std::string& str,float x,float y,float limit,float size,Hue c,int rows=4)const{
        auto lines=wrap(str,size,limit);
        for(int i=0;i<rows&&i<int(lines.size());i++){
            if(i==rows-1&&int(lines.size())>rows)lines[i]=fit(lines[i]+"...",size,limit);
            text(lines[i],x,y+i*size*1.17f,size,c,leftAlign);
        }
    }
    bool hot(U t,int n=0)const{return d.hover.action==t&&d.hover.index==n;}
    void small(const std::string& label,float x,float y,Hue c=faint,Alignment a=leftAlign)const{
        text(label,x,y,14,c,a,1.7f);
    }
    void tab(Box b,const std::string& label,bool on,bool focus,float size=17)const{
        fill(b,on?0x463526:focus?0x263044:0x151b27,1,3);
        if(on||focus){
            rim(b,on?bronze:0x5c6982,.84f);
            if(on)rect(b.cx(),b.bottom()-1,b.w,2,gold);
        }
        text(label,b.cx(),b.cy()-.5f,size,on?gilt:focus?white:light);
    }
    void button(Box b,const std::string& label,bool bright=false,bool focus=false,float size=17)const{
        if(bright){
            fill(b,focus?gilt:gold,1,4);
            text(label,b.cx(),b.cy(),size,ink);
        }else{
            fill(b,focus?0x30394b:plate,1,4);
            if(focus)rim(b,gold,.67f);
            text(label,b.cx(),b.cy(),size,focus?gilt:light);
        }
    }
    void key(float x,float y,float w,const std::string& str,Hue c)const{
        rect(x,y,w,24,0x151a25,1,0,3);
        rim({x-w*.5f,y-12,w,24},0x3c4656);
        text(str,x,y,15,c);
    }
    void toggle(Box b,const char* name,bool on,bool focus)const{
        if(focus||on)fill(b,focus?0x293443:0x18202d,1,3);
        const float u=b.x+16;
        const Hue c=on?mint:focus?gilt:faint;
        rect(u,b.cy(),12,12,c,1,0,2);
        rect(u,b.cy(),9,9,on?c:plate,1,0,1);
        if(on){
            line(u-3,b.cy(),u-.65f,b.cy()+2.1f,ink,1.82f);
            line(u-.65f,b.cy()+2.1f,u+3.1f,b.cy()-2.35f,ink,1.82f);
        }
        text(name,b.x+29,b.cy(),17,on?white:focus?paper:light,leftAlign);
    }
    void head()const;
    void roster()const;
    void viewport()const;
    void gallery()const;
    void inspector()const;
    void timeline()const;
    void rig()const;
    void annotation()const;
    void reference()const;
    void overlays()const;
    void hint()const;
};

void Canvas::head()const{
    fill({0,0,w,l.top},0x0c101a);
    rect(mx,l.top-.65f,w,1.3f,0x443a34);
    rect(L,l.top*.5f,1.2f,36,divider);
    rect(w-445,l.top*.5f,1.2f,33,divider);
    const auto& desc=ui.texture(Art::Mark)->GetDesc();
    art(Art::Mark,{L*.5f-47,3,94,34},1,0xffffff,
        {desc.width*.266f,0,desc.width*.468f,desc.height*.262f});
    text("ASHEN VOW",L*.5f-43,51,19,paper,WIFALIGN_CENTER,.85f,true);
    text("STUDIO",L*.5f+70,51,15,gold,WIFALIGN_CENTER,1.5f);
    rect(L*.5f+28,51,1.1f,16,bronze);
    for(auto& q:d.buttons){
        if(q.overlay)continue;
        Box b=q.rect;
        bool f=hot(q.action,q.index);
        Hue c=f?gilt:light;
        float x=b.cx(),y=b.cy();
        switch(q.action){
        case U::Grid:if(f)rect(x,l.top-2,b.w-12,2,gold);break;
        case U::Find:
            if(f)fill(b,plate,1,4);
            rect(x-2,y-2,16,16,c,1,0,9);rect(x-2,y-2,12.4f,12.4f,f?plate:0x0c101a,1,0,7);
            line(x+3,y+3,x+10,y+10,c,2.1f);
            break;
        case U::Stage:tab(b,"Stage",!d.arena,f);break;
        case U::Arena:tab(b,"Arena",d.arena,f);break;
        case U::Rig:toggle(b,"Rig",d.rig,f);break;
        case U::VFX:toggle(b,"VFX",d.fx,f);break;
        case U::Solo:toggle(b,"Solo",d.solo,f);break;
        case U::Sound:toggle(b,"Sound",d.sound,f);break;
        case U::Help:
            if(f)fill(b,plate,1,4);
            rect(x,y,24,24,c,1,0,12);rect(x,y,21,21,ink,1,0,11);text("?",x,y,19,c);break;
        case U::Clean:
            if(f)fill(b,plate,1,4);
            for(float i:{1.f,-1.f})for(float j:{1.f,-1.f}){
                rect(x+10*i,y+4.9f*j,2,7,c);
                rect(x+7.64f*i,y+7.5f*j,6.6f,2,c);
            }
            break;
        case U::History:
            if(f)fill(b,plate,1,4);
            rim({x-10,y-6,21,15},c,1,1.64f);
            rect(x-5,y-8,9,3,c);rect(x,y-1,15,1.5f,c,.78f);
            break;
        case U::Copy:button(b,"Copy cue",false,f);break;
        case U::Note:button(b,"+ Note",false,f);break;
        case U::Save:{
            fill(b,f?gilt:gold,1,4);
            float a=b.x+20;
            rim({a-9,y-6,18,13},ink,1,1.78f);rect(a,y-7,8,2.4f,ink);
            rect(a,y,7,7,ink,1,0,4);rect(a,y,4.2f,4.2f,f?gilt:gold,1,0,3);
            text("Save frame",x+12,y,17,ink);break;
        }
        default:break;
        }
    }
}
void Canvas::roster()const{
    fill({0,l.top,L,l.viewport.h},panel);
    grad({L-18,l.top,18,l.viewport.h},ink,0,.39f);
    rect(L-.5f,l.viewport.cy(),1,l.viewport.h,divider);
    for(auto& q:d.buttons)if(q.action==U::Actor){
        int i=q.index;
        const auto& a=bestiary::pages[std::max(0,i-1)];
        Box b=q.rect;
        if(i==0||i==1||i==4||i==10){
            const char* heading=!i?"HERO":i==1?"GUARDIANS":i==4?"CREATURES":"TRAVELERS";
            small(heading,21,b.y-16);
            const float edge=width(heading,14,false,1.7f)+34;
            line(edge,b.y-15,L-22,b.y-15,divider,1);
        }
        const bool current=i==d.actor;
        bool focus=hot(U::Actor,i);
        const Hue tint=current?gilt:focus?white:light;
        const Hue hue=i?a.color:mint;
        if(current||focus){
            fill(b,current?0x292527:0x1b2432,1,3);
            grad(b,current?0x865126:hue,current?.49f:.145f);
            rect(b.x+1.5f,b.cy(),3,b.h-2,current?gold:hue);
            if(current)diamond(b.right()-20,b.cy(),7,gold);
        }
        float side=std::min(b.h-6,49.f);
        Box tile{b.x+10,b.cy()-side*.5f,side,side};
        if(!i){fill(tile,ink,1,3);art(Art::Portrait,tile);}
        else art(Art::Bestiary,tile,current||focus?1:.86f,0xffffff,{float((i-1)%4*256+3),float((i-1)/4*256+3),250,250});
        rim(tile,current?gold:focus?hue:0x455065,current?1:.7f);
        text(i?a.name:"Hero",tile.right()+13,b.cy(),20,tint,leftAlign);
    }
}
void Canvas::rig()const{
    if(!d.rig)return;
    for(size_t i=0;i<d.parent.size();i++){
        const int parent=d.parent[i];
        if(parent<0||parent>=int(d.parent.size())||int(i)==parent)continue;
        V a=d.jointScreen[i],b=d.jointScreen[parent];
        if((a-b).len()>h*3)continue;
        line(a.x,a.z,b.x,b.z,ink,4,.86f);
        line(a.x,a.z,b.x,b.z,int(i)==d.hoveredJoint?gilt:mint,2,.97f);
    }
    for(size_t i=0;i<d.jointScreen.size();i++){
        V v=d.jointScreen[i];
        if(!l.viewport.contains(v))continue;
        bool focus=int(i)==d.hoveredJoint;
        diamond(v.x,v.z,focus?12.f:6.f,ink);
        diamond(v.x,v.z,focus?9.f:4.f,focus?gold:paper);
    }
    if(!d.saving&&d.hoveredJoint>=0&&d.popup==Popup::None&&d.drag==Drag::None){
        auto label=d.boneNames[d.hoveredJoint];
        float a=width(label,18)+26,x=std::clamp(d.mouse.x+a*.5f+13,L+a*.5f,R-a*.5f);
        float y=d.mouse.z-29;
        rect(x,y,a,34,ink,1,0,3);text(label,x,y,18,gold);
    }
}
void Canvas::annotation()const{
    if(d.grid)return;
    V p=d.point();
    if(d.saving&&!d.savedNote.empty()){
        float boxW=std::min(w-100.f,796.f);
        const auto lines=wrap(d.savedNote,18,boxW-48);
        const float barH=62.f+lines.size()*21.1f;
        float y=d.marked&&p.z>h*.78f?15.f:h-barH-19;
        Box panel{(w-boxW)*.5f,y,boxW,barH};
        fill(panel,ink,.93f,6);
        rect(panel.x+2,panel.cy(),4,panel.h,gold);
        text(fit(d.label(),19,panel.w-44),panel.x+23,y+24,19,gilt,leftAlign);
        for(size_t i=0;i<lines.size();++i)
            text(lines[i],panel.x+23,y+55+i*21.1f,18,white,leftAlign);
    }
    if(!d.marked)return;
    if(p.x<0||p.x>w||p.z<0||p.z>h)return;
    for(int k=0;k<4;k++){
        V dirXZ=dir(.5f*pi*k);
        V a=p+dirXZ*14,b=p+dirXZ*24;
        line(a.x,a.z,b.x,b.z,ink,5);
        line(a.x,a.z,b.x,b.z,gold,2.1f);
        V prev=p+dirXZ.rot(.236f)*16;
        for(int i=1;i<=9;i++){
            V v=p+dirXZ.rot(.236f+i*.122f)*16;
            line(prev.x,prev.z,v.x,v.z,ink,5);
            line(prev.x,prev.z,v.x,v.z,gilt,2.54f);
            prev=v;
        }
    }
}
void Canvas::reference()const{
    if(!d.comparing||!d.still.IsValid())return;
    // The full-resolution reference comes from a normal viewport capture.
    // Preserve its aspect if the window changed since the review.
    const auto& tex=d.still.GetTexture();
    const float cut=d.seam(),height=h;
    const auto& src=tex.GetDesc();
    const float ratio=src.height/height;
    if(ratio<=0)return;
    const float span=src.width/ratio;
    const float x=std::max(L,mx-span*.5f),edge=std::min(cut,mx+span*.5f);
    if(edge>x){
        wi::image::Params p;
        p.pos={x*s,l.top*s,0};
        p.siz={(edge-x)*s,l.viewport.h*s};
        p.pivot={0,0};
        p.sampleFlag=wi::image::SAMPLEMODE_CLAMP;
        p.enableDrawRect({(x-mx+span*.5f)*ratio,l.top*ratio,(edge-x)*ratio,l.viewport.h*ratio});
        wi::image::Draw(&tex,p,cmd);
    }
    const bool focus=hot(U::Divider)||d.drag==Drag::Compare;
    rect(cut,l.viewport.cy(),4,l.viewport.h,ink,.71f);
    rect(cut,l.viewport.cy(),1.7f,l.viewport.h,focus?gilt:gold);
    rect(cut,l.viewport.cy(),38,38,focus?gilt:gold,1,0,20);
    tip(cut-7,l.viewport.cy(),-5,ink);tip(cut+7,l.viewport.cy(),5,ink);
    if(cut-L>107){
        std::string label=fit(d.reference.title,16,std::min(cut-L-94,474.f));
        if(cut-L<184)label.clear();
        float extent=label.empty()?82.f:92.f+width(label,16);
        rect(L+14+extent*.5f,B-89,extent,32,ink,.94f,0,3);
        small("SAVED",L+27,B-89,gold);
        if(!label.empty())text(label,L+92,B-89,16,paper,leftAlign);
    }
    if(R-cut>96){
        rect(R-51,B-89,62,32,ink,.94f,0,3);
        small("LIVE",R-51,B-89,mint,WIFALIGN_CENTER);
    }
}
void Canvas::viewport()const{
    // Edge lighting leaves the center of the image ungraded for review.
    grad({L,l.top,R-L,110},ink,.83f,0,true);
    grad({L,B-99,R-L,99},ink,0,.93f,true);
    grad({L,l.top,40,B-l.top},ink,.4f);
    grad({R-40,l.top,40,B-l.top},ink,0,.4f);
    float x=L+26,y=l.top+35;
    text(d.name(),x,y,36,paper,leftAlign,.55f,true);
    std::string kind=d.scene().playsHero()&&d.actor?std::string("KEEPSAKE  /  ")+caps(aspect(d.scene().weapon(d.arm)).name):d.title();
    small(kind,x,y+28,d.color());
    for(auto& q:d.buttons){
        if(q.overlay)continue;
        Box b=q.rect;
        bool f=hot(q.action,q.index);
        switch(q.action){
        case U::Camera:{
            Lens view;view.preset(q.index);
            bool on=std::abs(wrapAngle(view.yaw-d.lens.yaw))<.035f&&std::abs(view.tilt-d.lens.tilt)<.035f;
            tab(b,views[q.index],on,f,15);break;
        }
        case U::Reset:button(b,"Reset",false,f,16);break;
        case U::View:{
            bool on=d.popup==Popup::View||d.pass!=Pass::Shaded;
            fill(b,on?0x463526:f?0x263044:0x151b27,1,3);
            rim(b,on?bronze:divider,1);
            text(passNames[int(d.pass)],b.cx()-8,b.cy(),16,on?gilt:white);
            tip(b.right()-16,b.cy(),d.popup==Popup::View?5.f:-5.f,gold,true);break;
        }
        case U::Auto:tab(b,"Rotate",d.lens.spin,f,16);break;
        case U::Compare:tab(b,"Compare",d.comparing,f,16);break;
        case U::Follow:tab(b,"Follow",d.lens.follow,f,16);break;
        case U::ZoomIn:case U::ZoomOut:
            button(b,q.action==U::ZoomIn?"+":"-",false,f,23);break;
        default:break;
        }
    }
    text(number(int(std::lround(100*d.lens.zoom)),1)+"%",R-87,B-36,16,paper);
    if(!d.toastTime){
        const float start=L+(d.scene().single()?331.f:415.f),end=R-160;
        std::string hint=d.comparing?"Drag divider     /     C   Close":pad?"Right stick   Orbit      LT / RT   Zoom":"Drag   Orbit      Right drag   Pan      Wheel   Zoom";
        if(width(hint,16)>end-start)hint="Drag to orbit      Wheel to zoom";
        text(hint,(start+end)*.5f,B-35,16,light);
    }
}

void Canvas::inspector()const{
    const auto& c=d.scene();
    const float start=R+21,edge=w-20,width=edge-start;
    fill({R,l.top,w-R,l.viewport.h},panel);
    rect(R+.5f,l.viewport.cy(),1,l.viewport.h,divider);
    small("TAKES",start,l.top+25,light);
    text(number(d.focused()+1)+"  /  "+number(int(d.list.size())),start+70,l.top+25,16,faint,leftAlign);
    if(d.shelf==Shelf::Source){
        small("NATIVE SCENE",start,l.top+118);
        text(std::to_string(HeroRig::sourceCount)+" clips",edge,l.top+118,16,gold,rightAlign);
    }
    for(auto& q:d.buttons){
        int i=q.index;
        bool f=hot(q.action,i);
        Box b=q.rect;
        switch(q.action){
        case U::Category:tab(b,tabs[i],i==int(d.shelf),f,d.actor?17.f:16.f);break;
        case U::Weapon:{
            const auto& title=aspect(Arm(i));
            bool on=i==int(c.weapon(d.arm));
            fill(b,ink);
            art(Art::Arms,b,on?.63f:f?.52f:.29f,0xffffff,{float(i*512+7),306,498,252});
            rect(b.cx(),b.cy(),b.w,b.h,ink,.49f);
            text(i==1?"Talons":title.name,b.cx(),b.cy(),17,on?paper:f?white:light);
            rim(b,on?title.color:f?gold:divider,.88f,on?1.8f:1.f);
            break;
        }
        case U::Filter:
            fill(b,f?divider:plate,1,3);
            if(i==1){
                text(groups[d.filter],b.x+10,b.cy(),16,paper,leftAlign);tip(b.right()-14,b.cy(),4.3f,light);
            }else tip(b.cx(),b.cy(),-4.3f,light);
            break;
        case U::Action:{
            const auto& a=d.choices[i];
            bool current=i==d.item;
            Hue mark=current?gold:f?paper:0x798399;
            if(current||f){
                fill(b,current?0x2d2726:0x202838,1,3);
                if(current){
                    grad(b,0x765633,.39f);
                    rect(b.x+1.6f,b.cy(),3,b.h-1,gold);
                }
            }
            if(a.type==ShotType::Call||a.type==ShotType::Gift){
                House h=a.type==ShotType::Call?House(a.index):giftInfo(a.gift()).house;
                Hue accent=patron(h).color;
                diamond(b.x+19,b.cy(),12,accent);
                diamond(b.x+19,b.cy(),9,ink);
                diamond(b.x+19,b.cy(),a.type==ShotType::Call?6.f:4.f,accent);
            }else if(current&&d.tr.running){
                for(int k=-1;k<=1;k++){
                    float a=4+5*std::abs(std::sin(d.elapsed*7.f+k*1.3f));
                    rect(b.x+19+k*4.5f,b.cy(),2.3f,a*1.84f,gold);
                }
            }else playIcon(b.x+18,b.cy(),10,mark);
            text(fit(a.label,18,b.w-100),b.x+36,b.cy(),18,current?gilt:f?white:light,leftAlign);
            text(digits(a.seconds)+"s",b.right()-10,b.cy(),15,current?gold:f?light:faint,rightAlign);
            break;
        }
        case U::Up:case U::Down:{
            if(f)fill(b,plate,1,3);
            bool more=q.action==U::Up?d.offset>0:d.offset+d.shown()<int(d.list.size());
            tip(b.cx(),b.cy(),q.action==U::Up?-5.f:5.f,more?(f?gold:light):divider,true);break;
        }
        default:break;
        }
    }
    if(int(d.list.size())>d.shown()){
        const float h=l.entry*d.shown()-5;
        const float q=h/d.list.size();
        rect(w-11,l.listY+h*.5f,3,h,divider);
        rect(w-11,l.listY+q*(d.offset+.5f*d.shown()),3,q*d.shown(),gold,.85f);
    }
    const float y=B-195;
    fill({R+1,y,w-R-1,B-y},0x0d111b);
    rect((R+w)*.5f,y,w-R,1,divider);
    grad({R+1,y+1,w-R-1,74},d.color(),.061f,0,true);
    small(caps(c.group()),start,y+25,d.color());
    text(c.label,start,y+55,this->width(c.label,24,true)<width?24.f:21.f,paper,leftAlign,0,true);
    paragraph(c.detail,start,y+88,width,17,light);
    const auto& battle=d.tape.at(d.tr.frame);
    if(c.single()){
        small(c.source()?"AUTHORED":"IN GAME",start,B-21);
        text(digits(d.tape.span())+" s",edge,B-21,16,light,rightAlign);
    }else if(c.playsHero()&&c.shelf!=Shelf::Motion){
        text(std::to_string(battle.hero.hp)+" HP",start,B-21,16,light,leftAlign);
        if(c.gift()==Gift::Zeal||c.type==ShotType::Call)
            text(std::to_string(int(battle.charge))+"% charge",edge,B-21,16,mint,rightAlign);
        else if(c.gift()==Gift::Toll)text(std::to_string(battle.gold)+" gold",edge,B-21,16,gold,rightAlign);
        else if(c.gift()==Gift::HighWind)text(digits(battle.hero.dodge,1)+" dashes",edge,B-21,16,mint,rightAlign);
        else text(std::to_string(battle.hits)+" hits  /  "+std::to_string(battle.damageDealt)+" damage",edge,B-21,16,gold,rightAlign);
    }else{
        static constexpr const char* states[]={"ARRIVAL","TRACKING","WINDUP","RUSH","RECOVERY","FLINCH","DEFEATED"};
        auto& e=battle.foes[0];
        small(c.playsHero()?"GROUND SPEED":states[int(e.state)],start,B-21);
        if(c.playsHero())text(digits(battle.hero.groundSpeed.len())+" m/s",edge,B-21,16,mint,rightAlign);
        else text(e.alive()?digits(e.time)+" s":"",edge,B-21,16,mint,rightAlign);
    }
}
void Canvas::timeline()const{
    const auto& tr=d.tr;
    const auto& tape=d.tape;
    const auto& b=l.timeline;
    const auto head=d.scrubX(tr.frame);
    fill({0,B,w,h-B},0x0c101a);
    rect(mx,B,w,1.3f,0x554331);
    rect(L,B+64,1,83,divider);rect(R,B+64,1,83,divider);
    float y=b.y+31;
    const float start=d.scrubX(tr.first),end=d.scrubX(tr.last);
    const float ratio=(b.w/tape.span());
    const int step=ratio<138?120:ratio<303?60:ratio<512?30:12;
    const bool trimmed=tr.first||tr.last<tape.last;
    if(trimmed){
        rect((start+end)*.5f,y,end-start,36,gold,.099f);
        for(auto x:{start,end})rect(x,y,2,38,gold);
    }
    rect(b.cx(),y,b.w,5,0x354052,1,0,2);
    rect((b.x+head)*.5f,y,head-b.x,5,gold,.89f,0,2);
    for(int n=0;n<=tape.last;n+=step/6){
        float x=d.scrubX(n);
        bool major=n%step==0;
        rect(x,y-9.5f,1,major?13.f:6.f,major?0x707c90:divider);
        if(major&&x<b.right()-12)text(digits(n*tick,step>=60?1:2),x,y-34,14,faint);
    }
    for(int i=0;i<int(tape.marks.size());++i){
        auto& mark=tape.marks[i];
        float x=d.scrubX(mark.frame);
        diamond(x,y-13,hot(U::Mark,i)?11.f:8.f,ink);
        diamond(x,y-13,hot(U::Mark,i)?9.f:6.f,beatColor(mark.beat));
    }
    if(hot(U::Timeline)){
        float x=std::clamp(d.mouse.x,b.x,b.right());
        rect(x,y,1.6f,19,white,.6f);
        int n=int(std::lround((x-b.x)/b.w*tape.last));
        rect(x,y-37,64,26,ink);text("f"+number(n),x,y-37,16,paper);
    }
    rect(head,y-2,2.1f,38,paper);
    diamond(head,y+13,11,paper);diamond(head,y+13,6,gold);
    text("f "+number(tr.frame,3)+"  /  "+number(tape.last,3),L*.5f,B+98,20,paper);
    text(digits(tr.frame*tick,3)+" s",R-32,B+102,20,paper,rightAlign);
    small("PLAYBACK",R+19,B+17);
    text("120 Hz",w-20,B+17,15,faint,rightAlign);
    std::string beat;
    Hue hue=light;
    for(auto& mark:tape.marks)if(mark.frame<=tr.frame){beat=mark.text;hue=beatColor(mark.beat);}
    if(!beat.empty()){
        diamond(L+246,B+102,6,hue);
        text(beat,L+258,B+102,17,hue,leftAlign);
    }
    if(trimmed)text("f "+number(tr.first)+"  -  "+number(tr.last),b.cx()+48,B+102,16,gold);
    text(tr.running?(tr.direction<0?"REVERSE":"PLAYING"):"PAUSED",w-22,B+97,15,tr.running?mint:gold,rightAlign,1.6f);
    for(auto& q:d.buttons){
        auto a=q.rect;
        auto f=hot(q.action,q.index);
        Hue c=f?gilt:light;
        float x=a.cx(),z=a.cy();
        switch(q.action){
        case U::Rewind:case U::Previous:case U::Next:case U::Reverse:{
            if(f)fill(a,plate,1,3);
            if(q.action==U::Reverse){
                tip(x-4,z,-6,tr.direction<0?gold:c);tip(x+4,z,-6,tr.direction<0?gold:c);
            }else if(q.action==U::Rewind){
                rect(x-8,z,2.5f,16,c);tip(x-1,z,-6,c);tip(x+6,z,-6,c);
            }else{
                float sign=q.action==U::Previous?-1.f:1.f;
                tip(x-sign*2,z,7*sign,c);
                rect(x+7*sign,z,2.5f,16,c);
            }
            break;
        }
        case U::Play:
            if(f)aura(x,z,107,gold,.31f);
            fill(a,f?gilt:gold,1,a.w*.5f);
            if(tr.running){for(float r:{-1.f,1.f})rect(x+r*5.5f,z,5,20,ink);}
            else playIcon(x,z,19,ink);
            break;
        case U::In:case U::Out:case U::Clear:
            button(a,q.action==U::In?"In":q.action==U::Out?"Out":"Clear",false,f,16);break;
        case U::Speed:tab(a,rates[q.index],d.speed==q.index,f,15);break;
        case U::Export:button(a,"Export GIF",false,f,16);break;
        case U::Loop:toggle(a,"Loop",tr.loop,f);break;
        default:break;
        }
    }
}

void Canvas::gallery()const{
    const auto first=l.card(0),last=l.card(11);
    fill({0,0,w,first.y},0x0b0f18);
    fill({0,last.bottom(),w,h-last.bottom()},0x0b0f18);
    fill({0,first.y,first.x,last.bottom()-first.y},0x0b0f18);
    fill({last.right(),first.y,w-last.right(),last.bottom()-first.y},0x0b0f18);
    for(int i=0;i<3;i++){
        auto b=l.card(i);
        fill({b.right(),first.y,10,last.bottom()-first.y},0x0b0f18);
    }
    for(int i=0;i<2;++i){
        auto b=l.card(i*4);
        fill({0,b.bottom(),w,10},0x0b0f18);
    }
    text("Cast overview",37,46,36,paper,leftAlign,.36f,true);
    line(308,29,308,63,divider,1.42f);
    small(std::to_string(bestiary::count+1)+" CHARACTERS    /    "+std::to_string(d.sourceCount)+" SOURCE CLIPS",337,46,gold);
    for(auto& q:d.buttons)if(!q.overlay){
        auto b=q.rect;
        if(q.action==U::Grid)button(b,"Inspect",true,hot(U::Grid),18);
        if(q.action==U::History)button(b,"Saved frames",false,hot(U::History),18);
        if(q.action==U::Help)button(b,"?",false,hot(U::Help),19);
        if(q.action==U::Find)button(b,"Find a take",false,hot(U::Find),18);
        if(q.action!=U::Card)continue;
        int i=q.index;
        const auto& p=bestiary::pages[std::max(0,i-1)];
        bool focus=d.card==i;
        Hue c=i?p.color:mint;
        grad({b.x,b.y,b.w*.46f,b.h},ink,.68f);
        grad({b.x,b.bottom()-63,b.w,63},ink,0,.68f,true);
        grad({b.x,b.y,b.w,46},ink,.46f,0,true);
        rim(b,focus?gold:0x384050,focus?.94f:.78f,focus?2.f:1.f);
        if(focus){
            rect(b.x+b.w*.5f,b.y+1,b.w*.34f,2,gold);
            diamond(b.x+b.w*.5f,b.y+1,7,gold);
            tip(b.right()-21,b.bottom()-24,6,gilt);
        }
        small(number(i+1),b.x+16,b.y+24,focus?gold:faint);
        small(i==0?"HERO":i<=3?"GUARDIAN":i<=9?"CREATURE":"TRAVELER",b.x+16,b.bottom()-49,c);
        text(i?p.name:"Hero",b.x+15,b.bottom()-23,23,focus?gilt:white,leftAlign,.11f,true);
    }
    auto move=pad?"D-pad    Select       A    Inspect       Right stick    Rotate":"Click a character to inspect       Right drag to rotate";
    auto play=pad?(d.animating?"X    Pause":"X    Play"):(d.animating?"Space    Pause":"Space    Play");
    text(std::string(move)+"        "+play+(pad?"        View    Return":"        F2    Return"),mx,h-34,18,light);
}
void Canvas::hint()const{
    if(d.hoverTime<.42f||d.drag!=Drag::None||d.popup!=Popup::None)return;
    std::string label;
    const auto& b=d.hover;
    switch(b.action){
    case U::Grid:label="Live cast overview  [F2]";break;
    case U::Find:label="Find any take  [Ctrl+F]";break;
    case U::Stage:label="Neutral lighting  [T]";break;
    case U::View:label="Surface, mesh and effects views  [F3]";break;
    case U::Arena:label="In the arena  [T]";break;
    case U::Rig:label="Skeleton and joint names  [G]";break;
    case U::VFX:label="Visual effects  [V]";break;
    case U::Solo:label="Hide supporting models  [S]";break;
    case U::Sound:label="Audition sound during playback  [M]";break;
    case U::Help:label="Shortcuts  [F1]";break;
    case U::Clean:label="Hide controls  [H]";break;
    case U::History:label="Saved frames  [B]";break;
    case U::Copy:label="Copy frame and launch command  [Ctrl+C]";break;
    case U::Note:label="Add a note  [N]     Ctrl + click to mark a spot";break;
    case U::Save:label="Save PNG and matching cue  [F12]";break;
    case U::Weapon:label=std::string(aspect(Arm(b.index)).name)+"  [Shift+"+number(b.index+1,1)+"]";break;
    case U::Up:case U::Down:label="Scroll takes";break;
    case U::Camera:label=std::string(views[b.index])+"  ["+number(b.index+1,1)+"]";break;
    case U::Reset:label="Reset camera  [R]";break;
    case U::Follow:label="Switch between character and action framing  [F]";break;
    case U::Auto:label="Turntable  [O]";break;
    case U::Compare:label="Compare with the last saved or opened frame  [C]";break;
    case U::Play:label="Play / pause  [Space]";break;
    case U::Rewind:label="Go to start  [Home]";break;
    case U::Previous:label="Previous frame  [Left]";break;
    case U::Next:label="Next frame  [Right]";break;
    case U::Reverse:label="Reverse playback  [J]";break;
    case U::In:label="Set loop start  [I]";break;
    case U::Out:label="Set loop end  [P]";break;
    case U::Clear:label="Clear loop range  [Delete]";break;
    case U::Export:label="Save the loop as an animated GIF  [E]";break;
    case U::Loop:label="Repeat  [X]";break;
    case U::Mark:
        if(b.index<int(d.tape.marks.size())){
            const auto& marker=d.tape.marks[b.index];
            label=std::string(marker.text)+"  /  f"+number(marker.frame);
        }
        break;
    default:break;
    }
    if(label.empty())return;
    float a=width(label,16)+26;
    float x=std::clamp(b.rect.cx(),a*.5f+6,w-a*.5f-6);
    float y=b.rect.y>100?b.rect.y-25:b.rect.bottom()+25;
    rect(x,y,a,34,ink,1,0,4);rim({x-a*.5f,y-17,a,34},bronze,.73f);
    text(label,x,y,16,paper);
}
void Canvas::overlays()const{
    if(d.popup==Popup::View){
        Box p=d.viewPanel();
        fill({p.x-3,p.y+5,p.w+6,p.h+2},0x02030a,.51f,6);
        fill(p,panel,1,4);
        rim(p,bronze);
        std::string unit=d.scene().playsHero()?"Hero":d.name();
        text(unit+"   /   Base mesh",p.x+21,p.y+25,20,gilt,leftAlign,0,true);
        auto count=std::to_string(d.triangles);
        if(count.size()>3)count.insert(count.size()-3,",");
        text(count+" tris    /    "+std::to_string(d.joints)+" joints    /    "+std::to_string(d.clips)+" clips",
            p.x+21,p.y+55,16,light,leftAlign);
        line(p.x+18,p.y+78,p.right()-18,p.y+78,divider,1);
        const char* descriptions[]={"Game materials and light","Geometry without textures","Paint without lighting","Triangle overlay","Hide all character meshes"};
        for(auto& q:d.buttons)if(q.overlay&&q.action==U::Pass){
            auto& b=q.rect;
            const int i=q.index;
            const bool focus=d.passCursor==i,selected=int(d.pass)==i;
            fill(b,focus?0x403128:hot(U::Pass,i)?divider:plate);
            if(selected)diamond(b.x+15,b.cy(),7,gold);
            text(passNames[i],b.x+32,b.cy(),18,selected||focus?gilt:white,leftAlign);
            text(descriptions[i],b.x+113,b.cy(),16,focus?paper:light,leftAlign);
        }
        if(d.rawHero())text("No effects on the raw hero rig",p.cx(),p.y+297,16,faint);
        text(pad?"D-pad    Select       A    Apply       B    Back":"Up / Down    Select      Enter    Apply      Esc    Back",
             p.cx(),p.bottom()-19,15,light);
        return;
    }
    if(d.popup!=Popup::None){
        const bool pin=d.popup==Popup::Note&&d.marked;
        const float mx=pin?d.noteCenter():w*.5f;
        rect(w*.5f,my,w,h,0x03050b,pin?.2f:.79f);
        auto frame=[&](float a,float b,const char* name){
            Box panelBox{mx-a*.5f,my-b*.5f,a,b};
            fill(panelBox,panel);
            grad({panelBox.x,panelBox.y,panelBox.w,118},0x363852,.37f,0,true);
            rim(panelBox,bronze,.91f,1.3f);
            rect(mx,panelBox.y,104,2,gold);
            diamond(mx,panelBox.y,9,gold);diamond(mx,panelBox.y,4,ink);
            text(name,mx,panelBox.y+45,31,paper,WIFALIGN_CENTER,.3f,true);
        };
        if(d.popup==Popup::Search){
            frame(802,600,"Find a take");
            fill({mx-369,my-212,738,42},ink);
            rim({mx-369,my-212,738,42},bronze);
            std::string draft;
            if(!d.query.empty())wi::helper::StringConvert(d.query,draft);
            text(fit(draft.empty()?"Character, direction, move or power...":draft+"|",19,620),
                mx-350,my-191,19,draft.empty()?faint:paper,leftAlign);
            text(std::to_string(d.matches.size()),mx+349,my-191,17,gold,rightAlign);
            if(d.matches.empty())text("No matching takes",mx,my+10,22,light);
            text("Up / Down    Select        Enter    Open        Esc    Back",mx-365,my+254,17,light,leftAlign);
        }else if(d.popup==Popup::Help){
            frame(974,682,"Studio shortcuts");
            const char* left[][2]={{"Page Up / Down","Previous / next character"},{"Tab / Shift + Tab","Next / previous category"},{"Up / Down","Previous / next take"},{"Shift + 1 / 2 / 3","Hero loadout"},{"Space","Play or pause"},{"Left / Right","One frame at 120 Hz"},{"Shift + Left / Right","Jump between events"},{"J / K / L","Reverse, pause, forward"},{"I / P / Delete","Loop in, out, clear range"},{"X      - / +","Loop, slower / faster"},{"Home / End","Start / end of range"}};
            const char* right[][2]={{"Left / right drag","Orbit / pan"},{"Wheel","Zoom or scroll takes"},{"1 to 5    R","Camera presets, reset"},{"O / F","Rotate / follow"},{"T / S / F3","Stage, solo, surface view"},{"V / G / M","VFX, skeleton, sound"},{"H / F11","Hide panels / fullscreen"},{"F12 / N / E","Save frame, note, export GIF"},{"Ctrl + C / V","Copy / reopen a frame"},{"Ctrl + F / B / C","Find, saved frames, compare"},{"F2 / Esc","Cast overview / Back"}};
            for(int i=0;i<2;++i){
                auto rows=i?right:left;
                float x=mx-447+469*i;
                small(i?"CAMERA & REVIEW":"SELECTION & PLAYBACK",x,my-247,gold);
                for(int j=0;j<11;++j){
                    float y=my-214+33.f*j;
                    text(rows[j][0],x,y,17,paper,leftAlign);
                    text(rows[j][1],x+177,y,17,light,leftAlign);
                }
            }
            line(mx-451,my+149,mx+451,my+149,divider,1);
            small("CONTROLLER",mx-447,my+177,gold);
            text("LB / RB   Character     Y   Tab     LB + Y   Cast     D-pad   Take / step     A   Play     X   Loadout or VFX",mx,my+208,18,light);
            text("Right stick   Orbit     Triggers   Zoom     Click sticks   Follow / reset     View   Clean     LB + Menu   Surface",mx,my+237,17,light);
        }else if(d.popup==Popup::Note){
            frame(668,340,"Add a review note");
            text(fit(d.label(),17,602),mx,my-76,17,gold);
            fill({mx-301,my-51,602,124},ink);
            rim({mx-301,my-51,602,124},bronze);
            std::string draft;
            if(!d.comment.empty())wi::helper::StringConvert(d.comment,draft);
            if(draft.empty())text(d.marked?"What needs work at this point?":"What should change on this frame?",mx-284,my-24,19,faint,leftAlign);
            else{
                auto lines=wrap(draft+"|",18,563);
                int first=std::max(0,int(lines.size())-4);
                for(int i=first;i<int(lines.size());++i)
                    text(lines[i],mx-284,my-25+(i-first)*21.1f,18,paper,leftAlign);
            }
            text(std::to_string(d.comment.size())+" / 220",mx+286,my+56,14,faint,rightAlign);
        }else if(d.popup==Popup::Export){
            frame(632,320,"Export loop");
            const auto& p=d.exportPlan;
            text(fit(d.label(),17,564),mx,my-72,17,gold);
            text("Frames "+number(p.first,1)+" to "+number(p.last,1)+"     /     "+rates[d.speed]+" speed     /     "+digits(.01f*p.centiseconds)+" s",mx,my-28,19,paper);
            text(std::to_string(p.width)+" x "+std::to_string(p.height)+"    /    "+std::to_string(p.frames)+" images    /    Live view, no sound",mx,my+6,17,light);
            text("Saved with a review cue in screenshots / Studio",mx,my+44,17,faint);
        }else if(d.popup==Popup::History){
            frame(800,602,"Saved frames");
            text("Enter   Reopen frame       C   Compare to live       Esc   Back",mx,my-226,16,faint);
            if(d.pins.empty()){
                text("No saved frames yet",mx,my-30,26,paper,WIFALIGN_CENTER,0,true);
                text("Press F12 to save a frame or N to add a note.",mx,my+16,18,light);
                text("Drop a Studio PNG, GIF or text file in the main view to reopen it.",mx,my+55,17,faint);
            }
            if(d.pages()>1)text(std::to_string(d.pinIndex/6+1)+" / "+std::to_string(d.pages()),mx-263,my+249,18,light);
        }else{
            frame(504,224,"Close Studio?");
            text("Your saved frames will stay in screenshots / Studio.",mx,my-8,17,light);
        }
        for(auto& q:d.buttons){
            if(!q.overlay)continue;
            Box b=q.rect;
            bool f=hot(q.action,q.index);
            switch(q.action){
            case U::Close:button(b,"Back",true,f);break;
            case U::Cancel:button(b,"Cancel",false,f);break;
            case U::Confirm:button(b,d.popup==Popup::Note?"Save frame":d.popup==Popup::Export?"Export GIF":"Close Studio",true,f);break;
            case U::Copy:button(b,"Copy cue",false,f);break;
            case U::Match:{
                const auto& m=d.index[d.matches[q.index]];
                bool active=q.index==d.result;
                fill(b,active?0x403128:f?divider:plate);
                int i=m.actor-1;
                Box face{b.x+8,b.y+6,35,35};
                if(i<0)art(Art::Portrait,face);
                else art(Art::Bestiary,face,1,white,{float((i%4)*256+4),float((i/4)*256+4),248,248});
                text(fit(m.label,19,282),b.x+58,b.cy(),19,active?gilt:white,leftAlign);
                text(fit(m.section,17,355),b.right()-48,b.cy(),17,active?paper:light,rightAlign);
                if(f||active)tip(b.right()-21,b.cy(),6,gold);
                break;
            }
            case U::Recent:{
                auto& pin=d.pins[q.index];
                fill(b,d.pinIndex==q.index?0x403128:f?divider:plate);
                text(fit(pin.title,19,b.w-58),b.x+16,b.cy()-12,19,paper,leftAlign);
                text(fit(pin.note.empty()?pin.name:pin.note,16,b.w-58),b.x+16,b.cy()+13,16,light,leftAlign);
                tip(b.right()-21,b.cy(),6,gold);
                break;
            }
            case U::Against:button(b,"Compare",false,f,16);break;
            case U::NotesPage:button(b,q.index>0?">":"<",false,f);break;
            default:break;
            }
        }
    }
    if(d.toastTime>0&&(!d.clean||d.grid)&&d.popup!=Popup::Note){
        auto label=fit(d.toast,17,l.viewport.w-156);
        float a=width(label,17)+42,x=d.grid?w*.5f:l.viewport.cx(),y=d.popup==Popup::None?(d.grid?h-35:B-35):my+361;
        rect(x,y,a,39,ink,.98f,0,5);
        rim({x-a*.5f,y-19.5f,a,39},bronze);
        text(label,x,y,17,gilt);
    }
}
}
void Desk::warmFonts(const Presentation& g){
    // Wicked packs newly measured glyphs into the atlas on the next frame.
    // Request the UI set before playback so changing timecodes never lose digits.
    float s=std::max(.01f,std::min(g.GetLogicalWidth()/1440.f,g.GetLogicalHeight()/900.f));
    if(fontScale==s)return;
    fontScale=s;
    auto cache=[&](int size,bool serif){
        wi::font::Params params;
        params.style=serif?g.ui.display:g.ui.body;
        params.size=int(std::round(size*s*(serif?1.01f:1.115f)));
        wi::font::TextWidth("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789.,!?+-_*()<>[]/|'%:&=",params);
    };
    for(int size=14;size<=20;size++)cache(size,false);
    for(int size:{19,21,23,24,31,36})cache(size,true);
}
void Desk::compose(const Presentation& g,wi::graphics::CommandList cmd)const{
    if(!initialized)return;
    Canvas render(*this,g,cmd);
    if(recording){
        if(rig&&!clean)render.rig();
        if(!clean){
            render.head();render.roster();render.inspector();
            float t=progress(),x=layout.viewport.cx(),b=layout.base;
            render.fill({0,b,layout.w,layout.h-b},ink);
            render.text(t<.5f?"Capturing loop":"Encoding GIF",x,b+37,22,paper);
            render.rect(x,b+68,420,5,divider);
            render.rect(x-210*(1-t),b+68,420*t,5,gold);
            render.text(std::to_string(int(100*t))+"%       /       Esc   Cancel",x,b+96,16,light);
        }
        return;
    }
    if(saving){
        if(grid)render.gallery();
        else{
            if(rig&&!clean)render.rig();
            render.annotation();
        }
        return;
    }
    if(grid){
        render.gallery();
    }else if(!clean){
        render.rig();
        render.reference();
        render.viewport();
        render.roster();
        render.inspector();
        render.timeline();
        render.head();
        render.hint();
    }
    if(!comparing||clean||point().x>seam())render.annotation();
    render.overlays();
}
}
