#include <WickedEngine.h>
#include "presentation.hpp"
#include "studio.hpp"
#include <filesystem>
#include <shellapi.h>
#include <fstream>
#include <algorithm>
#include <vector>

using namespace vow;
namespace {
struct Application final : wi::Application {
    Presentation game;
    bool started = false;

    void Update(float dt) override {
        if (!started) {
            started = true;
            game.init(canvas);
            game.Load();
            if(!game.done)ActivatePath(&game);
        }
        wi::Application::Update(dt);
        // A rejected asynchronous asset can end the first update before
        // the scene has any render resources. Run() still calls Render().
        if(game.failed&&game.done)ActivatePath(nullptr);
    }
} app;

bool ready = false;
bool sizing = false;
bool resize = false;
bool fullscreen = false;
WINDOWPLACEMENT previous = {sizeof(WINDOWPLACEMENT)};

void toggleScreen(HWND window) {
    if (!fullscreen) {
        GetWindowPlacement(window, &previous);
        MONITORINFO m{sizeof(MONITORINFO)};
        GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &m);
        SetWindowLongPtrW(window, GWL_STYLE, WS_POPUP | WS_VISIBLE);
        SetWindowPos(window, HWND_TOP, m.rcMonitor.left, m.rcMonitor.top,
            m.rcMonitor.right-m.rcMonitor.left, m.rcMonitor.bottom-m.rcMonitor.top,
            SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    } else {
        SetWindowLongPtrW(window, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
        SetWindowPlacement(window, &previous);
        SetWindowPos(window, nullptr, 0,0,0,0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
    }
    fullscreen = !fullscreen;
    resize = true;
}

LRESULT CALLBACK WindowProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if(ready){
        if(m==WM_CHAR&&app.game.studio)app.game.studio->character(wchar_t(w));
        app.game.device.message(m,w,l);
        if(!app.game.windowless&&(m==WM_LBUTTONDOWN||m==WM_RBUTTONDOWN||m==WM_MBUTTONDOWN))SetCapture(h);
        if((m==WM_LBUTTONUP||m==WM_RBUTTONUP||m==WM_MBUTTONUP)&&
           !(w&(MK_LBUTTON|MK_RBUTTON|MK_MBUTTON))&&GetCapture()==h)ReleaseCapture();
    }
    switch (m) {
    case WM_DROPFILES:{
        auto files=reinterpret_cast<HDROP>(w);
        if(ready&&app.game.studio){
            UINT n=DragQueryFileW(files,0,nullptr,0);
            if(n&&n<32768){
                std::wstring file(n+1,L'\0');
                if(DragQueryFileW(files,0,file.data(),n+1)==n){
                    file.resize(n);
                    app.game.studio->dropped=std::move(file);
                }
            }
        }
        DragFinish(files);
        return 0;
    }
    case WM_GETMINMAXINFO:
        reinterpret_cast<MINMAXINFO*>(l)->ptMinTrackSize = {800, 490};
        return 0;
    case WM_ENTERSIZEMOVE: sizing=true; return 0;
    case WM_EXITSIZEMOVE: sizing=false; resize=true; return 0;
    case WM_SIZE: case WM_DPICHANGED:
        if (ready && !sizing && !IsIconic(h)) resize=true;
        return 0;
    case WM_SETCURSOR:
        if (LOWORD(l)==HTCLIENT && ready) {
            SetCursor(app.game.hideCursor ? nullptr : LoadCursor(nullptr,IDC_ARROW));
            return TRUE;
        }
        break;
    case WM_SYSKEYDOWN:
        if (w == VK_RETURN && !(l & (1<<30))) { toggleScreen(h); return 0; }
        break;
    case WM_KEYDOWN:
        if (w==VK_F11 && !(l & (1<<30))) { toggleScreen(h); return 0; }
        if (w==VK_F12 && !(l & (1<<30))) { app.game.snap="manual"; return 0; }
        break;
    case WM_INPUT:
        if (ready && wi::initializer::IsInitializeFinished(wi::initializer::INITIALIZED_SYSTEM_INPUT))
            wi::input::rawinput::ParseMessage((void*)l);
        break;
    case WM_KILLFOCUS:
        if (ready && !app.game.test) {
            app.is_window_active = false;
            app.game.lostFocus();
        }
        return 0;
    case WM_SETFOCUS:
        app.is_window_active = true;
        if(ready)app.game.audio.focus(true);
        return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h,m,w,l);
}

int option(const std::wstring& line, const wchar_t* name, int fallback) {
    auto loc=line.find(name);
    if(loc==std::wstring::npos) return fallback;
    int n=_wtoi(line.c_str()+loc+wcslen(name));
    return n>0?n:fallback;
}
}

int APIENTRY wWinMain(HINSTANCE instance, HINSTANCE, LPWSTR line, int) {
    wchar_t exe[32768]={};
    GetModuleFileNameW(nullptr, exe, DWORD(std::size(exe)));
    std::filesystem::current_path(std::filesystem::path(exe).parent_path());
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    wi::arguments::Parse(line);
    const auto arg=wi::arguments::HasArgument;
    auto& game=app.game;
    game.test=arg("--qa");
    if(arg("--studio"))game.studio=std::make_shared<studio::Desk>(line);
    if(game.test&&arg("--bestiary"))game.book=option(line,L"--subject=",0);
    if(game.test)std::ofstream("run.txt")<<"Starting DirectX 12 and Wicked Engine\n";
    const int studyFrames=arg("--combos")?1200:(arg("--reactions")||arg("--dashes"))?480:1920;
    const int bookFrames=arg("--film")||arg("--rehearse")?1338:game.book?133:1433;
    game.frames=option(line,L"--frames=",arg("--studio-check")?540:arg("--studio-tour")?171:game.book>=0?bookFrames:arg("--movement-reel")?1218:arg("--footwork")?studyFrames:arg("--poses")?720:arg("--hero")?830:arg("--strike")?600:arg("--tour")?33000:arg("--menus")?360:arg("--idle")?1200:
                      arg("--soak")?120000:(arg("--practice")||arg("--breakage"))?480:arg("--inputs")?671:(arg("--film")||arg("--rehearse"))?34000:arg("--visitors")?360:arg("--gallery")?1558:140);
    std::wstring options(line);
    auto seedArg=options.find(L"--seed=");
    if(seedArg!=std::wstring::npos)game.forcedSeed=wcstoul(options.c_str()+seedArg+7,nullptr,0);
    game.windowless=game.test&&!arg("--show");
    int w=option(line,L"--width=",1600), h=option(line,L"--height=",900);
    RECT work{};
    SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
    if(!game.test){
        float fit=std::min({(work.right-work.left-32)/float(w),(work.bottom-work.top-60)/float(h),1.f});
        w=int(w*fit); h=int(h*fit);
    }
    WNDCLASSEXW wc{sizeof(wc)};
    wc.style=CS_HREDRAW|CS_VREDRAW;
    wc.lpfnWndProc=WindowProc;
    wc.hInstance=instance;
    wc.hIcon=LoadIconW(instance, MAKEINTRESOURCEW(101));
    wc.hCursor=LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszClassName=L"AshenVow.Window";
    RegisterClassExW(&wc);
    RECT bounds={0,0,w,h};
    const DWORD style=game.windowless?WS_POPUP:WS_OVERLAPPEDWINDOW;
    AdjustWindowRect(&bounds, style, FALSE);
    int sx=bounds.right-bounds.left, sy=bounds.bottom-bounds.top;
    HWND hwnd=CreateWindowExW(0,wc.lpszClassName,game.studio?L"Ashen Vow  /  Studio":L"Ashen Vow",style,
        (work.right+work.left-sx)/2,(work.bottom+work.top-sy)/2,sx,sy,nullptr,nullptr,instance,nullptr);
    if (!hwnd) return 2;
    if(game.studio)DragAcceptFiles(hwnd,TRUE);
    if(!game.windowless) ShowWindow(hwnd,SW_SHOWNORMAL);
    game.window=hwnd;
    wi::renderer::SetShaderSourcePath(WE_SHADER_DIR);
    wi::renderer::SetShaderPath(wi::helper::GetCurrentPath()+"/shaders/");
    app.allow_hdr=false;
    app.swapChain.desc.vsync=!game.test;
    // Bound concurrent pipeline work. On this DX12 driver a startup with
    // fourteen simultaneous low-priority workers failed in the shader compiler.
    // The engine applies this limit to each pool before any jobs are queued.
    wi::jobsystem::Initialize(6);
    app.SetWindow(hwnd);
    ready=true;
    if(arg("--fullscreen")) toggleScreen(hwnd);
    bool quit=false;
    MSG msg{};
    std::vector<float> times;
    int discard=0;
    while(!quit && !game.done) {
        while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)) {
            if(msg.message==WM_QUIT){ quit=true; break; }
            // WM_CHAR is queued separately. Do not let the shortcut that
            // opened a text field arrive there as its first letter.
            if(!game.studio||(msg.message!=WM_KEYUP&&msg.message!=WM_KEYDOWN)||
               (msg.message==WM_KEYDOWN&&(game.studio->popup==studio::Popup::Note||game.studio->popup==studio::Popup::Search)&&
                (!(msg.lParam&(1<<30))||msg.wParam==VK_BACK)))
                TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if(quit) break;
        if(resize && !sizing && !IsIconic(hwnd)){
            resize=false;
            app.SetWindow(hwnd);
        }
        if(IsIconic(hwnd)){ WaitMessage(); continue; }
        auto before=wi::graphics::GetDevice()->GetBackBuffer(&app.swapChain);
        app.Run();
        // Yield while the loading art is on screen so the renderer's low
        // priority workers get CPU time. Incoming window messages wake us.
        if(game.ui.preparing)MsgWaitForMultipleObjectsEx(0,nullptr,15,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
        if(game.film&&!game.dress&&game.frame>=Presentation::firstVideoFrame)game.captureVideo(before);
        if(game.studio&&game.studio->recording)game.studio->captureLoop(game,before);
        if(game.test && game.frame>40 && --discard<=0) times.push_back(game.elapsed*1000.f);
        if(!game.snap.empty() && app.started){
            discard=3;
            const bool manual=game.snap=="manual";
            const bool review=manual&&game.studio&&!game.ui.preparing;
            std::string folder=review?game.studio->reviewFolder():"../screenshots/";
            std::error_code error;
            std::filesystem::create_directories(folder,error);
            if(manual){
                const std::string name=(review?game.studio->fileStem():std::string("AshenVow-"))+wi::helper::getCurrentDateTimeAsString();
                game.snap=name;
                for(int n=2;!error&&std::filesystem::exists(folder+game.snap+".png",error);n++)
                    game.snap=name+"-"+std::to_string(n);
            }
            const auto destination=folder+game.snap+".png";
            const bool saved=!error&&(review?game.studio->saveFrame(before,destination):
                                           wi::helper::saveTextureToFile(before,destination));
            if(review)game.studio->afterCapture(folder+game.snap,saved);
            else if(manual){game.ui.saved=saved;game.ui.shutter=1.44f;}
            if(!saved&&game.test)game.failed=true;
            game.snap.clear();
        }
    }
    game.device.vibrate({});
    // Closing the window on the loading screen can race the async initializer.
    ready=false;
    wi::initializer::WaitForInitializationsToFinish();
    game.actors.company.drain();
    wi::jobsystem::ShutDown();
    wi::graphics::GetDevice()->WaitForGPU();
    if(game.test) {
        std::ofstream out("run.txt");
        out<<"Frames "<<game.frame<<"\n";
        out<<"Wave "<<game.battle.wave<<" kills "<<game.battle.kills<<" hp "<<game.battle.hero.hp<<" result "<<int(game.battle.result)<<"\n";
        if(!times.empty()){
            std::sort(times.begin(),times.end());
            auto percentile=[&](float f){ return times[size_t(f*(times.size()-1))]; };
            out<<"p50 "<<percentile(.5f)<<" ms, p95 "<<percentile(.95f)<<" ms, p99 "<<percentile(.99f)<<" ms\n";
        }
        out<<"Seed "<<game.battle.seed<<" gifts "<<game.battle.book.count<<" calls "<<game.battle.invocations<<" perfect "<<game.battle.perfect<<" time "<<game.battle.time<<"\n";
        out<<"Weapon "<<vow::aspect(game.battle.arm).name<<" feats "<<game.battle.feats<<" damage taken "<<game.battle.damageTaken<<" routes "<<game.battle.journeyMask<<"\n";
        out<<game.audio.report()<<"\n"<<game.report;
        auto resolution=game.GetInternalResolution();
        out<<"Graphics "<<game.graphics<<" / "<<resolution.x<<"x"<<resolution.y<<" / "
           <<game.getMSAASampleCount()<<"x MSAA / SSR "<<game.getSSREnabled()
           <<" / SSGI "<<game.getSSGIEnabled()<<" / FSR "<<game.getFSREnabled()<<"\n";
        out<<"Renderer warmup "<<game.warming<<" frames, peak "<<game.maxPending<<" pipeline jobs, "<<game.warmTime<<" s\n";
        const auto& rig=game.rigMetrics;
        if(rig.samples)out<<"Rig "<<rig.samples<<" poses / max wrist "<<std::acos(std::clamp(rig.alignment,-1.f,1.f))*180/pi
            <<" deg / support gap "<<rig.supportGap*1000<<" mm / low point "<<rig.clearance
            <<" m / boot clearance "<<rig.soleHeight*1000<<" mm\n";
        const auto& particles=game.effects.particles.peak;
        out<<"GPU particle peaks "<<particles.lit<<" sparks / "<<particles.soft<<" dust\n";
        const auto& chips=game.effects.fragments.stats;
        out<<"Fragments "<<chips.count<<" cast / "<<chips.peak<<" peak / "<<chips.bounces
           <<" contacts / "<<chips.slept<<" at rest\n";
        if(game.film)out<<"Video starts at "<<Presentation::firstVideoFrame<<"\n";
        if(game.tour&&game.battle.heat==3&&(game.inspected&504)==504)
            out<<"Ember III verified all three rematch warnings and attacks\n";
        if(game.studio||game.inputs||game.soak||game.tour||game.inspectHero||game.footwork||game.floorTest||game.menus||game.gallery||arg("--strike"))out<<"Passed "<<game.passed<<" live checks\n";
        size_t activeSkins=0,totalSkins=0,vertices=0,skipped=0;
        for(const auto& role:game.actors.company.roles)for(const auto& skin:role.pool){
            const auto& mesh=*stage().meshes.GetComponent(skin.mesh);
            vertices+=mesh.vertex_positions.size();
            if(mesh.streamoutBuffer.IsValid())++activeSkins;
            else skipped+=mesh.vertex_positions.size();
            ++totalSkins;
        }
        out<<"Cast GPU "<<activeSkins<<"/"<<totalSkins<<" skins in last frame, "
           <<skipped<<"/"<<vertices<<" vertices idle\n";
        out<<wi::backlog::getText();
    }
    return game.failed?1:0;
}
