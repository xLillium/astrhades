#include "presentation.hpp"
#include "fx.hpp"
#include "studio.hpp"
namespace vow {
void verifyCast(Presentation& game);
void Presentation::applyGraphics(){
    const int level=ui.options.graphics;
    const bool fast=level==0,ultra=level==2;
    // Keep UI at native resolution. Cap the 3D pixel budget on high-density
    // monitors and let Wicked upscale the world when necessary.
    const float pixels=float(GetPhysicalWidth())*float(GetPhysicalHeight());
    const float budget=fast?921600.f:1440000.f;
    const float scale=ultra?1.f:std::clamp(std::sqrt(budget/std::max(pixels,1.f)),.5f,1.f);
    if(scale!=resolutionScale){
        resolutionScale=scale;
        setFSRSharpness(.44f);
        setFSREnabled(scale<1);
    }
    if(graphics==level)return;
    graphics=level;
    setMSAASampleCount(fast?1:ultra?4:2);
    setFXAAEnabled(true);
    setSSRQuality(ultra?wi::renderer::PostProcessQuality::Medium:wi::renderer::PostProcessQuality::Low);
    setSSREnabled(!fast);
    setSSGIEnabled(ultra);
    setAO(fast?AO_DISABLED:AO_MSAO);
    setAOPower(ultra?1.26f:1.55f);
    int shadows=fast?1024:ultra?3072:2048;
    wi::renderer::SetShadowProps2D(shadows);
    stage().lights.GetComponent(temple.sun)->forced_shadow_resolution=shadows;
}
void Presentation::Load(){
    wi::backlog::Lock();
    wi::renderer::SetOcclusionCullingEnabled(false);
    wi::renderer::SetTemporalAAEnabled(false);
    setOcclusionCullingEnabled(false);
    setBloomEnabled(true);
    setEyeAdaptionEnabled(false);
    setDepthOfFieldEnabled(false);
    setReflectionsEnabled(false);
    setLightShaftsEnabled(false);
    setShadowsEnabled(true);
    setExposure(.884f);
    setContrast(1.05f);
    setBloomThreshold(5.85f);
    setSaturation(1.057f);
    wi::RenderPath3D::Load();
    actors.company.start();
    temple.build();
    if(studio)studio->build(*this);
    if(!actors.build()){
        assetError();
        return;
    }
    effects.build();
    if(!studio)armory.build();
    ui.load(test||studio!=nullptr);
    if((test||studio)&&wi::arguments::HasArgument("--fast"))ui.options.graphics=0;
    if((test||studio)&&wi::arguments::HasArgument("--ultra"))ui.options.graphics=2;
    applyGraphics();
    if(!test&&!studio){
        wchar_t base[32768]{};
        DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",base,DWORD(std::size(base)));
        ui.archive.load(n>0&&n<std::size(base)?std::filesystem::path(base)/L"AshenVow":std::filesystem::path(L"progress"));
    }
    dress=test&&wi::arguments::HasArgument("--rehearse");
    film=test&&(wi::arguments::HasArgument("--film")||dress);
    // Hold some detail through the gate and arrival fades in the 60 Hz takes.
    if(film)ui.fadeStrength=.5f;
    heroReel=film&&wi::arguments::HasArgument("--hero-reel");
    talonReel=heroReel&&wi::arguments::HasArgument("--talons");
    movementReel=film&&wi::arguments::HasArgument("--movement-reel");
    audio.load(test,!film?nullptr:book>=0?"take-cast.tsv":movementReel?"take-motion.tsv":talonReel?"take-talons.tsv":heroReel?"take-hero.tsv":"take.tsv");
    view.update(*camera,battle,GetAspect(),0,0,0,false,true);
    const auto arg=wi::arguments::HasArgument;
    if(studio)return;
    if(test){
        breakage=arg("--breakage");
        footwork=breakage||movementReel||arg("--footwork");
        sideView=arg("--side");
        walkStudy=arg("--walk");
        reactions=arg("--reactions");
        dashStudy=arg("--dashes");
        comboStudy=arg("--combos");
        poses=arg("--poses");
        roster=arg("--roster")||poses||footwork;gallery=arg("--gallery")||arg("--visitors");
        tour=arg("--tour");
        idle=arg("--idle");
        menus=arg("--menus");
        inputs=arg("--inputs");
        if(tour&&arg("--ember")){
            auto& profile=ui.archive.profile;
            profile.heat=3;profile.wins=3;profile.attempts=3;
            profile.topHeat=2;profile.best=lastChamber;
        }
        if(arg("--talons"))ui.archive.profile.arm=Arm::Talons;
        if(arg("--meridian"))ui.archive.profile.arm=Arm::Meridian;
        soak=arg("--soak");
        inspectHero=arg("--hero");
        floorTest=arg("--practice");
        onTitle=book>=0||menus||inputs||floorTest||(film&&!footwork)||arg("--title")||inspectHero;
        device.mouse={.724f,.53f};
        if(!onTitle)begin();
        if(idle)pilot.style=3;
        if(roster){
            battle.foes={};
            battle.spawn(Kind::Hound,{-4.56f,-2},0);
            battle.spawn(Kind::Seer,{5.8f,1.4f},0);
            battle.spawn(Kind::Titan,{-5.26f,2.77f},0);
            battle.spawn(Kind::Regent,{1.71f,4.23f},0);
            for(auto& e:battle.foes) if(e.alive())e.enter(State::Track);
            battle.hero.facing={-.688f,-.725f};
            battle.hero.pos={.43f,-1.34f};
        }
    }
}

void Presentation::begin(Choice mode){
    uint32_t key=forcedSeed;
    if(!key){
        if(test)key=37031;
        else{
            LARGE_INTEGER q{};QueryPerformanceCounter(&q);
            key=branchSeed(q.LowPart,ui.profile().attempts,7,GetTickCount()&65535);
        }
    }
    if(mode==Choice::Continue)ui.archive.resume(battle);
    else{
        if(mode==Choice::Retry)key=battle.seed;
        ui.archive.profile.launch(battle,key);
        if(test&&roster){
            battle.start(key,House::Sun,0,false);
        }
        if(!test)ui.archive.writeProfile();
    }
    recorded=false;inspected=0;checkpointID=-1;savedUrns=-1;ui.lastPhase=-1;
    lastRoom=battle.wave;
    ui.previousBest=ui.profile().best;
    ui.previousOath=ui.profile().maxDifficulty();
    boundary();
    effects.reset();actors.company.reset();feedback.reset();
    pilot={};
    if(film)pilot.style=1;
    if(soak){
        constexpr int sequence[]={3,0,1,2,3,0};
        pilot.style=sequence[runs%std::size(sequence)];
    }
    pending={};
    blockHeld=true;
    view.reset();
    accumulator=0;
    ui.delayedHP=float(battle.hero.hp);ui.card=battle.phase==Phase::Shop?0:1;
    ui.transition=.211f;
    ui.switchTo(Screen::Fight);
}
void Presentation::boundary(){
    if(battle.phase==Phase::Practice)return;
    if(battle.result!=Result::Active){
        if(!recorded){
            recorded=true;
            auto& data=ui.archive;
            data.profile.finish(battle);
            if(!test){data.erase();data.writeProfile();}
            data.available=false;
        }
        return;
    }
    if(checkpointID==battle.phaseSerial&&(battle.phase!=Phase::Exits||savedUrns==battle.urnsBroken))return;
    if(battle.wave!=lastRoom){
        effects.reset();actors.company.reset();feedback.reset();lastRoom=battle.wave;
        ui.transition=ui.options.gentle?.168f:.264f;
        view.focus=battle.room.arrival()*.39f;
        view.velocity={};view.exitZoom=0;
    }
    checkpointID=battle.phaseSerial;savedUrns=battle.urnsBroken;
    if(battle.phase==Phase::Clear||battle.phase==Phase::Crossing)return;
    if(!test||inputs||menus)ui.archive.checkpoint(battle);
}
void Presentation::choose(Choice c){
    if(c!=Choice::Quiet)audio.menu(c);
    switch(c){
    case Choice::Practice:{
        const bool entering=ui.screen==Screen::Armory;
        battle.practice(Arm(ui.previewArm));
        if(entering){
            view.reset();
            ui.switchTo(Screen::Fight);
        }else if(ui.faceLock.len2()>.5f)battle.hero.facing=battle.hero.seek=ui.faceLock;
        effects.reset();actors.company.reset();feedback.reset();
        pending={};accumulator=0;blockHeld=ui.intercepted=true;
        view.focus=view.velocity=view.jitter={};
        view.update(*camera,battle,GetAspect(),0,0,0,ui.options.gentle,false);
        ui.transition=entering?.14f:0;
        break;
    }
    case Choice::Play:case Choice::Continue:case Choice::Retry:begin(c);break;
    case Choice::Title:ui.switchTo(Screen::Title);effects.reset();actors.company.reset();break;
    case Choice::Stored:if(!test)ui.archive.writeProfile();break;
    case Choice::Confirm:case Choice::Travel:case Choice::Select:
        if(ui.screen==Screen::Fight){
            pending={};blockHeld=true;
            if(c==Choice::Select)ui.transition=.042f;
            boundary();
        }
        break;
    case Choice::Pause:pending={};break;
    case Choice::Resume:blockHeld=true;ui.switchTo(Screen::Fight);break;
    case Choice::Exit:done=true;break;
    case Choice::Changed:if(!test)ui.options.save();break;
    default:break;
    }
}
void Presentation::lostFocus(){
    audio.focus(false);
    feedback.reset();
    device.clear();
    pending={};
    if(studio){studio->focusLost();return;}
    if(battle.phase==Phase::Practice&&(ui.screen==Screen::Fight||ui.screen==Screen::Photo)){
        ui.switchTo(Screen::Armory,ui.previewArm);
        hideCursor=false;
        return;
    }
    if(ui.screen==Screen::Photo)ui.photoReturn=Screen::Pause;
    if(ui.screen==Screen::Fight && battle.result==Result::Active){
        ui.switchTo(Screen::Pause);
        hideCursor=false;
    }
}

void Presentation::assetError(){
    failed=done=true;
    report="Missing or incompatible character asset. "+actors.company.error+" Extract the complete Ashen Vow folder.\n";
    if(!test)MessageBoxW(window,L"A character asset could not be loaded. Extract the complete Ashen Vow folder, including assets/characters.",L"Ashen Vow",MB_ICONERROR);
}

void Presentation::Update(float dt){
    if(done)return;
    elapsed=dt;
    ui.layout=Layout(GetLogicalWidth(),GetLogicalHeight());
    // Engine initialization can finish before DX12 finishes creating the mesh PSOs.
    // Keep presenting the illustrated loading screen while those jobs run. Starting
    // the simulation earlier would show fire and HUD over an empty arena.
    if(studio)studio->warmFonts(*this);
    if(ui.preparing){
        if(!actors.company.collect()){
            assetError();
            return;
        }
        ui.castReady=actors.company.assembled;
        int jobs=wi::renderer::IsPipelineCreationActive();
        maxPending=std::max(maxPending,jobs);
        settled=jobs>0||ui.castReady<cast::count?0:settled+1;
        if(settled<3||(test&&wi::arguments::HasArgument("--warming")&&warming<38)){
            ++warming;
            warmTime+=dt;
            ui.clock+=std::min(.06f,dt);
            if(test&&warming==26&&wi::arguments::HasArgument("--warming"))snap="preparing";
            if(test&&warming==2&&wi::arguments::HasArgument("--close-loading")){
                check(ui.castReady<cast::count,"loading window close hits an unfinished roster");
                PostMessageW(window,WM_CLOSE,0,0);
            }
            if(device.press[VK_ESCAPE])done=true;
            device.finish();
            wi::RenderPath3D::Update(std::min(.06f,dt));
            return;
        }
        ui.preparing=false;
        if(test&&wi::arguments::HasArgument("--verify-cast"))verifyCast(*this);
        if(test)check(battle.time==0,"no play during renderer startup");
    }
    ++frame;
    const float real=test?1.f/60:std::min(dt,.072f);
    if(studio){
        studio->update(*this,real);
        device.finish();
        wi::RenderPath3D::Update(real);
        // Scene update has now exchanged the emitters' alive lists.
        effects.particles.uploadTick();
        return;
    }
    XINPUT_STATE synthetic{};
    if(inputs)injectInput(synthetic);
    if(floorTest)practiceInput(synthetic);
    if(soak)repeatEncounter();
    const bool photoPad=inspectHero&&frame>=591&&frame<=610;
    if(photoPad){
        if(frame==591)synthetic.Gamepad.wButtons=XINPUT_GAMEPAD_X;
        if(frame==605)synthetic.Gamepad.wButtons=XINPUT_GAMEPAD_RIGHT_THUMB;
        if(frame==607)synthetic.Gamepad.wButtons=XINPUT_GAMEPAD_RIGHT_SHOULDER;
        if(frame==609)synthetic.Gamepad.wButtons=XINPUT_GAMEPAD_B;
    }
    const bool slowPad=inspectHero&&frame>=205&&frame<=219;
    if(slowPad&&frame<219)synthetic.Gamepad.bLeftTrigger=255;
    device.sample(window,real,test,((inputs&&frame>=206)||photoPad||slowPad||floorTest)?&synthetic:nullptr);
    ui.update(battle,real);
    if(test)testInput();
    if(battle.result==Result::Active||ui.screen!=Screen::Fight)choose(ui.route(device,battle,view));
    applyGraphics();
    const bool fullArmory=(ui.screen==Screen::Armory||ui.screen==Screen::Bestiary)&&ui.armorySolo;
    if((ui.screen==Screen::Photo||(fullArmory&&!device.press[VK_SPACE]))&&
       (device.confirm||device.press[VK_RETURN]))snap="manual";
    if(snap=="manual")ui.shutter=0;
    bool hide=(ui.screen==Screen::Fight&&battle.phase!=Phase::Shop&&battle.phase!=Phase::Gift&&battle.phase!=Phase::Intro&&battle.phase!=Phase::Exits&&battle.phase!=Phase::Visit)||device.usePad||fullArmory;
    if(hideCursor!=hide){
        hideCursor=hide;
        if(!test)SetCursor(hideCursor?nullptr:LoadCursor(nullptr,IDC_ARROW));
    }
    const auto& option=ui.options;
    feedback.advance(real);
    if(ui.screen==Screen::Fight&&!roster){
        const bool practice=battle.phase==Phase::Practice;
        auto cmd=device.actions(battle,view.aim(device.mouse,battle.hero.pos),-view.front.y);
        if(practice&&ui.faceLock.len2()>.5f)cmd.aim=ui.faceLock;
        if(ui.intercepted||battle.offerOpen()||battle.phase==Phase::Intro){
            if(cmd.attack)blockHeld=true;
            cmd={};pending={};
        }
        else if(blockHeld){
            // A click that selected a card must be released before attacking.
            // Independent, fresh dash/cast inputs should still work immediately.
            if(!cmd.attack||cmd.attackPressed)blockHeld=false;
            else cmd.attack=false;
        }
        pending.move=cmd.move;pending.aim=cmd.aim;
        pending.attack=cmd.attack;
        pending.attackPressed|=cmd.attackPressed;
        pending.dash|=cmd.dash;
        pending.special|=cmd.special;
        pending.invoke|=cmd.invoke;
        accumulator+=real*(practice&&ui.practiceSlow?.25f:1.f);
        while(accumulator>=tick){
            if(test&&!menus&&!inputs&&!gallery&&!practice)pending=pilot.decide(battle);
            battle.advance(pending);
            pending.attackPressed=pending.dash=pending.special=pending.invoke=false;
            boundary();
            accumulator-=tick;
            const float effectTime=tick*(battle.freeze>0?.29f:1);
            effects.update(effectTime,battle.room);
            actors.company.advance(effectTime);
            for(auto& e:battle.events){
                if(e.type==Cue::Vanquish)actors.company.vanish(e,battle.room);
                effects.emit(e,option.gentle);
                feedback.emit(e);
                audio.emit(e,battle.hero.pos);
            }
            battle.events.clear();
            if(battle.freeze<=0)clock+=tick;
        }
        if(battle.ending>=(battle.result==Result::Victory?finalClear:.56f))ui.switchTo(Screen::End);
    }
    if(ui.overTitle()||(roster&&!footwork))clock+=real;
    bool paused=ui.screen!=Screen::Fight;
    if(paused||battle.offerOpen()||battle.phase==Phase::Intro)feedback.reset();
    if(!test)device.vibrate(feedback.motors(option.rumble*.1f));
    view.update(*camera,battle,GetAspect(),paused?0:real,option.shake*.1f,
                paused?0:device.wheel,option.gentle,roster||ui.overTitle(),feedback.recoil());
    if(test&&!paused&&!menus&&!inputs&&!roster&&!gallery&&(battle.phase==Phase::Fight||battle.phase==Phase::Clear)){
        device.mouse=view.project(lift(battle.hero.pos+battle.hero.seek*4.38f,.88f));
    }
    const bool portrait=ui.liveGift(battle);
    if(meeting!=portrait){
        meeting=portrait;
        camera->aperture_size=0;
        setDepthOfFieldEnabled(meeting);
    }
    if(meeting){
        // Frame the actual visitor in the current room. Offset the lens
        // without changing the gameplay aim ray or the view's zoom memory.
        const auto& layout=ui.layout;
        const float space=layout.w*.5f-116;
        const bool forge=battle.room.realm()==2;
        const float height=std::max(2.44f/900.f,(forge?2.017f:1.922f)/space)*layout.h;
        const float pan=height*(layout.w*.5f-layout.visitorX())/layout.h-(forge?.131f:0.f);
        const float distance=6.9f;
        const float y=forge?1.87f:1.824f;
        camera->Eye=xyz(lift(battle.room.host(),y+.28f)+X*pan-Z*distance);
        camera->At=xyz((Z*distance-Y*.28f).unit());
        camera->Up={0,1,0};
        camera->fov=2*std::atan(.5f*height/distance);
        camera->zNearP=.1f;camera->zFarP=32.f;
        camera->aperture_size=.623f;camera->focal_length=distance-.241f;
        camera->UpdateCamera();
    }
    if(ui.screen==Screen::Armory){
        if(!armory.active){
            setDepthOfFieldEnabled(true);
            ui.previewArm=ui.selected<3?ui.selected:int(ui.profile().arm);
        }
        const int previous=armory.cut;
        ui.previewSlow=device.down[VK_SHIFT]||device.leftTrigger>=98;
        armory.show(*camera,actors,ui,device,real);
        ui.previewPlaying=armory.playing;
        if(armory.cut&&armory.cut!=previous)audio.emit({Cue::Swipe,{},{},armory.cut},{});
    }else if(armory.active){
        armory.active=false;armory.cut=0;
        camera->aperture_size=0;
        setDepthOfFieldEnabled(false);
    }
    if(ui.screen==Screen::Bestiary){
        if(armory.page<0)setDepthOfFieldEnabled(true);
        ui.previewSlow=device.down[VK_SHIFT]||device.leftTrigger>=98;
        armory.exhibit(*camera,actors,ui,device,real);
    }else if(armory.page>=0){
        armory.page=-1;
        camera->aperture_size=0;
        setDepthOfFieldEnabled(false);
    }
    if(ui.screen==Screen::Photo){
        if(!photo.active)setDepthOfFieldEnabled(true);
        if(breakage)studyBreakage();
        else if(footwork)studyMovement();
        else if(poses)studyPose();
        else photo.show(*camera,battle,device,GetAspect(),real,ui.lens);
    }else if(photo.active){
        photo.active=false;
        if(!armory.active){
            camera->aperture_size=0;
            setDepthOfFieldEnabled(false);
        }
    }
    if(!ui.overTitle()){
        fx::cameraAxes(*camera);
        const bool solo=photo.active&&ui.photoSolo;
        temple.update(battle,clock,actors.company,solo,option.mild);
        effects.sight={};
        if(meeting){
            actors.hideHero();
        }else{
            actors.draw(battle,clock,option.mild,photo.active,solo?Actors::Focus::Hero:Actors::Focus::Ensemble,
                        battle.phase!=Phase::Practice||ui.practiceHints);
            effects.marks=actors.marks;
            if(!photo.active&&battle.phase==Phase::Fight&&battle.result==Result::Active)
                effects.sight={view.eye,view.front,view.up,lift(battle.hero.pos,.39f),actors.helmet};
            effects.groundContact(actors.boots,battle.room.realm(),option.mild);
        }
        effects.draw(battle,option.mild,photo.active,solo||meeting);
    }
    actors.company.finish();
    const bool visible=!ui.overTitle()&&!meeting&&!(photo.active&&ui.photoSolo);
    effects.particles.submit(battle.hero,option.mild,visible);
    effects.fragments.submit(visible);
    if(test&&(tour||soak||inspectHero||movementReel||breakage))
        check(effects.fragments.valid(visible),"fragment visibility, rigid transform and floor contact");
    audio.update(ui,battle,real);
    if(test)testCapture();
    device.finish();
    wi::RenderPath3D::Update(real);
}
void Presentation::Compose(wi::graphics::CommandList cmd) const {
    wi::RenderPath3D::Compose(cmd);
    if(studio&&!ui.preparing&&!failed){
        studio->compose(*this,cmd);
        return;
    }
    if(!failed&&!(ui.screen==Screen::Photo&&snap=="manual"))ui.draw(cmd,battle,effects,device,view);
}

// These paths only run under --qa. No debug shortcuts alter a normal encounter.
void Presentation::testInput(){
    if(book>=0){inspectBook();return;}
    if(poses||footwork){
        if(frame==1){
            battle.foes={};battle.events.clear();battle.hero={};
            ui.switchTo(Screen::Photo);ui.photoControls=false;
        }
        return;
    }
    if(heroReel){heroTake();return;}
    if(inspectHero){inspectRig();return;}
    if(gallery){galleryInput();return;}
    if(film){
        int n=frame-firstVideoFrame;
        if(n==75)device.vertical=1;
        if(n==97||n==264)device.confirm=true;
        if(n==231)device.press['1'+int(ui.profile().arm)]=true;
        if(ui.screen==Screen::Build&&ui.age>2.56f){
            if(ui.leaf==1)device.confirm=true;
            else device.press[VK_TAB]=true;
        }
    }
    if((tour||film)&&ui.screen==Screen::Build&&ui.leaf==1&&ui.age>.21f&&battle.wave==4){
        V p=ui.layout.routeNode(8+!battle.routes[0].haven());
        device.mouse={p.x/ui.layout.w,p.z/ui.layout.h};
        device.pointerMoved=true;
    }
    if(tour&&ui.screen==Screen::Build&&ui.age>.68f)device.confirm=true;
    if(!menus&&!inputs&&!roster&&ui.screen==Screen::Fight&&battle.phase!=Phase::Practice)navigate();
    // Freeze a live encounter on the first swing and orbit through Photo Mode.
    if(wi::arguments::HasArgument("--strike")){
        if(!inspected&&battle.hero.act==Act::Swing&&battle.hero.progress()>.24f){
            inspected=frame;
            device.press[VK_F2]=true;
        }else if(inspected&&ui.screen==Screen::Photo){
            const int age=frame-inspected;
            if(age==1){
                device.press['H']=true;
                if(battle.arm!=Arm::Meridian)device.wheel=1;
            }
            device.right={age<28?.94f:-1.f,age<8?-.6f:0.f};
            if(age==6||age==26||age==65||age==82||age==102||age==115)
                snap="strike-"+std::to_string(int(battle.arm))+"-"+std::to_string(age);
            if(age==116)done=true;
        }
        if(done||frame==frames)check(done&&photo.active,"live swing orbit");
        return;
    }
    if(!menus)return;
    if(frame>=132&&frame<137)device.vertical=1;
    if(frame==137||frame==143||frame==149)device.horizontal=1;
    if(frame==154)device.vertical=1;
    if(frame==156)device.horizontal=-1;
    if(frame==158)device.horizontal=1;
    switch(frame){
    case 41:case 70:case 101:case 130:case 250:case 280:device.vertical=1;break;
    case 42:case 71:case 102:case 131:case 168:case 251:case 281:device.confirm=true;break;
    case 68:case 98:case 128:case 162:case 278:case 308:device.back=true;break;
    case 163:case 164:case 165:case 166:device.vertical=-1;break;
    case 198:device.press['3']=true;break;
    case 215:case 238:device.press[VK_TAB]=true;break;
    case 247:case 321:device.pause=true;break;
    }
}
void Presentation::testCapture(){
    if(armory.active||(!ui.overTitle()&&!meeting)){
        actors.hero.measure(rigMetrics);
        rigMetrics.supportGap=std::max(rigMetrics.supportGap,actors.supportGap);
        float height=std::min(actors.bladeTip.y,actors.otherTip.y);
        if(height<rigMetrics.clearance){
            rigMetrics.clearance=height;
            if(height<.04f)report+="low point "+std::to_string(frame)+" "+std::to_string(height)+"\n";
        }
    }
    if((inspectHero||talonReel)&&armory.playing){
        const float cards=ui.armorySolo?1.f:(ui.layout.weapon(0).x-83)/ui.layout.w;
        auto visible=[&](P point){
            XMFLOAT3 tip;
            const auto v=xyz(point);
            XMStoreFloat3(&tip,XMVector3TransformCoord(XMLoadFloat3(&v),camera->GetViewProjection()));
            const float u=.5f+.5f*tip.x,y=.5f-.5f*tip.y;
            return u>.01f&&u<cards-.01f&&y>.01f&&y<.94f&&tip.z>0&&tip.z<=1;
        };
        check(visible(actors.bladeTip),"preview blade within Armory viewport");
        if(armory.arm==int(Arm::Talons))check(visible(actors.otherTip),"second Talon within Armory viewport");
    }
    if(floorTest)checkPractice();
    else if(breakage)measureBreakage();
    else if(footwork)measureMovement();
    else if(talonReel){
        const int n=frame-firstVideoFrame;
        if(n==115)check(armory.active&&armory.arm==1&&ui.armorySolo&&armory.yawOffset<-1.5f,"Rose Talons in profile");
        if(dress&&(n==62||n==88||n==115||n==164||n==217||n==329||n==347||n==368))
            snap="talon-view-"+std::to_string(n);
        if(n==183||n==229||n==300){
            check(armory.playing&&ui.previewSlow&&armory.cut==(n==183?1:n==229?2:3),"quarter-speed combo");
            if(dress)snap="talon-preview-"+std::to_string(n);
        }
        if(n==382)check(ui.screen==Screen::Title&&ui.profile().arm==Arm::Talons,"equip Talons");
        if(dress&&inspected&&frame==inspected+70)snap="talon-orbit";
        if(n==1079)check(inspected>0&&!photo.active&&battle.kills>0&&battle.arm==Arm::Talons,"Talons in combat");
    }else if(heroReel){
        const int n=frame-firstVideoFrame;
        if(n==156)check(armory.active&&armory.zoom>.87f,"close-up in Armory");
        if(n==232||n==361||n==480)
            check(armory.playing&&armory.arm==(n==232?0:n==361?1:2),"weapon demo");
        if(n==580)check(ui.screen==Screen::Title&&ui.profile().arm==Arm::Dawnfire,"equip sword");
        if(n==1439)check(inspected>0&&!photo.active&&battle.kills>0,"photo and return to combat");
    }else if(film){
        if(ui.screen==Screen::End&&ui.age>=2.61f){
            check(battle.result==Result::Victory,"preview reached victory");
            check((inspected&7)==7,"preview journals complete");
            done=true;
        }
        if(dress&&book<0)tourCapture();
    }else if(inputs){
        checkInput();
    }else if(menus){
        const int start=wi::arguments::HasArgument("--ultra")?2:wi::arguments::HasArgument("--fast")?0:1;
        auto expect=[&](Screen screen,const char* label){check(ui.screen==screen,label);snap=label;};
        if(frame==38)expect(Screen::Title,"title");
        if(frame==62)expect(Screen::Armory,"armory");
        if(frame==92)expect(Screen::Shrine,"reliquary");
        if(frame==120)expect(Screen::Guide,"controls");
        if(frame==141||frame==147||frame==151){
            int preset=(start+(frame==141?1:frame==147?2:0))%3;
            check(graphics==preset&&getMSAASampleCount()==(1u<<preset)&&
                  getSSGIEnabled()==(preset==2)&&getSSREnabled()==(preset>0),"switch graphics profile");
        }
        if(frame==152)expect(Screen::Settings,"options");
        if(frame==156)check(ui.selected==6&&ui.options.rumble==6&&ui.options.shake==7,"rumble slider");
        if(frame==158)check(ui.selected==6&&ui.options.rumble==7&&ui.options.graphics==start,"independent feedback settings");
        if(frame==195){check(battle.phase==Phase::Gift,"opening draft");snap="opening";}
        if(frame==231)expect(Screen::Build,"build");
        if(frame==248)expect(Screen::Pause,"pause");
        if(frame==275)expect(Screen::Guide,"pause-guide");
        if(frame==300)expect(Screen::Settings,"pause-options");
        if(frame==343)expect(Screen::Fight,"input");
    }else if(tour){
        tourCapture();
        if(battle.heat&&!snap.empty())snap="ember-"+snap;
    }
    if(frame==frames-3&&book<0&&!menus&&!inputs&&!soak&&!film&&!gallery&&!inspectHero&&!poses&&!footwork&&!floorTest)snap=roster?"roster":tour?"victory":idle?"defeat":onTitle?"title":"action";
    if(frame>=frames){
        done=true;
        if(tour&&battle.result!=Result::Victory)failed=true;
        if(idle&&battle.result!=Result::Defeat)failed=true;
        if(soak&&runs<6)failed=true;
        if(inputs&&frame<663)failed=true;
    }
}
}
