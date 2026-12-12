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
    film=test&&wi::arguments::HasArgument("--film");
    audio.load(test,film);
    view.update(*camera,battle,GetAspect(),0,0,0,false,true);
    const auto arg=wi::arguments::HasArgument;
    if(test){
        roster=arg("--roster");
        tour=arg("--tour");
        idle=arg("--idle");
        menus=arg("--menus");
        inputs=arg("--inputs");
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

void Presentation::begin(){
    battle.start();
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
    ui.delayedHP=maxHealth;
    ui.transition=.211f;
    ui.switchTo(Screen::Fight);
}
void Presentation::choose(Choice c){
    if(c!=Choice::Quiet)audio.menu(c);
    switch(c){
    case Choice::Play:begin();break;
    case Choice::Title:ui.switchTo(Screen::Title);effects.reset();break;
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
    device.sample(window,real,test,inputs&&frame>=156?&synthetic:nullptr);
    if(test)testInput();
    ui.update(battle,real);
    if(battle.result==Result::Active||ui.screen!=Screen::Fight)choose(ui.route(device));
    bool hide=ui.screen==Screen::Fight||device.usePad;
    if(hideCursor!=hide){
        hideCursor=hide;
        if(!test)SetCursor(hideCursor?nullptr:LoadCursor(nullptr,IDC_ARROW));
    }
    const auto& option=ui.options;
    if(ui.screen==Screen::Fight&&!roster){
        auto cmd=device.actions(battle,view.aim(device.mouse,battle.hero.pos));
        if(blockHeld){
            blockHeld=cmd.attack;
            cmd.attack=cmd.attackPressed=cmd.dash=cmd.special=false;
        }
        pending.move=cmd.move;pending.aim=cmd.aim;
        pending.attack=cmd.attack;
        pending.attackPressed|=cmd.attackPressed;
        pending.dash|=cmd.dash;
        pending.special|=cmd.special;
        accumulator+=real;
        while(accumulator>=tick){
            if(test&&!menus&&!inputs)pending=pilot.decide(battle);
            battle.advance(pending);
            pending.attackPressed=pending.dash=pending.special=false;
            accumulator-=tick;
            effects.update(tick*(battle.freeze>0?.29f:1));
            for(auto& e:battle.events){
                effects.emit(e);
                audio.emit(e,battle.hero.pos);
            }
            battle.events.clear();
            if(battle.freeze<=0)clock+=tick;
        }
        if(battle.ending>=(battle.result==Result::Victory?.89f:.56f))ui.switchTo(Screen::End);
    }
    if(ui.overTitle()||roster)clock+=real;
    bool paused=ui.screen!=Screen::Fight;
    view.update(*camera,battle,GetAspect(),paused?0:real,option.shake*.1f,
                paused?0:device.wheel,option.gentle,roster||ui.overTitle());
    if(test&&!paused&&!menus&&!inputs&&!roster){
        device.mouse=view.project(lift(battle.hero.pos+battle.hero.seek*4.38f,.88f));
    }
    if(!ui.overTitle()){
        temple.update(clock,battle.rage);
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
    if(film&&frame==firstVideoFrame+120)device.confirm=true;
    if(!menus)return;
    switch(frame){
    case 42:case 83:case 156:device.vertical=1;break;
    case 43:case 84:case 128:case 157:case 191:device.confirm=true;break;
    case 82:case 125:case 185:case 216:device.back=true;break;
    case 126:case 127:device.vertical=-1;break;
    case 154:case 220:device.pause=true;break;
    }
}
void Presentation::testCapture(){
    if(film){
        if(ui.screen==Screen::End&&ui.age>=2.61f)done=true;
    }else if(inputs){
        checkInput();
    }else if(menus){
        if(frame==38)snap="title";
        if(frame==69)snap="controls";
        if(frame==116)snap="options";
        if(frame==155)snap="pause";
        if(frame==178)snap="pause-guide";
        if(frame==236)snap="input";
    }else if(tour){
        switch(frame){
        case 60:case 117:case 167:case 238:case 304:case 505:case 553:case 633:case 796:
        case 1018:case 1088:case 1152:case 1279:case 1530:case 1720:case 1794:case 1880:
        case 1992:case 2091:case 2188:case 2287:case 2349:case 2468:case 2590:
            snap="trial-"+std::to_string(frame);break;
        }
    }
    if(frame==frames-3&&!menus&&!inputs&&!soak&&!film)snap=roster?"roster":tour?"victory":idle?"defeat":onTitle?"title":"action";
    if(frame>=frames){
        done=true;
        if(tour&&battle.result!=Result::Victory)failed=true;
        if(idle&&battle.result!=Result::Defeat)failed=true;
        if(soak&&runs<6)failed=true;
        if(inputs&&frame<340)failed=true;
    }
}
}
