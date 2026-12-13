#include "presentation.hpp"
namespace vow {
// Use this window's message handler, the XInput sampling path and the regular
// UI. Run on a populated in-memory archive so an accidental write is visible.
void Presentation::practiceInput(XINPUT_STATE& state){
    auto key=[&](int code,bool down){SendMessageW(window,down?WM_KEYDOWN:WM_KEYUP,code,0);};
    auto tap=[&](int code){key(code,true);key(code,false);};
    auto& pad=state.Gamepad;
    if(frame>23&&frame<41)device.mouse=view.project(lift(battle.hero.pos+V{0,-2.16f},.88f));
    if(frame>41&&frame<204)device.mouse={.81f,.32f};
    if(frame>=294&&frame<348){
        pad.sThumbLX=-26800;pad.sThumbLY=-23900;
        pad.sThumbRY=30000;
    }
    if(frame>=323&&frame<346)pad.bLeftTrigger=255;
    switch(frame){
    case 1:
        battle.start(91104,House::Sun,0,false,Arm::Meridian);
        battle.startWave(6);
        ui.archive.checkpoint(battle);
        ui.switchTo(Screen::Armory);break;
    case 21:tap(VK_F3);break;
    case 40:tap('F');break;
    case 43:key('W',true);key('A',true);key(VK_CONTROL,true);break;
    case 98:key('A',false);key(VK_CONTROL,false);break;
    case 131:key('W',false);break;
    case 135:tap('R');break;
    case 140:key(VK_TAB,true);key('D',true);break;
    case 154:tap(VK_SPACE);break;
    case 184:key('D',false);key(VK_TAB,false);break;
    case 196:tap('2');break;
    case 202:key('J',true);break;
    case 215:tap(VK_F2);break;
    case 217:key('J',false);tap('I');break;
    case 228:tap(VK_F2);break;
    case 240:tap('H');break;
    case 251:tap('H');tap('F');break;
    case 253:tap('3');break;
    case 258:tap('K');break;
    case 270:tap(VK_ESCAPE);break;
    case 280:pad.wButtons=XINPUT_GAMEPAD_LEFT_THUMB;break;
    case 309:pad.wButtons=XINPUT_GAMEPAD_LEFT_THUMB;break;
    case 352:pad.wButtons=XINPUT_GAMEPAD_DPAD_LEFT;break;
    case 362:pad.wButtons=XINPUT_GAMEPAD_DPAD_DOWN;break;
    case 365:pad.wButtons=XINPUT_GAMEPAD_DPAD_UP;break;
    case 368:pad.wButtons=XINPUT_GAMEPAD_DPAD_DOWN;break;
    case 371:pad.wButtons=XINPUT_GAMEPAD_RIGHT_THUMB;break;
    case 377:pad.wButtons=XINPUT_GAMEPAD_B;break;
    case 389:pad.wButtons=XINPUT_GAMEPAD_START;break;
    case 393:pad.wButtons=XINPUT_GAMEPAD_DPAD_DOWN;break;
    case 408:pad.wButtons=XINPUT_GAMEPAD_A;break;
    case 412:lostFocus();break;
    case 413:audio.focus(true);break;
    case 424:{
        auto pos=ui.layout.practice();
        device.mouse={pos.x/ui.layout.w,pos.z/ui.layout.h};
        SendMessageW(window,WM_LBUTTONDOWN,MK_LBUTTON,0);break;
    }
    case 426:SendMessageW(window,WM_LBUTTONUP,0,0);break;
    case 430:tap(VK_F2);break;
    case 436:lostFocus();break;
    case 437:audio.focus(true);break;
    case 452:tap(VK_ESCAPE);break;
    case 465:tap(VK_RETURN);break;
    }
}
void Presentation::checkPractice(){
    const auto& h=battle.hero;
    const bool live=battle.phase==Phase::Practice&&ui.screen==Screen::Fight;
    if(live){
        check(!battle.nearest(h.pos)&&!armory.active&&battle.result==Result::Active,"practice is clear");
        auto within=[&](P point){
            const auto v=view.project(point);
            return v.x>.016f&&v.x<.984f&&v.z>.045f&&v.z<.941f;
        };
        check(within(actors.boots[0])&&within(actors.boots[1])&&within(lift(h.pos,2.38f)),"full body in practice frame");
    }
    if(frame<465){
        const auto& slot=ui.archive.saved;
        check(ui.archive.available&&slot.seed==91104&&slot.wave==6&&slot.arm==Arm::Meridian&&
              slot.phase!=Phase::Practice&&ui.profile().attempts==0&&ui.profile().arm==Arm::Dawnfire,
              "practice preserves descent and loadout");
    }
    switch(frame){
    case 34:check(live&&battle.arm==Arm::Dawnfire,"enter from Armory");snap="practice";break;
    case 87:check(live&&h.groundSpeed.len()>1.8f&&h.groundSpeed.len()<2.1f&&h.pos.x<-.8f&&h.pos.z>.8f&&h.facing.z<-.99f,"walk backwards diagonally");snap="walking";break;
    case 119:check(live&&h.groundSpeed.z>6.6f&&h.facing.z<-.99f,"backpedal");snap="backpedal";break;
    case 135:check(live&&h.pos.len()<.0001f,"recenter");pauseTime=battle.time;break;
    case 174:check(live&&h.act==Act::Dash&&ui.practiceSlow&&battle.time-pauseTime<.245f,"slow dash");snap="slow-dash";break;
    case 213:check(live&&battle.arm==Arm::Talons&&h.act==Act::Swing,"practice Talons");break;
    case 215:pauseTime=battle.time;break;
    case 223:check(ui.screen==Screen::Photo&&ui.photoSolo&&battle.time==pauseTime,"isolated pose");break;
    case 247:check(live&&!ui.practiceHints&&battle.time>pauseTime,"clean live practice");snap="free";break;
    case 266:check(live&&h.act==Act::Cast&&battle.arm==Arm::Meridian,"practice Meridian");break;
    case 271:check(armory.active&&ui.selected==2&&armory.arm==2,"return to preview");break;
    case 285:check(live&&device.usePad&&battle.arm==Arm::Meridian,"controller practice");break;
    case 341:check(live&&h.facing.z>.99f&&h.groundSpeed.z<0&&ui.practiceSlow&&ui.faceLock.z>.99f,"pad reverse diagonal");snap="practice-pad";break;
    case 363:check(live&&!ui.practiceHints&&battle.arm==Arm::Talons,"pad hide and cycle");break;
    case 366:check(live&&h.pos.len()<.0001f,"pad reset");break;
    case 374:check(photo.active,"pad photograph");break;
    case 382:check(live&&h.act==Act::Free,"pad photo return without dash");break;
    case 400:check(armory.active&&ui.selected==4,"practice button focused");snap="armory-pad";break;
    case 409:check(live,"launch focused button");break;
    case 415:case 440:check(armory.active&&!photo.active&&ui.selected==1,"focus loss to Armory");break;
    case 425:check(live&&h.act==Act::Free,"mouse practice without accidental attack");break;
    case 457:check(ui.screen==Screen::Title&&ui.selected==0,"return to Continue");break;
    case 476:check(ui.screen==Screen::Fight&&battle.wave==6&&battle.arm==Arm::Meridian&&battle.seed==91104,"resume saved chamber");break;
    }
}
}
