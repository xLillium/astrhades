#include "bestiary.hpp"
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

// Inspect the combat-sized props and hand sockets using the real skinned mesh
// in the renderer. These isolated poses are separate from the playable film.
void Presentation::studyPose(){
    photo.active=true;
    const int page=(frame-1)/240;
    if(page>=3){done=true;return;}
    int f=(frame-1)%240;
    battle.arm=Arm(page);
    auto& h=battle.hero;
    h={};h.pos={};h.facing=h.seek=h.dashDir={0,-1};
    float turn=.33f,elev=.205f,half=1.678f,distance=6.9f;
    P target={0,1.203f,0};
    const char* label=nullptr;
    if(f<48){
        const char* name[]={"front","side","reverse","back"};
        const float orbit[]={.245f,1.51f,-1.32f,2.52f};
        turn=orbit[f/12];
        if(f%12==10)label=name[f/12];
    }else if(f<84){
        int i=(f-48)/12;
        turn=i==0?.93f:i==1?-1.27f:-.45f;
        half=.424f;distance=2.14f;
        target=page==0?P{-.36f,1.24f,-.41f}:page==1?P{-.32f,1.846f,-.449f}:P{-.406f,1.22f,-.21f};
        if(i==2)target=page==0?P{.433f,1.36f,-.493f}:page==1?P{.194f,1.57f,-.55f}:P{.163f,1.55f,-.724f};
        if(f%12==10)label=i==0?"grip":i==1?"palm":"other";
    }else if(f<108){
        h.groundSpeed=h.velocity={0,-6.75f};h.walk=(f-84)*tau/24;
        h.pos.z=-.109f*(f-84);target.z=h.pos.z;
        turn=.96f;
        if(f==94||f==105)label=f==94?"run":"stride";
    }else if(f<198){
        int n=(f-108)/30;
        h.act=Act::Swing;h.combo=h.serial=n+1;h.duration=aspect(battle.arm).timing[n];
        h.time=((f-108)%30)/30.f*h.duration;
        turn=n==1?-1.07f:.88f;half=2.132f;distance=8.91f;
        if(f%30==26)label=n==0?"attack":n==1?"return":"spin";
        if(f%30==2)label=n==0?"follow":n==1?"recover":"wheel";
        if(page==1&&f>=193){
            half=1.623f;
            turn=f<195?1.38f:.19f;
            if(f==194)label="profile";
            if(f==196)label="crossed";
        }
    }else{
        h.act=f<219?Act::Dash:Act::Cast;
        h.time=((f-198)%21)/21.f;h.duration=1;
        turn=1.14f;half=2.02f;
        if(f==206||f==227)label=f==206?"dash":"cast";
    }
    if(label)snap="study-"+std::to_string(page)+"-"+label;
    const P towards=lift(dir(pi+turn)*std::cos(elev),std::sin(elev));
    camera->Eye=xyz(target+towards*distance);camera->At=xyz(-towards);
    camera->Up={0,1,0};camera->aperture_size=.12f;camera->focal_length=distance;
    camera->fov=2*std::atan(half/distance);camera->zNearP=.09f;camera->zFarP=75.f;
    camera->UpdateCamera();
}

// A single continuous take, captured through the same controls as the player.
// The fight uses the usual pilot, with an orbit around its first sword strike.
void Presentation::heroTake(){
    const int n=frame-firstVideoFrame;
    device.right={};
    if(talonReel){
        if(n==17)device.vertical=1;
        if(n==39||n==402)device.confirm=true;
        if(n==55||n==372)device.press['H']=true;
        if(n>=65&&n<165)device.right={.873f*std::sin((n-65)*tau/100),0};
        if(n==166)device.press[VK_SPACE]=true;
        device.down[VK_SHIFT]=n>=166&&n<336;
        if(n==378)device.press['2']=true;
    }else{
        if(n==31)device.vertical=1;
        if(n==52||n==614)device.confirm=true;
        if(n>=72&&n<115)device.right={.34f,0};
        if(n==119)device.wheel=8;
        if(n>=129&&n<183)device.right={-.36f,0};
        if(n==190)device.press[VK_RBUTTON]=true;
        if(n==218||n==345||n==459)device.press[VK_SPACE]=true;
        if(n==310||n==417)device.horizontal=1;
        if(n==575)device.press['1']=true;
    }
    if(ui.screen==Screen::Fight){
        navigate();
        if(battle.phase==Phase::Gift&&battle.phaseTime>1.3f)device.press['1'+pilot.pick(battle)]=true;
        bool pose=talonReel?(battle.hero.combo==3&&battle.hero.progress()>.79f):battle.hero.progress()>.21f;
        if(!inspected&&battle.hero.act==Act::Swing&&pose){
            inspected=frame;
            device.press[VK_F2]=true;
            if(talonReel)device.press['I']=true;
        }
    }else if(ui.screen==Screen::Photo){
        int age=frame-inspected;
        if(age==1){
            device.press['H']=true;
            if(talonReel)device.wheel=2;
        }
        const float arc=std::sin(pi*sat(age/109.f));
        device.right=talonReel?V{-.521f*arc,-.07f*arc}:V{.92f*arc,.21f*arc};
        if(age==109)device.back=true;
    }
}

void Presentation::inspectRig(){
    if(frame==1)ui.switchTo(Screen::Armory,int(ui.profile().arm));
    if(frame==28)device.wheel=8;
    if(frame==53)device.press[VK_RBUTTON]=true;
    if(frame==64||frame==197||frame==317)device.press[VK_SPACE]=true;
    if(frame==74)device.down[VK_SHIFT]=true;
    if(frame==88){
        check(ui.previewSlow&&armory.playing&&std::abs(armory.elapsed-.11833f)<.001f,"slow preview with Shift");
        device.down[VK_SHIFT]=false;
    }
    if(frame==219)check(ui.previewSlow&&armory.playing&&std::abs(armory.elapsed-.09433f)<.001f,"slow preview with left trigger");
    if(frame==221)check(!ui.previewSlow&&armory.playing,"resume preview speed");
    if(frame==170||frame==301)device.horizontal=1;
    if(frame==435)device.back=true;
    if(frame==440)device.confirm=true;
    if(frame==455)device.press['1']=true;
    if(frame==19||frame==23||frame==311||frame==315)device.press['H']=true;
    if(frame==21||frame==313){
        check(ui.armorySolo&&armory.arm==(frame==21?0:2),"full Armory weapon view");
        snap=frame==21?"dawnfire-full":"meridian-full";
    }
    if(frame==25)snap="hero";
    if(frame==51)snap="helm";
    if(frame==49)device.mouse={.19f,.43f};
    if(frame==50)device.press[VK_LBUTTON]=device.down[VK_LBUTTON]=true;
    if(frame==52)device.mouse.x+=.12f;
    if(frame==53){
        device.down[VK_LBUTTON]=false;
        check(armory.yawOffset<-.7f,"drag hero");
    }
    if(frame==58)check(armory.yawOffset==0.f&&!armory.drag,"reset rotation");
    // Both side views matter. A front view alone can hide a reversed socket
    // or two props sitting at exactly the same depth.
    if(frame==173){armory.yawOffset=-1.63f;snap="talons-right";}
    if(frame==176){armory.yawOffset=-.78f;snap="talons-quarter";}
    if(frame==179){armory.yawOffset=1.51f;snap="talons-left";}
    if(frame==182){armory.yawOffset=.71f;snap="talons-other";}
    if(frame==185)device.press[VK_RBUTTON]=true;
    if(frame==189)snap="talons";
    if(frame==190){device.press['H']=true;device.mouse={.77f,.41f};}
    if(frame==191){
        device.mouse={.77f,.41f};
        device.press[VK_LBUTTON]=device.down[VK_LBUTTON]=true;
        snap="talons-full";
    }
    if(frame==192){
        check(ui.armorySolo&&ui.turningHero&&armory.arm==1,"full view drag over the hidden cards");
        device.down[VK_LBUTTON]=false;
        device.confirm=true;
    }
    if(frame==193){
        check(ui.saved&&ui.shutter>0&&ui.armorySolo,"full Armory capture");
        device.edges|=XINPUT_GAMEPAD_Y;
    }
    if(frame==194){
        device.press[VK_RBUTTON]=true;
        check(!ui.armorySolo&&armory.arm==1&&ui.profile().arm==Arm::Dawnfire,"leave full view without equipping");
    }
    if(frame==251){
        device.press[VK_F2]=true;
        pauseTime=armory.elapsed;
    }
    if(frame==252){
        armory.yawOffset-=.86f;
        snap="talons-frozen";
    }
    if(frame==253){
        check(ui.previewFrozen&&pauseTime==armory.elapsed&&armory.cut==3,"freeze both Talons");
        auto follows=[](const BladeTrail& trail,P tip){
            return trail.count>1&&(trail.path[trail.count-1].tip-tip).len()<.0002f;
        };
        check(follows(actors.trail,actors.bladeTip)&&follows(actors.secondTrail,actors.otherTip),
              "both trails turn with the frozen pose");
        device.press[VK_RBUTTON]=true;
    }
    if(frame==254)device.edges|=XINPUT_GAMEPAD_LEFT_SHOULDER;
    if(frame==255)check(!ui.previewFrozen&&armory.elapsed>pauseTime,"resume a frozen preview");
    if(frame==280){
        check(armory.playing&&!armory.cut,"Talons easing out of the crossed pose");
        snap="talons-unfold";
    }
    if(frame==294)check(!armory.playing,"Talons back in the ready pose");
    if(frame==310)snap="meridian";
    if(frame==432)snap="recovery";
    if(frame==475)snap="returned";
    for(int f:{75,81,88,99,105,118,129,139,149,162,208,212,218,224,231,236,244,250,260,266,272,330,365,399}){
        if(frame==f)snap="cut-"+std::to_string(f);
    }
    if(frame==51)check(armory.zoom>.90f,"Armory close-up");
    if(frame==76||frame==203||frame==325)check(armory.playing,"preview combo");
    if(frame==189||frame==310)check(armory.arm==(frame==189?1:2),"preview switch");
    if(frame==437)check(ui.screen==Screen::Title&&!armory.active,"close live Armory");
    if(frame==475)check(ui.screen==Screen::Fight&&battle.phase==Phase::Fight,"return to play");
    if(frame==479){
        pauseTime=battle.time;
        device.press[VK_F2]=true;
    }
    if(frame==496){
        check(ui.screen==Screen::Photo&&photo.active&&battle.time==pauseTime,"photo mode pauses play");
        snap="photo";
    }
    if(frame==499)device.confirm=true;
    if(frame==501){
        check(ui.saved&&ui.shutter>0,"clean screenshot");
        device.press['F']=true;device.wheel=4;
    }
    if(frame==506||frame==520)device.press['I']=true;
    if(frame==517){
        bool hidden=!actors.company.visible();
        check(ui.photoSolo&&hidden&&effects.active==0&&battle.time==pauseTime,"isolated hero");
        check(effects.particles.hidden()&&effects.particles.frozen(),"hide paused GPU effects");
        snap="isolated";
    }
    if(frame==524){
        bool visible=actors.company.visible();
        check(!ui.photoSolo&&visible&&battle.time==pauseTime,"restore photographed enemies");
        check(ui.lens==2&&photo.distance<4,"portrait focus and zoom");
        check(!effects.particles.hidden()&&effects.particles.frozen(),"restore frozen GPU particles");
        snap="zoom";
    }
    if(frame==528)device.press['H']=true;
    if(frame>=528&&frame<579)device.right={1,.24f};
    if(frame==579)device.right={};
    if(frame==580)check(!ui.photoControls&&battle.time==pauseTime,"freeze during orbit");
    if(frame==590)snap="orbit";
    if(frame==594)device.back=true;
    if(frame==601){
        check(!photo.active&&ui.screen==Screen::Fight&&battle.time>pauseTime,"return from photo mode");
        device.pause=true;
    }
    if(frame==607)check(photo.active&&ui.pad,"controller orbit mode");
    if(frame==608)check(ui.photoSolo,"isolate with right bumper");
    if(frame==612)check(!photo.active&&!ui.photoSolo&&ui.screen==Screen::Pause,"photo returns to pause");
    if(frame==613)device.pause=true;
    if(frame>620&&inspected==0&&battle.hero.act==Act::Swing&&battle.hero.progress()>.21f){
        inspected=frame;device.press[VK_F2]=true;
    }
    if(inspected&&frame==inspected+1)device.press['H']=true;
    if(inspected&&frame==inspected+14)snap="strike";
    if(inspected&&frame==inspected+22)device.back=true;
    if(frame==829)check(inspected>0&&!photo.active,"live swing capture");
}

void Presentation::injectInput(XINPUT_STATE& state){
    auto key=[&](int k,bool held){SendMessageW(window,held?WM_KEYDOWN:WM_KEYUP,k,0);};
    auto tap=[&](int k){key(k,true);key(k,false);};
    auto& pad=state.Gamepad;
    if(frame>=78&&frame<190)device.mouse=view.project(lift(battle.hero.pos+V{4,0},.88f));
    if(frame>=221&&frame<234){pad.sThumbLX=32767;pad.sThumbRY=-32767;}
    if(frame>=287&&frame<331)pad.wButtons=XINPUT_GAMEPAD_X;
    switch(frame){
    case 20:{
        auto pos=ui.layout.button(Screen::Title,0);
        device.mouse={pos.x/ui.layout.w,pos.z/ui.layout.h};
        SendMessageW(window,WM_LBUTTONDOWN,MK_LBUTTON,0);
        break;
    }
    case 21:SendMessageW(window,WM_LBUTTONUP,0,0);break;
    case 32:tap('R');break;
    case 45:case 50:tap(VK_TAB);break;
    case 55:tap('1');break;
    case 58:key('W',true);break;
    case 67:key('W',false);key('Z',true);key('Q',true);break;
    case 78:key('Q',false);key('Z',false);break;
    case 81:SendMessageW(window,WM_LBUTTONDOWN,MK_LBUTTON,0);break;
    case 100:SendMessageW(window,WM_LBUTTONUP,0,0);break;
    case 101:SendMessageW(window,WM_RBUTTONDOWN,MK_RBUTTON,0);break;
    case 102:SendMessageW(window,WM_RBUTTONUP,0,0);break;
    case 121:key('A',true);tap(VK_SPACE);break;
    case 124:key('A',false);break;
    case 138:SendMessageW(window,WM_MOUSEWHEEL,MAKEWPARAM(0,WHEEL_DELTA),0);break;
    case 146:tap(VK_ESCAPE);break;
    case 158:tap('P');break;
    case 161:tap('H');break;
    case 178:lostFocus();break;
    case 179:audio.focus(true);break;
    case 181:case 184:case 187:tap(VK_DOWN);break;
    case 189:tap(VK_RETURN);break;
    case 194:tap(VK_DOWN);break;
    case 197:tap(VK_RETURN);break;
    case 209:pad.wButtons=XINPUT_GAMEPAD_Y;break;
    case 220:pad.wButtons=XINPUT_GAMEPAD_A;break;
    case 236:pad.wButtons=XINPUT_GAMEPAD_A;break;
    case 258:case 259:pad.bRightTrigger=239;break;
    case 333:case 393:pad.wButtons=XINPUT_GAMEPAD_START;break;
    case 340:pad.wButtons=XINPUT_GAMEPAD_B;break;
    case 355:
        if(windowless)SetWindowPos(window,nullptr,0,0,1024,768,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
        break;
    case 395:pad.wButtons=XINPUT_GAMEPAD_DPAD_UP;break;
    case 397:pad.wButtons=XINPUT_GAMEPAD_A;break;
    case 401:case 403:case 421:case 423:case 440:pad.wButtons=XINPUT_GAMEPAD_DPAD_DOWN;break;
    case 406:case 426:case 445:pad.wButtons=XINPUT_GAMEPAD_A;break;
    case 410:pad.wButtons=XINPUT_GAMEPAD_DPAD_RIGHT;break;
    case 413:pad.wButtons=XINPUT_GAMEPAD_A;break;
    case 427:pad.wButtons=XINPUT_GAMEPAD_Y;break;
    case 429:pad.wButtons=XINPUT_GAMEPAD_DPAD_DOWN;break;
    case 430:case 433:case 449:pad.wButtons=XINPUT_GAMEPAD_B;break;
    case 453:case 455:case 457:case 459:pad.wButtons=XINPUT_GAMEPAD_DPAD_UP;break;
    case 461:pad.wButtons=XINPUT_GAMEPAD_A;break;
    case 467:case 477:pad.wButtons=XINPUT_GAMEPAD_BACK;break;
    case 470:case 474:pad.wButtons=XINPUT_GAMEPAD_RIGHT_SHOULDER;break;
    case 481:pad.bLeftTrigger=246;break;
    case 484:tap('P');break;
    case 486:tap(VK_UP);break;
    case 489:case 497:case 501:tap(VK_RETURN);break;
    case 494:case 499:tap(VK_DOWN);break;
    case 524:{
        V p=ui.layout.card(1);
        device.mouse={p.x/ui.layout.w,p.z/ui.layout.h};
        SendMessageW(window,WM_LBUTTONDOWN,MK_LBUTTON,0);
        break;
    }
    case 526:tap(VK_SPACE);break;
    case 531:SendMessageW(window,WM_LBUTTONUP,0,0);break;
    case 548:tap('R');break;
    case 551:tap('M');break;
    case 554:tap('C');break;
    case 556:{
        V p=ui.layout.bookshelf();
        device.mouse={p.x/ui.layout.w,p.z/ui.layout.h};
        SendMessageW(window,WM_LBUTTONDOWN,MK_LBUTTON,0);
        break;
    }
    case 557:SendMessageW(window,WM_LBUTTONUP,0,0);break;
    case 560:tap('G');break;
    case 558:tap(VK_RIGHT);break;
    case 561:tap('C');break;
    case 565:tap('P');break;
    case 567:tap(VK_UP);break;
    case 569:tap(VK_RETURN);break;
    case 573:case 578:case 611:case 621:case 646:{
        V p=frame==573?ui.layout.button(Screen::Title,3):frame==646?ui.layout.oath(0):ui.layout.shrine(9);
        device.mouse={p.x/ui.layout.w,p.z/ui.layout.h};
        SendMessageW(window,WM_LBUTTONDOWN,MK_LBUTTON,0);
        break;
    }
    case 574:case 579:case 612:case 622:case 647:SendMessageW(window,WM_LBUTTONUP,0,0);break;
    case 581:pad.wButtons=XINPUT_GAMEPAD_DPAD_UP;break;
    case 584:case 605:pad.wButtons=XINPUT_GAMEPAD_A;break;
    case 589:
        // No real save is loaded. Emulate the victories needed to open Ember II.
        ui.archive.profile.wins=2;ui.archive.profile.best=12;ui.archive.profile.topHeat=1;
        break;
    case 592:pad.wButtons=XINPUT_GAMEPAD_DPAD_RIGHT;break;
    case 616:tap('1');break;
    case 628:tap('3');break;
    case 634:tap(VK_ESCAPE);break;
    case 637:case 653:case 662:tap(VK_RETURN);break;
    case 659:tap(VK_RIGHT);break;
    }
}
void Presentation::checkInput(){
    const Hero& h=battle.hero;
    switch(frame){
    case 20:check(ui.screen==Screen::Fight&&h.act==Act::Free,"begin click");break;
    case 31:check(battle.phase==Phase::Gift&&battle.time==0,"opening blessing");break;
    case 34:check(battle.redraws==1&&battle.bonusDraw==0,"keyboard redraw");break;
    case 46:check(ui.screen==Screen::Build&&battle.time==0,"Tab from opening draft");break;
    case 51:check(ui.screen==Screen::Fight&&battle.offerOpen(),"return to opening draft");break;
    case 56:check(battle.book.count==1&&battle.phase==Phase::Fight,"number selects a blessing");break;
    case 66:check(h.pos.z>-.95f,"W movement");break;
    case 77:check(h.pos.x<-.5f&&h.pos.z>-.36f,"ZQ movement");break;
    case 82:check(h.act==Act::Swing&&h.facing.x>.99f,"mouse aim and attack");break;
    case 102:check(h.act==Act::Cast||h.specialBuffer>0,"right mouse input buffered during a swing");break;
    case 112:check(h.act==Act::Cast&&h.special>2.6f,"Sunlance released on recovery");break;
    case 122:check(h.act==Act::Dash&&h.facing.x<-.99f&&h.invuln>0,"Space dodge");break;
    case 141:{
        check(view.zoom<1,"mouse wheel");
        Device keyboard;
        keyboard.down['S']=keyboard.down['D']=keyboard.down[VK_CONTROL]=true;
        auto walk=keyboard.actions(battle,{0,1});
        check(std::abs(walk.move.len()-.29f)<.00001f&&walk.move.x>0&&walk.move.z<0&&walk.aim.z==1,
              "walk a reverse diagonal independently of aim");
        keyboard.down[VK_CONTROL]=false;
        auto sprint=keyboard.actions(battle,{0,1});
        check((walk.move-sprint.move*.29f).len()<.00001f,"keyboard stride on Ctrl release");
        // Exercise the same projection as a live cursor at three aspect ratios.
        wi::scene::CameraComponent testCamera;
        for(float aspect:{4.f/3,16.f/9,21.f/9}){
            View testView;
            testView.update(testCamera,battle,aspect,0,0,0,false,false);
            const V cursor={.73f,.41f};
            V stable=testView.aim(cursor,h.pos);
            V impulse={.19f,-.11f};
            testView.update(testCamera,battle,aspect,0,1,0,false,false,impulse);
            check(testView.jitter.len()>.01f,"directional camera response");
            check((testView.aim(cursor,h.pos)-stable).len()<.00001f,"impacts preserve aim");
            testView.update(testCamera,battle,aspect,0,1,0,true,false,impulse);
            check(testView.jitter.len2()==0,"reduced motion rejects recoil");
            testView.update(testCamera,battle,aspect,0,0,0,false,false,impulse);
            check(testView.jitter.len2()==0,"disabled camera shake rejects recoil");
            View coarse=testView;
            coarse.update(testCamera,battle,aspect,1.f/30,0,0,false,false);
            for(int i=0;i<4;i++)testView.update(testCamera,battle,aspect,tick,0,0,false,false);
            check((testView.focus-coarse.focus).len()<.00001f,"camera response rate independence");
        }
        break;
    }
    case 146:check(ui.screen==Screen::Pause,"Escape pause");pauseTime=battle.time;break;
    case 157:check(battle.time==pauseTime,"pause freezes simulation");break;
    case 159:check(ui.screen==Screen::Fight&&battle.time>pauseTime,"P resume");break;
    case 162:check(!ui.keyHints,"HUD hints");break;
    case 179:check(ui.screen==Screen::Pause,"focus loss pause");break;
    case 191:check(ui.screen==Screen::Abandon,"restart confirmation");break;
    case 198:check(ui.screen==Screen::Fight&&battle.phase==Phase::Gift&&h.hp==100&&h.special==0,"pause restart");break;
    case 212:check(device.usePad&&battle.redraws==1,"controller redraw");break;
    case 220:check(battle.book.count==1&&battle.phase==Phase::Fight&&h.act==Act::Free,"controller accepts without dash");break;
    case 230:check(device.usePad&&h.pos.x>.75f&&h.facing.z<-.99f,"left and right sticks");break;
    case 236:
        check(h.act==Act::Dash,"controller dash");
        check(feedback.motors(1).len2()>0,"dash creates a controller pulse");
        check(!device.lastVibration.wLeftMotorSpeed&&!device.lastVibration.wRightMotorSpeed,"synthetic input silences hardware");
        break;
    case 258:check(h.act==Act::Cast&&h.special>2.7f&&device.triggerEdge,"right trigger");break;
    case 259:check(!device.triggerEdge,"trigger edge");break;
    case 291:check(h.act==Act::Swing&&h.combo==1,"controller X");break;
    case 317:check(h.combo>=2,"held combo");snap="gamepad";break;
    case 334:
        check(ui.screen==Screen::Pause,"Start pause");
        check(!feedback.motors(1).len2()&&!feedback.recoil().len2(),"pause cancels impact feedback");
        break;
    case 341:check(ui.screen==Screen::Fight,"B resume");break;
    case 381:
        if(windowless)check(std::abs(GetAspect()-4.f/3)<.001f,"resize to 4:3");
        snap="resized";
        break;
    case 398:check(ui.screen==Screen::Title,"controller main menu");break;
    case 400:check(ui.archive.available&&ui.selected==0,"continue available after leaving");break;
    case 407:check(ui.screen==Screen::Armory,"controller armory");break;
    case 415:check(ui.screen==Screen::Title&&ui.profile().arm==Arm::Talons&&ui.selected==1,"controller equip");break;
    case 427:check(ui.screen==Screen::Shrine&&ui.library>=0,"controller reliquary collection");break;
    case 429:check(ui.highlight==1&&ui.library>=0,"controller collection details");break;
    case 431:check(ui.screen==Screen::Shrine&&ui.library<0,"collection returns to reliquary");break;
    case 446:check(ui.screen==Screen::Guide,"controller controls");break;
    case 450:check(ui.screen==Screen::Title,"controller return");break;
    case 462:check(ui.screen==Screen::Fight&&battle.arm==Arm::Dawnfire&&battle.time<.12f&&battle.book.count==1,"continue original arm and gift");break;
    case 469:check(ui.screen==Screen::Build,"controller inspect");break;
    case 471:check(ui.screen==Screen::Build&&ui.leaf==1,"controller map");snap="map-pad";break;
    case 475:check(ui.screen==Screen::Build&&ui.leaf==2,"controller bonds");snap="bonds-pad";break;
    case 478:check(ui.screen==Screen::Fight,"controller leave build");break;
    case 482:check(h.invocationBuffer>.204f&&battle.invocations==0,"left trigger activation buffered while charging");break;
    case 490:check(ui.screen==Screen::Title&&ui.archive.available,"keyboard save and return");break;
    case 498:check(ui.screen==Screen::Abandon,"confirm replacing checkpoint");break;
    case 502:check(battle.arm==Arm::Talons&&battle.offerOpen(),"newly equipped arm active on fresh run");break;
    case 525:check(battle.phase==Phase::Fight&&battle.book.count==1&&h.act==Act::Free,"held card click suppresses attack");break;
    case 527:check(h.act==Act::Dash,"dash without releasing mouse after a choice");break;
    case 549:check(h.invocationBuffer>.204f&&battle.invocations==0,"R buffers invocation instead of restarting in combat");break;
    case 552:check(ui.screen==Screen::Build&&ui.leaf==1,"M hotkey");break;
    case 555:check(ui.screen==Screen::Build&&ui.leaf==2,"C hotkey");break;
    case 557:check(ui.library==0&&ui.highlight==5,"click to open bond in collection");break;
    case 559:check(ui.library==1,"browse the next patron");snap="collection-pad";break;
    case 560:check(ui.library<0&&ui.leaf==2,"return to bonds");break;
    case 562:check(ui.screen==Screen::Fight,"repeat C to return to combat");break;
    case 575:check(ui.screen==Screen::Shrine,"click the reliquary");break;
    case 580:check(ui.screen==Screen::Oaths&&ui.selected==0,"oath preview");break;
    case 585:check(ui.screen==Screen::Oaths&&ui.selected==1&&!ui.profile().heat,"locked before first win");snap="oaths-locked";break;
    case 600:check(ui.selected==2&&ui.pad,"controller oath selection");snap="oaths-pad";break;
    case 606:check(ui.screen==Screen::Shrine&&ui.profile().heat==2,"equip Ember II");break;
    case 617:check(ui.screen==Screen::Shrine&&ui.profile().heat==1,"keyboard oath shortcut");break;
    case 629:check(ui.screen==Screen::Oaths&&ui.selected==3&&ui.profile().heat==1,"locked upper tier");break;
    case 635:check(ui.screen==Screen::Shrine&&ui.selected==9&&ui.profile().heat==1,"cancel oath change");break;
    case 642:check(ui.screen==Screen::Oaths&&ui.selected==1,"reopen equipped oath");break;
    case 648:check(ui.screen==Screen::Shrine&&ui.profile().heat==0,"click Oathbound");break;
    case 654:check(ui.screen==Screen::Oaths&&ui.selected==0,"reopen default difficulty");break;
    case 663:check(ui.screen==Screen::Shrine&&ui.profile().heat==0,"return from oaths");break;
    }
}
void Presentation::repeatEncounter(){
    if(ui.screen!=Screen::End||ui.age<.24f)return;
    ++runs;
    bool won=battle.result==Result::Victory;
    check(battle.result!=Result::Active,"encounter ended");
    if(pilot.style==0)check(won&&battle.wave==lastChamber&&battle.kills>=60,"victory");
    if(pilot.style==3)check(!won&&battle.hero.hp==0,"defeat");
    PROCESS_MEMORY_COUNTERS_EX mem{};
    GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&mem),sizeof(mem));
    report+="Run "+std::to_string(runs)+(won?" victory ":" defeat ")+std::to_string(battle.kills)+
        " kills, "+std::to_string(mem.PrivateUsage/1024/1024)+" MiB private\n";
    if(runs>=6){done=true;return;}
    ui.archive.profile.arm=Arm(runs%3);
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

namespace vow {
void Presentation::navigate(){
    // Exercise live menu inputs as well as movement. A tour plays the same
    // combat as a run from the title, with a repeatable policy for decisions.
    if(battle.result!=Result::Active)return;
    const auto& b=battle;
    float t=b.phaseTime;
    if(b.phase==Phase::Visit&&t>(film?2.36f:tour?1.13f:.24f)&&b.walkingTo<0){
        device.press['F']=true;
    }else if(b.phase==Phase::Gift){
        int choice=pilot.pick(b);
        if(t>.16f){
            device.mouse=b.source==Source::Haven?ui.layout.pact(choice):ui.layout.card(choice);
            device.mouse={device.mouse.x/ui.layout.w,device.mouse.z/ui.layout.h};
            device.pointerMoved=true;
        }
        if(t>=(soak?.19f:film?2.36f:tour?1.13f:.31f))device.press['1'+choice]=true;
    }else if(b.phase==Phase::Exits){
        int choice=pilot.destination(b);
        if((tour||film)&&(b.wave==4||b.wave==8))choice=b.routes[0].haven()?0:1;
        if(film&&t>.6f&&b.walkingTo<0&&b.wave==6&&!(inspected&2)){
            device.press['C']=true;inspected|=2;return;
        }
        if(film&&t>.6f&&b.walkingTo<0&&b.wave==10&&!(inspected&4)){
            device.press[VK_TAB]=true;inspected|=4;return;
        }
        if((tour||film)&&t>(film?1.19f:.69f)&&b.wave==4&&b.walkingTo<0&&!(inspected&1)){
            inspected|=1;device.press['M']=true;
            device.pointerMoved=false;
            return;
        }
        V tag=ui.layout.sign(b,view,choice);
        device.mouse={tag.x/ui.layout.w,tag.z/ui.layout.h};
        device.pointerMoved=true;
        if(t>=(soak?.09f:film?1.3f:tour?.74f:.23f)&&b.walkingTo<0)device.press[VK_LBUTTON]=true;
    }else if(b.phase==Phase::Shop&&t>=(soak?.21f:film?1.66f:.93f)){
        int choice=pilot.purchase(b);
        if(choice<0)device.back=true;
        else device.press['1'+choice]=true;
    }else if(b.phase==Phase::Intro&&!film&&t>(soak?.24f:tour?1.61f:.35f))device.confirm=true;
}
void Presentation::tourCapture(){
    if(ui.screen==Screen::Build){
        if(ui.age>.32f&&ui.age<.335f)snap=ui.leaf==1?"path":ui.leaf==2?"bonds":"journal";
        return;
    }
    int n=int(battle.phaseTime*60+.42f);
    int id=battle.wave;
    auto room=std::to_string(id);
    if(battle.finale()>=0){
        int f=int(battle.finale()*60+.42f);
        if(f==9||f==21||f==33||f==50)snap="fallen-"+room+"-"+std::to_string(f);
    }
    if(battle.phase==Phase::Fight&&battle.result==Result::Active){
        for(const auto& p:effects.pulses)if(p.signal.type==Cue::Wall&&p.age>.051f&&p.age<.069f)
            snap="slam-"+room;
    }
    if(battle.phase==Phase::Visit&&n==52)snap="visitor-"+room;
    if(battle.phase==Phase::Gift&&n==38){
        snap=battle.source==Source::First?"oath":battle.source==Source::Merchant?"well-gift-"+room:"choice-"+room;
    }
    if(battle.phase==Phase::Shop&&n==27)snap="well-"+room;
    if(battle.phase==Phase::Intro&&n==48)snap="guardian-"+room;
    if(battle.phase==Phase::Exits&&(n==39||n==78))snap="gate-"+room+"-"+std::to_string(n);
    if(battle.phase==Phase::Fight&&battle.result==Result::Active&&
        (n==75||n==137||n==256||n==345||n==511||n==639||n==739||n==821||n==933))
        snap="trial-"+room+"-"+std::to_string(n);
    if(battle.phase==Phase::Fight&&battle.room.boss()&&battle.foes[0].bound&&int(battle.foes[0].time*60+.42f)==62)
        snap="links-"+room;
    if(wi::arguments::HasArgument("--cast-stills")&&battle.phase==Phase::Fight&&snap.empty()){
        static bool shown[vow::cast::count][std::size(vow::cast::moves)][4]{};
        for(auto& e:battle.foes){
            if(!e.targetable())continue;
            int k=e.state==State::Windup&&e.progress()>.85f?0:
                  e.state==State::Rush&&e.progress()>.594f?1:
                  e.state==State::Recover&&e.time>.058f&&e.time<.158f?2:
                  e.state==State::Recover&&e.time>.21f&&e.time<.25f?3:-1;
            if(k<0||shown[int(e.kind)][int(e.move)][k])continue;
            shown[int(e.kind)][int(e.move)][k]=true;
            snap=std::string("strike-")+vow::cast::names[int(e.kind)]+"-"+
                 vow::cast::moves[int(e.move)]+"-"+std::to_string(k);
            break;
        }
    }
    if(battle.rematch()&&battle.omen.live()){
        const auto& o=battle.omen;
        const float target[]={.22f,1.88f,.67f};
        int k=battle.room.realm(),flag=8<<(k*2);
        if(k==1&&o.age>=o.tell+.45f&&!(inspected&512)){
            inspected|=512;snap="second-tide";
        }
        if(o.age>=o.tell*.7f&&!(inspected&flag)){
            inspected|=flag;snap="tell-"+room;
        }
        if(o.age>=o.tell+target[k]&&!(inspected&(2*flag))){
            inspected|=2*flag;snap="danger-"+room;
        }
    }
    if(ui.screen==Screen::End&&ui.age>.48f&&ui.age<.504f){
        snap=battle.result==Result::Victory?"victory":"defeat";
        check(battle.result==Result::Victory,"complete descent");
        if(battle.heat==3)check((inspected&504)==504,"all three rematch warnings and live attacks");
        if(tour||film){
            check((inspected&1)!=0,"inspected physical route");
            for(int d:{5,9}){
                auto room=chamberFor(battle.seed,d,(battle.journeyMask>>(d-1))&1);
                check(room.haven(),"visited a haven");
            }
        }
        if(!film)done=true;
    }
}
void Presentation::galleryInput(){
    if(wi::arguments::HasArgument("--visitors")){
        const int beat=(frame-1)%180;
        const bool forge=frame>180;
        const std::string name=forge?"ione":"nema";
        if(!beat||beat==153){
            ui.options.gentle=beat==153;
            const int depth=forge?9:5;
            ui.transition=0;ui.switchTo(Screen::Fight);ui.visitorArt=false;
            battle.start(37031,House::Sun,0,true);
            battle.startWave(depth,!chamberFor(battle.seed,depth,0).haven());
            battle.hero.pos=battle.room.host()-V{0,2.4f};
            battle.openDraft(Source::Haven);
        }
        if(beat==19)snap="visitor-"+name+"-raise";
        if(beat==95)snap="visitor-"+name+"-gift";
        if(beat==101){
            if(forge)device.edges|=XINPUT_GAMEPAD_Y;
            else device.press['V']=true;
        }
        if(beat==111){
            check(!meeting&&ui.visitorArt&&battle.phase==Phase::Gift,"visitor illustration");
            snap="visitor-"+name+"-art";
        }
        if(beat==115){
            const V at=ui.layout.visitorToggle();
            device.mouse={at.x/ui.layout.w,at.z/ui.layout.h};
            device.press[VK_LBUTTON]=true;
        }
        if(beat==126){
            check(meeting&&battle.phase==Phase::Gift&&actors.company.visible(),"live visitor");
            device.press['2']=true;
        }
        if(beat==149){
            check(!meeting&&!ui.visitorArt&&battle.phase==Phase::Exits&&stage().objects.GetComponent(actors.hero.object())->IsRenderable(),
                  "visitor to exits");
            snap="visitor-"+name+"-return";
        }
        if(beat==154)check(!meeting&&battle.phase==Phase::Gift,"gentle visitor starts on illustration");
        if(beat==164)device.press['1']=true;
        if(beat==166){
            check(battle.phase==Phase::Exits&&battle.clock-temple.offerStart<.33f,
                  "early visitor choice preserves the first gesture");
            ui.options.gentle=false;
        }
        return;
    }
    // Visual regression poses. Never used in combat verification or recording.
    const int page=(frame-1)/30;
    static const char* labels[]={"draw","fire","exit","well","bront","bront-play","water","water-gates",
        "thessa","thessa-play","stars","stars-gates","avar","avar-play","shrine","codex","bond","guide",
        "options","abandon","title","armory","title-save","talons","meridian","quay","nema","forge","ione","fault","tide","ray","ray-warn","lane","pools","altar","needles","colonnade","map","bonds","forecast","crowded","mastery","wheel","vortex","bloom","shield","dawn","embers","collection","collection-bond","collection-visitors"};
    if(page>=int(std::size(labels))){done=true;return;}
    if(frame%30==16)snap=std::string("inspect-")+labels[page];
    if(frame%30!=1)return;
    roster=true;
    ui.transition=0;ui.switchTo(Screen::Fight);
    battle.start(37031,House::Sun,0,true);
    auto& b=battle;
    b.phaseTime=.9f;
    if(page==0)return;
    int depth=page<=2?2:page==3?3:page<6?4:page<8?6:page<10?8:page<12?10:12;
    b.startWave(depth);
    b.phaseTime=1.2f;b.waveAge=3.82f;b.gold=67;b.charge=88;b.hero.pos={-.36f,-2.16f};
    b.hero.facing={-.688f,-.725f};
    if(page==2||page==7||page==11||page==3){
        b.foes={};b.waveKills=b.waveCount;b.reserves=0;b.phase=page==3?Phase::Shop:Phase::Exits;
        if(page==3){b.hero.hp=76;b.hero.pos=b.room.well();}
    }else if(page==4||page==8||page==12)b.phase=Phase::Intro;
    else{
        b.phase=Phase::Fight;
        if(b.room.boss()){
            b.foes[0].pos={1.42f,2.77f};b.foes[0].facing={-.51f,-.86f};
        }
        for(auto& e:b.foes)if(e.alive())e.enter(State::Track);
    }
    if(page==14){
        ui.archive.profile.best=6;ui.archive.profile.cinders=10;
        ui.switchTo(Screen::Shrine,1);
    }
    if(page==15){
        for(int i=0;i<15;i++)b.grant(Gift(i*2));
        ui.switchTo(Screen::Build,11);
    }
    if(page==16){
        b.offers={Gift::Afterdark,Gift::Flare,Gift::Shatter};
        b.phase=Phase::Gift;b.source=Source::Chamber;
    }
    if(page==17)ui.switchTo(Screen::Guide);
    if(page==18)ui.switchTo(Screen::Settings);
    if(page==19)ui.switchTo(Screen::Abandon);
    if(page==20)ui.switchTo(Screen::Title);
    if(page==21)ui.switchTo(Screen::Armory,1);
    if(page==22){
        ui.archive.available=true;ui.archive.saved=b;
        ui.archive.profile.arm=Arm::Talons;
        ui.switchTo(Screen::Title,1);
    }
    effects.reset();
    if(page>=49){
        ui.archive.profile.discovered=0x5D009A54A035ull;
        ui.switchTo(Screen::Shrine);
        ui.library=page==49?5:page==50?1:3;
        ui.highlight=page==49?7:page==50?5:6;
    }else if(page>=47){
        for(int i=0;i<15;i++)b.grant(Gift(i*3));
        b.kills=107;b.time=305.9f;b.feats=4;b.perfect=11;
        b.result=page==47?Result::Victory:Result::Defeat;
        b.cause=Kind::Regent;
        ui.switchTo(Screen::End);
        ui.age=1.f;
    }else if(page==42){
        b.startWave(4);b.openDraft(Source::Chamber);b.phaseTime=.9f;
    }else if(page>=43){
        b.arm=page==45?Arm::Talons:page==44?Arm::Meridian:Arm::Dawnfire;
        b.hero.pos={-.96f,-1.7f};b.hero.facing={.54f,.842f};
        b.hero.act=Act::Swing;b.hero.combo=3;
        b.hero.duration=aspect(b.arm).timing[2];b.hero.time=b.hero.duration*.37f;
        V p=b.hero.pos+b.hero.facing*3.48f;
        if(page==43||page==46){
            b.shoot(p,b.hero.facing*16,65,true,true,page==43?Shot::Wheel:Shot::Guard);
            b.bolts[0].age=.207f;
        }else if(page==44){
            b.play(Cue::Vortex,b.hero.pos,b.hero.facing,0,6);
            b.shoot({-3.36f,2.4f},{-16,9},37,true,false,Shot::Comet);
            b.bolts[0].age=.219f;
        }else{
            b.foes[0].brands=3;b.play(Cue::Blossom,p,b.hero.facing,0,2.88f);
        }
    }else if(page==41){
        b.hero.pos={1.42f,3.98f};b.hero.facing={0,-1};
        b.foes[0].pos={1.42f,2.77f};b.foes[0].facing={0,1};
        b.play(Cue::Impact,b.foes[0].pos,{0,-1},71,1.3f,Kind::Regent);
        b.play(Cue::Hurt,b.hero.pos,{0,1},21,1,Kind::Regent);
    }else if(page>=38){
        b.start(37031);b.startWave(8);b.journeyMask=38;
        b.phase=Phase::Exits;b.phaseTime=1.3f;
        for(auto gift:{Gift::Bramble,Gift::Echo,Gift::ColdEdge,Gift::Trident,Gift::Corona})b.grant(gift);
        ui.openPage(page==39?2:1,b);
        if(page==40)ui.selected=16+int(b.routes[0].haven());
    }else if(page>=33){
        for(uint32_t key=114;key<4096;key++){
            if(chamberFor(key,6,0).layout==page-32){
                b.start(key);b.startWave(6);break;
            }
        }
        b.phaseTime=b.waveAge=3.48f;b.hero.pos={-1.42f,-4.f};
        for(auto& e:b.foes)if(e.alive())e.enter(State::Track);
    }else if(page>=29){
        int depth=page==29?4:page==30?8:12;
        b.startWave(depth);b.skipIntro();b.waveAge=3.48f;
        b.hero.pos={-3.6f,-2.36f};
        b.foes[0].enter(State::Track);b.foes[0].pos={1.57f,2.92f};
        b.conjure(page==29?Hazard::Fault:page==30?Hazard::Surge:Hazard::Eclipse,{0,0},
            page==30?V{1,0}:V{-.77f,.452f});
        b.omen.age=page==32?.77f:b.omen.tell+(page==29?.243f:1.55f);
    }else if(page>=25){
        int depth=page<=26?5:9;
        b.startWave(depth,!chamberFor(b.seed,depth,0).haven());
        b.phaseTime=.81f;b.gold=116;
        if(page==26||page==28){
            b.openDraft(Source::Haven);b.phaseTime=.74f;
        }
    }
    if(page>=41){
        for(const auto& e:b.events)if(e.type==Cue::Hurt||e.type==Cue::Impact||e.type==Cue::Vortex||e.type==Cue::Blossom)effects.emit(e);
        for(int i=0;i<15;i++)effects.update(tick,b.room);
    }
    if(page==23||page==24){
        b.arm=page==23?Arm::Talons:Arm::Meridian;
        b.hero.act=Act::Swing;b.hero.combo=page==23?2:1;
        b.hero.duration=aspect(b.arm).timing[b.hero.combo-1];b.hero.time=b.hero.duration*.37f;
        b.hero.facing={-.793f,.609f};
        b.foes[0].pos={-2.86f,.14f};b.foes[0].brands=page==23?3:0;
        b.foes[0].hp-=13;
    }
}
}

namespace vow {
void Presentation::inspectBook(){
    if(film){
        // A two-second portrait per page, captured through the live Bestiary.
        // Block the orbit, lens and time in each take on the same 60 Hz
        // clock as the full descent. The authored gesture crests on beat 3.
        struct Shot {int page,move;float left,right,start,end;Cue cue;};
        constexpr Shot cut[]={
            {0,0,-.37f,.54f,.89f,.17f,Cue::Pounce},  // Bront
            {3,0,-.21f,.54f,.08f,.41f,Cue::Pounce},
            {5,0,.62f,-.21f,.42f,0,Cue::Smash},
            {4,0,-.28f,.61f,.16f,.66f,Cue::Cast},
            {9,0,.54f,-.11f,.29f,.81f,Cue::Offer},
            {1,0,-.25f,.53f,.79f,.14f,Cue::Blink},  // Thessa
            {6,1,.65f,-.12f,.09f,.43f,Cue::Cast},
            {7,0,-.39f,.66f,.44f,.04f,Cue::Pounce},
            {10,0,-.16f,.53f,.27f,.82f,Cue::Chime},
            {8,0,.59f,-.29f,.28f,.69f,Cue::Arc},
            {2,2,-.18f,.59f,.69f,.04f,Cue::Fury},   // Avar
        };
        static_assert(std::size(cut)==bestiary::count);
        const int time=std::max(0,frame-firstVideoFrame);
        const int n=std::min(time/120,bestiary::count-1),f=time%120;
        const auto& shot=cut[n];
        if(frame==1){ui.switchTo(Screen::Bestiary);actors.hideHero();}
        ui.armorySolo=true;ui.subject=armory.page=shot.page;ui.action=shot.move;
        const auto& page=bestiary::pages[ui.subject];
        const auto& rig=actors.company.roles[page.role].rig;
        const auto* take=rig.clip(page.moves[ui.action].clip);
        if(!take){check(false,"missing cast close-up");done=true;return;}
        const float u=f/119.f,travel=.32f*u+.68f*smooth(u);
        armory.yawOffset=mix(shot.left,shot.right,travel);
        armory.zoom=armory.desiredZoom=mix(shot.start,shot.end,travel);
        armory.request=ui.playbackRequest;
        armory.poseTime=.54f+u*2.f;
        armory.playing=true;
        armory.elapsed=(.061f+.878f*u)*take->seconds-1.f/60;
        if(frame>=firstVideoFrame&&f==60)audio.emit({shot.cue,{}},{});
        if(dress&&frame>=firstVideoFrame&&(f==8||f==60||f==111))
            snap=std::string("portrait-")+cast::names[page.role]+"-"+std::to_string(f);
        return;
    }
    const int subjects=book?1:bestiary::count;
    if(book>bestiary::count){check(false,"subject range");done=true;return;}
    if(frame==1){ui.subject=book?book-1:0;device.press['B']=true;}
    const int local=(frame-1)%130;
    const int n=book?book-1:(frame-1)/130;
    if(frame>subjects*130){
        if(frame==subjects*130+1)device.back=true;
        if(frame==subjects*130+3)check(ui.screen==Screen::Title&&!actors.company.visible(),"book closes cleanly");
        return;
    }
    const auto& entry=bestiary::pages[n];
    const auto& rig=actors.company.roles[entry.role].rig;
    std::string name=std::string("bestiary-")+cast::names[entry.role];
    if(local==0&&frame>1)device.horizontal=1;
    if(local==12){
        check(armory.page==n&&ui.screen==Screen::Bestiary&&actors.company.visible(),"bestiary selection");
        for(int i=0;i<entry.count();i++)check(rig.clip(entry.moves[i].clip)!=nullptr,"preview action exists");
        snap=name;
    }
    if(local==14)device.press['H']=true;
    if(local==23)snap=name+"-full";
    if(local==24)device.press[VK_SPACE]=true;
    int peak=51;
    if(const auto* action=rig.clip(entry.moves[0].clip))peak=24+int(action->seconds*30);
    if(local==peak){check(ui.previewPlaying,"preview action starts");device.press[VK_F2]=true;}
    if(local==peak+2){check(ui.previewFrozen,"preview freezes");snap=name+"-peak";}
    if(local==peak+3){device.press[VK_F2]=true;device.wheel=8;}
    // Long offerings and the Ward's 2.4 s Hex put contact on or after
    // the old fixed detail frame. Allow the lens to settle after contact.
    const int detail=std::min(123,peak+27);
    if(local==detail)snap=name+"-detail";
    if(local==detail+1)device.press[VK_RBUTTON]=true;
    if(local==126)device.back=true;
    if(local==129)check(!ui.armorySolo&&ui.screen==Screen::Bestiary,"leave portrait");
}
}
