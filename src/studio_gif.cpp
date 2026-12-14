#include "studio_gif.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <ostream>

namespace vow::studio::gif {
namespace {
constexpr int colorsInGrid=64*64*64;
constexpr int capacity=224;
constexpr size_t limit=136u*1024u*1024u;
inline int index(RGB c){return (int(c.r>>2)<<12)+(int(c.g>>2)<<6)+(c.b>>2);}
inline int sqr(int value){return value*value;}
inline int contrast(RGB a,RGB b){
    return 3*sqr(int(a.r)-b.r)+4*sqr(int(a.g)-b.g)+2*sqr(int(a.b)-b.b);
}
inline RGB read(const uint8_t* src,Format format){
    if(format==Format::RGBA)return {src[0],src[1],src[2]};
    if(format==Format::BGRA)return {src[2],src[1],src[0]};
    uint32_t v;
    std::memcpy(&v,src,4);
    return {uint8_t(v>>2),uint8_t(v>>12),uint8_t(v>>22)};
}
void put(std::ostream& out,int n){out.put(char(n));}
void word(std::ostream& out,int n){put(out,n&255);put(out,(n>>8)&255);}
void blocks(std::ostream& out,const char* data,size_t n){
    while(n){
        int k=int(std::min<size_t>(255,n));
        put(out,k);out.write(data,k);n-=k;data+=k;
    }
    put(out,0);
}
}

FramePlan FramePlan::make(int from,int to,float rate,int x,int y,int w,int h){
    if(w<2||h<2||x<0||y<0||from<0||to<=from||to>10000||!std::isfinite(rate)||rate<.05f||rate>16)return {};
    int length=to-from+1;
    int cs=std::max(4,int(std::lround(100.*length/(120.*rate))));
    int n=std::clamp(int(std::lround(cs/5.)),2,std::min(length,capacity));
    // A single, stable palette for the whole loop avoids colour flicker.
    // Bound the uncompressed frames even on a 4K monitor at 0.1x speed.
    double scale=std::min({1.,880./w,688./h,std::sqrt(double(limit)/n/sizeof(RGB)/w/h)});
    int width=int(w*scale+.0001),height=int(h*scale+.0001);
    return {from,to,x,y,w,h,width,height,n,cs};
}
int FramePlan::tickAt(int n)const{
    if(frames<=1)return first;
    return first+int(std::lround(double(last-first)*std::clamp(n,0,frames-1)/(frames-1)));
}
int FramePlan::delay(int n)const{
    auto t=[&](int i){return int(std::lround(double(i)*centiseconds/frames));};
    return frames>0?t(n+1)-t(n):0;
}
bool Writer::begin(FramePlan p){
    if(p.frames<2||p.frames>capacity||p.width<1||p.width>880||p.height<1||p.height>688||
       p.width>p.w||p.height>p.h||p.x<0||p.y<0||p.centiseconds<2*p.frames)return false;
    size_t area=size_t(p.width)*p.height;
    if(area*p.frames*sizeof(RGB)>limit)return false;
    count=written=colors=0;
    plan=p;pixels.clear();pixels.reserve(area*p.frames);
    histogram.assign(colorsInGrid,{});indices.assign(area,0);
    lookup.assign(colorsInGrid,0);
    return true;
}
bool Writer::capture(const uint8_t* source,int w,int h,Format format){
    if(count>=plan.frames||!source||plan.w>w||plan.h>h||plan.x>w-plan.w||plan.y>h-plan.h)return false;
    const int width=plan.width,height=plan.height;
    const float dx=float(plan.w)/width,dy=float(plan.h)/height;
    // Area filtering retains thin chains, fingers and curved trails.
    for(int y=0;y<height;y++){
        float y0=y*dy,y1=std::min(float(plan.h),(y+1)*dy);
        for(int x=0;x<width;x++){
            float x0=x*dx,x1=std::min(float(plan.w),(x+1)*dx);
            RGB c;
            if(width==plan.w&&height==plan.h){
                c=read(source+4*((plan.y+y)*w+plan.x+x),format);
            }else{
                float sumR=0,sumG=0,sumB=0;
                for(int yy=int(y0);yy<y1;yy++){
                    float a=std::min(float(yy+1),y1)-std::max(float(yy),y0);
                    const auto* line=source+4*((plan.y+yy)*w+plan.x);
                    for(int xx=int(x0);xx<x1;xx++){
                        float b=a*(std::min(float(xx+1),x1)-std::max(float(xx),x0));
                        RGB pixel=read(line+4*xx,format);
                        sumR+=b*pixel.r;sumG+=b*pixel.g;sumB+=b*pixel.b;
                    }
                }
                const float inv=1/((x1-x0)*(y1-y0));
                auto pack=[&](float v){return uint8_t(std::clamp(int(v*inv+.5f),0,255));};
                c={pack(sumR),pack(sumG),pack(sumB)};
            }
            pixels.push_back(c);
            if((x+3*y+count)%4==0){
                auto& b=histogram[index(c)];
                ++b.n;b.r+=c.r;b.g+=c.g;b.b+=c.b;
            }
        }
    }
    ++count;
    return true;
}

void Writer::palette(){
    struct Sample {double v[3],weight;};
    std::vector<Sample> samples;
    for(const auto& b:histogram)if(b.n){
        const double inv=1./b.n;
        samples.push_back({{b.r*inv,b.g*inv,b.b*inv},std::pow(double(b.n),.77)});
    }
    if(samples.empty()){
        table[1]=pixels.front();colors=1;return;
    }
    struct Partition {
        size_t first,last;
        double mean[3],rank;
        int dimension;
    };
    auto calculate=[&](size_t first,size_t last){
        Partition box{first,last,{},0,0};
        double sum=0,squares[3]{};
        for(auto n=first;n<last;n++){
            auto& s=samples[n];
            sum+=s.weight;
            for(int i=0;i<3;i++){
                double v=s.v[i]*s.weight;
                box.mean[i]+=v;squares[i]+=v*s.v[i];
            }
        }
        constexpr double importance[3]={3,4,2};
        for(int i=0;i<3;i++){
            box.mean[i]/=sum;
            double wt=importance[i]*(squares[i]-sum*box.mean[i]*box.mean[i]);
            if(last-first>1&&wt>box.rank){
                box.rank=wt;box.dimension=i;
            }
        }
        return box;
    };
    std::vector<Partition> boxes{calculate(0,samples.size())};
    boxes.reserve(255); // index zero is reserved for transparent deltas
    while(boxes.size()<255){
        auto it=std::max_element(boxes.begin(),boxes.end(),[](auto& a,auto& b){return a.rank<b.rank;});
        if(it->rank<.01)break;
        const size_t first=it->first,last=it->last;
        int d=it->dimension;
        auto at=std::partition(samples.begin()+first,samples.begin()+last,[&](auto& s){return s.v[d]<it->mean[d];});
        size_t mid=size_t(at-samples.begin());
        if(mid<=first||mid>=last){it->rank=0;continue;}
        *it=calculate(first,mid);
        boxes.push_back(calculate(mid,last));
    }
    colors=0;
    for(const auto& b:boxes){
        auto ch=[&](int j){return uint8_t(b.mean[j]+.5);};
        table[++colors]={ch(0),ch(1),ch(2)};
    }
}
uint8_t Writer::nearest(RGB c,int x,int y){
    // Anchor the dither to the screen. Near-black studio gradients need
    // less error than the bright areas along a brazier or magic effect.
    static constexpr int matrix[]={0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5};
    int step=matrix[(x&3)+4*(y&3)]*2-15;
    int delta=(step*(6+std::max({int(c.r),int(c.g),int(c.b)})/15))/53;
    auto ch=[&](int v){return uint8_t(std::clamp(v+delta,0,255));};
    int key=index({ch(c.r),ch(c.g),ch(c.b)});
    auto& found=lookup[key];
    if(found)return found;
    c={uint8_t(((key>>12)&63)*4+2),uint8_t(((key>>6)&63)*4+2),uint8_t((key&63)*4+2)};
    int best=1000000;
    for(int j=1;j<=colors;++j){
        int dist=contrast(c,table[j]);
        if(dist<best){best=dist;found=uint8_t(j);}
    }
    return found;
}

namespace {
// GIF LZW, little-endian codes, independent dictionary for every frame.
struct Codes {
    static constexpr int clear=256,stop=257;
    static constexpr uint32_t mask=8191;
    std::array<uint32_t,mask+1> dictionary{};
    std::vector<char> bytes;
    int width=9,next=258,last=-1,used=0;
    uint32_t bits=0;
    void code(int n){
        bits|=uint32_t(n)<<used;
        used+=width;
        while(used>=8){bytes.push_back(char(bits&255));bits>>=8;used-=8;}
    }
    void reset(){
        code(clear);
        dictionary.fill(~0u);
        width=9;next=258;
    }
    void push(uint8_t c){
        if(last<0){last=c;return;}
        uint32_t pair=(uint32_t(last)<<8)|c;
        uint32_t at=(pair*2654435761u)>>(32-13);
        while(dictionary[at]!=~0u){
            if((dictionary[at]>>12)==pair){last=dictionary[at]&4095;return;}
            at=(at+1)&mask;
        }
        code(last);
        if(next>=4096)reset();
        else{
            if(next==(1<<width))++width;
            dictionary[at]=(pair<<12)|uint32_t(next++);
        }
        last=c;
    }
    void output(std::ostream& out){
        code(last);
        if(next==(1<<width)&&width<12)++width;
        code(stop);
        if(used)bytes.push_back(char(bits&255));
        put(out,8);
        blocks(out,bytes.data(),bytes.size());
    }
};
}
bool Writer::header(std::ostream& out,const std::string& comment){
    if(!plan.frames||count!=plan.frames||colors||!out.good())return false;
    palette();
    out.write("GIF89a",6);
    word(out,plan.width);word(out,plan.height);
    put(out,0xf7);put(out,0);put(out,0);
    out.write(reinterpret_cast<const char*>(table),sizeof(table));
    put(out,0x21);put(out,0xff);put(out,11);out.write("NETSCAPE2.0",11);
    put(out,3);put(out,1);word(out,0);put(out,0);
    if(!comment.empty()){
        put(out,0x21);put(out,0xfe);blocks(out,comment.data(),comment.size());
    }
    return out.good();
}
bool Writer::encode(std::ostream& out){
    if(!colors||written>=plan.frames||!out.good())return false;
    int w=plan.width,h=plan.height;
    const auto* src=pixels.data()+size_t(written)*w*h;
    int x0=w,x1=-1,y0=h,y1=-1;
    std::vector<uint8_t> changes(size_t(w)*h);
    for(int y=0;y<h;y++)for(int x=0;x<w;x++){
        size_t i=y*w+x;
        uint8_t prev=indices[i],value=nearest(src[i],x,y);
        if(value==prev)continue;
        // Hold visually identical colours across frames. This avoids
        // synchronising changes to a large background on every GPU tick.
        if(prev&&contrast(src[i],table[prev])<=contrast(src[i],table[value])+44)continue;
        changes[i]=indices[i]=value;
        x0=std::min(x,x0);x1=std::max(x,x1);
        y0=std::min(y,y0);y1=std::max(y,y1);
    }
    if(x1<0)x0=y0=x1=y1=0;
    put(out,0x21);put(out,0xf9);put(out,4);put(out,5);
    word(out,plan.delay(written));put(out,0);put(out,0);
    put(out,0x2c);
    word(out,x0);word(out,y0);word(out,x1-x0+1);word(out,y1-y0+1);put(out,0);
    Codes codes;
    codes.bytes.reserve(size_t(x1-x0+1)*(y1-y0+1)/4);
    codes.reset();
    for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x)codes.push(changes[y*w+x]);
    codes.output(out);
    ++written;
    return out.good();
}
bool Writer::finish(std::ostream& out){
    if(!colors||written!=plan.frames)return false;
    put(out,0x3b);
    out.flush();
    colors=0;
    return out.good();
}
}
