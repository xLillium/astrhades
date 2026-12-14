#include "studio.hpp"
#include "studio_review.hpp"
#include "presentation.hpp"
#include <sstream>
#include <charconv>
#include <iomanip>
#include <fstream>

namespace vow::studio {
namespace {
int wrap(int index,int total){return total>0?((index%total)+total)%total:0;}
using T=ShotType;
std::string value(const std::string& line,const char* key){
    auto token=std::string("--")+key+"=";
    auto i=line.find(token);
    if(i==std::string::npos)return {};
    i+=token.size();
    return line.substr(i,line.find_first_of(" \t\r\n",i)-i);
}
int number(const std::string& line,const char* key,int fallback){
    const auto text=value(line,key);
    int n=0;
    auto r=std::from_chars(text.data(),text.data()+text.size(),n);
    return r.ec==std::errc{}&&r.ptr==text.data()+text.size()?n:fallback;
}
std::string utf8(const std::wstring& s){
    std::string str;
    if(!s.empty())wi::helper::StringConvert(s,str);
    return str;
}
std::wstring wide(const std::string& s){
    std::wstring text;
    if(!s.empty())wi::helper::StringConvert(s,text);
    return text;
}
std::vector<SourceClip> heroClips(const Presentation& g){
    std::vector<SourceClip> result;
    for(int i=0;i<HeroRig::sourceCount;i++){
        int keys=g.actors.hero.sourceKeys(i);
        if(keys>=2)result.push_back({HeroRig::sourceName(i),float(keys-1)/30.f,keys});
    }
    return result;
}
const char* actorID(int i){return i?cast::names[bestiary::pages[i-1].role]:"hero";}
int grouping(const Scene& s){
    if(s.type==ShotType::Call)return 1;
    auto g=s.gift();
    if(g==Gift::None)return 0;
    if(g>=Gift::Sunwheel)return 10;
    if(g>=Gift::TideKnot)return 9;
    if(g>=Gift::Flashfire)return 8;
    return int(giftInfo(g).house)+2;
}
}
const char* Desk::id()const{return actorID(actor);}
const char* Desk::name()const{return actor?bestiary::pages[actor-1].name:"Hero";}
const char* Desk::title()const{if(!actor&&scene().source())return "SOURCE MOTION";return actor?bestiary::pages[actor-1].title:aspect(scene().weapon(arm)).title;}
Hue Desk::color()const{return actor?bestiary::pages[actor-1].color:aspect(scene().weapon(arm)).color;}
int Desk::focused()const{
    auto it=std::find(list.begin(),list.end(),item);
    return it==list.end()?-1:int(it-list.begin());
}
int Desk::shown()const{return std::min(int(list.size()),layout.slots);}
int Desk::pages()const{return std::max(1,(int(pins.size())+5)/6);}
float Desk::scrubX(int n)const{return layout.timeline.x+layout.timeline.w*n/tape.last;}
void Desk::ensureVisible(){
    int n=focused();
    if(n>=0){
        if(n<offset)offset=n;
        if(n>=offset+layout.slots)offset=n-layout.slots+1;
    }
    offset=std::clamp(offset,0,std::max(0,int(list.size())-layout.slots));
}
void Desk::rebuild(Presentation& g){
    layout.size(g.GetLogicalWidth(),g.GetLogicalHeight(),actor==0,powers());
    list.clear();
    for(int i=0;i<int(choices.size());i++)if(choices[i].shelf==shelf&&
        (!powers()||!filter||grouping(choices[i])==filter))list.push_back(i);
    ensureVisible();
}
void Desk::choose(Presentation& g,int unit,Shelf tab,std::string_view action,bool keepView){
    actor=wrap(unit,bestiary::count+1);
    std::vector<SourceClip> src;
    if(actor){
        auto& rig=g.actors.company.roles[role()].rig;
        for(auto& c:rig.clips)src.push_back({c.name,c.seconds,int(c.frames)});
    }
    if(!actor)src=heroClips(g);
    choices=library(role(),arm,src);
    int match=-1;
    for(int i=0;i<int(choices.size());++i){
        auto& c=choices[i];
        if(!action.empty()&&c.id==action){match=i;break;}
        if(c.shelf!=tab)continue;
        if(match<0)match=i;
        if(tab==Shelf::Motion&&(c.id=="clip-idle"||c.id=="idle"))match=i;
    }
    filter=offset=0;
    select(g,std::max(0,match),keepView);
}
void Desk::select(Presentation& g,int index,bool keepView){
    if(index<0||index>=int(choices.size()))return;
    const auto& c=choices[index];
    const bool soloView=c.single()||c.shelf==Shelf::Motion;
    bool previous=tape.scene.single()||tape.scene.shelf==Shelf::Motion;
    item=index;
    marked=false;joint=-1;toastTime=0;
    savedNote.clear();
    shelf=c.shelf;
    if(shelf!=Shelf::Skills)filter=0;
    rebuild(g);
    if(!keepView||previous!=soloView){
        lens=Lens{};
        lens.follow=soloView;
        if(!soloView)lens.preset(c.type==T::Omen||arena?5:1);
        if(c.type==T::Omen||c.type==T::Seal){lens.tilt=.93f;lens.yaw=0;}
        else if(!soloView){lens.tilt=.46f;lens.yaw=1.05f;}
        if(role()==0&&soloView)lens.yaw=.97f;
    }
    tape.record(c,arm);
    if(rawHero()&&effectsOnly())changePass(Pass::Shaded);
    meshInfo(g);
    tr.reset(tape.last);
    tr.running=true;
    changed=true;
    drag=Drag::None;
}
void Desk::changeShelf(Presentation& g,int direction){
    choose(g,actor,Shelf(wrap(int(shelf)+direction,actor?3:4)),{},true);
}
void Desk::changeActor(Presentation& g,int step){choose(g,actor+step,Shelf::Motion);}
void Desk::changeAction(Presentation& g,int step){
    if(!list.empty())select(g,list[wrap(focused()+step,int(list.size()))]);
}
void Desk::focusLost(){
    tr.running=false;
    lens.spin=false;
    drag=Drag::None;
}
void Desk::notify(std::string text,float seconds){toast=std::move(text);toastTime=seconds;}
void Desk::modal(Popup panel){
    if(panel!=Popup::None&&popup==Popup::None){resume=tr.running;tr.running=false;}
    if(panel==Popup::None)tr.running=resume;
    popup=panel;drag=Drag::None;
    if(panel==Popup::Note)comment=wide(savedNote);
    if(panel==Popup::View)passCursor=int(pass);
    if(panel==Popup::Search){query.clear();filtered=L"\t";search();}
    if(panel==Popup::History)recent();
}
void Desk::character(wchar_t c){
    if(popup!=Popup::Note&&popup!=Popup::Search)return;
    auto& line=popup==Popup::Note?comment:query;
    if(c==L'\b'&&!line.empty()){
        if(line.back()>=0xdc00&&line.back()<=0xdfff&&line.size()>1)line.pop_back();
        line.pop_back();
    }
    if(c>=32&&c!=127&&line.size()<(popup==Popup::Note?220:51))line+=c;
}
bool Desk::open(Presentation& g,std::string command){
    const auto actorKey=value(command,"actor"),takeKey=value(command,"take");
    int unit=1;
    if(!actorKey.empty()){
        int i=0;
        for(;i<=bestiary::count;i++)if(actorKey==actorID(i))break;
        if(i>bestiary::count)return false;
        unit=i;
    }
    auto weapon=value(command,"weapon");
    Arm selected=Arm::Dawnfire;
    for(int i=0;i<3;i++)if(weapon==weapons[i])selected=Arm(i);
    if(!takeKey.empty()){
        std::vector<SourceClip> clips;
        if(unit){
            auto& rig=g.actors.company.roles[bestiary::pages[unit-1].role].rig;
            for(auto& c:rig.clips)clips.push_back({c.name,c.seconds,int(c.frames)});
        }
        if(!unit)clips=heroClips(g);
        auto entries=library(unit?bestiary::pages[unit-1].role:heroRole,selected,clips);
        if(std::none_of(entries.begin(),entries.end(),[&](const Scene& scene){return scene.id==takeKey;}))return false;
    }
    arm=selected;
    enterGrid(false);
    arena=value(command,"set")=="arena";
    solo=number(command,"solo",0)!=0;
    pass=Pass::Shaded;
    const auto mode=value(command,"view");
    for(int i=1;i<int(Pass::Count);++i)if(mode==passIDs[i])pass=Pass(i);
    fx=effectsOnly()||number(command,"fx",pass==Pass::Shaded)!=0;
    shadedFX=pass==Pass::Shaded?fx:true;
    rig=number(command,"rig",0)!=0;
    clean=number(command,"clean",0)!=0;
    speed=std::clamp(number(command,"speed",3),0,int(std::size(speeds))-1);
    tr.speed=speeds[speed];
    tr.loop=number(command,"loop",1)!=0;
    choose(g,unit,Shelf::Motion,takeKey);
    if(arena)lens.preset(5);
    auto camera=value(command,"camera");
    if(!camera.empty()){
        std::replace(camera.begin(),camera.end(),',',' ');
        std::istringstream input(camera);
        Lens l;
        if(input>>l.yaw>>l.tilt>>l.zoom>>l.panX>>l.panY){
            l.constrain();lens=l;
        }
    }
    lens.follow=number(command,"follow",int(lens.follow))!=0;
    lens.spin=false;
    tr.first=std::clamp(number(command,"in",0),0,tape.last-1);
    tr.last=std::clamp(number(command,"out",tape.last),tr.first+1,tape.last);
    int n=number(command,"frame",-1);
    if(n>=0)tr.seek(std::min(n,tape.last));else tr.frame=tr.first;
    comparing=false;
    auto mark=value(command,"mark");
    if(!mark.empty()){
        std::replace(mark.begin(),mark.end(),',',' ');
        std::istringstream input(mark);
        if(input>>annotation.x>>annotation.z&&annotation.len2()<5000){
            marked=true;
            joint=number(command,"joint",-1);
        }
    }
    const bool overview=actorKey.empty()&&takeKey.empty()&&!g.test;
    if(number(command,"grid",overview?1:0)){
        enterGrid(true);
        groupTime=std::clamp(number(command,"time",0),0,10000000)*tick;
        turn=std::clamp(number(command,"turn",0),-31416,31416)*.0001f;
        animating=n<0;
    }
    return true;
}
std::string Desk::cue()const{
    std::ostringstream s;
    s<<std::setprecision(7)<<"Studio.bat --actor="<<id()<<" --take="<<scene().id<<" --frame="<<tr.frame;
    if(grid)s<<" --grid=1 --time="<<int(std::lround(groupTime*tickRate))<<" --turn="<<int(std::lround(turn*10000));
    if(!actor||scene().playsHero())s<<" --weapon="<<weapons[int(scene().weapon(arm))];
    if(!grid&&marked){
        s<<" --mark="<<annotation.x<<","<<annotation.z;
        if(joint>=0)s<<" --joint="<<joint;
    }
    if(arena)s<<" --set=arena";
    if(solo)s<<" --solo=1";
    if(pass!=Pass::Shaded)s<<" --view="<<passIDs[int(pass)];
    if(!fx)s<<" --fx=0";
    else if(pass!=Pass::Shaded&&!effectsOnly())s<<" --fx=1";
    if(rig)s<<" --rig=1";
    if(clean)s<<" --clean=1";
    if(speed!=3)s<<" --speed="<<speed;
    if(!tr.loop)s<<" --loop=0";
    if(tr.first>0)s<<" --in="<<tr.first;
    if(tr.last<tape.last)s<<" --out="<<tr.last;
    s<<" --follow="<<int(lens.follow)<<" --camera="<<lens.yaw<<","<<lens.tilt<<","<<lens.zoom<<","<<lens.panX<<","<<lens.panY;
    return s.str();
}
std::string Desk::label()const{
    std::ostringstream s;
    if(grid)return "Cast overview  /  "+std::to_string(int(std::lround(groupTime*tickRate)))+" frames";
    s<<name()<<"  /  ";
    if(scene().playsHero()&&!scene().source())s<<aspect(scene().weapon(arm)).name<<"  /  ";
    if(pass!=Pass::Shaded)s<<passNames[int(pass)]<<"  /  ";
    s<<scene().label<<"  /  f"<<tr.frame<<"  ("<<std::fixed<<std::setprecision(3)<<tr.frame*tick<<" s)";
    if(marked&&joint>=0&&joint<int(boneNames.size()))s<<"  /  "<<boneNames[joint];
    return s.str();
}
std::string Desk::memo()const{
    std::string note=grid?std::string{}:popup==Popup::Note?utf8(comment):savedNote;
    return label()+"\r\n"+note+"\r\n"+cue()+"\r\n";
}
std::string Desk::fileStem()const{if(grid)return "roster-";return std::string(id())+"-"+scene().id+"-f"+std::to_string(tr.frame)+"-";}
bool Desk::saveFrame(const wi::graphics::Texture& texture,const std::string& path)const{
    wi::vector<uint8_t> file;
    if(!wi::helper::saveTextureToMemoryFile(texture,"PNG",file))return false;
    if(!review::png({reinterpret_cast<const char*>(file.data()),file.size()}))return false;
    const auto tag=review::pngChunk(memo());
    if(tag.empty())return false;
    file.insert(file.begin()+33,tag.begin(),tag.end());
    return wi::helper::FileWrite(path,file.data(),file.size());
}
void Desk::importReview(Presentation& g){
    auto path=std::move(dropped);
    dropped.clear();
    if(recording||popup!=Popup::None){
        notify(recording?"Finish the export first":"Close the dialog to open a review",3);
        return;
    }
    std::error_code ec;
    auto ext=path.extension().wstring();
    for(auto& c:ext)if(c>=L'A'&&c<=L'Z')c+=L'a'-L'A';
    review::Memo info;
    if((ext==L".gif"||ext==L".png"||ext==L".txt")&&std::filesystem::is_regular_file(path,ec)){
        std::ifstream input(path,std::ios::binary);
        std::array<char,review::headerLimit> header;
        input.read(header.data(),header.size());
        if(review::readHeader({header.data(),size_t(input.gcount())},info)){
            if(!open(g,info.args)){notify("This take is unavailable");return;}
            savedNote=grid?"":info.note;
            notify(savedNote.empty()?"Reopened review":savedNote,4);
            return;
        }
    }
    notify("Drop an original Studio PNG, GIF or review text file",3);
}
void Desk::afterCapture(const std::string& path,bool saved){
    bool noted=false;
    if(saved){
        std::ofstream out(path+".txt",std::ios::binary);
        out<<memo();
        out.close();noted=out.good();
        if(!grid){
            reference={cue(),label(),savedNote,std::filesystem::u8path(path).filename().u8string()};
            still={};
            comparing=false;
        }
    }
    saving=false;
    if(!saved)notify("Could not save frame. Check the game folder.",3);
    else if(!noted)notify("PNG saved. Could not write the review note.",3);
    else notify("Saved to screenshots / Studio    [B]",2.4f);
}
void Desk::recent(){
    pins.clear();pinIndex=0;
    std::error_code ec;
    namespace fs=std::filesystem;
    struct Record {std::string file;fs::file_time_type stamp;};
    std::vector<Record> files;
    auto root=fs::path(reviewFolder());
    for(fs::directory_iterator it(root,ec),end;!ec&&it!=end;it.increment(ec)){
        const auto& file=*it;
        if(file.path().extension()!=".txt"||!file.is_regular_file(ec)||file.file_size(ec)>8192)continue;
        auto stamp=file.last_write_time(ec);
        if(!ec)files.push_back({file.path().u8string(),stamp});
    }
    std::sort(files.begin(),files.end(),[](auto& a,auto& b){return a.stamp>b.stamp;});
    for(auto& file:files){
        std::ifstream in(fs::u8path(file.file),std::ios::binary);
        std::array<char,8192> text;
        in.read(text.data(),text.size());
        review::Memo memo;
        if(!review::parse({text.data(),size_t(in.gcount())},memo))continue;
        pins.push_back({memo.args,memo.title,memo.note,fs::u8path(file.file).stem().u8string(),memo.movie});
    }
}
void Desk::compare(Presentation& g,const Pin& pin){
    if(pin.movie||pin.name.empty()||pin.args.find(" --grid=1")!=std::string::npos){
        notify("Save a character frame with F12 first");return;
    }
    const auto file=std::string(reviewFolder())+pin.name+".png";
    std::error_code ec;
    auto length=std::filesystem::file_size(std::filesystem::u8path(file),ec);
    if(ec||length<24||length>(64ull<<20)){
        notify("This review has no matching PNG");return;
    }
    if(pin.name!=reference.name||!still.IsValid()){
        auto saved=wi::resourcemanager::Load(file);
        if(!saved.IsValid()||!saved.GetTexture().IsValid()){
            notify("Couldn't open the saved image");return;
        }
        still=std::move(saved);
    }
    if(grid&&!open(g,pin.args)){notify("This take is unavailable");return;}
    reference=pin;
    popup=Popup::None;clean=false;
    tr.running=lens.spin=false;
    comparing=true;split=.5f;
    toastTime=0;
}
void Desk::copy(HWND window){
    if(!OpenClipboard(window)){notify("Clipboard is busy");return;}
    std::wstring data=wide(memo());
    const size_t bytes=(data.size()+1)*sizeof(wchar_t);
    HGLOBAL memory=GlobalAlloc(GMEM_MOVEABLE,bytes);
    bool ok=false;
    if(memory){
        if(void* raw=GlobalLock(memory)){
            std::memcpy(raw,data.c_str(),bytes);GlobalUnlock(memory);
            if(EmptyClipboard()&&SetClipboardData(CF_UNICODETEXT,memory))ok=true;
        }
        if(!ok)GlobalFree(memory);
    }
    CloseClipboard();
    notify(ok?"Copied frame and launch command":"Could not copy frame");
}
void Desk::paste(Presentation& g){
    std::string text;
    if(OpenClipboard(g.window)){
        HANDLE data=GetClipboardData(CF_UNICODETEXT);
        if(data&&GlobalSize(data)<65536)if(auto p=static_cast<wchar_t*>(GlobalLock(data))){
            text=utf8(std::wstring(p,wcsnlen(p,GlobalSize(data)/sizeof(wchar_t))));
            GlobalUnlock(data);
        }
        CloseClipboard();
    }
    if(popup==Popup::Note||popup==Popup::Search){
        for(auto c:wide(text))if(c>=32)character(c);
        return;
    }
    // Clipboard and sidecars are data only. Parse a known cue, never run it.
    auto start=text.rfind("Studio.bat --actor=");
    if(start==std::string::npos||!open(g,text.substr(start,text.find_first_of("\r\n",start)-start)))
        notify("No Studio cue found");
    else{
        // A pasted three-line note is local text. The command alone also works.
        if(start>0&&!grid){
            auto end=text.find_last_not_of("\r\n",start-1);
            if(end!=std::string::npos){
                auto begin=text.find_last_of("\n",end);
                if(begin!=std::string::npos){
                    auto first=text.substr(0,begin);
                    if(first.find("  /  f")!=std::string::npos&&end-begin<=880&&start-end<=3)
                        savedNote=text.substr(begin+1,end-begin);
                }
            }
        }
        notify(savedNote.empty()?"Reopened frame":savedNote,3);
    }
}
}

namespace vow::studio {
namespace {
std::string plain(std::string s){
    for(auto& c:s){
        unsigned char k=static_cast<unsigned char>(c);
        c=std::isalnum(k)?char(std::tolower(k)):' ';
    }
    return s;
}
}
void Desk::indexTakes(Presentation& g){
    index.clear();
    sourceCount=0;
    static const char* tabs[]={"Motion","Actions","Skills","Source"};
    for(int i=0;i<=bestiary::count;++i){
        const auto& p=bestiary::pages[std::max(0,i-1)];
        std::vector<SourceClip> src;
        if(!i)src=heroClips(g);
        else for(auto& c:g.actors.company.roles[p.role].rig.clips)src.push_back({c.name,c.seconds,int(c.frames)});
        sourceCount+=int(src.size());
        for(int w=0;w<(i?1:3);++w)for(const auto& take:library(i?p.role:heroRole,Arm(w),src)){
            if(!i&&w&&(take.shelf==Shelf::Skills||take.source()))continue;
            std::string unit=i?p.name:"Hero";
            std::string section=unit+"  /  "+tabs[int(take.shelf)];
            if(!i&&take.shelf!=Shelf::Skills&&!take.source())
                section+="  /  "+std::string(aspect(Arm(w)).name);
            std::string terms=section+" "+take.label+" "+take.id+" "+actorID(i)+" "+take.group();
            if(take.playsHero()&&!take.source()&&(!i||take.shelf!=Shelf::Skills)){
                auto gear=take.weapon(Arm(w));
                if(take.shelf!=Shelf::Skills||rarity(take.gift())==GradeOfGift::Mastery)
                    terms+=" "+std::string(aspect(gear).title)+" "+weapons[int(gear)];
            }
            index.push_back({i,take.weapon(Arm(w)),take.shelf,take.id,take.label,section,plain(terms),plain(take.detail)});
        }
    }
    filtered=L"\t";
    search();
}
void Desk::search(){
    if(query==filtered)return;
    filtered=query;
    result=scroll=0;matches.clear();
    std::istringstream input(plain(utf8(query)));
    std::vector<std::string> words;
    for(std::string word;input>>word;)words.push_back(word);
    std::vector<std::pair<int,int>> scores;
    for(int n=0;n<int(index.size());++n){
        auto& m=index[n];
        int score=0;
        bool valid=true;
        const auto label=plain(m.label);
        for(auto& word:words){
            auto pos=m.term.find(word);
            if(pos!=std::string::npos){
                score+=label.find(word)==0?80:label.find(word)!=std::string::npos?60:pos==0?55:33;
            }else if(m.body.find(word)!=std::string::npos)score+=3;
            else{valid=false;break;}
        }
        if(valid){
            if(m.actor==actor)score+=7;
            if(m.arm==arm&&!m.actor)score+=1;
            scores.emplace_back(-score,n);
        }
    }
    std::sort(scores.begin(),scores.end());
    for(auto& score:scores)matches.push_back(score.second);
}
void Desk::enterGrid(bool value){
    if(grid==value)return;
    grid=value;card=actor;
    changed=true;
    if(grid){
        groupTime=turn=0;
        animating=true;
    }
    drag=Drag::None;
}
}
