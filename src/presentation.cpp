#include "presentation.hpp"
namespace vow {
void Presentation::Load(){
    wi::backlog::Lock();
    wi::renderer::SetOcclusionCullingEnabled(false);
    wi::renderer::SetTemporalAAEnabled(false);
    setOcclusionCullingEnabled(false);
    setBloomEnabled(true);
    setMSAASampleCount(4);
    setFXAAEnabled(false);
    setEyeAdaptionEnabled(false);
    setDepthOfFieldEnabled(false);
    setReflectionsEnabled(false);
    setLightShaftsEnabled(false);
    setSSREnabled(true);
    setAO(AO_HBAO);
    setAOPower(2.2f);
    setShadowsEnabled(true);
    setExposure(.884f);
    setContrast(1.05f);
    setBloomThreshold(5.85f);
    setSaturation(1.057f);
    wi::RenderPath3D::Load();
    temple.build();
    actors.build();
    effects.build();
    ui.load(test);
    if(!test){
        wchar_t base[32768]{};
        DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",base,DWORD(std::size(base)));
        ui.archive.load(n>0&&n<std::size(base)?std::filesystem::path(base)/L"AshenVow":std::filesystem::path(L"progress"));
    }
    dress=test&&wi::arguments::HasArgument("--rehearse");
    film=test&&(wi::arguments::HasArgument("--film")||dress);
    audio.load(test,film);
    view.update(*camera,battle,GetAspect(),0,0,0,false,true);
    const auto arg=wi::arguments::HasArgument;
    if(test){
        roster=arg("--roster");gallery=arg("--gallery");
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
        onTitle=menus||inputs||film||arg("--title");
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
    effects.reset();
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
        effects.reset();lastRoom=battle.wave;
        ui.transition=ui.options.gentle?.168f:.264f;
        view.focus=battle.room.arrival()*.39f;
        view.exitZoom=0;
    }
    checkpointID=battle.phaseSerial;savedUrns=battle.urnsBroken;
    if(battle.phase==Phase::Clear||battle.phase==Phase::Crossing)return;
    if(!test||inputs||menus)ui.archive.checkpoint(battle);
}
void Presentation::choose(Choice c){
    if(c!=Choice::Quiet)audio.menu(c);
    switch(c){
    case Choice::Play:case Choice::Continue:case Choice::Retry:begin(c);break;
    case Choice::Title:ui.switchTo(Screen::Title);effects.reset();break;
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
    device.clear();
    pending={};
    if(ui.screen==Screen::Fight && battle.result==Result::Active){
        ui.switchTo(Screen::Pause);
        hideCursor=false;
    }
}

void Presentation::Update(float dt){
    elapsed=dt;
    ui.layout=Layout(GetLogicalWidth(),GetLogicalHeight());
    // Engine initialization can finish before DX12 finishes creating the mesh PSOs.
    // Keep presenting the illustrated loading screen while those jobs run. Starting
    // the simulation earlier would show fire and HUD over an empty arena.
    if(ui.preparing){
        int jobs=wi::renderer::IsPipelineCreationActive();
        maxPending=std::max(maxPending,jobs);
        settled=jobs>0?0:settled+1;
        if(settled<3||(test&&wi::arguments::HasArgument("--warming")&&warming<38)){
            ++warming;
            warmTime+=dt;
            ui.clock+=std::min(.06f,dt);
            if(test&&warming==26&&wi::arguments::HasArgument("--warming"))snap="preparing";
            if(device.press[VK_ESCAPE])done=true;
            device.finish();
            wi::RenderPath3D::Update(std::min(.06f,dt));
            return;
        }
        ui.preparing=false;
        if(test)check(battle.time==0,"no play during renderer startup");
    }
    ++frame;
    const float real=test?1.f/60:std::min(dt,.072f);
    XINPUT_STATE synthetic{};
    if(inputs)injectInput(synthetic);
    if(soak)repeatEncounter();
    device.sample(window,real,test,inputs&&frame>=206?&synthetic:nullptr);
    ui.update(battle,real);
    if(test)testInput();
    if(battle.result==Result::Active||ui.screen!=Screen::Fight)choose(ui.route(device,battle,view));
    bool hide=(ui.screen==Screen::Fight&&battle.phase!=Phase::Shop&&battle.phase!=Phase::Gift&&battle.phase!=Phase::Intro&&battle.phase!=Phase::Exits&&battle.phase!=Phase::Visit)||device.usePad;
    if(hideCursor!=hide){
        hideCursor=hide;
        if(!test)SetCursor(hideCursor?nullptr:LoadCursor(nullptr,IDC_ARROW));
    }
    const auto& option=ui.options;
    if(ui.screen==Screen::Fight&&!roster){
        auto cmd=device.actions(battle,view.aim(device.mouse,battle.hero.pos));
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
        accumulator+=real;
        while(accumulator>=tick){
            if(test&&!menus&&!inputs&&!gallery)pending=pilot.decide(battle);
            battle.advance(pending);
            pending.attackPressed=pending.dash=pending.special=pending.invoke=false;
            boundary();
            accumulator-=tick;
            effects.update(tick*(battle.freeze>0?.29f:1));
            for(auto& e:battle.events){
                effects.emit(e);
                audio.emit(e,battle.hero.pos);
            }
            battle.events.clear();
            if(battle.freeze<=0)clock+=tick;
        }
        if(battle.ending>=(battle.result==Result::Victory?finalClear:.56f))ui.switchTo(Screen::End);
    }
    if(ui.overTitle()||roster)clock+=real;
    bool paused=ui.screen!=Screen::Fight;
    view.update(*camera,battle,GetAspect(),paused?0:real,option.shake*.1f,
                paused?0:device.wheel,option.gentle,roster||ui.overTitle());
    if(test&&!paused&&!menus&&!inputs&&!roster&&!gallery&&(battle.phase==Phase::Fight||battle.phase==Phase::Clear)){
        device.mouse=view.project(lift(battle.hero.pos+battle.hero.seek*4.38f,.88f));
    }
    if(!ui.overTitle()){
        temple.update(battle,clock);
        actors.draw(battle,clock,option.mild);
        effects.draw(battle,option.mild);
    }
    audio.update(ui,battle,real);
    if(test)testCapture();
    device.finish();
    wi::RenderPath3D::Update(real);
}
void Presentation::Compose(wi::graphics::CommandList cmd) const {
    wi::RenderPath3D::Compose(cmd);
    ui.draw(cmd,battle,effects,device,view);
}

// These paths only run under --qa. No debug shortcuts alter a normal encounter.
void Presentation::testInput(){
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
    if(!menus&&!inputs&&!roster&&ui.screen==Screen::Fight)navigate();
    if(!menus)return;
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
    if(film){
        if(ui.screen==Screen::End&&ui.age>=2.61f){
            check(battle.result==Result::Victory,"preview reached victory");
            check((inspected&7)==7,"preview journals complete");
            done=true;
        }
        if(dress)tourCapture();
    }else if(inputs){
        checkInput();
    }else if(menus){
        auto expect=[&](Screen screen,const char* label){check(ui.screen==screen,label);snap=label;};
        if(frame==38)expect(Screen::Title,"title");
        if(frame==62)expect(Screen::Armory,"armory");
        if(frame==92)expect(Screen::Shrine,"reliquary");
        if(frame==120)expect(Screen::Guide,"controls");
        if(frame==152)expect(Screen::Settings,"options");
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
    if(frame==frames-3&&!menus&&!inputs&&!soak&&!film&&!gallery)snap=roster?"roster":tour?"victory":idle?"defeat":onTitle?"title":"action";
    if(frame>=frames){
        done=true;
        if(tour&&battle.result!=Result::Victory)failed=true;
        if(idle&&battle.result!=Result::Defeat)failed=true;
        if(soak&&runs<6)failed=true;
        if(inputs&&frame<663)failed=true;
    }
}
}
