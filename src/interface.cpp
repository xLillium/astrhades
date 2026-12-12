#include "interface.hpp"
#include <cstdio>

namespace vow {
namespace {
using namespace wi::font;
using Art=GameUI::Art;
constexpr Hue ivory=0xfff1d0,gold=0xf5c679,muted=0xc19d6b,ink=0x070817;
constexpr Hue cyan=0x75ffdd,red=0xff5862,purple=0xf5bcff;
const char* roman[]={"","I","II","III","IV"};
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
            art(Art::Selection,p.x,p.z,397+3*d,62,alpha);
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
    void title()const{
        // Anchor the painting to the figure's helmet, leaving breathing room for the wordmark.
        float sw=1.77778f*h;
        if(w>sw+.5f){
            // Preserve the figure's proportions. Extend the quiet sky into the wide margin.
            const auto* cover=ui.texture(Art::Cover);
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
        }else art(Art::Cover,cx,cy,sw,h);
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
        float y=cy-182;
        art(Art::Mark,x,y,564,342);
        art(Art::Aura,x,y-134,95,83,.21f+.14f*std::sin(2.07f*ui.clock),0xff470d);
        if(ui.preparing){
            text("PREPARING THE ARENA",x,cy+100,23,ivory,true,1.77f);
            for(int j=0;j<5;j++){
                float a=.5f+.5f*std::cos(j*1.21f-ui.clock*5.36f);
                rhombus(x+(j-2)*24,cy+148,6+3*a,gold,.3f+.7f*a);
            }
        }else if(ui.screen==Screen::Title){
            button(0,"BEGIN");button(1,"CONTROLS");button(2,"OPTIONS");button(3,"QUIT");
            if(ui.pad)hint(x-62,cy+367,"A","Select",29,.9f);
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
        panel(cx,cy,893,731);
        text("CONTROLS",cx,cy-298,53,ivory,true,3);
        rule(cx,cy-253,446);
        text("KEYBOARD  /  MOUSE",cx+13,cy-204,19.5f,gold,false,1.51f);
        text("CONTROLLER",cx+286,cy-204,19.5f,gold,false,1.51f);
        const char* labels[]={"Move","Aim","Blade combo","Dash","Sunlance","Pause"};
        const char* keys[]={"WASD  /  ZQSD","Mouse","Left click  (hold)","Space  /  Shift","Right click  /  E","Esc"};
        const char* pad[]={"Left stick","Right stick","X  /  RB","A  /  LB","Y  /  RT","Start"};
        for(int i=0;i<6;i++){
            float y=cy-160+i*47.f;
            text(labels[i],cx-388,y,28,ivory,true,.4f,1,WIFALIGN_LEFT);
            text(keys[i],cx+13,y,25,0xffecd4);
            text(pad[i],cx+286,y,25,0xffecd4);
            rect(cx,y+22,775,1.1f,gold,.192f);
        }
        text("The third slash destroys bolts. Dodge a hit to recharge Sunlance faster.",cx,cy+147,23.5f,cyan);
        text("Release the right stick to aim at the nearest enemy.",cx,cy+188,22,ivory);
        text("Wheel    Zoom       /       F11    Fullscreen       /       H    Toggle hints",cx,cy+231,21,gold);
        button(0,"BACK");
    }
    void settings(){
        panel(cx,cy,769,636);
        text("OPTIONS",cx,cy-243,51,ivory,true,3);
        rule(cx,cy-196,394);
        const char* labels[]={"Sound effects","Music","Camera shake","Reduced motion","Reduced flashes"};
        for(int i=0;i<5;i++){
            float y=ui.layout.button(Screen::Settings,i).z;
            bool sel=i==ui.selected;
            if(sel){
                rect(cx,y,628,52,0x781327,.6f);
                rect(cx,y+26,628,1.4f,muted,.73f);
                rect(cx,y-26,628,1.4f,muted,.73f);
                rhombus(cx-314,y,8,gold);rhombus(cx+314,y,8,gold);
            }
            text(labels[i],cx-286,y+1,28,sel?ivory:gold,true,.5f,1,WIFALIGN_LEFT);
            if(i<3){
                int n=i==0?ui.options.effects:i==1?ui.options.music:ui.options.shake;
                for(int j=0;j<10;j++)rhombus(cx+11+j*18,y,10.45f,j<n?gold:0x433849);
                text(std::to_string(n*10)+"%",cx+242,y,23,ivory);
            }else{
                bool on=i==3?ui.options.gentle:ui.options.mild;
                text(on?"ON":"OFF",cx+177,y,24,on?cyan:ivory,false,1.56f);
            }
        }
        button(5,"BACK");
        text(ui.pad?"D-pad to adjust     /     B to return":"Left / right to adjust     /     Esc to return",cx,cy+282,19.5f,muted);
    }
    void pause(){
        panel(cx,cy,516,627);
        text("PAUSED",cx,cy-194,69,ivory,true,4);
        rule(cx,cy-132,343);
        button(0,"RESUME");button(1,"CONTROLS");button(2,"OPTIONS");button(3,"RESTART");button(4,"MAIN MENU");
    }
    void outcome(const Battle& b){
        bool win=b.result==Result::Victory;
        Hue accent=win?gold:red;
        art(Art::Aura,cx,cy,w*.94f,h,.89f,0x050715);
        art(Art::Aura,cx,cy-151,760,377,.42f,win?0x9e4724:0x8e112b);
        text(win?"THE SEAL IS BROKEN":"THE GATE HOLDS",cx,cy-235,25,gold,false,5);
        text(win?"VICTORY":"GAME OVER",cx,cy-137,109,win?ivory:0xffbaac,true,4);
        rule(cx,cy-62,592,accent);
        text(std::string("WAVE  ")+roman[b.wave]+"    /    "+std::to_string(b.kills)+"  SLAIN    /    "+duration(b.time),
             cx,cy-11,25,ivory,false,1.78f);
        button(0,"RESTART");button(1,"MAIN MENU");
        text(ui.pad?"Y    Quick restart":"R    Quick restart",cx,cy+242,21,gold,false,1);
    }

    void health(const Hero& hero)const{
        float fraction=hero.hp/float(maxHealth);
        art(Art::Aura,163,61,753,281,.994f,0x030615);
        art(Art::Health,242,65,344,54);
        float x=96,len=291;
        rect(x+len*.5f,65,len,27,0x2d0d1d);
        rect(x+len*.5f*ui.delayedHP/maxHealth,65,len*ui.delayedHP/maxHealth,26,0xffd989);
        rect(x+len*.5f*fraction,65,len*fraction,26,0xb51735);
        rect(x+len*.5f*fraction,59,len*fraction,13,0xe93141);
        rect(x+len*.5f*fraction,54,len*fraction,2,0xff9a62);
        rect(x+len*.5f*fraction,76,len*fraction,2,0x80102b);
        for(int i=1;i<4;i++)rect(x+len*i/4,65,1.3f,26,0x330d1d,.49f);
        text(std::to_string(hero.hp)+"  /  100",249,65.6f,23,0xfffae8,false,.85f,1,WIFALIGN_CENTER,.13f);
        art(Art::Portrait,74,60,101,108);
    }
    void skills(const Hero& hero)const{
        float y=h-65;
        art(Art::Aura,201,y,881,279,.99f,0x02030f);
        for(int i=0;i<2;++i){
            float x=i==0?72.f:271.f;
            bool ready=i==0?hero.dodge>=1:hero.special<=0;
            Hue c=i==0?cyan:gold;
            if(ready)art(Art::Aura,x,y,126,126,.23f+.044f*std::sin(ui.clock*4),c);
            art(i==0?Art::Dash:Art::Lance,x,y,81,81,1,ready?0xffffff:0x535164);
            if(!ready){
                float time=i==0?(1-hero.dodge)*dashRefill:hero.special;
                text(value(time),x,y,25,ivory,false,0,1,WIFALIGN_CENTER,.13f);
            }
            text(i==0?"DASH":"SUNLANCE",x+44,y-13,21.5f,ivory,true,1,1,WIFALIGN_LEFT);
            text(i==0?(ui.pad?"A":"SPACE"):(ui.pad?"Y":"RMB"),x+44,y+7,17.4f,muted,false,1.09f,1,WIFALIGN_LEFT,.09f);
            int n=i==0?2:1;
            float len=i==0?49.f:123.f;
            for(int j=0;j<n;++j){
                float x0=x+44+(len+5)*j;
                float f=i==0?sat(hero.dodge-j):sat(1-hero.special/lanceRefill);
                rect(x0+len/2,y+24,len+3,7,0x070512);
                rect(x0+len/2,y+24,len,4.6f,0x594453);
                rect(x0+len*f/2,y+24,len*f,4.6f,c);
            }
        }
        if(ui.keyHints){
            art(Art::Aura,w-268,y+17,1146,168,.85f,0x030613);
            if(ui.pad){
                hint(w-457,y+18,"LS","Move",34);
                hint(w-345,y+18,"RS","Aim",34);
                hint(w-249,y+18,"X","Strike",29);
                hint(w-138,y+18,"START","Pause",63);
            }else{
                hint(w-456,y+18,ui.azerty?"ZQSD":"WASD","Move",65);
                hint(w-313,y+18,"LMB","Strike",49);
                hint(w-187,y+18,"ESC","Pause",45);
            }
        }
    }
    void progress(const Battle& world)const{
        float x=w-144;
        art(Art::Aura,x,62,584,223,.98f,0x040411);
        text(std::string("WAVE  ")+roman[world.wave]+" / IV",x,47,30,ivory,true,1.47f);
        for(int i=1;i<=waves;i++){
            float xx=x+(i-2.5f)*34;
            if(i!=waves)rect(xx+17,75,20,1.6f,gold,.75f);
            rhombus(xx,75,11.44f,ink);
            rhombus(xx,75,9.3f,i<=world.wave?gold:muted);
            if(i>=world.wave)rhombus(xx,75,6.35f,i==world.wave?0xf04736:ink);
        }
        if(world.wave<waves){
            text(std::to_string(world.waveCount-world.waveKills)+" REMAINING",x,101,17,0xffddaa,false,2);
        }else for(auto& e:world.foes)if(e.boss()&&e.alive()){
            float len=std::min(519.f,w-856.f),f=sat(float(e.hp)/e.maxHp);
            art(Art::Aura,cx,48,len*1.72f,201,.95f,0x060412);
            text("AVAR, THE SUN EATER",cx,40,28.5f,ivory,true,2.38f);
            rect(cx,71,len+13,20,ink);
            rect(cx,71,len+6,15,gold);
            rect(cx,71,len+3,12,0x2e0d1b);
            rect(cx-len*(1-f)*.5f,71,len*f,10.45f,e.angry?0xff5424:0xd32939);
            rect(cx-len*(1-f)*.5f,68,len*f,2.5f,0xff9c6d);
            for(float q:{-.5f,0.f,.5f}){
                rhombus(cx+q*len,71,q==0?9.f:15.5f,gold);
                rhombus(cx+q*len,71,q==0?6.f:11.5f,ink);
                if(q!=0)rhombus(cx+q*len,71,7.36f,e.angry?0xff722d:red);
            }
        }
        if(world.rest>0&&world.rest<2.1f){
            float a=smooth(std::min(world.rest,2.1f-world.rest)*4);
            art(Art::Aura,cx,cy-186,761,209,.95f*a,0x090716);
            text("WAVE CLEARED",cx,cy-198,44,ivory,true,3,a);
            rule(cx,cy-165,309,gold,a);
            if(world.heal>0)text("Health restored",cx,cy-140,21.5f,cyan,false,.9f,a);
        }else if(world.waveAge<1.73f){
            float a=smooth(world.waveAge*4.4f)*smooth((1.73f-world.waveAge)*3.1f);
            float y=world.wave==4?154.f:132.f;
            art(Art::Aura,cx,y,619,183,.92f*a,0x050918);
            text(waveName(world.wave),cx,y,35,ivory,true,3.8f,a);
            rule(cx,y+27,288,gold,a);
        }
    }
    void numbers(const Battle& b,const Effects& fx,const View& view)const{
        for(auto& e:b.foes){
            if(!e.targetable())continue;
            float top=e.boss()?4.75f:e.kind==Kind::Hound?1.54f:e.kind==Kind::Seer?2.93f:3.34f;
            V p=view.project(lift(e.pos,top)),base=view.project(lift(e.pos,.68f));
            float x=w*p.x,y=h*p.z;
            if(base.z>.987f||base.z<.054f||base.x<.031f||base.x>.969f){
                float u=std::clamp(base.x*w,27.f,w-27),v=std::clamp(base.z*h,36.f,h-36);
                art(Art::Aura,u,v,61,61,.97f,ink);
                rhombus(u,v,17,ink);rhombus(u,v,12.5f,gold);rhombus(u,v,9.4f,red);
            }else if(!e.boss() && e.hp<e.maxHp && y>8){
                float len=e.kind==Kind::Titan?76.f:55.f;
                float f=float(e.hp)/e.maxHp;
                y-=e.state==State::Windup?12:2;
                rect(x,y,len+6,9,0x070818,.94f);
                rect(x,y,len+1,5,0x572130);
                rect(x+(f-1)*len*.5f,y,len*f,4.7f,e.kind==Kind::Seer?0xe369ff:0xff4653);
                rect(x+(f-1)*len*.5f,y-1,len*f,1.6f,0xffbd9d);
            }
        }
        std::array<V,32> placed{};
        int numPlaced=0;
        for(auto it=fx.pulses.rbegin();it!=fx.pulses.rend();++it){
            const auto& p=*it;
            const auto& e=p.signal;
            bool hurt=e.type==Cue::Hurt,hitted=e.type==Cue::Impact||e.type==Cue::LanceHit;
            if(!hurt&&!hitted&&e.type!=Cue::Evade&&e.type!=Cue::Clear)continue;
            float u=p.progress(),a=sat((1-u)*3.09f);
            float dy=1.69f;
            if(hitted)dy=e.kind==Kind::Hound?1.054f:e.kind==Kind::Regent?3.09f:2.05f;
            V pin=view.project(lift(e.pos,dy));
            float x=w*pin.x+19*e.dir.x,y=h*pin.z-43*fall(u)-12;
            if(numPlaced>=int(placed.size()))break;
            // Prioritize the newest number and clear older ones above it.
            for(int i=0;i<numPlaced;i++){
                auto other=placed[i];
                if(std::abs(other.x-x)<56&&std::abs(other.z-y)<29){
                    y=other.z-30;
                    i=-1;
                }
            }
            placed[numPlaced++]={x,y};
            if(e.type==Cue::Evade)text("EVADE",x,y,22.5f,cyan,false,1.44f,a);
            else if(e.type==Cue::Clear){
                if(e.value>0)text("+"+std::to_string(e.value),x,y,32,cyan,false,0,a);
            }else{
                bool big=e.size>1.18f||hurt;
                float size=(big?32.f:25.5f)*(1+.26f*std::sin(pi*sat(u*3.9f)));
                text((hurt?"-":"")+std::to_string(e.value),x,y,size,hurt?red:big?0xffdf7c:ivory,false,.41f,a,WIFALIGN_CENTER,.1f);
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
    if(overTitle())p.title();
    else{
        bool hurt=b.hero.hit>0;
        p.art(Vignette,p.cx,p.cy,p.w,p.h,.59f,0x040316);
        p.art(Shade,p.cx,81,p.w,162,.55f,0x030514);
        p.art(Shade,p.cx,p.h-71,p.w,142,.73f,0x030413,pi);
        if(hurt)p.art(Vignette,p.cx,p.cy,p.w,p.h,sat(b.hero.hit*3)*(options.mild?.42f:.91f),0xef071d);
        if(screen==Screen::Fight){
            p.numbers(b,fx,view);p.health(b.hero);p.skills(b.hero);p.progress(b);p.reticle(input);
        }
        if(transition>0)p.rect(p.cx,p.cy,p.w,p.h,0x030413,sat(transition*4.7f));
    }
    if(screen==Screen::Fight||screen==Screen::Title)return;
    float opacity=screen==Screen::End?.64f:.69f;
    p.rect(p.cx,p.cy,p.w,p.h,0x030514,opacity);
    if(screen==Screen::Settings)p.settings();
    if(screen==Screen::Pause)p.pause();
    if(screen==Screen::Guide)p.guide();
    if(screen==Screen::End)p.outcome(b);
}
}
