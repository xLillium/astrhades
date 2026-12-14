#include "studio_export.hpp"
#include "presentation.hpp"
#include <sstream>

namespace vow::studio {
namespace fs=std::filesystem;
Recording::~Recording(){
    if(out.is_open())out.close();
    if(!temporary.empty()){
        std::error_code ec;
        fs::remove(temporary,ec);
    }
}
float Desk::progress()const{
    if(!recording)return 0;
    auto& wr=recording->writer;
    return (wr.acquired()+wr.encoded())/(2.f*std::max(1,wr.layout().frames));
}

void Desk::exportDialog(Presentation& g){
    if(grid||recording)return;
    const auto& l=layout;
    auto b=clean?Box{0,0,l.w,l.h}:l.viewport;
    const float sx=g.GetPhysicalWidth()/l.w,sy=g.GetPhysicalHeight()/l.h;
    int pad=clean?0:2;
    int x=int(std::ceil(b.x*sx))+pad,y=int(std::ceil(b.y*sy))+pad;
    int x1=int(std::floor(b.right()*sx+.001f))-pad,y1=int(std::floor(b.bottom()*sy+.001f))-pad;
    exportPlan=gif::FramePlan::make(tr.first,tr.last,tr.speed,x,y,x1-x,y1-y);
    modal(Popup::Export);
}

void Desk::beginLoop(Presentation& g){
    popup=Popup::None;
    tr.running=lens.spin=false;
    recording=std::make_unique<Recording>();
    auto& r=*recording;
    r.width=int(g.GetPhysicalWidth());
    r.height=int(g.GetPhysicalHeight());
    r.previous=tr.frame;
    if(!r.writer.begin(exportPlan)){
        stopLoop(g,"Could not prepare this range",false);return;
    }
    std::error_code ec;
    fs::create_directories(reviewFolder(),ec);
    const auto base=std::string(reviewFolder())+id()+"-"+scene().id+"-loop-"+wi::helper::getCurrentDateTimeAsString();
    r.filename=base;
    for(int k=2;!ec&&(fs::exists(r.filename+".gif",ec)||fs::exists(r.filename+".txt",ec)||
                     fs::exists(r.filename+".partial",ec));++k)
        r.filename=base+"-"+std::to_string(k);
    if(!ec)r.out.open(r.filename+".partial",std::ios::binary);
    if(ec||!r.out.is_open()){
        stopLoop(g,"Cannot create a file in screenshots / Studio",false);return;
    }
    r.temporary=fs::u8path(r.filename+".partial");
    std::ostringstream s;
    s<<"GIF  /  "<<name()<<"  /  ";
    if(scene().playsHero()&&!scene().source())s<<aspect(scene().weapon(arm)).name<<"  /  ";
    s<<scene().label<<"  /  f"<<tr.first<<" - "<<tr.last<<"  ("<<tr.speed<<"x)\r\n";
    if(!savedNote.empty())s<<savedNote;
    s<<"\r\n"<<cue()<<"\r\n";
    r.description=s.str();
    toastTime=0;
    if(g.test&&exportTest)g.frames=g.frame+2*exportPlan.frames+6;
}
void Desk::stopLoop(Presentation& g,const std::string& message,bool success){
    if(recording)tr.seek(recording->previous);
    if(g.test&&exportTest){
        g.check(success,"GIF export completed");
        if(success&&recording)g.report+="Loop "+recording->filename+".gif\n";
        if(!success)g.done=true;
    }
    recording.reset();
    notify(message,3.f);
    if(!g.test)SetWindowTextW(g.window,L"Ashen Vow  /  Studio");
}
void Desk::prepareLoop(Presentation& g){
    // Capture one tick per present, then compress a frame per present. Input
    // including close, focus, resize and Escape stays live during both passes.
    auto& r=*recording;
    auto& wr=r.writer;
    if(g.snap=="manual")g.snap.clear();
    if(int(g.GetPhysicalWidth())!=r.width||int(g.GetPhysicalHeight())!=r.height){
        stopLoop(g,"Export cancelled on resize. Try again at the new size.",false);return;
    }
    if(!g.test){
        const auto title=L"Ashen Vow  /  Studio     Exporting GIF   "+std::to_wstring(int(progress()*100))+L"%     Esc to cancel";
        SetWindowTextW(g.window,title.c_str());
    }
    if(wr.acquired()<exportPlan.frames){
        tr.seek(exportPlan.tickAt(wr.acquired()));
        r.readback=true;
        return;
    }
    if((!wr.encoded()&&!wr.header(r.out,r.description))||!wr.encode(r.out)){
        stopLoop(g,"Could not write GIF. Check disk space.",false);
        return;
    }
    if(wr.encoded()<exportPlan.frames)return;
    bool ok=wr.finish(r.out);
    r.out.close();
    std::error_code ec;
    if(ok&&r.out.good())fs::rename(r.temporary,fs::u8path(r.filename+".gif"),ec);
    if(!ok||!r.out.good()||ec){
        stopLoop(g,"Could not finish the GIF file",false);return;
    }
    r.temporary.clear();
    std::ofstream out(r.filename+".txt",std::ios::binary);
    out<<r.description;
    out.close();
    stopLoop(g,out.good()?"GIF saved to screenshots / Studio    [B]":"GIF saved. Could not write the review cue.",out.good());
}
void Desk::captureLoop(Presentation& g,const wi::graphics::Texture& texture){
    auto& r=*recording;
    if(!r.readback)return;
    r.readback=false;
    const auto& desc=texture.GetDesc();
    using F=wi::graphics::Format;
    gif::Format layout;
    if(desc.format==F::R10G10B10A2_UNORM)layout=gif::Format::RGB10;
    else if(desc.format==F::R8G8B8A8_UNORM||desc.format==F::R8G8B8A8_UNORM_SRGB)layout=gif::Format::RGBA;
    else if(desc.format==F::B8G8R8A8_UNORM||desc.format==F::B8G8R8A8_UNORM_SRGB)layout=gif::Format::BGRA;
    else{stopLoop(g,"GIF capture needs a standard colour buffer",false);return;}
    if(desc.width!=uint32_t(r.width)||desc.height!=uint32_t(r.height)||
       !wi::helper::saveTextureToMemory(texture,r.pixels)||r.pixels.size()!=size_t(r.width)*r.height*4||
       !r.writer.capture(r.pixels.data(),r.width,r.height,layout)){
        stopLoop(g,"Could not read the Studio frame",false);
    }
}
}
