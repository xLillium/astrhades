#pragma once
#include <cstdint>
#include <iosfwd>
#include <string>
#include <vector>

// The only inputs to the GIF encoder are the resolved game pixels and the
// tick range. It does not record the desktop, depend on FFmpeg or spawn tools.
namespace vow::studio::gif {
struct FramePlan {
    int first=0,last=0;
    int x=0,y=0,w=0,h=0; // source crop, in back-buffer pixels
    int width=0,height=0,frames=0,centiseconds=0;
    int tickAt(int n)const;
    int delay(int n)const;
    static FramePlan make(int first,int last,float speed,int x,int y,int w,int h);
};
enum class Format { RGBA, RGB10, BGRA };
struct RGB {uint8_t r,g,b;};
static_assert(sizeof(RGB)==3);

class Writer {
    struct Bin {uint32_t n=0,r=0,g=0,b=0;};
    FramePlan plan;
    std::vector<RGB> pixels;
    std::vector<Bin> histogram;
    std::vector<uint8_t> indices;
    std::vector<uint8_t> lookup;
    RGB table[256]{};
    int colors=0,count=0,written=0;
    void palette();
    uint8_t nearest(RGB c,int x,int y);
public:
    bool begin(FramePlan layout);
    bool capture(const uint8_t* bytes,int w,int h,Format format);
    bool header(std::ostream& out,const std::string& comment);
    bool encode(std::ostream& out);
    bool finish(std::ostream& out);
    const FramePlan& layout()const{return plan;}
    int acquired()const{return count;}
    int encoded()const{return written;}
};
}
