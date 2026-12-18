#pragma once
#include "controls.hpp"
#include "view.hpp"
#include "effects.hpp"
#include "archive.hpp"

namespace vow {
enum class Screen{Title,Fight,Pause,Guide,Settings,End,Shrine,Build,Abandon,Armory,Oaths,Photo,Bestiary};
enum class Choice{Quiet,Move,Confirm,Play,Resume,Pause,Title,Exit,Changed,Stored,Continue,Retry,Select,Travel,Practice};

struct Preferences {
    int effects=8,music=6,shake=7,graphics=1,rumble=7;
    bool gentle=false,mild=false;
    void read();
    void save()const;
};
struct Layout {
    float w=1600,h=900,s=1;
    Layout()=default;
    Layout(float width,float height){
        s=std::min(width/1370.f,height/900.f);
        w=width/s;h=height/s;
    }
    V button(Screen screen,int i)const;
    float halfWidth(Screen screen)const;
    V card(int i)const{return {w*.5f+(i-1)*391.f,h*.5f+6};}
    float armoryX()const{return w-std::max(324.f,w*.234f);}
    float heroX()const{return .5f*(armoryX()-std::max(314.f,w*.223f));}
    V weapon(int i)const{return {armoryX()+(i-1)*181.f,h*.5f-146};}
    V bust(int i)const{return {armoryX()+83.f*(i<6?i-2.5f:i-8.f),h*.5f+(i<6?-277:-189)};}
    V pageArrow(int step)const{return {armoryX()+step*222.f,h*.5f+147};}
    V practice()const{return {armoryX()-134,h*.5f+378};}
    float visitorX()const{return std::max(w*.5f-523.f,(w*.5f-116.f)*.5f);}
    V visitorToggle()const{return {visitorX(),h*.5f+309};}
    V pact(int i)const{return {w*.5f+242,h*.5f-54+i*139.f};}
    V shop(int i)const{return {w*.5f,h*.5f-82+i*119.f};}
    V shrine(int i)const;
    V oath(int i)const{
        if(i==0||i==4)return {w*.5f+(i?210.f:-210.f),h*.5f+338};
        return {w*.5f+(i-2)*384.f,h*.5f-9};
    }
    V bookshelf()const{return {w*.5f+392,h*.5f+341};}
    V domain(int i)const{return {w*.5f+(i-2.5f)*181.f,h*.5f-222};}
    V entry(int i)const{return {w*.5f-314,h*.5f-119+i*53.5f};}
    V page(int i)const;
    V tabTitle(int i)const{return {w*.5f+(i-1)*178.f,h*.5f-331};}
    V routeNode(int i)const;
    static bool fork(int depth){return depth>1&&depth%4;}
    V bond(int i)const{return {w*.5f+(i%2?277:-277),h*.5f-174+(i/2)*160.f};}
    V sign(const Battle& world,const View& view,int i)const;
    float endingX()const{return std::max(467.f,w*.302f);}
    float titleX()const{return std::max(323.f,w*.5f-404);}
};
struct GameUI {
    enum Art{Cover,Mark,Portrait,Selection,Health,Dash,Lance,Aura,Vignette,Shade,Patrons,Guardians,Arms,Havens,Realms,Masteries,Dawn,Embers,Bestiary,Count};
    std::array<wi::Resource,Count> art;
    int display=0,body=0;
    Screen screen=Screen::Title,from=Screen::Title;
    int selected=0,lastSelected=0,card=1,hotGate=-1;
    int leaf=0,library=-1,highlight=0;
    int previewArm=0,subject=0,action=0,hotBust=-1;
    unsigned playbackRequest=0;
    float playback=0;
    bool previewLoop=false,visitorArt=false;
    bool liveGift(const Battle& b)const{
        return screen==Screen::Fight&&b.phase==Phase::Gift&&b.source==Source::Haven&&
               b.room.haven()&&!(lastPhase==b.phaseSerial?visitorArt:options.gentle);
    }
    bool turningHero=false,previewPlaying=false,previewSlow=false;
    bool armorySolo=false,previewFrozen=false;
    bool practiceHints=true,practiceSlow=false;
    V faceLock{};
    Screen photoReturn=Screen::Fight;
    int lens=1,photoSelection=0;
    bool photoControls=true,photoSolo=false;
    float shutter=0;
    bool saved=false;
    static bool canPhotograph(const Battle& b){
        return b.result==Result::Active&&(b.phase==Phase::Fight||b.phase==Phase::Clear||b.phase==Phase::Exits||b.phase==Phase::Practice);
    }
    int seen=0,previousBest=0,previousOath=0,lastPhase=-1;
    Archive archive;
    bool intercepted=false;
    const Profile& profile()const{return archive.profile;}
    int titleCount()const{return archive.available?8:7;}
    bool keyHints=true,azerty=false,preparing=true;
    int castReady=0;
    float age=0,clock=0,delayedHP=maxHealth;
    float transition=0,fadeStrength=1;
    bool pad=false;
    Preferences options;
    Layout layout;
    void load(bool test);
    bool overTitle()const{return screen==Screen::Title||screen==Screen::Bestiary||screen==Screen::Shrine||screen==Screen::Armory||screen==Screen::Oaths||
        ((screen==Screen::Guide||screen==Screen::Settings||screen==Screen::Abandon)&&from==Screen::Title);}
    void switchTo(Screen s,int index=0){
        screen=s;selected=index;library=-1;age=0;
        armorySolo=previewFrozen=turningHero=false;
    }
    void update(const Battle& world,float dt);
    Choice route(const Device& input,Battle& b,const View& view);
    Choice choosePower(const Device& input,Battle& b);
    Choice threshold(const Device& input,Battle& b,const View& view);
    Choice shrine(const Device& input);
    Choice oaths(const Device& input);
    Choice collection(const Device& input);
    Choice armory(const Device& input);
    Choice browse(const Device& input);
    void openPage(int id,const Battle& b);
    Choice page(const Device& input,Battle& b);
    void draw(wi::graphics::CommandList cmd,const Battle& b,const Effects& fx,const Device& input,const View& view)const;
    const wi::graphics::Texture* texture(Art name)const{return &art[name].GetTexture();}
};
}
