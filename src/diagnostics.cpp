#include "presentation.hpp"
#include <Psapi.h>

namespace vow {
// Test input is directed only to this game's own window. No system cursor moves or
// global keystrokes. Normal input sampling remains in control unless --qa is set.
void Presentation::check(bool result,const char* name){
    if(result){++passed;return;}
    failed=true;
    report+="FAIL frame "+std::to_string(frame)+" "+name+"\n";
}

void Presentation::injectInput(XINPUT_STATE& state){
    auto key=[&](int k,bool held){SendMessageW(window,held?WM_KEYDOWN:WM_KEYUP,k,0);};
    auto tap=[&](int k){key(k,true);key(k,false);};
    auto& pad=state.Gamepad;
    if(frame>=42&&frame<156)device.mouse=view.project(lift(battle.hero.pos+V{4,0},.88f));
    if(frame>=156&&frame<169){pad.sThumbLX=32767;pad.sThumbRY=-32767;}
    if(frame>=222&&frame<266)pad.wButtons=XINPUT_GAMEPAD_X;
    switch(frame){
    case 20:{
        auto pos=ui.layout.button(Screen::Title,0);
        device.mouse={pos.x/ui.layout.w,pos.z/ui.layout.h};
        SendMessageW(window,WM_LBUTTONDOWN,MK_LBUTTON,0);
        break;
    }
    case 21:SendMessageW(window,WM_LBUTTONUP,0,0);break;
    case 22:key('W',true);break;
    case 31:key('W',false);key('Z',true);key('Q',true);break;
    case 42:key('Q',false);key('Z',false);break;
    case 45:SendMessageW(window,WM_LBUTTONDOWN,MK_LBUTTON,0);break;
    case 64:SendMessageW(window,WM_LBUTTONUP,0,0);break;
    case 65:SendMessageW(window,WM_RBUTTONDOWN,MK_RBUTTON,0);break;
    case 66:SendMessageW(window,WM_RBUTTONUP,0,0);break;
    case 85:key('A',true);tap(VK_SPACE);break;
    case 88:key('A',false);break;
    case 102:SendMessageW(window,WM_MOUSEWHEEL,MAKEWPARAM(0,WHEEL_DELTA),0);break;
    case 110:tap(VK_ESCAPE);break;
    case 122:tap('P');break;
    case 125:tap('H');break;
    case 142:lostFocus();break;
    case 143:audio.focus(true);break;
    case 145:case 148:case 151:tap(VK_DOWN);break;
    case 153:tap(VK_RETURN);break;
    case 171:pad.wButtons=XINPUT_GAMEPAD_A;break;
    case 193:case 194:pad.bRightTrigger=239;break;
    case 268:case 328:pad.wButtons=XINPUT_GAMEPAD_START;break;
    case 275:pad.wButtons=XINPUT_GAMEPAD_B;break;
    case 290:
        if(windowless)SetWindowPos(window,nullptr,0,0,1024,768,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
        break;
    case 330:pad.wButtons=XINPUT_GAMEPAD_DPAD_UP;break;
    case 332:pad.wButtons=XINPUT_GAMEPAD_A;break;
    case 339:pad.wButtons=XINPUT_GAMEPAD_DPAD_DOWN;break;
    case 340:pad.wButtons=XINPUT_GAMEPAD_A;break;
    case 347:pad.wButtons=XINPUT_GAMEPAD_B;break;
    }
}
void Presentation::checkInput(){
    const Hero& h=battle.hero;
    switch(frame){
    case 20:check(ui.screen==Screen::Fight&&h.act==Act::Free,"begin click");break;
    case 30:check(h.pos.z>-.95f,"W movement");break;
    case 41:check(h.pos.x<-.5f&&h.pos.z>-.36f,"ZQ movement");break;
    case 46:check(h.act==Act::Swing&&h.facing.x>.99f,"mouse aim and attack");break;
    case 66:check(h.act==Act::Cast||h.specialBuffer>0,"right mouse input buffered during a swing");break;
    case 76:check(h.act==Act::Cast&&h.special>2.6f,"Sunlance released on recovery");break;
    case 86:check(h.act==Act::Dash&&h.facing.x<-.99f&&h.invuln>0,"Space dodge");break;
    case 105:check(view.zoom<1,"mouse wheel");break;
    case 110:check(ui.screen==Screen::Pause,"Escape pause");pauseTime=battle.time;break;
    case 121:check(battle.time==pauseTime,"pause freezes simulation");break;
    case 123:check(ui.screen==Screen::Fight&&battle.time>pauseTime,"P resume");break;
    case 126:check(!ui.keyHints,"HUD hints");break;
    case 143:check(ui.screen==Screen::Pause,"focus loss pause");break;
    case 154:check(ui.screen==Screen::Fight&&battle.time<.06f&&h.hp==100&&h.special==0,"pause restart");break;
    case 165:check(device.usePad&&h.pos.x>.75f&&h.facing.z<-.99f,"left and right sticks");break;
    case 171:check(h.act==Act::Dash,"controller dash");break;
    case 193:check(h.act==Act::Cast&&h.special>2.7f&&device.triggerEdge,"right trigger");break;
    case 194:check(!device.triggerEdge,"trigger edge");break;
    case 226:check(h.act==Act::Swing&&h.combo==1,"controller X");break;
    case 252:check(h.combo>=2,"held combo");snap="gamepad";break;
    case 269:check(ui.screen==Screen::Pause,"Start pause");break;
    case 276:check(ui.screen==Screen::Fight,"B resume");break;
    case 316:
        if(windowless)check(std::abs(GetAspect()-4.f/3)<.001f,"resize to 4:3");
        snap="resized";
        break;
    case 333:check(ui.screen==Screen::Title,"controller main menu");break;
    case 344:check(ui.screen==Screen::Guide,"controller controls");break;
    case 348:check(ui.screen==Screen::Title,"controller return");break;
    }
}
void Presentation::repeatEncounter(){
    if(ui.screen!=Screen::End||ui.age<.24f)return;
    ++runs;
    bool won=battle.result==Result::Victory;
    check(battle.result!=Result::Active,"encounter ended");
    if(pilot.style==0)check(won&&battle.kills==19,"victory");
    if(pilot.style==3)check(!won&&battle.hero.hp==0,"defeat");
    PROCESS_MEMORY_COUNTERS_EX mem{};
    GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&mem),sizeof(mem));
    report+="Run "+std::to_string(runs)+(won?" victory ":" defeat ")+std::to_string(battle.kills)+
        " kills, "+std::to_string(mem.PrivateUsage/1024/1024)+" MiB private\n";
    if(runs>=6){done=true;return;}
    SendMessageW(window,WM_KEYDOWN,'R',0);
    SendMessageW(window,WM_KEYUP,'R',0);
}

// tools/record.py connects stdout to FFmpeg without capturing the desktop.
// The back buffer is the same one used by the F12 screenshot path.
void Presentation::captureVideo(const wi::graphics::Texture& texture){
    using wi::graphics::Format;
    auto reject=[&](const char* reason){check(false,reason);done=true;};
    HANDLE stream=GetStdHandle(STD_OUTPUT_HANDLE);
    if(GetFileType(stream)!=FILE_TYPE_PIPE)return reject("no video pipe");
    static wi::vector<uint8_t> rgba;
    if(!wi::helper::saveTextureToMemory(texture,rgba))return reject("readback");
    auto format=texture.GetDesc().format;
    if(format==Format::R10G10B10A2_UNORM){
        uint32_t* p=reinterpret_cast<uint32_t*>(rgba.data());
        for(size_t i=0;i<rgba.size()/4;i++){
            uint32_t pixel=p[i];
            p[i]=((pixel>>2)&255u)|((pixel>>4)&0xff00u)|((pixel>>6)&0xff0000u)|0xff000000u;
        }
    }else if(format!=Format::R8G8B8A8_UNORM&&format!=Format::R8G8B8A8_UNORM_SRGB){
        return reject("unexpected video format");
    }
    for(size_t sent=0;sent<rgba.size();){
        DWORD written=0;
        if(!WriteFile(stream,rgba.data()+sent,DWORD(rgba.size()-sent),&written,nullptr)||!written)
            return reject("video pipe closed");
        sent+=written;
    }
}
}
