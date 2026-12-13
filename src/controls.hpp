#pragma once
#include "combat.hpp"
#include <WickedEngine.h>
#include <Xinput.h>

namespace vow {
struct Device {
    std::array<bool,256> down{},press{};
    bool pad=false, pointerMoved=false,confirm=false,back=false,pause=false,restart=false;
    bool usePad=false,connected=false,hadCursor=false;
    V mouse{},stick{},right{};
    int vertical=0,horizontal=0,index=0;
    float wheel=0,reconnect=0;
    WORD buttons=0,edges=0;
    BYTE trigger=0,leftTrigger=0;
    bool triggerEdge=false,callEdge=false;
    int oldVertical=0,oldHorizontal=0;
    void message(UINT msg,WPARAM key,LPARAM data);
    void sample(HWND window,float dt,bool offline,const XINPUT_STATE* simulated=nullptr);
    Input actions(const Battle& world,V aim,float pitch=.738f) const;
    void finish(){press.fill(false);wheel=0;}
    // Only controllers used by this session ever receive motor commands.
    XINPUT_VIBRATION lastVibration{};
    void vibrate(V motors);
    void clear();
};
}
