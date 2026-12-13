#include "controls.hpp"
#include <windowsx.h>
namespace vow {
namespace {
V deadzone(SHORT x,SHORT y){
    V stick={x/32767.f,y/32767.f};
    return stick.unit()*sat((stick.len()-.19f)/.77f);
}
}
void Device::vibrate(V motors){
    if(!connected||!usePad)motors={};
    const WORD low=WORD(sat(motors.x)*65535.f+.5f);
    const WORD high=WORD(sat(motors.z)*65535.f+.5f);
    if(low==lastVibration.wLeftMotorSpeed&&high==lastVibration.wRightMotorSpeed)return;
    XINPUT_VIBRATION state{low,high};
    if(XInputSetState(index,&state)==ERROR_SUCCESS)lastVibration=state;
    else lastVibration={};
}
void Device::clear(){
    vibrate({});
    press.fill(false);down.fill(false);
    stick={};right={};buttons=edges=0;
    oldVertical=oldHorizontal=0;
    trigger=leftTrigger=0;triggerEdge=callEdge=false;wheel=0;
}
void Device::message(UINT msg,WPARAM key,LPARAM data){
    int k=int(key);
    bool held=false;
    switch(msg){
    case WM_MOUSEWHEEL:wheel+=GET_WHEEL_DELTA_WPARAM(key)/float(WHEEL_DELTA);return;
    case WM_KEYUP:case WM_KEYDOWN:
        if(k<0||k>=256)return;
        held=msg==WM_KEYDOWN;break;
    case WM_LBUTTONDOWN:case WM_LBUTTONUP:k=VK_LBUTTON;held=msg==WM_LBUTTONDOWN;break;
    case WM_RBUTTONDOWN:case WM_RBUTTONUP:k=VK_RBUTTON;held=msg==WM_RBUTTONDOWN;break;
    case WM_MBUTTONDOWN:case WM_MBUTTONUP:k=VK_MBUTTON;held=msg==WM_MBUTTONDOWN;break;
    default:return;
    }
    if(held&&!down[k]){press[k]=true;pad=false;}
    down[k]=held;
}
void Device::sample(HWND hwnd,float dt,bool offline,const XINPUT_STATE* simulated){
    POINT p{};
    RECT r{};
    GetClientRect(hwnd,&r);
    if(!offline){
        GetCursorPos(&p);
        ScreenToClient(hwnd,&p);
        V next={float(p.x)/std::max(1L,r.right),float(p.y)/std::max(1L,r.bottom)};
        pointerMoved=hadCursor&&(next-mouse).len2()>0.00000008f;
        hadCursor=true;mouse=next;
        if(pointerMoved || press[VK_LBUTTON] || press[VK_RBUTTON])pad=false;
    }
    reconnect-=dt;
    edges=0;triggerEdge=callEdge=false;
    if(simulated||(!offline && (connected || reconnect<=0))){
        XINPUT_STATE state{};
        DWORD status=ERROR_SUCCESS;
        if(simulated)state=*simulated;
        else status=XInputGetState(index,&state);
        if(status!=ERROR_SUCCESS){
            bool wasLive=connected;
            vibrate({});
            connected=false;pad=false;buttons=0;trigger=leftTrigger=0;
            stick=right={};oldVertical=oldHorizontal=0;
            reconnect=.27f;
            index=(index+1)%XUSER_MAX_COUNT;
            if(wasLive)press[VK_ESCAPE]=true;
        }else{
            connected=true;
            auto& g=state.Gamepad;
            stick=deadzone(g.sThumbLX,g.sThumbLY);
            right=deadzone(g.sThumbRX,g.sThumbRY);
            edges=g.wButtons&~buttons;
            buttons=g.wButtons;
            triggerEdge=trigger<98 && g.bRightTrigger>=98;
            trigger=g.bRightTrigger;
            callEdge=leftTrigger<98&&g.bLeftTrigger>=98;
            leftTrigger=g.bLeftTrigger;
            if(edges||triggerEdge||callEdge||stick.len2()>.05f||right.len2()>.05f)pad=true;
        }
    }
    usePad=pad&&connected;
    int sv=stick.z<-.52f?1:stick.z>.52f?-1:0;
    int sh=stick.x<-.52f?-1:stick.x>.52f?1:0;
    bool up=press[VK_UP]||press['W']||press['Z']||(edges&XINPUT_GAMEPAD_DPAD_UP)||(sv==-1&&sv!=oldVertical);
    bool dn=press[VK_DOWN]||press['S']||(edges&XINPUT_GAMEPAD_DPAD_DOWN)||(sv==1&&sv!=oldVertical);
    bool left=press[VK_LEFT]||press['A']||press['Q']||(edges&XINPUT_GAMEPAD_DPAD_LEFT)||(sh==-1&&sh!=oldHorizontal);
    bool rt=press[VK_RIGHT]||press['D']||(edges&XINPUT_GAMEPAD_DPAD_RIGHT)||(sh==1&&sh!=oldHorizontal);
    oldVertical=sv;oldHorizontal=sh;
    vertical=int(dn)-int(up);
    horizontal=int(rt)-int(left);
    confirm=press[VK_RETURN]||press[VK_SPACE]||(edges&XINPUT_GAMEPAD_A);
    pause=press[VK_ESCAPE]||press['P']||(edges&XINPUT_GAMEPAD_START);
    back=press[VK_BACK]||press[VK_ESCAPE]||(edges&XINPUT_GAMEPAD_B);
    restart=press['R']||(edges&XINPUT_GAMEPAD_Y);
}
Input Device::actions(const Battle& world,V aim,float pitch)const{
    Input in;
    if(usePad){
        in.move=stick;
        if(right.len2()>.02f)in.aim=V{right.x,right.z/pitch}.unit();
        else{
            const Foe* best=world.nearest(world.hero.pos);
            if(best)in.aim=(best->pos-world.hero.pos).unit(world.hero.facing);
            else in.aim=stick;
        }
        in.attack=buttons&(XINPUT_GAMEPAD_X|XINPUT_GAMEPAD_RIGHT_SHOULDER);
        in.attackPressed=edges&(XINPUT_GAMEPAD_X|XINPUT_GAMEPAD_RIGHT_SHOULDER);
        in.dash=edges&(XINPUT_GAMEPAD_A|XINPUT_GAMEPAD_B|XINPUT_GAMEPAD_LEFT_SHOULDER);
        in.special=triggerEdge||(edges&XINPUT_GAMEPAD_Y);
        in.invoke=callEdge;
    }else{
        const int right=(down['D']||down[VK_RIGHT])-(down['A']||down['Q']||down[VK_LEFT]);
        const int forward=(down['W']||down['Z']||down[VK_UP])-(down['S']||down[VK_DOWN]);
        in.move=V{float(right),float(forward)}.unit();
        if(down[VK_CONTROL])in.move*=.29f;
        in.aim=aim;
        in.attack=down[VK_LBUTTON]||down['J'];
        in.attackPressed=press[VK_LBUTTON]||press['J'];
        in.dash=press[VK_SPACE]||press[VK_SHIFT]||press[VK_MBUTTON];
        in.special=press[VK_RBUTTON]||press['E']||press['K'];
        in.invoke=press['R'];
    }
    return in;
}
}
