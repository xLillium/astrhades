#include "../src/studio_gif.hpp"
#include "../src/studio_review.hpp"
#include <iostream>
#include <sstream>
#include <fstream>
#include <cmath>

using namespace vow::studio::gif;

int main(int argc,char** argv){
    int checks=0;
    #define VERIFY(c) do{++checks;if(!(c)){std::cerr<<"GIF check failed, line "<<__LINE__<<", "<<#c<<"\n";return 1;}}while(0)
    for(float speed:{.1f,.25f,.5f,1.f,1.5f,2.f}){
        for(int steps:{1,8,121,472,773}){
            auto p=FramePlan::make(7,7+steps,speed,0,0,3840,2160);
            VERIFY(p.frames>=2&&p.frames<=224);
            VERIFY(p.tickAt(0)==7&&p.tickAt(p.frames-1)==7+steps);
            VERIFY(size_t(p.width)*p.height*p.frames*3u<=136u*1024u*1024u);
            int elapsed=0;
            for(int i=0;i<p.frames;i++){
                if(i)VERIFY(p.tickAt(i)>p.tickAt(i-1));
                VERIFY(p.delay(i)>=2);
                elapsed+=p.delay(i);
            }
            VERIFY(elapsed==p.centiseconds);
            VERIFY(std::abs(elapsed*.01-(steps+1)/(120.*speed))<.035);
        }
    }
    Writer w;
    VERIFY(!w.begin(FramePlan::make(78,69,.5f,0,0,1081,715)));
    VERIFY(!w.begin(FramePlan::make(5,9,0,0,0,50,50)));
    auto p=FramePlan::make(0,59,1,7,5,320,240);
    VERIFY(w.begin(p));
    std::ostringstream bytes(std::ios::binary);
    VERIFY(!w.header(bytes,"Incomplete input"));
    VERIFY(!w.capture(nullptr,350,253,Format::RGBA));
    std::vector<uint8_t> rgb(350*253*4,255);
    VERIFY(!w.capture(rgb.data(),320,253,Format::RGBA));
    for(int f=0;f<p.frames;f++){
        // Two identical frames, then enough fine detail to roll the
        // variable-length code table many times. First and last stay solid.
        for(int y=0;y<240;y++)for(int x=0;x<320;x++){
            int i=((y+5)*350+x+7)*4;
            int k=f<2||f==p.frames-1?0:(x*72119+y*13+f*1459)^(x*y*17);
            rgb[i]=k?uint8_t(k%256):uint8_t(f!=p.frames-1?255:0);
            rgb[i+1]=k?uint8_t(k/256):uint8_t(f==p.frames-1?255:0);
            rgb[i+2]=k?uint8_t((x*y*f)%256):0;
        }
        VERIFY(w.capture(rgb.data(),350,253,Format::RGBA));
    }
    VERIFY(!w.capture(rgb.data(),350,253,Format::RGBA));
    VERIFY(!w.encode(bytes));
    namespace review=vow::studio::review;
    review::Memo parsed;
    const std::string cue="Studio.bat --actor=hero --take=raw-pace_bl --frame=37 --rig=1 --camera=0.2,0.26,1,1e-06,0";
    const std::string note="Épaules / vérifier à l'impact. "+std::string(187,'b');
    const std::string title="Hero  /  f37",text=title+"\r\n"+note+"\r\n"+cue+"\r\n";
    VERIFY(review::parse(text,parsed)&&parsed.args==cue&&parsed.note==note&&!parsed.movie);
    VERIFY(review::parse("\xef\xbb\xbf"+title+"\n\n"+cue,parsed)&&parsed.note.empty());
    VERIFY(!review::parse(title+"\n\n"+cue+" & echo invalid",parsed));
    VERIFY(!review::parse(title+"\n\nStudio.bat --actor=hero",parsed));
    VERIFY(!review::parse(title+"\n"+std::string(900,'a')+"\n"+cue,parsed));
    VERIFY(!review::parse(std::string("Bad\0data",8)+text,parsed));
    auto chunk=review::pngChunk(text);
    std::string file("\x89PNG\r\n\x1a\n\0\0\0\rIHDR",16);
    file.resize(33);
    file.append(chunk.begin(),chunk.end());
    VERIFY(review::readHeader(file,parsed)&&parsed.title==title&&parsed.note==note&&parsed.args==cue);
    for(size_t i=0;i<file.size();++i)VERIFY(!review::readHeader(std::string_view(file).substr(0,i),parsed));
    file.back()^=4;
    VERIFY(!review::readHeader(file,parsed));
    file[33]=char(255);
    VERIFY(!review::readHeader(file,parsed));
    VERIFY(w.header(bytes,"GIF  /  "+text));
    VERIFY(!w.header(bytes,"Repeated header"));
    VERIFY(!w.finish(bytes));
    for(int i=0;i<p.frames;i++)VERIFY(w.encode(bytes));
    VERIFY(!w.encode(bytes));
    VERIFY(w.finish(bytes));VERIFY(!w.finish(bytes));
    auto data=bytes.str();
    VERIFY(data.substr(0,6)=="GIF89a"&&data.back()==';');
    VERIFY(data.find("NETSCAPE2.0")!=std::string::npos);
    VERIFY(review::readHeader(data,parsed)&&parsed.movie&&parsed.args==cue&&parsed.note==note);
    auto end=data.find(cue.substr(cue.size()-12));
    VERIFY(end!=data.npos);
    for(size_t i=0;i<end;++i)VERIFY(!review::readHeader(std::string_view(data).substr(0,i),parsed));
    VERIFY(!review::readHeader("GIF89a",parsed));
    if(argc==2){std::ofstream save(argv[1],std::ios::binary);save<<data;VERIFY(save.good());}
    std::cout<<"GIF | "<<checks<<" checks, "<<p.frames<<" frames, "<<data.size()<<" bytes\n";
    return 0;
}
