#include "interface.hpp"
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
    }
}
void Preferences::save()const{
    std::ofstream out("preferences.txt");
    out<<effects<<" "<<music<<" "<<shake<<" "<<int(gentle)<<" "<<int(mild)<<"\n";
}
V Layout::button(Screen screen,int i)const{
    switch(screen){
    case Screen::Title:return {titleX(),h*.5f+74+63*i};
    case Screen::Pause:return {w*.5f,h*.5f-46+65*i};
    case Screen::Settings:return {w*.5f,h*.5f-119+65*i+(i==5?29:0)};
    case Screen::Guide:return {w*.5f,h*.5f+299};
    case Screen::End:return {w*.5f,h*.5f+83+67*i};
    default:return {};
    }
}
float Layout::halfWidth(Screen screen)const{return screen==Screen::Settings?291.f:198.f;}
void GameUI::load(bool test){
    const char* names[]={"oath","mark","portrait","selection","health","dash","lance","aura","vignette","shade"};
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
    transition=std::max(0.f,transition-dt);
    delayedHP=std::max(float(b.hero.hp),delayedHP-dt*43.f);
}
Choice GameUI::route(const Device& input){
    pad=input.usePad;
    if(screen==Screen::Fight){
        if(input.pause){
            switchTo(Screen::Pause);return Choice::Pause;
        }
        if(input.press['H'])keyHints=!keyHints;
        return Choice::Quiet;
    }
    if(screen==Screen::End&&input.restart)return Choice::Play;
    int count=screen==Screen::Title?4:screen==Screen::Pause?5:screen==Screen::Guide?1:screen==Screen::Settings?6:2;
    bool sub=screen==Screen::Guide||screen==Screen::Settings;
    bool click=input.press[VK_LBUTTON]&&!pad;
    int previous=selected,hover=-1;
    V pos={layout.w*input.mouse.x,layout.h*input.mouse.z};
    if(input.pointerMoved||click){
        for(int i=0;i<count;i++){
            V d=pos-layout.button(screen,i);
            if(std::abs(d.x)<layout.halfWidth(screen)&&std::abs(d.z)<29)hover=i;
        }
        if(hover>=0)selected=hover;
    }
    if(input.vertical)selected=(selected+count+input.vertical)%count;
    if(input.back||(screen==Screen::Pause&&input.pause)){
        if(sub){switchTo(from,lastSelected);return Choice::Confirm;}
        if(screen==Screen::Pause)return Choice::Resume;
        if(screen==Screen::End)return Choice::Title;
        if(screen==Screen::Title){
            if(selected!=3){selected=3;return Choice::Move;}
            return Choice::Exit;
        }
    }
    bool activate=input.confirm||(click&&hover>=0);
    if(screen==Screen::Settings&&selected<5&&(activate||input.horizontal)){
        if(selected<3){
            int& n=selected==0?options.effects:selected==1?options.music:options.shake;
            if(click&&pos.x>layout.w*.5f-19&&pos.x<layout.w*.5f+199)
                n=std::clamp(int(std::floor((pos.x-layout.w*.5f+7)/18.f)),0,10);
            else if(input.horizontal)n=std::clamp(n+input.horizontal,0,10);
            else n=(n+1)%11;
        }else if(selected==3)options.gentle=!options.gentle;
        else options.mild=!options.mild;
        return Choice::Changed;
    }
    if(activate){
        if(sub){switchTo(from,lastSelected);return Choice::Confirm;}
        if(screen==Screen::End)return selected==0?Choice::Play:Choice::Title;
        if(screen==Screen::Pause){
            if(selected==0)return Choice::Resume;
            if(selected==3)return Choice::Play;
            if(selected==4)return Choice::Title;
        }
        if(screen==Screen::Title){
            if(selected==0)return Choice::Play;
            if(selected==3)return Choice::Exit;
        }
        from=screen;lastSelected=selected;
        switchTo(selected==1?Screen::Guide:Screen::Settings);
        return Choice::Confirm;
    }
    return previous!=selected?Choice::Move:Choice::Quiet;
}
}
