#pragma once
#include "studio_playback.hpp"
#include "geometry.hpp"
#include "studio_gif.hpp"
#include <memory>
#include <filesystem>

namespace vow {
struct Presentation;
namespace studio {

struct Box {
    float x=0,y=0,w=0,h=0;
    float cx()const{return x+w*.5f;}
    float cy()const{return y+h*.5f;}
    float right()const{return x+w;}
    float bottom()const{return y+h;}
    bool contains(V p)const{return p.x>=x&&p.x<right()&&p.z>=y&&p.z<bottom();}
};
enum class Tool {
    None,Viewport,Actor,Category,Action,Weapon,Filter,Up,Down,
    Stage,Arena,Solo,VFX,Rig,Sound,Help,Clean,Copy,Save,Note,History,
    Camera,Follow,ZoomIn,ZoomOut,Reset,Auto,Compare,Against,Divider,
    Rewind,Reverse,Previous,Play,Next,Loop,Speed,Timeline,Mark,In,Out,Clear,
    Close,Recent,Confirm,Cancel,NotesPage,Find,Match,Grid,Card,Export,View,Pass
};
struct Button {
    Box rect;
    Tool action=Tool::None;
    int index=0;
    bool overlay=false;
    bool same(const Button& b)const{return action==b.action&&index==b.index;}
};
struct Layout {
    float w=1600,h=900,s=1;
    float top=72,base=765,left=261,right=1270,row=48,entry=48,listY=190;
    int slots=8;
    Box viewport,timeline;
    void size(float width,float height,bool hero,bool filter);
    Box card(int i)const;
};
struct Lens {
    float yaw=.42f,tilt=.155f,zoom=1,panX=0,panY=0;
    bool follow=true,spin=false;
    void preset(int index);
    void constrain();
};
struct Pin {
    std::string args,title,note,name;
    bool movie=false;
};
constexpr const char* weapons[]={"dawnfire","talons","meridian"};
constexpr float speeds[]={.1f,.25f,.5f,1.f,1.5f,2.f};
enum class Popup { None,Help,Note,History,Exit,Search,Export,View };
enum class Pass { Shaded,Clay,Unlit,Wire,Effects,Count };
constexpr const char* passNames[]={"Shaded","Clay","Unlit","Wire","FX only"};
constexpr const char* passIDs[]={"lit","clay","unlit","wire","fx"};
static_assert(std::size(passIDs)==int(Pass::Count)&&std::size(passNames)==int(Pass::Count));
enum class Drag { None,Rotate,Pan,Scrub,Compare };
struct Match {
    int actor;
    Arm arm;
    Shelf tab;
    std::string id,label,section,term,body;
};
struct Set;
struct Projection;
struct Recording;

struct Desk {
    std::wstring launch;
    std::filesystem::path dropped;
    std::unique_ptr<Set> set;
    std::unique_ptr<Projection> projector;
    std::unique_ptr<Recording> recording;
    gif::FramePlan exportPlan{};
    bool exportTest=false;
    std::vector<Scene> choices;
    std::vector<int> list;
    std::vector<Button> buttons;
    std::vector<Pin> pins;
    Pin reference;
    wi::Resource still;
    bool comparing=false;
    float split=.5f;
    std::vector<Match> index;
    std::vector<int> matches;
    std::wstring query,filtered;
    int result=0,scroll=0;
    std::vector<std::string> boneNames;
    std::vector<V> jointScreen;
    std::vector<int> parent;
    Layout layout;
    Tape tape;
    Transport tr;
    Lens lens;
    Button hover;
    V mouse{},previous{},annotation{};
    bool marked=false;
    int joint=-1;
    int actor=1,item=0,offset=0,filter=0,speed=3;
    Arm arm=Arm::Dawnfire;
    Shelf shelf=Shelf::Motion;
    bool arena=false,solo=false,fx=true,rig=false,sound=false,clean=false;
    Pass pass=Pass::Shaded;
    int passCursor=0;
    bool shadedFX=true;
    int triangles=0,joints=0,clips=0;
    void meshInfo(const Presentation& game);
    Box viewPanel()const{return {layout.left+18,layout.base-425,392,362};}
    bool rawHero()const{return !actor&&scene().source();}
    bool effectsOnly()const{return pass==Pass::Effects;}
    void changePass(Pass next);
    float fontScale=0;
    int sourceCount=0;
    void warmFonts(const Presentation& game);
    bool initialized=false,changed=false,resume=false,saving=false;
    bool grid=false,animating=true;
    int card=0;
    float groupTime=0,turn=0;
    bool playbackTest=false,showcase=false;
    bool sweepTest=false;
    int samples=4;
    int hoveredJoint=-1,pinIndex=0;
    Popup popup=Popup::None;
    Drag drag=Drag::None;
    std::string toast;
    float toastTime=0,hoverTime=0,elapsed=0,repeat=0;
    std::wstring comment;
    std::string savedNote;
    Desk(const wchar_t* args);
    ~Desk();
    void build(Presentation& game);
    void update(Presentation& game,float real);
    void compose(const Presentation& game,wi::graphics::CommandList cmd)const;
    void focusLost();
    void character(wchar_t c);
    bool saveFrame(const wi::graphics::Texture& texture,const std::string& path)const;
    void afterCapture(const std::string& path,bool saved);
    void importReview(Presentation& game);
    void exportDialog(Presentation& game);
    void beginLoop(Presentation& game);
    void stopLoop(Presentation& game,const std::string& status,bool success);
    void prepareLoop(Presentation& game);
    void captureLoop(Presentation& game,const wi::graphics::Texture& texture);
    float progress()const;
    const char* reviewFolder()const{return playbackTest||exportTest?"../screenshots/Studio-QA/":"../screenshots/Studio/";}
    std::string fileStem()const;
    std::string cue()const;
    std::string label()const;
    std::string memo()const;
    void copy(HWND window);
    void paste(Presentation& game);
    void recent();
    void compare(Presentation& game,const Pin& pin);
    float seam()const{return layout.left+split*layout.viewport.w;}
    void indexTakes(Presentation& game);
    void search();
    void enterGrid(bool value);
    V point()const;
    float noteCenter()const;
    void castWall(Presentation& game);
    void notify(std::string text,float seconds=2);
    void modal(Popup panel);
    int role()const{return actor==0?heroRole:bestiary::pages[actor-1].role;}
    const char* id()const;
    const char* name()const;
    const char* title()const;
    Hue color()const;
    const Scene& scene()const{return tape.scene;}
    bool powers()const{return !actor&&shelf==Shelf::Skills;}
    int pages()const;
    int focused()const;
    int shown()const;
    float scrubX(int n)const;
    void ensureVisible();
    void choose(Presentation& game,int unit,Shelf tab,std::string_view action={},bool keepView=false);
    void select(Presentation& game,int index,bool keepView=true);
    void changeShelf(Presentation& game,int direction);
    void changeActor(Presentation& game,int step);
    void changeAction(Presentation& game,int step);
    bool open(Presentation& game,std::string command);
    void rebuild(Presentation& game);
    void widgets();
    void addOverlay();
    void input(Presentation& game,float dt);
    void activate(Presentation& game,Tool tool,int index=0);
    void render(Presentation& game,float real);
    void runChecks(Presentation& game);
    void measure(Presentation& game);
};
}
}
