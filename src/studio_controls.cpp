#include "studio.hpp"
#include "presentation.hpp"
#include "studio_render.hpp"

namespace vow::studio {
namespace {
using U=Tool;
int wrap(int k,int n){return (k%n+n)%n;}
}
void Layout::size(float width,float height,bool hero,bool filter){
    s=std::max(.01f,std::min(width/1440.f,height/900.f));
    w=width/s;h=height/s;
    base=h-132;
    left=std::clamp(w*.1625f,246.f,292.f);
    right=w-std::clamp(w*.213f,324.f,360.f);
    viewport={left,top,right-left,base-top};
    timeline={left+34,base+30,right-left-68,57};
    // Group headings are fixed height. Portrait rows consume spare height.
    row=(base-top-142)/12;
    listY=top+98+(hero?57:0)+(filter?45:0);
    float space=base-listY-208;
    slots=std::max(3,int(space/44.f));
    entry=space/slots;
}
void Desk::addOverlay(){
    const float mx=layout.w*.5f,my=layout.h*.5f;
    auto btn=[&](Tool t,float x,float y,float a,float b,int n=0){buttons.push_back({{x,y,a,b},t,n,true});};
    if(popup==Popup::View){
        auto panel=viewPanel();
        for(int i=0;i<int(Pass::Count);i++)
            if(i!=int(Pass::Effects)||!rawHero())
                btn(U::Pass,panel.x+11,panel.y+91+i*46,panel.w-22,43,i);
        return;
    }
    if(popup==Popup::Search){
        for(int i=scroll;i<std::min(scroll+8,int(matches.size()));++i)
            btn(U::Match,mx-369,my-155+(i-scroll)*47.f,738,45,i);
        btn(U::Close,mx+208,my+233,160,40);
        return;
    }
    if(popup==Popup::Export){
        btn(U::Cancel,mx-212,my+80,204,44);
        btn(U::Confirm,mx+8,my+80,204,44);
        return;
    }
    if(popup==Popup::Exit){
        btn(U::Cancel,mx-212,my+38,204,44);
        btn(U::Confirm,mx+8,my+38,204,44);
        return;
    }
    if(popup==Popup::Note){
        const float mx=noteCenter();
        btn(U::Cancel,mx-301,my+98,118,42);
        btn(U::Copy,mx-13,my+98,137,42);
        btn(U::Confirm,mx+135,my+98,166,42);
        return;
    }
    if(popup==Popup::Help){btn(U::Close,mx-101,my+272,202,42);return;}
    if(popup==Popup::History){
        int start=pinIndex/6*6;
        for(int i=start;i<std::min(int(pins.size()),start+6);i++){
            float y=my-205+(i-start)*70.f;
            bool frame=!pins[i].movie&&pins[i].args.find(" --grid=1")==std::string::npos;
            btn(U::Recent,mx-363,y,frame?616.f:726.f,66,i);
            if(frame)btn(U::Against,mx+259,y+12,104,42,i);
        }
        if(pages()>1){
            btn(U::NotesPage,mx-358,my+229,44,41,-1);
            btn(U::NotesPage,mx-212,my+229,44,41,1);
        }
        btn(U::Close,mx+204,my+229,153,41);
        return;
    }
}
Box Layout::card(int i)const{
    const float cellW=(w-60)/4,cellH=(h-158)/3;
    return {30+cellW*(i%4)+5,91+cellH*(i/4)+5,cellW-10,cellH-10};
}
void Desk::widgets(){
    buttons.clear();
    auto btn=[&](Tool t,float x,float y,float a,float b,int n=0){buttons.push_back({{x,y,a,b},t,n});};
    const auto& l=layout;
    const auto w=l.w,h=l.h,L=l.left,R=l.right,B=l.base;
    const float mx=w*.5f,my=h*.5f;
    if(grid){
        for(int i=0;i<12;i++)buttons.push_back({l.card(i),U::Card,i});
        btn(U::Grid,w-191,26,154,42);
        btn(U::Find,w-367,26,162,42);
        btn(U::History,w-548,26,167,42);
        btn(U::Help,w-603,26,41,42);
        addOverlay();
        return;
    }
    if(clean){btn(U::Viewport,0,0,w,h);addOverlay();return;}
    buttons.push_back({l.viewport,U::Viewport});
    if(comparing)btn(U::Divider,seam()-13,l.top,26,l.viewport.h);
    btn(U::Stage,L+20,17,84,38);
    btn(U::Arena,L+104,17,84,38);
    btn(U::VFX,L+215,17,78,38);
    btn(U::Rig,L+300,17,76,38);
    btn(U::Solo,L+383,17,78,38);
    btn(U::Sound,L+468,17,97,38);
    btn(U::Find,w-597,17,44,38);
    btn(U::Grid,6,0,L-10,l.top);
    btn(U::Clean,w-543,17,42,38);
    btn(U::Help,w-494,17,42,38);
    btn(U::History,w-438,17,50,38);
    btn(U::Copy,w-378,17,108,38);
    btn(U::Note,w-260,17,105,38);
    btn(U::Save,w-145,15,125,42);
    float y=l.top+9;
    for(int i=0;i<=bestiary::count;i++){
        if(i==0||i==1||i==4||i==10)y+=31;
        btn(U::Actor,10,y+1,L-20,l.row-2,i);
        y+=l.row;
    }
    float panel=w-R-36;
    int tabs=actor==0?4:3;
    for(int i=0;i<tabs;i++)btn(U::Category,R+18+panel*i/tabs,l.top+48,panel/tabs,37,i);
    if(!actor&&!scene().source())for(int i=0;i<3;i++)btn(U::Weapon,R+18+panel*i/3,l.top+97,panel/3,44,i);
    if(powers()){
        btn(U::Filter,R+18,l.listY-44,panel-44,34,1);
        btn(U::Filter,w-56,l.listY-44,38,34,-1);
    }
    for(int j=0;j<shown();++j)btn(U::Action,R+12,l.listY+j*l.entry,w-R-31,l.entry-2,list[offset+j]);
    if(int(list.size())>shown()){
        btn(U::Up,w-83,l.top+9,31,31);
        btn(U::Down,w-51,l.top+9,31,31);
    }
    // Camera controls are anchored to the viewport, including at ultrawide ratios.
    const float camX=R-356;
    for(int i=0;i<5;i++)btn(U::Camera,camX+51*i,l.top+22,50,33,i);
    btn(U::Reset,R-93,l.top+22,74,33);
    btn(U::View,L+19,B-53,111,34);
    btn(U::Auto,L+137,B-53,78,34);
    if(!scene().single())btn(U::Follow,L+222,B-53,81,34);
    btn(U::Compare,L+(scene().single()?222:310),B-53,99,34);
    btn(U::ZoomOut,R-154,B-53,34,34);
    btn(U::ZoomIn,R-54,B-53,34,34);
    btn(U::Rewind,L*.5f-111,B+31,38,42);
    btn(U::Previous,L*.5f-71,B+31,38,42);
    btn(U::Play,L*.5f-27,B+25,54,54);
    btn(U::Next,L*.5f+33,B+31,38,42);
    btn(U::Reverse,L*.5f+73,B+31,38,42);
    buttons.push_back({l.timeline,U::Timeline});
    for(int i=0;i<int(tape.marks.size());++i)btn(U::Mark,scrubX(tape.marks[i].frame)-7,l.timeline.y-1,14,24,i);
    btn(U::In,L+29,B+87,51,30);
    btn(U::Out,L+86,B+87,57,30);
    btn(U::Clear,L+149,B+87,65,30);
    btn(U::Loop,R+18,B+79,84,34);
    btn(U::Export,R+110,B+79,100,34);
    for(int i=0;i<6;i++)btn(U::Speed,R+18+panel*i/6,B+32,panel/6-2,34,i);
    addOverlay();
}

void Desk::activate(Presentation& g,Tool t,int n){
    auto seek=[&](int pos){tr.seek(std::clamp(pos,0,tape.last));};
    switch(t){
    case U::Grid:enterGrid(!grid);break;
    case U::Card:enterGrid(false);clean=false;choose(g,n,Shelf::Motion);break;
    case U::Find:modal(Popup::Search);break;
    case U::Match:
        if(n>=0&&n<int(matches.size())){
            const auto& m=index[matches[n]];
            enterGrid(false);clean=false;
            popup=Popup::None;
            if(!m.actor&&m.tab!=Shelf::Skills)arm=m.arm;
            choose(g,m.actor,m.tab,m.id);
        }
        break;
    case U::Actor:choose(g,n,Shelf::Motion);break;
    case U::Category:if(n!=int(shelf))choose(g,actor,Shelf(n),{},true);break;
    case U::Action:select(g,n);break;
    case U::Weapon:{
        if(actor||scene().source())break;
        std::string action=scene().id;
        if(rarity(scene().gift())==GradeOfGift::Mastery)
            action="gift-"+std::to_string(int(Gift::Sunwheel)+n*2+(int(scene().gift())%2));
        int old=filter;
        arm=Arm(n);choose(g,actor,shelf,action,true);
        filter=old;rebuild(g);
        break;
    }
    case U::Filter:
        filter=wrap(filter+n,11);offset=0;rebuild(g);
        if(!list.empty()&&focused()<0)select(g,list[0]);break;
    case U::Up:case U::Down:
        offset=std::clamp(offset+(t==U::Up?-1:1),0,std::max(0,int(list.size())-shown()));break;
    case U::Stage:case U::Arena:
        arena=t==U::Arena;
        lens.preset(arena?5:scene().single()?1:2);
        if(!arena&&!scene().single())lens.tilt=.37f;
        lens.panX=lens.panY=0;break;
    case U::Solo:solo=!solo;break;
    case U::View:modal(Popup::View);break;
    case U::Pass:
        if(n>=0&&n<int(Pass::Count))changePass(Pass(n));
        modal(Popup::None);break;
    case U::VFX:
        if(effectsOnly()){changePass(Pass::Shaded);fx=false;}
        else fx=!fx;
        break;
    case U::Sound:sound=!sound;break;
    case U::Rig:rig=!rig;break;
    case U::Help:modal(Popup::Help);break;
    case U::History:modal(Popup::History);break;
    case U::Against:
        if(n>=0&&n<int(pins.size()))compare(g,pins[n]);
        break;
    case U::Compare:
        if(comparing){comparing=false;break;}
        if(reference.name.empty()){
            recent();
            for(auto& pin:pins)if(!pin.movie&&pin.args.find(" --grid=1")==std::string::npos){
                reference=pin;break;
            }
        }
        compare(g,reference);break;
    case U::Divider:drag=Drag::Compare;break;
    case U::Note:modal(Popup::Note);break;
    case U::Clean:clean=!clean;break;
    case U::Close:case U::Cancel:
        if(popup==Popup::Note&&savedNote.empty())marked=false;
        modal(Popup::None);break;
    case U::Export:exportDialog(g);break;
    case U::Confirm:
        if(popup==Popup::Export){beginLoop(g);break;}
        if(popup==Popup::Exit){g.done=true;break;}
        if(popup==Popup::Note){
            savedNote.clear();
            if(!comment.empty())wi::helper::StringConvert(comment,savedNote);
            popup=Popup::None;activate(g,U::Save);
        }
        break;
    case U::NotesPage:pinIndex=wrap(pinIndex/6+n,pages())*6;break;
    case U::Recent:
        if(n>=0&&n<int(pins.size())){
            if(open(g,pins[n].args)){
                popup=Popup::None;savedNote=pins[n].note;
                if(!grid&&!pins[n].movie&&reference.name!=pins[n].name){still={};reference=pins[n];}
                notify(savedNote.empty()?"Reopened frame":savedNote,4);
            }else notify("This take is unavailable");
        }
        break;
    case U::Copy:
        if(grid)animating=false;else tr.running=false;
        lens.spin=false;copy(g.window);break;
    case U::Save:
        g.snap="manual";saving=true;
        break;
    case U::Camera:lens.preset(n);break;
    case U::Reset:
        lens=Lens{};lens.follow=scene().single()||shelf==Shelf::Motion;
        if(arena||scene().type==ShotType::Omen||scene().type==ShotType::Seal)lens.preset(5);
        else if(!lens.follow){lens.yaw=1.05f;lens.tilt=.46f;}
        else if(role()==0)lens.yaw=.97f;
        break;
    case U::Follow:lens.follow=!lens.follow;lens.panX=lens.panY=0;break;
    case U::Auto:lens.spin=!lens.spin;break;
    case U::ZoomIn:case U::ZoomOut:lens.zoom*=t==U::ZoomIn?1.18f:1/1.18f;break;
    case U::Rewind:tr.frame=tr.first;tr.direction=1;tr.remainder=0;break;
    case U::Previous:case U::Next:seek(tr.frame+(t==U::Previous?-1:1));break;
    case U::Play:tr.toggle();break;
    case U::Reverse:
        if(tr.running&&tr.direction==-1)tr.play();else tr.play(-1);break;
    case U::Loop:tr.loop=!tr.loop;break;
    case U::Speed:speed=wrap(n,int(std::size(speeds)));tr.speed=speeds[speed];break;
    case U::Timeline:drag=Drag::Scrub;break;
    case U::Mark:if(n>=0&&n<int(tape.marks.size()))seek(tape.marks[n].frame);break;
    case U::In:
        tr.first=std::min(tr.frame,tape.last-1);
        tr.last=std::max(tr.last,tr.first+1);tr.loop=true;break;
    case U::Out:
        tr.last=std::max(tr.frame,1);
        tr.first=std::min(tr.first,tr.last-1);tr.loop=true;break;
    case U::Clear:tr.first=0;tr.last=tape.last;break;
    default:break;
    }
}

float Desk::noteCenter()const{
    if(!marked)return layout.w*.5f;
    return point().x<layout.w*.5f?layout.w-360.f:360.f;
}
V Desk::point()const{
    if(joint>=0&&joint<int(jointScreen.size())&&rig&&!clean)return jointScreen[joint];
    return set->project(set->pivot,layout)+annotation*(layout.h/(2*std::max(.01f,set->half)));
}
void Desk::input(Presentation& g,float dt){
    auto& d=g.device;
    const auto& p=d.press;
    const auto& l=layout;
    previous=mouse;mouse={d.mouse.x*l.w,d.mouse.z*l.h};
    const V delta=mouse-previous;
    Button was=hover;
    hover={};
    if(!d.usePad)for(auto& it:buttons)if(it.overlay==(popup!=Popup::None)&&it.rect.contains(mouse))hover=it;
    hoverTime=hover.same(was)?hoverTime+dt:0;
    const bool ctrl=d.down[VK_CONTROL]||p[VK_CONTROL],shift=d.down[VK_SHIFT]||p[VK_SHIFT];
    const bool click=p[VK_LBUTTON];
    const bool back=p[VK_ESCAPE]||(d.edges&XINPUT_GAMEPAD_B);
    auto press=[&](Tool t,int n=0){activate(g,t,n);};
    if(recording){
        if(back)stopLoop(g,"GIF export cancelled",false);
        return;
    }
    if(popup!=Popup::None){
        if(back){press(U::Close);return;}
        if(popup==Popup::View){
            int change=d.vertical+d.horizontal+(d.wheel<0)-(d.wheel>0);
            if(change)passCursor=wrap(passCursor+change,int(Pass::Count)-int(rawHero()));
            else if(!d.confirm&&delta.len2()>.01f&&d.pointerMoved&&hover.action==U::Pass)passCursor=hover.index;
            if(click)press(hover.action==U::Pass?U::Pass:U::Close,hover.index);
            else if(p[VK_F3]||(d.edges&XINPUT_GAMEPAD_START))press(U::Close);
            else if(d.confirm)press(U::Pass,passCursor);
            return;
        }
        if(popup==Popup::Search){
            if(ctrl&&p['V'])paste(g);
            if(ctrl&&p['A'])query.clear();
            search();
            if(!matches.empty()){
                int v=int(p[VK_DOWN]||(d.edges&XINPUT_GAMEPAD_DPAD_DOWN))-int(p[VK_UP]||(d.edges&XINPUT_GAMEPAD_DPAD_UP));
                v+=7*(int(p[VK_NEXT])-int(p[VK_PRIOR]))+2*((d.wheel<0)-(d.wheel>0));
                if(v)result=std::clamp(result+v,0,int(matches.size())-1);
                scroll=std::min(result,std::max(scroll,result-7));
                if(p[VK_RETURN]||(d.edges&XINPUT_GAMEPAD_A))press(U::Match,result);
            }
        }else if(popup==Popup::Note){
            if(ctrl&&p['V'])paste(g);
            else if(ctrl&&p['C'])press(U::Copy);
            else if(p[VK_RETURN]||(d.edges&XINPUT_GAMEPAD_A))press(U::Confirm);
        }else if(popup==Popup::History){
            if(!pins.empty()){
                int n=d.vertical+(d.wheel<0)-(d.wheel>0);
                if(n)pinIndex=wrap(pinIndex+n,int(pins.size()));
                if(d.horizontal)press(U::NotesPage,d.horizontal);
                if(d.confirm)press(U::Recent,pinIndex);
                else if(p['C'])press(U::Against,pinIndex);
            }else if(d.confirm)press(U::Close);
        }else if(popup==Popup::Help){
            if(d.confirm||p[VK_F1]||p[VK_OEM_2]||(d.edges&XINPUT_GAMEPAD_START))press(U::Close);
        }else if(d.confirm)press(U::Confirm);
        if(click)press(hover.action,hover.index);
        return;
    }
    if(ctrl&&p['F']){press(U::Find);return;}
    if(!grid&&!clean&&(p[VK_F3]||((d.buttons&XINPUT_GAMEPAD_LEFT_SHOULDER)&&(d.edges&XINPUT_GAMEPAD_START)))){
        press(U::View);return;
    }
    if(p[VK_F1]||p[VK_OEM_2]||(d.edges&XINPUT_GAMEPAD_START)){press(U::Help);return;}
    if(ctrl&&p['V']){paste(g);return;}
    if(ctrl&&p['C']){press(U::Copy);return;}
    if(p['B']){press(U::History);return;}
    if(p[VK_F2]||((d.buttons&XINPUT_GAMEPAD_LEFT_SHOULDER)&&(d.edges&XINPUT_GAMEPAD_Y))){press(U::Grid);return;}
    if(grid){
        if(back||p[VK_TAB]||(d.edges&XINPUT_GAMEPAD_BACK)){enterGrid(false);return;}
        if(d.pointerMoved&&hover.action==U::Card)card=hover.index;
        if(d.vertical||d.horizontal)card=wrap(card+4*d.vertical+d.horizontal,12);
        if(p[VK_RETURN]||(d.edges&XINPUT_GAMEPAD_A))press(U::Card,card);
        if(p[VK_SPACE]||(d.edges&XINPUT_GAMEPAD_X))animating=!animating;
        if(d.down[VK_RBUTTON])turn=wrapAngle(turn-delta.x*.0061f);
        turn=wrapAngle(turn-d.right.x*dt*2.7f);
        if(p['R']||(d.edges&XINPUT_GAMEPAD_RIGHT_THUMB))turn=0;
        if(animating&&g.snap.empty())groupTime+=dt;
        if(click&&hover.action==U::Grid)press(U::Card,card);
        else if(click)press(hover.action,hover.index);
        return;
    }
    if(back){
        if(clean)clean=false;
        else if(comparing)comparing=false;
        else modal(Popup::Exit);
        return;
    }
    if(p['E']){press(U::Export);return;}
    if(p['C'])press(U::Compare);
    if(click&&ctrl&&hover.action==U::Viewport){
        if(comparing&&!clean&&mouse.x<=seam()){
            notify("Mark the live side, or press C to close Compare");
            return;
        }
        V mark=mouse;
        joint=-1;
        if(rig&&!clean){
            float best=15.f;
            for(int i=0;i<int(jointScreen.size());++i){
                float dist=(jointScreen[i]-mouse).len();
                if(dist<best){best=dist;joint=i;}
            }
            if(joint>=0)mark=jointScreen[joint];
        }
        annotation=(mark-set->project(set->pivot,layout))*(2*set->half/l.h);
        marked=true;savedNote.clear();
        press(U::Note);return;
    }
    if(p['N']){press(U::Note);return;}
    if(p['H']||(d.edges&XINPUT_GAMEPAD_BACK))press(U::Clean);
    if(p['V'])press(U::VFX);
    if(p['G'])press(U::Rig);
    if(p['M'])press(U::Sound);
    if(p['S'])press(U::Solo);
    if(p['T'])press(arena?U::Stage:U::Arena);
    if(p['F']||(d.edges&XINPUT_GAMEPAD_LEFT_THUMB))press(U::Follow);
    if(p['R']||(d.edges&XINPUT_GAMEPAD_RIGHT_THUMB))press(U::Reset);
    if(p['O'])press(U::Auto);
    if(p[VK_TAB]||(d.edges&XINPUT_GAMEPAD_Y))changeShelf(g,shift?-1:1);
    if(p[VK_PRIOR]||(d.edges&XINPUT_GAMEPAD_LEFT_SHOULDER))changeActor(g,-1);
    if(p[VK_NEXT]||(d.edges&XINPUT_GAMEPAD_RIGHT_SHOULDER))changeActor(g,1);
    if(d.edges&XINPUT_GAMEPAD_X){
        if(!actor)press(U::Weapon,(int(scene().weapon(arm))+1)%3);else press(U::VFX);
    }
    for(int i=0;i<5;i++)if(p['1'+i]||p[VK_NUMPAD1+i]){
        if(shift&&actor==0&&i<3)press(U::Weapon,i);
        else press(U::Camera,i);
    }
    if(d.confirm)press(U::Play);
    if(p['K'])tr.running=false;
    if(p['L'])tr.play(1);
    if(p['J'])tr.play(-1);
    if(p['I'])press(U::In);
    if(p['P'])press(U::Out);
    if(p[VK_DELETE])press(U::Clear);
    if(p['X'])press(U::Loop);
    if(p[VK_HOME])tr.seek(tr.first);
    if(p[VK_END])tr.seek(tr.last);
    if(p[VK_OEM_MINUS]||p[VK_SUBTRACT]||p[VK_OEM_4])press(U::Speed,speed-1);
    if(p[VK_OEM_PLUS]||p[VK_ADD]||p[VK_OEM_6])press(U::Speed,speed+1);
    int dy=p['S']?0:d.vertical,dx=d.horizontal;
    // A held arrow steps deliberately at first. Once repeating, time is in seconds.
    int hx=int(d.down[VK_RIGHT]||(d.buttons&XINPUT_GAMEPAD_DPAD_RIGHT))-
           int(d.down[VK_LEFT]||(d.buttons&XINPUT_GAMEPAD_DPAD_LEFT));
    int hy=int(d.down[VK_DOWN]||(d.buttons&XINPUT_GAMEPAD_DPAD_DOWN))-
           int(d.down[VK_UP]||(d.buttons&XINPUT_GAMEPAD_DPAD_UP));
    if(dx||dy)repeat=.34f;
    else if(hx||hy){
        repeat-=dt;
        if(repeat<=0){dx=hx;dy=hy;repeat=dx?.046f:.132f;}
    }else repeat=0;
    if(dy){
        if(shift)changeActor(g,dy);else changeAction(g,dy);
    }
    if(dx){
        if(shift)tr.seek(tape.adjacent(tr.frame,dx));
        else if(ctrl)tr.seek(std::clamp(tr.frame+dx*12,0,tape.last));
        else press(dx>0?U::Next:U::Previous);
    }
    if(d.wheel){
        if(hover.action==U::Viewport||hover.action==U::Divider)lens.zoom*=std::exp(d.wheel*.141f);
        else if(hover.action==U::Timeline||hover.action==U::Mark)
            tr.seek(std::clamp(tr.frame+int((shift?1:6)*d.wheel),0,tape.last));
        else if(mouse.x>=l.right&&mouse.z<l.base&&mouse.z>l.top){
            offset=std::clamp(offset-int(d.wheel*2),0,int(list.size())-shown());
        }else if(mouse.x<l.left)changeActor(g,d.wheel>0?-1:1);
    }
    if(click){
        if(hover.action==U::Viewport){
            drag=Drag::Rotate;lens.spin=false;
        }else press(hover.action,hover.index);
    }
    if((p[VK_RBUTTON]||p[VK_MBUTTON])&&hover.action==U::Viewport)drag=Drag::Pan;
    if(drag==Drag::Compare){
        split=std::clamp((mouse.x-l.left)/l.viewport.w,.035f,.965f);
    }else if(drag==Drag::Scrub){
        float u=sat((mouse.x-l.timeline.x)/l.timeline.w);
        tr.seek(int(std::lround(u*tape.last)));
    }else if(drag==Drag::Rotate&&!click){
        lens.yaw-=delta.x*.0061f;
        lens.tilt+=delta.z*.0046f;
    }else if(drag==Drag::Pan&&!p[VK_RBUTTON]&&!p[VK_MBUTTON]){
        lens.panX-=delta.x*2*set->half/l.h;
        lens.panY+=delta.z*2*set->half/l.h;
    }
    if(!d.down[VK_LBUTTON]&&!d.down[VK_RBUTTON]&&!d.down[VK_MBUTTON])drag=Drag::None;
    if(d.right.len2()>.002f)lens.spin=false;
    lens.yaw-=d.right.x*dt*2.7f;
    lens.tilt+=d.right.z*dt*1.35f;
    lens.zoom*=std::exp((int(d.trigger)-int(d.leftTrigger))*dt*.0059f);
    if(lens.spin)lens.yaw+=dt*.445f;
    lens.constrain();
}

void Desk::update(Presentation& g,float real){
    if(!initialized){
        playbackTest=g.test&&wi::arguments::HasArgument("--studio-check");
        exportTest=g.test&&wi::arguments::HasArgument("--studio-loop");
        showcase=g.test&&wi::arguments::HasArgument("--studio-tour");
        sweepTest=g.test&&wi::arguments::HasArgument("--studio-sweep");
        indexTakes(g);
        if(sweepTest){
            samples=wi::arguments::HasArgument("--more-samples")?23:4;
            g.frames=int(index.size())*samples;
        }
        std::string args;
        wi::helper::StringConvert(launch,args);
        if(!open(g,args)){
            choose(g,1,Shelf::Motion);
            notify("Unknown cue. Showing Bront.",3);
            if(g.test)g.check(false,"known Studio cue");
        }
        initialized=true;
    }
    elapsed+=real;
    toastTime=std::max(0.f,toastTime-real);
    g.applyGraphics();
    Layout old=layout;
    layout.size(g.GetLogicalWidth(),g.GetLogicalHeight(),actor==0,powers());
    if(old.slots!=layout.slots)ensureVisible();
    if(!dropped.empty())importReview(g);
    // Refresh the pixel crop even when the aspect stays fixed (e.g. F11).
    if(popup==Popup::Export)exportDialog(g);
    widgets();
    // Scripted input goes through the same edge and axis decoder as live input.
    if(g.test)runChecks(g);
    if(!playbackTest)g.device.sample(g.window,real,g.test);
    const auto oldLens=lens;
    const int oldFrame=tr.frame;
    const bool annotated=marked;
    if(popup==Popup::Search)search();
    input(g,real);
    saving=g.snap=="manual";
    if(saving&&!grid){
        if(popup==Popup::Note){
            savedNote.clear();
            if(!comment.empty())wi::helper::StringConvert(comment,savedNote);
        }
        // The entire annotation may have been pasted and saved within one
        // frame. Add any new glyphs before rendering this first (only) PNG.
        if(!savedNote.empty()){
            wi::font::Params params;
            params.style=g.ui.body;
            params.size=int(std::round(18*layout.s*1.115f));
            wi::font::TextWidth(savedNote,params);
            wi::font::UpdateAtlas(g.GetDPIScaling());
        }
    }
    if(!grid&&!changed&&!saving&&popup==Popup::None)tr.update(real);
    if(!changed&&!recording){
        if(tr.frame!=oldFrame)savedNote.clear();
        if(annotated&&(tr.frame!=oldFrame||lens.yaw!=oldLens.yaw||lens.tilt!=oldLens.tilt||
           lens.panX!=oldLens.panX||lens.panY!=oldLens.panY||lens.follow!=oldLens.follow))marked=false;
    }
    if(recording)prepareLoop(g);
    render(g,real);
    widgets();
    if(g.test)measure(g);
    changed=false;
}
}
