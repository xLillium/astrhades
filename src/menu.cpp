#include "interface.hpp"
#include "bestiary.hpp"
#include <fstream>
namespace vow {
void Preferences::read(){
    std::ifstream in("preferences.txt");
    int a,b,c,m,f;
    if(in>>a>>b>>c>>m>>f){
        effects=std::clamp(a,0,10);
        music=std::clamp(b,0,10);
        shake=std::clamp(c,0,10);
        gentle=m!=0;mild=f!=0;
        int preset;
        if(in>>preset)graphics=std::clamp(preset,0,2);
        // Pre-footwork preferences have only five or six values.
        int feedback;
        if(in>>feedback)rumble=std::clamp(feedback,0,10);
    }
}
void Preferences::save()const{
    std::ofstream out("preferences.txt");
    out<<effects<<" "<<music<<" "<<shake<<" "<<int(gentle)<<" "<<int(mild)<<" "<<graphics<<" "<<rumble<<"\n";
}
V Layout::button(Screen screen,int i)const{
    switch(screen){
    case Screen::Title:return {titleX(),h*.5f-3+48.f*i};
    case Screen::Pause:return {w*.5f,h*.5f-46+65*i};
    case Screen::Settings:return {w*.5f,h*.5f-167+55*i+(i==7?20:0)};
    case Screen::Guide:return {w*.5f,h*.5f+299};
    case Screen::End:return {endingX(),h*.5f+162+59*i};
    case Screen::Armory:return {armoryX()+134,h*.5f+378};
    case Screen::Shrine:case Screen::Build:return {w*.5f,h*.5f+338};
    case Screen::Abandon:return {w*.5f,h*.5f+28+66*i};
    default:return {};
    }
}
float Layout::halfWidth(Screen screen)const{return screen==Screen::Settings?291.f:198.f;}
void GameUI::load(bool test){
    const char* names[]={"oath","mark","portrait","selection","health","dash","lance","aura","vignette","shade","pantheon","guardians","armory","havens","realms","masteries","dawn","embers","bestiary"};
    for(int i=0;i<Count;i++)art[i]=wi::resourcemanager::Load(std::string("../assets/art/")+names[i]+".png");
    wchar_t directory[MAX_PATH];
    GetWindowsDirectoryW(directory,MAX_PATH);
    std::string fonts;
    wi::helper::StringConvert(std::wstring(directory),fonts);
    auto font=[&](const char* path){
        std::string file=fonts+"/Fonts/"+path;
        return wi::helper::FileExists(file)?std::max(0,wi::font::AddFontStyle(file)):0;
    };
    display=font("palab.ttf");
    body=font("bahnschrift.ttf");
    azerty=MapVirtualKeyW(0x11,MAPVK_VSC_TO_VK)=='Z';
    if(!test)options.read();
}
void GameUI::update(const Battle& b,float dt){
    clock+=dt;age+=dt;
    shutter=std::max(0.f,shutter-dt);
    transition=std::max(0.f,transition-dt);
    delayedHP=std::min(float(b.capacity()),std::max(float(b.hero.hp),delayedHP-dt*43.f));
    intercepted=false;
    if(lastPhase!=b.phaseSerial){
        lastPhase=b.phaseSerial;hotGate=-1;visitorArt=options.gentle;
        if(b.offerOpen())card=b.phase==Phase::Shop?0:1;
    }
}

namespace {
V pointer(const Layout& l,const Device& d){return {l.w*d.mouse.x,l.h*d.mouse.z};}
bool hover(V p,V center,float width,float height){
    V delta=p-center;
    return std::abs(delta.x)<=width*.5f&&std::abs(delta.z)<=height*.5f;
}
bool tab(const Device& d){return d.press[VK_TAB]||(d.edges&XINPUT_GAMEPAD_BACK);}
bool click(const Device& d){return d.press[VK_LBUTTON]&&!d.usePad;}
int number(const Device& d){
    for(int i=0;i<3;i++)if(d.press['1'+i]||d.press[VK_NUMPAD1+i])return i;
    return -1;
}
}
V Layout::sign(const Battle& b,const View& view,int i)const{
    // The full 3D gate and the approach stay below the label.
    V proj=view.project(lift(b.room.goal(i),.18f));
    float side=i==0?-1.f:1.f;
    float x=std::clamp(std::abs(proj.x-.5f)*w,194.f,272.f);
    if(b.room.market()&&i==0)x=166.f;
    if(b.room.market()&&i==2)x=252.f;
    return {w*.5f+side*x,81.f};
}
V Layout::shrine(int i)const{
    if(i<6)return {w*.5f+(i-2.5f)*181.f,h*.5f-145};
    if(i<10)return {w*.5f+(i-7.5f)*275.f,h*.5f+179};
    return button(Screen::Shrine,0);
}
V Layout::page(int i)const{
    if(i==0)return {w*.5f-369,h*.5f-33};
    return {w*.5f-21+((i-1)/8)*338,h*.5f-212+((i-1)%8)*62.f};
}
Choice GameUI::choosePower(const Device& d,Battle& b){
    intercepted=true;
    bool shop=b.phase==Phase::Shop;
    if(shop&&d.back){b.leaveShop();return Choice::Select;}
    // No action held through a clear may select a card or attack behind the UI.
    if(b.phaseTime<.153f)return Choice::Quiet;
    V pos=pointer(layout,d);
    int target=-1,previous=card;
    if(!shop&&b.source==Source::Haven){
        if(d.press['V']||(d.edges&XINPUT_GAMEPAD_Y)||(click(d)&&hover(pos,layout.visitorToggle(),266,51))){
            visitorArt=!visitorArt;
            return Choice::Move;
        }
        for(int i=0;i<3;i++)if(hover(pos,layout.pact(i),648,127))target=i;
        if(target>=0&&(click(d)||d.pointerMoved))card=target;
        if(d.vertical||d.horizontal)card=(card+3+(d.vertical?d.vertical:d.horizontal))%3;
        int n=number(d);if(n>=0)card=n;
        if((d.confirm||(click(d)&&target>=0)||n>=0)&&b.take(card))return Choice::Select;
        return previous!=card?Choice::Move:Choice::Quiet;
    }
    for(int i=0;i<3;i++){
        if(shop?hover(pos,layout.shop(i),864,107):hover(pos,layout.card(i),356,561))target=i;
    }
    if(hover(pos,{layout.w*.5f,layout.h*.5f+(shop?301:338)},349,59))target=3;
    if((d.pointerMoved||click(d))&&target>=0)card=target;
    if(shop){
        if(d.vertical)card=(card+4+d.vertical)%4;
        if(d.horizontal)card=(card+4+d.horizontal)%4;
    }else{
        if(d.horizontal)card=(std::min(card,2)+3+d.horizontal)%3;
        if(d.vertical)card=card==3?1:3;
    }
    int num=number(d);
    bool reroll=!shop&&(d.press['R']||(d.edges&XINPUT_GAMEPAD_Y));
    if(num>=0)card=num;
    if(reroll)card=3;
    if(d.confirm||(click(d)&&target>=0)||num>=0||reroll){
        bool acted=true;
        if(card==3){
            if(shop)b.leaveShop();else acted=b.reroll();
        }else acted=shop?b.buy(card):b.take(card);
        if(acted)return Choice::Select;
    }
    return previous!=card?Choice::Move:Choice::Quiet;
}
Choice GameUI::threshold(const Device& d,Battle& b,const View& v){
    V pos=pointer(layout,d);
    int previous=hotGate;hotGate=-1;
    int nearGate=b.nearbyTarget();
    for(int i=0;i<3;++i){
        if(i>=b.room.exits()&&!(b.room.market()&&i==2))continue;
        V p=layout.sign(b,v,i);
        V entry=v.project(lift(b.room.goal(i),.5f));
        bool offer=i<2&&!b.routes[i].boss()&&!b.routes[i].haven();
        if(!d.usePad&&(hover(pos,p,offer?369.f:326.f,offer?136.f:121.f)||hover(pos,{entry.x*layout.w,entry.z*layout.h},152,92)))hotGate=i;
    }
    int goal=-1;
    if(d.press['F']||d.press[VK_RETURN]||(d.edges&XINPUT_GAMEPAD_A)){
        goal=nearGate;
        if(goal<0)goal=hotGate;
    }
    if(click(d)&&hotGate>=0)goal=hotGate;
    int num=number(d);
    if(num>=0)goal=num;
    if(d.edges&XINPUT_GAMEPAD_DPAD_LEFT)goal=0;
    if(d.edges&XINPUT_GAMEPAD_DPAD_RIGHT)goal=1;
    if(d.edges&XINPUT_GAMEPAD_DPAD_UP)goal=2;
    if(b.room.market()&&goal==1)goal=2;
    if(goal>=0&&b.request(goal)){
        intercepted=true;return Choice::Travel;
    }
    return previous!=hotGate&&hotGate>=0?Choice::Move:Choice::Quiet;
}

Choice GameUI::browse(const Device& d){
    const V pos=pointer(layout,d);
    const bool tap=click(d);
    const float x=layout.armoryX(),y=layout.h*.5f;
    if(d.press['H']||(d.edges&XINPUT_GAMEPAD_Y)||(armorySolo&&d.back)){
        armorySolo=!armorySolo;
        turningHero=false;shutter=0;
        return Choice::Confirm;
    }
    if(d.back||(!armorySolo&&tap&&hover(pos,{x+134,y+376},240,52))){
        switchTo(Screen::Title,lastSelected);return Choice::Confirm;
    }
    if(d.press[VK_LBUTTON])turningHero=armorySolo||pos.x<x-290;
    if(!d.down[VK_LBUTTON])turningHero=false;
    if(d.press[VK_F2]||(d.edges&XINPUT_GAMEPAD_LEFT_SHOULDER))previewFrozen=!previewFrozen;
    if(d.press['L']||(d.edges&XINPUT_GAMEPAD_RIGHT_SHOULDER)||
       (!armorySolo&&tap&&hover(pos,{x-134,y+376},240,52))){
        previewLoop=!previewLoop;
        if(previewLoop&&!previewPlaying){++playbackRequest;previewFrozen=false;}
        return Choice::Confirm;
    }
    int step=d.vertical;
    int next=bestiary::jump(subject+d.horizontal,bestiary::count);
    hotBust=-1;
    if(!armorySolo&&!turningHero&&!d.usePad){
        for(int i=0;i<bestiary::count;i++)if(hover(pos,layout.bust(i),80,82))hotBust=i;
        if(tap&&hotBust>=0)next=hotBust;
        if(tap)for(int i:{-1,1})if(hover(pos,layout.pageArrow(i),62,53))step=i;
    }
    if(subject!=next){
        subject=next;action=0;previewFrozen=false;
        return Choice::Move;
    }
    int n=bestiary::pages[subject].count();
    if(step&&n>1){
        action=bestiary::jump(action+step,n);previewFrozen=false;
        ++playbackRequest;return Choice::Move;
    }
    if(d.press[VK_SPACE]||d.press['J']||(d.edges&XINPUT_GAMEPAD_X)||
       (!armorySolo&&(d.confirm||(tap&&hover(pos,{x,y+293},402,55))))){
        previewFrozen=false;++playbackRequest;
        return Choice::Confirm;
    }
    return Choice::Quiet;
}

Choice GameUI::armory(const Device& d){
    int prev=selected,target=-1;
    auto& p=archive.profile;
    V pos=pointer(layout,d);
    if(d.press['H']||(d.edges&XINPUT_GAMEPAD_Y)||(armorySolo&&d.back)){
        armorySolo=!armorySolo;
        selected=previewArm;
        turningHero=false;
        shutter=0;
        return Choice::Confirm;
    }
    if(d.press[VK_F2]||(d.edges&XINPUT_GAMEPAD_LEFT_SHOULDER))previewFrozen=!previewFrozen;
    if(d.press[VK_SPACE]||d.press['J']||(d.edges&XINPUT_GAMEPAD_X))previewFrozen=false;
    if(d.press[VK_LBUTTON])turningHero=armorySolo||pos.x<layout.armoryX()-305;
    if(!d.down[VK_LBUTTON])turningHero=false;
    // Full view has no invisible cards or equip actions. The whole canvas
    // can be dragged, and changing the preview never writes the profile.
    if(!armorySolo){
        for(int i=0;i<3;i++)if(hover(pos,layout.weapon(i),166,269))target=i;
        if(hover(pos,layout.button(Screen::Armory,0),250,56))target=3;
        if(hover(pos,layout.practice(),250,56))target=4;
        if(!turningHero&&(d.pointerMoved||click(d))&&target>=0)selected=target;
    }
    if(d.horizontal)selected=selected<3?(selected+d.horizontal+3)%3:7-selected;
    if(!armorySolo&&d.vertical)selected=selected<3?4:previewArm;
    int n=number(d);
    if(n>=0)selected=n;
    if(selected<3&&previewArm!=selected){
        previewFrozen=false;
        previewArm=selected;
    }
    bool accept=(d.confirm&&!d.press[VK_SPACE])||(click(d)&&target>=0)||n>=0;
    if(d.press[VK_F3]||(d.edges&XINPUT_GAMEPAD_LEFT_THUMB)||(!armorySolo&&accept&&selected==4)){
        practiceHints=true;practiceSlow=false;faceLock={};
        return Choice::Practice;
    }
    if(armorySolo)return prev!=selected?Choice::Move:Choice::Quiet;
    if(d.back||(accept&&selected==3)){
        switchTo(Screen::Title,lastSelected);return Choice::Confirm;
    }
    if(accept){
        p.arm=Arm(selected);
        // Return with the new run selected even if there is another run to continue.
        switchTo(Screen::Title,int(archive.available));return Choice::Stored;
    }
    return prev!=selected?Choice::Move:Choice::Quiet;
}
Choice GameUI::shrine(const Device& d){
    auto& p=archive.profile;
    int previous=selected,target=-1;
    V pos=pointer(layout,d);
    if(d.pointerMoved||click(d)){
        for(int i=0;i<11;i++){
            if(hover(pos,layout.shrine(i),i<6?169.f:i==10?382.f:256.f,i<6?214.f:i==10?58.f:139.f))target=selected=i;
        }
    }
    if(d.back){switchTo(Screen::Title,lastSelected);return Choice::Confirm;}
    if(d.horizontal){
        int n=selected<6?6:4,offset=selected<6?0:6;
        selected=offset+(selected-offset+n+d.horizontal)%n;
    }
    if(d.vertical>0)selected=selected<6?6+int(selected*.67f):selected<10?10:int(p.relic);
    if(d.vertical<0)selected=selected<6?10:selected<10?std::min(5,int((selected-6)*1.67f)):7;
    if(d.confirm||(click(d)&&target>=0)){
        if(selected==10){switchTo(Screen::Title,lastSelected);return Choice::Confirm;}
        if(selected<6&&p.unlocked(House(selected))){
            p.relic=House(selected);return Choice::Stored;
        }
        if(selected==9){switchTo(Screen::Oaths,p.heat);return Choice::Confirm;}
        if(selected>=6&&selected<9&&p.buy(selected-6))return Choice::Stored;
    }
    return selected!=previous?Choice::Move:Choice::Quiet;
}
Choice GameUI::oaths(const Device& d){
    auto& p=archive.profile;
    V pos=pointer(layout,d);
    int previous=selected,target=-1;
    if(d.pointerMoved||click(d)){
        for(int i=0;i<5;++i){
            bool button=i==0||i==4;
            if(hover(pos,layout.oath(i),button?345.f:354.f,button?57.f:464.f))target=selected=i;
        }
    }
    if(d.horizontal){
        if(selected==0||selected==4)selected=4-selected;
        else selected=1+(selected-1+3+d.horizontal)%3;
    }
    if(d.vertical)selected=selected==0?1:selected==4?3:selected==3?4:0;
    int shortcut=number(d);
    if(shortcut>=0)selected=shortcut+1;
    bool base=d.press['0']||d.press[VK_NUMPAD0];
    if(base)selected=0;
    bool accept=base||shortcut>=0||d.confirm||(click(d)&&target>=0);
    if(d.back||(accept&&selected==4)){
        switchTo(Screen::Shrine,9);return Choice::Confirm;
    }
    if(accept&&selected<=p.maxDifficulty()){
        p.heat=selected;
        switchTo(Screen::Shrine,9);
        return Choice::Stored;
    }
    return previous!=selected?Choice::Move:Choice::Quiet;
}
V Layout::routeNode(int i)const{
    int depth=i/2+1;
    float y=(i/8-1)*175.f;
    if(fork(depth))y+=(i%2?36.f:-36.f);
    return {w*.5f-171+(i/2%4)*205.f,h*.5f+y-24};
}
void GameUI::openPage(int id,const Battle& b){
    leaf=id;
    int node=2*(b.wave-1)+b.room.route;
    if(b.phase==Phase::Exits)node=b.wave*2;
    switchTo(Screen::Build,leaf==0?b.book.count:leaf==1?node:0);
}
Choice GameUI::page(const Device& d,Battle& b){
    int prev=selected,count=b.book.count+1;
    V pos=pointer(layout,d);
    int target=-1;
    if(click(d))for(int i=0;i<3;i++)if(hover(pos,layout.tabTitle(i),171,66))target=i;
    if(d.edges&XINPUT_GAMEPAD_LEFT_SHOULDER||d.press[VK_PRIOR])target=(leaf+2)%3;
    if(d.edges&XINPUT_GAMEPAD_RIGHT_SHOULDER||d.press[VK_NEXT])target=(leaf+1)%3;
    if(d.press['M']&&leaf!=1)target=1;
    if(d.press['C']&&leaf!=2)target=2;
    if(target>=0){openPage(target,b);return Choice::Confirm;}
    if(d.back||tab(d)||d.pause||(d.press['M']&&leaf==1)||(d.press['C']&&leaf==2)||
       (click(d)&&hover(pos,layout.button(Screen::Build,0),326,58))){
        switchTo(from,lastSelected);return Choice::Confirm;
    }
    if(leaf==1){
        int depth=selected/2+1;
        if(d.horizontal)depth=(depth-1+lastChamber+d.horizontal)%lastChamber+1;
        bool split=Layout::fork(depth);
        int route=split?(selected%2):0;
        if(d.horizontal&&depth<=b.wave)route=(b.journeyMask>>(depth-1))&1;
        if(d.vertical&&split)route=1-route;
        selected=(depth-1)*2+route;
        bool pressed=false;
        if(d.pointerMoved||click(d)){
            for(int i=0;i<lastChamber*2;i++){
                if(i%2&&!Layout::fork(i/2+1))continue;
                if(hover(pos,layout.routeNode(i),180,68)){selected=i;pressed=click(d);}
            }
        }
        if((pressed||d.confirm)&&b.phase==Phase::Exits&&selected/2==b.wave&&b.request(selected%2)){
            switchTo(from,lastSelected);intercepted=true;return Choice::Travel;
        }
    }else if(d.confirm){switchTo(from,lastSelected);return Choice::Confirm;}
    else if(leaf==2){
        if(d.horizontal)selected^=1;
        if(d.vertical)selected=(selected+6+2*d.vertical)%6;
        if(d.pointerMoved||click(d))for(int i=0;i<6;i++)if(hover(pos,layout.bond(i),537,153))selected=i;
    }else{
        if(d.vertical)selected=(selected+d.vertical+count)%count;
        if(d.horizontal){
            if(!selected)selected=std::min(count-1,d.horizontal>0?1:9);
            else if(selected<9)selected=d.horizontal<0?0:std::min(count-1,selected+8);
            else selected=d.horizontal>0?0:selected-8;
        }
        if(d.pointerMoved||click(d)){
            for(int i=0;i<count;i++)if(hover(pointer(layout,d),layout.page(i),i?322.f:311.f,i?59.f:393.f))selected=i;
        }
    }
    return prev!=selected?Choice::Move:Choice::Quiet;
}

Choice GameUI::collection(const Device& d){
    V pos=pointer(layout,d);
    if(d.back||tab(d)||d.pause||d.press['G']||(d.edges&XINPUT_GAMEPAD_Y)||
       (click(d)&&hover(pos,layout.button(Screen::Build,0),326,58))){
        library=-1;return Choice::Confirm;
    }
    int previous=library,old=highlight;
    if(d.pointerMoved||click(d)){
        for(int i=0;i<patronCount;++i)if(hover(pos,layout.domain(i),173,117))library=i;
        for(int i=0;i<perHouse;++i)if(hover(pos,layout.entry(i),451,52))highlight=i;
    }
    int change=d.horizontal;
    if(d.edges&XINPUT_GAMEPAD_LEFT_SHOULDER||d.press[VK_PRIOR])change=-1;
    if(d.edges&XINPUT_GAMEPAD_RIGHT_SHOULDER||d.press[VK_NEXT])change=1;
    library=(library+patronCount+change)%patronCount;
    highlight=(highlight+perHouse+d.vertical)%perHouse;
    return library!=previous||highlight!=old?Choice::Move:Choice::Quiet;
}

Choice GameUI::route(const Device& d,Battle& b,const View& view){
    pad=d.usePad;
    const bool photo=d.press[VK_F2]||(d.edges&XINPUT_GAMEPAD_RIGHT_THUMB);
    if(screen==Screen::Photo){
        intercepted=true;
        if(photo||d.back||d.pause){
            photoSolo=false;
            switchTo(photoReturn,photoSelection);
            return photoReturn==Screen::Fight?Choice::Resume:Choice::Confirm;
        }
        if(d.press['H']||(d.edges&XINPUT_GAMEPAD_Y))photoControls=!photoControls;
        if(d.press['F']||(d.edges&XINPUT_GAMEPAD_LEFT_SHOULDER))lens=(lens+1)%3;
        if(d.press['I']||(d.edges&XINPUT_GAMEPAD_RIGHT_SHOULDER))photoSolo=!photoSolo;
        return Choice::Quiet;
    }
    if(photo&&(screen==Screen::Fight||screen==Screen::Pause)&&canPhotograph(b)){
        photoReturn=screen;photoSelection=selected;photoControls=true;
        photoSolo=d.down['I']||d.press['I']||(d.buttons&XINPUT_GAMEPAD_RIGHT_SHOULDER);
        switchTo(Screen::Photo);
        return Choice::Pause;
    }
    if(library>=0)return collection(d);
    if(screen==Screen::Shrine||screen==Screen::Build){
        bool visible=screen==Screen::Shrine||leaf==2;
        if(d.press['G']||(d.edges&XINPUT_GAMEPAD_Y)||(visible&&click(d)&&hover(pointer(layout,d),layout.bookshelf(),287,56))){
            library=screen==Screen::Shrine?selected<6?selected:int(profile().relic):
                leaf==2?int(giftInfo(Gift(int(Gift::Flashfire)+selected)).house):int(b.invocation);
            highlight=screen==Screen::Build&&leaf==2?5:0;
            return Choice::Confirm;
        }
    }
    if(screen==Screen::Armory)return armory(d);
    if(screen==Screen::Bestiary)return browse(d);
    if(screen==Screen::Title&&d.press['B']){
        lastSelected=selected;
        switchTo(Screen::Bestiary);
        return Choice::Confirm;
    }
    if(screen==Screen::Fight&&b.phase==Phase::Practice){
        if(d.pause||d.press[VK_BACK]||d.press[VK_F3]||(d.edges&XINPUT_GAMEPAD_BACK)){
            switchTo(Screen::Armory,previewArm);
            return Choice::Pause;
        }
        if(d.press['H']||(d.edges&XINPUT_GAMEPAD_DPAD_DOWN))practiceHints=!practiceHints;
        if(d.press['F']||(d.edges&XINPUT_GAMEPAD_LEFT_THUMB))
            faceLock=faceLock.len2()>.5f?V{}:b.hero.seek;
        practiceSlow=d.down[VK_TAB]||d.leftTrigger>=98;
        int next=number(d);
        if(d.edges&XINPUT_GAMEPAD_DPAD_LEFT)next=(previewArm+2)%3;
        if(d.edges&XINPUT_GAMEPAD_DPAD_RIGHT)next=(previewArm+1)%3;
        if(next>=0||d.press['R']||(d.edges&XINPUT_GAMEPAD_DPAD_UP)){
            if(next>=0)previewArm=next;
            return Choice::Practice;
        }
        return Choice::Quiet;
    }
    if(screen==Screen::Shrine)return shrine(d);
    if(screen==Screen::Oaths)return oaths(d);
    if(screen==Screen::Build)return page(d,b);
    if((screen==Screen::Fight||screen==Screen::End)&&(tab(d)||d.press['M']||d.press['C'])){
        from=screen;lastSelected=selected;
        openPage(d.press['M']?1:d.press['C']?2:0,b);
        return Choice::Pause;
    }
    if(screen==Screen::Fight){
        if(b.phase==Phase::Shop&&d.back)return choosePower(d,b);
        if(d.pause){switchTo(Screen::Pause);return Choice::Pause;}
        if(d.press['H'])keyHints=!keyHints;
        if(b.offerOpen())return choosePower(d,b);
        if(b.phase==Phase::Visit){
            V pos=pointer(layout,d);
            V proj=view.project(lift(b.room.host(),1.86f));
            bool approach=d.confirm||(d.edges&XINPUT_GAMEPAD_DPAD_UP)||d.press['F']||number(d)==0;
            if(click(d)&&(hover(pos,{proj.x*layout.w,proj.z*layout.h},263,216)||
                hover(pos,{layout.w*.5f,layout.h-106},584,141)))approach=true;
            if(approach&&b.request(3)){
                intercepted=true;return Choice::Travel;
            }
            return Choice::Quiet;
        }
        if(b.phase==Phase::Exits)return threshold(d,b,view);
        if(b.phase==Phase::Intro){
            intercepted=true;
            if((d.confirm||click(d)||d.back)&&b.phaseTime>.154f){b.skipIntro();return Choice::Select;}
        }
        return Choice::Quiet;
    }
    if(screen==Screen::End&&d.restart)return Choice::Play;
    int count=screen==Screen::Title?titleCount():screen==Screen::Pause?5:screen==Screen::Guide?1:
        screen==Screen::Settings?8:screen==Screen::Abandon?2:3;
    bool sub=screen==Screen::Guide||screen==Screen::Settings||screen==Screen::Abandon;
    int previous=selected,point=-1;
    V pos=pointer(layout,d);
    if(d.pointerMoved||click(d)){
        for(int i=0;i<count;i++)if(hover(pos,layout.button(screen,i),2*layout.halfWidth(screen),screen==Screen::Title?48.f:screen==Screen::Settings?54.f:57.f))point=i;
        if(point>=0)selected=point;
    }
    if(d.vertical)selected=(selected+count+d.vertical)%count;
    if(d.back||(screen==Screen::Pause&&d.pause)){
        if(sub){switchTo(from,lastSelected);return Choice::Confirm;}
        if(screen==Screen::Pause)return Choice::Resume;
        if(screen==Screen::End)return Choice::Title;
        if(screen==Screen::Title){
            if(selected!=count-1){selected=count-1;return Choice::Move;}
            return Choice::Exit;
        }
    }
    bool activate=d.confirm||(click(d)&&point>=0);
    if(screen==Screen::Settings&&selected<7&&(activate||d.horizontal)){
        if(selected<3||selected==6){
            int& n=selected==0?options.effects:selected==1?options.music:selected==6?options.rumble:options.shake;
            if(click(d)&&pos.x>layout.w*.5f-19&&pos.x<layout.w*.5f+199)
                n=std::clamp(int(std::floor((pos.x-layout.w*.5f+7)/18.f)),0,10);
            else if(d.horizontal)n=std::clamp(n+d.horizontal,0,10);
            else n=(n+1)%11;
        }else if(selected==3)options.gentle=!options.gentle;
        else if(selected==4)options.mild=!options.mild;
        else options.graphics=(options.graphics+(d.horizontal<0?2:1))%3;
        return Choice::Changed;
    }
    if(activate){
        if(screen==Screen::Abandon&&selected==1)return Choice::Play;
        if(sub){switchTo(from,lastSelected);return Choice::Confirm;}
        if(screen==Screen::End)return selected==0?Choice::Play:selected==1?Choice::Retry:Choice::Title;
        from=screen;lastSelected=selected;
        if(screen==Screen::Pause){
            if(selected==0)return Choice::Resume;
            if(selected==3){switchTo(Screen::Abandon);return Choice::Confirm;}
            if(selected==4)return Choice::Title;
            switchTo(selected==1?Screen::Guide:Screen::Settings);
        }else if(screen==Screen::Title){
            if(selected==0&&archive.available)return Choice::Continue;
            int item=selected-int(archive.available);
            if(item==0){
                if(!archive.available)return Choice::Play;
                switchTo(Screen::Abandon);
            }else if(item==6)return Choice::Exit;
            else if(item==5)switchTo(Screen::Bestiary);
            else if(item==1)switchTo(Screen::Armory,int(profile().arm));
            else if(item==2)switchTo(Screen::Shrine,int(profile().relic));
            else switchTo(item==3?Screen::Guide:Screen::Settings);
        }
        return Choice::Confirm;
    }
    return previous!=selected?Choice::Move:Choice::Quiet;
}
}
