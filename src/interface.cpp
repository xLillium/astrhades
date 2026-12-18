#include "interface.hpp"
#include "bestiary.hpp"
#include <cstdio>
#include <sstream>
#include <cctype>

namespace vow {
namespace {
using namespace wi::font;
using Art=GameUI::Art;
constexpr Hue ivory=0xfff1d0,gold=0xf5c679,muted=0xc19d6b,ink=0x070817;
constexpr Hue cyan=0x75ffdd,red=0xff5862,purple=0xf5bcff;
const char* roman[]={"","I","II","III","IV"};
std::string upper(std::string text){
    for(char& c:text)c=char(std::toupper(static_cast<unsigned char>(c)));
    return text;
}
std::string code(uint32_t seed){
    char label[15];snprintf(label,sizeof label,"%08X",seed);
    return label;
}
std::string countLabel(int n,const char* singular,const char* plural=nullptr){
    std::string number=std::to_string(n)+" ";
    if(n==1)return number+singular;
    if(plural)return number+plural;
    return number+singular+"S";
}
std::string value(float n){
    char number[18];snprintf(number,sizeof number,"%.1f",n);
    return number;
}
std::string duration(float t){
    char s[16];snprintf(s,sizeof s,"%02d:%02d",int(t)/60,int(t)%60);
    return s;
}
wi::Color paint(Hue color,float alpha){
    return wi::Color(uint8_t(color>>16),uint8_t(color>>8),uint8_t(color),uint8_t(255*sat(alpha)));
}
struct Painter {
    const GameUI& ui;
    wi::graphics::CommandList cmd;
    float w,h,s,cx,cy;
    Painter(const GameUI& u,wi::graphics::CommandList c):ui(u),cmd(c){
        w=u.layout.w;h=u.layout.h;s=u.layout.s;cx=w*.5f;cy=h*.5f;
    }
    void image(const wi::graphics::Texture* tex,float x,float y,float a,float b,Hue color,float alpha=1,float angle=0)const{
        if(alpha<=0||a<.01f||b<.01f)return;
        wi::image::Params p;
        p.pos={x*s,y*s,0};p.pivot={.5f,.5f};p.siz={a*s,b*s};p.rotation=angle;
        p.color=paint(color,alpha);
        p.sampleFlag=wi::image::SAMPLEMODE_CLAMP;
        wi::image::Draw(tex,p,cmd);
    }
    void art(Art id,float x,float y,float a,float b,float alpha=1,Hue hue=0xffffff,float angle=0)const{
        image(ui.texture(id),x,y,a,b,hue,alpha,angle);
    }
    void rect(float x,float y,float a,float b,Hue hue,float opacity=1,float angle=0)const{
        image(nullptr,x,y,a,b,hue,opacity,angle);
    }
    void rhombus(float x,float y,float side,Hue c,float a=1)const{
        rect(x,y,side,side,c,a,pi/4);
    }
    void text(const std::string& str,float x,float y,float size,Hue c,bool roman=false,
              float tracking=0,float a=1,Alignment align=WIFALIGN_CENTER,float weight=0)const{
        if(a<=.007f||str.empty())return;
        Params p(x*s,y*s,int(std::round(size*s)),align,WIFALIGN_CENTER,paint(c,a),paint(0x04020a,a*.97f));
        p.style=roman?ui.display:ui.body;
        p.spacingX=tracking*s;
        p.shadow_offset_y=1.69f*s;p.shadow_softness=.177f;p.shadow_bolden=.249f;
        p.bolden=weight;
        wi::font::Draw(str,p,cmd);
    }
    float length(const std::string& str,float size,bool serif=false,float tracking=0)const{
        Params p;
        p.size=int(std::round(size*s));p.style=serif?ui.display:ui.body;p.spacingX=tracking*s;
        return wi::font::TextWidth(str,p)/s;
    }
    void paragraph(const std::string& str,float x,float y,float width,float size,Hue c,float a=1)const{
        float row=size*1.164f;
        std::istringstream input(str);
        std::string word,line;
        while(input>>word){
            if(!line.empty()&&length(line+" "+word,size)>width){
                text(line,x,y,size,c,false,0,a);
                y+=row;line.clear();
            }
            if(!line.empty())line+=' ';
            line+=word;
        }
        if(!line.empty())text(line,x,y,size,c,false,0,a);
    }
    void illustration(Art id,int i,float x,float y,float width,float height,
                      float alpha=1,Hue hue=0xffffff,float zoom=1,float yWeight=.43f)const{
        bool boss=id==Art::Guardians||id==Art::Arms;
        bool haven=id==Art::Havens;
        float px=haven?756.f:500.f,py=boss||haven?1012.f:500.f;
        float aspect=width/height;
        float dx=std::min(px,py*aspect)/zoom;
        float dy=std::min(py,px/aspect)/zoom;
        float u=(haven?768.f:512.f)*(i%3)+6+(px-dx)*.5f;
        float v=512.f*(i/3)+6+(py-dy)*yWeight;
        wi::image::Params p;
        p.pos={x*s,y*s,0};p.pivot={.5f,.5f};p.siz={width*s,height*s};
        p.sampleFlag=wi::image::SAMPLEMODE_CLAMP;
        p.enableDrawRect({u,v,dx,dy});
        p.color=paint(hue,alpha);
        wi::image::Draw(ui.texture(id),p,cmd);
    }
    void rule(float x,float y,float len,Hue c=gold,float a=1)const{
        for(float sign:{-1.f,1.f}){
            rect(x+sign*(len*.25f+6),y,len*.5f-12,1.48f,c,.8f*a);
            rhombus(x+sign*len*.5f,y,4.2f,c,a);
            rhombus(x+sign*(len*.5f-8),y,2.4f,c,a);
        }
        rhombus(x,y,9.1f,c,a);rhombus(x,y,5.86f,ink,a);rhombus(x,y,3.83f,c,a);
    }
    void button(int index,const char* label,float alpha=1)const{
        V p=ui.layout.button(ui.screen,index);
        bool selected=index==ui.selected;
        if(selected){
            float d=std::sin(ui.clock*3.1f);
            art(Art::Selection,p.x,p.z,397+3*d,ui.screen==Screen::Title?56.f:62.f,alpha);
            for(float q:{-1.f,1.f})art(Art::Aura,p.x+(152+d)*q,p.z,69,32,alpha*.43f,gold);
        }else art(Art::Aura,p.x,p.z+1,428,151,.55f*alpha,0x000006);
        text(label,p.x+1,p.z+2,selected?34.f:30.f,selected?0xfff6df:0xf6d9a1,true,2.2f,alpha);
    }
    void hint(float x,float y,const char* key,const char* name,float keyWidth,float alpha=1)const{
        rect(x+keyWidth*.5f,y,keyWidth,25,0xd3b783,alpha*.93f);
        rect(x+keyWidth*.5f,y,keyWidth-2.6f,22.4f,0x151323,alpha);
        text(key,x+keyWidth*.5f,y+.2f,18.3f,ivory,false,.28f,alpha,WIFALIGN_CENTER,.13f);
        text(name,x+keyWidth+9,y+.2f,20.5f,ivory,false,.16f,alpha,WIFALIGN_LEFT);
    }
    void backdrop(Art id)const{
        // Preserve the silhouette on ordinary, narrow and ultrawide displays.
        float sw=1.77778f*h;
        if(w>sw+.5f){
            // Preserve the figure's proportions. Extend the quiet sky into the wide margin.
            const auto* cover=ui.texture(id);
            float width=float(cover->GetDesc().width);
            float padding=width*(w/sw-1);
            wi::image::Params p;
            p.siz={w*s,h*s};
            p.enableDrawRect({-padding,0,width+padding,float(cover->GetDesc().height)});
            p.sampleFlag=wi::image::SAMPLEMODE_CLAMP;
            p.gradient=wi::image::Params::Gradient::Linear;
            p.gradient_uv_start={0,0};
            p.gradient_uv_end={.26f,0};
            p.gradient_color={.024f,.043f,.092f,1};
            wi::image::Draw(cover,p,cmd);
        }else{
            float anchor=id==Art::Cover?cx:cx-(sw-w)*.311f;
            art(id,anchor,cy,sw,h);
        }
    }
    void title()const{
        backdrop(Art::Cover);
        float x=ui.layout.titleX();
        art(Art::Aura,x,cy,1178,1130,.65f,0x020513);
        for(int i=0;i<58;++i){
            Dice r{uint32_t(i+148)*13189u};
            float v=frac(ui.clock*r.range(.046f,.144f)+r.unit()),a=r.unit()*tau;
            float dx=r.range(-.49f*w,.48f*w)+55*std::sin(a+v*5),dy=h*(.52f-1.046f*v);
            float size=r.range(1.41f,3.53f),opacity=std::sin(v*pi)*(.62f+.34f*std::sin(a+ui.clock*3));
            art(Art::Aura,cx+dx,cy+dy,size*8,size*8,opacity*.88f,0xff4020);
            rect(cx+dx,cy+dy,size*.7f,size*1.77f,0xffb453,opacity,.57f*std::sin(a+v*6));
        }
        float y=cy-209;
        art(Art::Mark,x,y,564,342);
        art(Art::Aura,x,y-134,95,83,.21f+.14f*std::sin(2.07f*ui.clock),0xff470d);
        if(ui.preparing){
            text("KINDLING THE GATES",x,cy+100,23,ivory,true,1.77f);
            const auto barY=cy+148;
            const float dx=22;
            rect(x,barY,dx*(cast::count-1),1,gold,.4f);
            for(int j=0;j<cast::count;j++){
                const float v=x+(j-.5f*(cast::count-1))*dx;
                const float a=j==ui.castReady?.5f+.5f*std::cos(ui.clock*6.f):0.f;
                const bool lit=j<ui.castReady;
                rhombus(v,barY,lit?6.6f:5+2*a,gold,lit?1:.5f+.5f*a);
                if(!lit)rhombus(v,barY,3.8f,ink);
                if(a>0)art(Art::Aura,v,barY,51,51,.57f*a,0xff900a);
            }
        }else if(ui.screen==Screen::Title){
            int i=0;
            if(ui.archive.available)button(i++,"CONTINUE");
            button(i++,ui.archive.available?"NEW RUN":"BEGIN");
            button(i++,"ARMORY");button(i++,"RELIQUARY");button(i++,"CONTROLS");button(i++,"OPTIONS");button(i++,"BESTIARY");button(i,"QUIT");
            auto& profile=ui.profile();
            std::string note=upper(aspect(profile.arm).name)+"   /   "+upper(patron(profile.relic).invocation)+"   /   "+upper(difficultyName(profile.heat));
            if(ui.archive.available&&ui.selected==0)note="CHAMBER "+std::to_string(ui.archive.saved.wave)+"   /   "+upper(ui.archive.saved.room.name());
            if(ui.selected==2+int(ui.archive.available))note=countLabel(profile.cinders,"CINDER")+"   /   "+countLabel(profile.wins,"VICTORY","VICTORIES");
            if(ui.selected==5+int(ui.archive.available))note="B   /   INSPECT THE DENIZENS";
            float foot=cy+48*i+53;
            art(Art::Aura,x,foot,787,146,.99f,ink);
            art(Art::Aura,x,foot,671,84,.87f,ink);
            text(note,x,foot,19.1f,gold,false,1.32f);
            if(ui.archive.readonly||ui.archive.failed||ui.archive.recovered){
                text(ui.archive.readonly?"Save format is newer. Progress is read-only.":ui.archive.failed?
                    "Save unavailable. Progress may not persist.":"Recovered the previous save.",cx,h-28,19,ivory);
            }
            text("THE DESCENT     /     " ASHEN_VERSION_TEXT,w-34,h-29,16.3f,muted,false,1.63f,.95f,WIFALIGN_RIGHT);
        }
    }
    void panel(float sx,float sy,float width,float height){
        rect(sx,sy,width+11,height+11,ink,.93f);
        rect(sx,sy,width,height,muted,.91f);
        rect(sx,sy,width-3,height-3,0x090b1a,.993f);
        art(Art::Aura,sx,sy-height*.32f,width-.1f,height*.34f,.78f,0x312033);
        for(float s:{-1.f,1.f})for(float d:{-1.f,1.f}){
            float x=sx+s*width*.5f,y=sy+d*height*.5f;
            rect(x-32*s,y-d*7,48,1.4f,gold,.78f);
            rect(x-s*7,y-32*d,1.4f,48,gold,.78f);
            rhombus(x,y,9,muted);rhombus(x,y,5,0xa42a27);
        }
    }
    void guide(){
        panel(cx,cy,975,757);
        text("CONTROLS",cx,cy-311,49,ivory,true,3);
        rule(cx,cy-276,452);
        text("KEYBOARD  /  MOUSE",cx+13,cy-234,19.5f,gold,false,1.51f);
        text("CONTROLLER",cx+328,cy-234,19.5f,gold,false,1.51f);
        const char* labels[]={"Move  /  walk","Aim","Blade combo","Dash","Sunlance","Invocation","Choose / redraw","Gate or shop","Build / Map / Bonds","Pause"};
        const char* keys[]={"WASD  /  ZQSD  +  Ctrl","Mouse","Left click  (hold)","Space  /  Shift","Right click  /  E","R  when full","Click, 1-3  /  R","F nearby or click sign","Tab   /   M   /   C","Esc  /  P"};
        const char* pad[]={"Left stick","Right stick or auto","X  /  RB","A  /  LB","Y  /  RT","LT  when full","A  /  Y","A or D-pad","View then LB / RB","Start"};
        for(int i=0;i<10;i++){
            float y=cy-199+i*37.f;
            text(labels[i],cx-433,y,24.3f,ivory,true,.4f,1,WIFALIGN_LEFT);
            text(keys[i],cx+13,y,23,0xffecd4);
            text(pad[i],cx+328,y,23,0xffecd4);
            rect(cx,y+18,864,1.1f,gold,.19f);
        }
        text("Dash, then strike for +18 damage. A perfect dodge raises it to +50.",cx,cy+179,22.5f,cyan);
        text("Third hits destroy bolts. Slam foes into walls or pillars for 34 damage.",cx,cy+211,22,ivory);
        text(ui.pad?"Click RS    Photo mode     /     Right stick    Aim":
          "Wheel   Zoom     /     F2   Photo mode     /     F11   Fullscreen     /     H   Hints",cx,cy+246,20.5f,gold);
        button(0,"BACK");
    }
    void settings(){
        panel(cx,cy,769,701);
        text("OPTIONS",cx,cy-272,51,ivory,true,3);
        rule(cx,cy-222,394);
        const char* labels[]={"Sound effects","Music","Camera shake","Reduced motion","Reduced flashes","Graphics","Controller rumble"};
        for(int i=0;i<7;i++){
            float y=ui.layout.button(Screen::Settings,i).z;
            bool sel=i==ui.selected;
            if(sel){
                rect(cx,y,628,52,0x781327,.6f);
                rect(cx,y+26,628,1.4f,muted,.73f);
                rect(cx,y-26,628,1.4f,muted,.73f);
                rhombus(cx-314,y,8,gold);rhombus(cx+314,y,8,gold);
            }
            text(labels[i],cx-286,y+1,28,sel?ivory:gold,true,.5f,1,WIFALIGN_LEFT);
            if(i<3||i==6){
                int n=i==0?ui.options.effects:i==1?ui.options.music:i==6?ui.options.rumble:ui.options.shake;
                for(int j=0;j<10;j++)rhombus(cx+11+j*18,y,10.45f,j<n?gold:0x433849);
                text(std::to_string(n*10)+"%",cx+242,y,23,ivory);
            }else if(i==5){
                const char* profiles[]={"PERFORMANCE","BALANCED","ULTRA"};
                text(profiles[ui.options.graphics],cx+177,y,21.5f,cyan,false,1.56f);
            }else{
                bool on=i==3?ui.options.gentle:ui.options.mild;
                text(on?"ON":"OFF",cx+177,y,24,on?cyan:ivory,false,1.56f);
            }
        }
        button(7,"BACK");
        text(ui.pad?"D-pad to adjust     /     B to return":"Left / right to adjust     /     Esc to return",cx,cy+302,19.5f,muted);
    }
    void pause(const Battle& b){
        panel(cx,cy,516,627);
        text("PAUSED",cx,cy-194,69,ivory,true,4);
        rule(cx,cy-132,343);
        if(GameUI::canPhotograph(b))text(ui.pad?"CLICK RS   /   PHOTO MODE":"F2   /   PHOTO MODE",cx,cy-100,18,cyan,false,2);
        button(0,"RESUME");button(1,"CONTROLS");button(2,"OPTIONS");button(3,"NEW RUN");button(4,"SAVE & LEAVE");
        text("Continue from the last room checkpoint.",cx,cy+262,20,muted);
    }
    void photograph()const{
        if(ui.photoControls){
            art(Art::Shade,cx,82,w,164,.74f,ink);
            art(Art::Shade,cx,h-86,w,172,.94f,ink,pi);
            text("PHOTO MODE",114,45,24,ivory,true,1.56f);
            rule(114,72,151,gold);
            const char* focus[]={"DEEP","NATURAL","PORTRAIT"};
            text(std::string("FOCUS   /   ")+focus[ui.lens],w-34,44,18.3f,gold,false,1.96f,1,WIFALIGN_RIGHT);
            hint(w-226,83,ui.pad?"RB":"I",ui.photoSolo?"Show enemies":"Isolate hero",ui.pad?41.f:31.f);
            float y=h-48;
            if(ui.pad){
                hint(cx-578,y,"RS","Orbit",40);
                hint(cx-438,y,"LS","Frame",40);
                hint(cx-285,y,"LT / RT","Zoom",75);
                hint(cx-99,y,"LB","Focus",39);
                hint(cx+37,y,"X","Reset",32);
                hint(cx+166,y,"Y","Hide",32);
                hint(cx+294,y,"A","Capture",32);
                hint(cx+471,y,"B","Back",32);
            }else{
                hint(cx-620,y,"DRAG","Orbit",68);
                hint(cx-458,y,"WASD","Frame",69);
                hint(cx-278,y,"WHEEL","Zoom",77);
                hint(cx-99,y,"F","Focus",31);
                hint(cx+33,y,"R","Reset",31);
                hint(cx+161,y,"H","Hide",31);
                hint(cx+287,y,"F12","Capture",46);
                hint(cx+471,y,"ESC","Back",51);
            }
        }
        captureNotice();
    }
    void captureNotice()const{
        if(ui.shutter>0){
            float opacity=sat(ui.shutter*4);
            rect(cx,59,369,46,ink,.87f*opacity);
            text(ui.saved?"Saved to screenshots":"Could not save screenshot",cx,59,21,ui.saved?cyan:red,false,.41f,opacity);
        }
    }
    #include "rewards.inl"
    #include "collection.inl"
    #include "journal.inl"
    #include "chronicle.inl"
    #include "bestiary.inl"

    void practice(const Battle& b,const Device& input)const{
        if(!ui.practiceHints)return;
        const auto& kit=aspect(b.arm);
        const bool pad=ui.pad,locked=ui.faceLock.len2()>.5f;
        art(Art::Shade,cx,74,w,148,.84f,ink);
        art(Art::Shade,cx,h-73,w,146,.92f,ink,pi);
        art(Art::Vignette,cx,cy,w,h,.4f,ink);
        text("PRACTICE",44,42,18.3f,gold,false,3,1,WIFALIGN_LEFT);
        text(kit.name,42,81,35,ivory,true,1,1,WIFALIGN_LEFT);
        rect(97,61,106,1.35f,kit.color);
        rhombus(150,61,6,kit.color);
        text(locked?"FACING LOCKED":"FREE AIM",w-43,43,20,locked?cyan:ivory,false,1.86f,1,WIFALIGN_RIGHT);
        if(ui.practiceSlow)text("QUARTER SPEED",w-43,77,18.5f,gold,false,1.82f,1,WIFALIGN_RIGHT);
        const float y=h-48;
        hint(cx-619,y,pad?"LS":"CTRL",pad?"Move":"Walk",pad?43.f:67.f);
        hint(cx-477,y,pad?"L3":"F",locked?"Free aim":"Lock aim",42);
        hint(cx-310,y,pad?"LT":"TAB","Hold to slow",51);
        hint(cx-109,y,pad?"LEFT / RIGHT":"1 - 3","Switch",pad?137.f:66.f);
        hint(cx+(pad?122:66),y,pad?"UP":"R","Reset",42);
        hint(cx+(pad?246:203),y,pad?"R3":"F2","Photo",42);
        hint(cx+(pad?375:342),y,pad?"DOWN":"H","Hide",pad?64.f:37.f);
        hint(cx+505,y,pad?"START":"ESC","Exit",pad?74.f:58.f);
        if(!locked)reticle(input);
    }

    void health(const Battle& b)const{
        const Hero& hero=b.hero;
        int maximum=b.capacity();
        float fraction=hero.hp/float(maximum);
        art(Art::Aura,163,61,753,281,.994f,0x030615);
        art(Art::Health,242,65,344,54);
        float x=96,len=291;
        rect(x+len*.5f,65,len,27,0x2d0d1d);
        rect(x+len*.5f*ui.delayedHP/maximum,65,len*ui.delayedHP/maximum,26,0xffd989);
        rect(x+len*.5f*fraction,65,len*fraction,26,0xb51735);
        rect(x+len*.5f*fraction,59,len*fraction,13,0xe93141);
        rect(x+len*.5f*fraction,54,len*fraction,2,0xff9a62);
        rect(x+len*.5f*fraction,76,len*fraction,2,0x80102b);
        for(int i=1;i<4;i++)rect(x+len*i/4,65,1.3f,26,0x330d1d,.49f);
        text(std::to_string(hero.hp)+"  /  "+std::to_string(maximum),249,65.6f,23,0xfffae8,false,.85f,1,WIFALIGN_CENTER,.13f);
        art(Art::Portrait,74,60,101,108);
        rect(191,103,191,25,ink,.74f);
        rhombus(112,103,11,gold);rhombus(112,103,6,0x864220);
        text(std::to_string(b.gold),126,103,19.5f,gold,false,.5f,1,WIFALIGN_LEFT,.09f);
        text(countLabel(b.book.count,"GIFT"),229,103,17.4f,ivory,false,1.06f);
        if(b.guarded)text("AEGIS",304,103,17.5f,0x93e7ff,false,1,1,WIFALIGN_LEFT);
        if(b.has(Gift::Phoenix)&&!b.reborn)rhombus(382,103,10,0xa9ff8c);
    }
    void skills(const Battle& b)const{
        const auto& hero=b.hero;
        float y=h-65;
        art(Art::Aura,201,y,881,279,.99f,0x02030f);
        for(int i=0;i<2;++i){
            float x=i==0?72.f:271.f;
            bool ready=i==0?hero.dodge>=1:hero.special<=0;
            Hue c=i==0?cyan:gold;
            if(ready)art(Art::Aura,x,y,126,126,.23f+.044f*std::sin(ui.clock*4),c);
            art(i==0?Art::Dash:Art::Lance,x,y,81,81,1,ready?0xffffff:0x535164);
            if(!ready){
                float time=i==0?(1-hero.dodge)*b.dashCooldown():hero.special;
                text(value(time),x,y,25,ivory,false,0,1,WIFALIGN_CENTER,.13f);
            }
            text(i==0?"DASH":"SUNLANCE",x+44,y-13,21.5f,ivory,true,1,1,WIFALIGN_LEFT);
            text(i==0?(ui.pad?"A":"SPACE"):(ui.pad?"Y":"RMB"),x+44,y+7,17.4f,muted,false,1.09f,1,WIFALIGN_LEFT,.09f);
            int n=i==0?b.dashes():1;
            float len=i==0?(n==3?31.f:49.f):123.f;
            for(int j=0;j<n;++j){
                float x0=x+44+(len+5)*j;
                float f=i==0?sat(hero.dodge-j):sat(1-hero.special/b.castCooldown());
                rect(x0+len/2,y+24,len+3,7,0x070512);
                rect(x0+len/2,y+24,len,4.6f,0x594453);
                rect(x0+len*f/2,y+24,len*f,4.6f,c);
            }
        }
        invokeMeter(b,y);
        if(ui.keyHints){
            art(Art::Aura,w-268,y+17,1146,168,.85f,0x030613);
            if(ui.pad){
                hint(w-505,y+18,"VIEW","Build",55);
                hint(w-345,y+18,"RS","Aim",34);
                hint(w-249,y+18,"X","Strike",29);
                hint(w-138,y+18,"START","Pause",63);
            }else{
                hint(w-588,y+18,"TAB","Build",43);
                hint(w-456,y+18,ui.azerty?"ZQSD":"WASD","Move",65);
                hint(w-313,y+18,"LMB","Strike",49);
                hint(w-187,y+18,"ESC","Pause",45);
            }
        }
    }
    #include "hud.inl"
    void numbers(const Battle& b,const Effects& fx,const View& view)const{
        for(auto& e:b.foes){
            if(!e.targetable())continue;
            float top=e.boss()?4.75f:e.kind==Kind::Hound?1.54f:e.kind==Kind::Seer?2.93f:3.34f;
            const auto& mark=fx.marks[e.id];
            V p=view.project(mark.visible?mark.crown:lift(e.pos,top)),base=view.project(lift(e.pos,.68f));
            float x=w*p.x,y=h*p.z;
            if(base.z>.987f||base.z<.054f||base.x<.031f||base.x>.969f){
                float u=std::clamp(base.x*w,27.f,w-27),v=std::clamp(base.z*h,36.f,h-36);
                art(Art::Aura,u,v,61,61,.97f,ink);
                rhombus(u,v,17,ink);rhombus(u,v,12.5f,gold);rhombus(u,v,9.4f,red);
            }else if(!e.boss() && (e.hp<e.maxHp||e.elite||e.kind==Kind::Ward) && y>8){
                float len=e.kind==Kind::Titan?76.f:55.f;
                float f=float(e.hp)/e.maxHp;
                y-=e.state==State::Windup?12:2;
                rect(x,y,len+6,9,0x070818,.94f);
                rect(x,y,len+1,5,0x572130);
                rect(x+(f-1)*len*.5f,y,len*f,4.7f,e.kind==Kind::Seer?0xe369ff:0xff4653);
                rect(x+(f-1)*len*.5f,y-1,len*f,1.6f,0xffbd9d);
                if(e.armor>0){
                    float ratio=float(e.armor)/e.armorMax;
                    rect(x,y-7,len+6,7,ink);
                    rect(x+(ratio-1)*len*.5f,y-7,len*ratio,4.51f,gold);
                }
                if(e.kind==Kind::Ward)text("WARD",x,y-16,15.3f,0xffabff,false,1.3f);
            }
            if(e.brands&&p.z>.055f&&p.z<.97f&&p.x>.05f&&p.x<.95f){
                float label=y-(e.kind==Kind::Ward?31.f:e.armor?21.f:14.f);
                for(int j=0;j<e.brands;++j){
                    float u=x+(j-(e.brands-1)*.5f)*14;
                    rhombus(u,label,13.2f,0x270d24);
                    rhombus(u,label,10.4f,0xf41d59);
                    rhombus(u,label,5.6f,e.brands==3?0xfff8cf:0xffacda);
                }
            }
        }
        V crown=view.project(lift(b.hero.pos,2.31f));
        float hx=w*crown.x,hy=h*crown.z;
        if(b.obscured()){
            for(int pass=0;pass<2;pass++)for(float sgn:{-1.f,1.f})
                rect(hx+sgn*6.2f,hy-19,pass?18.f:23.f,pass?6.f:12.f,pass?cyan:ink,1,-sgn*.59f);
        }
        const auto feet=view.project(lift(b.hero.pos));
        const float metre=w*std::abs(view.project(lift(b.hero.pos,1)+X).x-view.project(lift(b.hero.pos,1)).x);
        clarity::Labels labels(w,b.room.boss()?129.f:99.f,{hx,hy-19},{w*feet.x,h*feet.z},std::max(41.f,.61f*metre));
        std::array<V,10> effectsAt{};
        int displayed=0;
        for(auto it=fx.pulses.rbegin();it!=fx.pulses.rend();++it){
            const auto& p=*it;
            const auto& e=p.signal;
            bool hurt=e.type==Cue::Hurt,hitted=e.type==Cue::Impact||e.type==Cue::LanceHit;
            bool effect=e.type==Cue::Sliver&&e.value>=18;
            if(effect){
                bool repeat=false;
                for(int i=0;i<displayed;++i)if((effectsAt[i]-e.pos).len()<1.46f)repeat=true;
                if(displayed>=int(effectsAt.size())||repeat)continue;
                effectsAt[displayed++]=e.pos;
            }
            if(!hurt&&!hitted&&!effect&&e.type!=Cue::Wall&&e.type!=Cue::Evade&&e.type!=Cue::Clear&&
                !(e.type==Cue::Heal&&e.value>=3)&&e.type!=Cue::Crush)continue;
            float u=p.progress(),a=sat((1-u)*3.09f);
            float dy=1.69f;
            if(hitted)dy=e.kind==Kind::Hound?1.054f:e.kind==Kind::Regent?3.09f:2.05f;
            V pin=view.project(lift(e.pos,dy));
            V at={w*pin.x+19*e.dir.x,h*pin.z-47*fall(u)-12};
            // Put guardian hits beside the head and casting hands. The
            // direction is the one at contact, independent of later turns.
            if((hitted||effect)&&isGuardian(e.kind)){
                const float side=std::abs(e.dir.x)>.16f?e.dir.x:e.dir.z;
                at.x+=std::copysign(metre*(1.17f+.16f*fall(u)),side);
            }
            auto label=[&](const std::string& str,float size,Hue col,float spacing,float pop=0.f){
                float peak=size*(1+pop);
                if(!labels.place(at,length(str,peak,false,spacing),peak*.85f,h*pin.z-176,e.dir.x))return;
                const float actual=size*(1+pop*std::sin(pi*sat(u*3.9f)));
                text(str,at.x,at.z,actual,col,false,spacing,a,WIFALIGN_CENTER,pop>0?.1f:0.f);
            };
            if(e.type==Cue::Wall)label("SLAM  "+std::to_string(e.value),23.5f,gold,.94f);
            else if(e.type==Cue::Evade)label("EVADE",22.5f,cyan,1.44f);
            else if(effect)label(std::to_string(e.value),21.5f,0xffc7fe,.21f);
            else if(e.type==Cue::Crush)label("GOLD",20,gold,.81f);
            else if(e.type==Cue::Clear||e.type==Cue::Heal){
                if(e.value>0)label("+"+std::to_string(e.value),32,cyan,0);
            }else{
                const bool big=e.size>1.18f||hurt;
                label((hurt?"-":"")+std::to_string(e.value),big?32.f:25.5f,hurt?red:big?0xffdf7c:ivory,.41f,.21f);
            }
        }
    }
    void reticle(const Device& d)const{
        if(ui.pad)return;
        float x=d.mouse.x*w,y=d.mouse.z*h;
        if(x<0||y<0||x>w||y>h)return;
        for(int pass=0;pass<2;pass++){
            float size=pass==0?4.7f:2;
            for(int i=0;i<4;i++){
                float a=i*pi/2;
                V v=dir(a);
                Hue c=pass==0?ink:0xfff1bf;
                rect(x+v.x*12,y+v.z*12,size,pass?8.12f:10.46f,c,1,a);
            }
        }
        rhombus(x,y,7.8f,ink);rhombus(x,y,4.1f,cyan);
    }
};
}
void GameUI::draw(wi::graphics::CommandList cmd,const Battle& b,const Effects& fx,const Device& input,const View& view)const{
    Painter p(*this,cmd);
    if(preparing){p.title();return;}
    if(screen==Screen::Photo){p.photograph();return;}
    if(screen==Screen::Armory){p.armory();return;}
    if(screen==Screen::Bestiary){p.bestiaryPage();return;}
    if(screen==Screen::Fight&&b.phase==Phase::Practice){p.practice(b,input);return;}
    if(overTitle())p.title();
    else{
        bool hurt=b.hero.hit>0;
        p.art(Vignette,p.cx,p.cy,p.w,p.h,.59f,0x040316);
        p.art(Shade,p.cx,81,p.w,162,.55f,0x030514);
        p.art(Shade,p.cx,p.h-71,p.w,142,.73f,0x030413,pi);
        if(hurt)p.art(Vignette,p.cx,p.cy,p.w,p.h,sat(b.hero.hit*3)*(options.mild?.42f:.91f),0xef071d);
        if(screen==Screen::Fight){
            if(b.finale()>=0)p.fallen(b);
            else if(b.phase==Phase::Visit)p.visit(b);
            else if(b.phase==Phase::Gift&&b.source==Source::Haven)p.pact(b);
            else if(b.phase==Phase::Intro)p.intro(b);
            else if(b.phase==Phase::Crossing)p.crossing(b);
            else if(b.phase==Phase::Gift)p.rewards(b);
            else if(b.phase==Phase::Shop)p.shop(b);
            else{
                if(b.phase==Phase::Exits)p.gateways(b,view);
                else{
                    p.numbers(b,fx,view);p.health(b);p.progress(b,fx);
                    p.skills(b);p.reticle(input);
                }
            }
        }
        if(transition>0)p.rect(p.cx,p.cy,p.w,p.h,0x030413,fadeStrength*sat(transition*4.7f));
    }
    if(screen==Screen::Fight||screen==Screen::Title)return;
    float opacity=screen==Screen::End?.64f:.69f;
    p.rect(p.cx,p.cy,p.w,p.h,0x030514,opacity);
    if(library>=0){p.collection(b);return;}
    if(screen==Screen::Settings)p.settings();
    if(screen==Screen::Pause)p.pause(b);
    if(screen==Screen::Guide)p.guide();
    if(screen==Screen::End)p.outcome(b);
    if(screen==Screen::Shrine)p.shrine();
    if(screen==Screen::Oaths)p.oaths();
    if(screen==Screen::Build)p.grimoire(b);
    if(screen==Screen::Abandon)p.abandon();
}
}
