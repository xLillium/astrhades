#pragma once
#include "controls.hpp"
#include "view.hpp"
#include "effects.hpp"

namespace vow {
enum class Screen{Title,Fight,Pause,Guide,Settings,End};
enum class Choice{Quiet,Move,Confirm,Play,Resume,Pause,Title,Exit,Changed};

struct Preferences {
    int effects=8,music=6,shake=7;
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
    float titleX()const{return std::max(323.f,w*.5f-404);}
};
struct GameUI {
    enum Art{Cover,Mark,Portrait,Selection,Health,Dash,Lance,Aura,Vignette,Shade,Count};
    std::array<wi::Resource,Count> art;
    int display=0,body=0;
    Screen screen=Screen::Title,from=Screen::Title;
    int selected=0,lastSelected=0;
    bool keyHints=true,azerty=false,preparing=true;
    float age=0,clock=0,delayedHP=maxHealth;
    float transition=0;
    bool pad=false;
    Preferences options;
    Layout layout;
    void load(bool test);
    bool overTitle()const{return screen==Screen::Title||((screen==Screen::Guide||screen==Screen::Settings)&&from==Screen::Title);}
    void switchTo(Screen s,int index=0){screen=s;selected=index;age=0;}
    void update(const Battle& world,float dt);
    Choice route(const Device& device);
    void draw(wi::graphics::CommandList cmd,const Battle& b,const Effects& fx,const Device& input,const View& view)const;
    const wi::graphics::Texture* texture(Art name)const{return &art[name].GetTexture();}
};
}
