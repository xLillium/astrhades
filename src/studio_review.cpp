#include "studio_review.hpp"

namespace vow::studio::review {
namespace {
constexpr std::string_view signature{"\x89PNG\r\n\x1a\n",8};
constexpr std::string_view keyword{"AshenVow.Review\0\0\0\0\0",20};
constexpr std::string_view cue{"Studio.bat --actor="};
uint32_t crc32(std::string_view bytes){
    uint32_t v=~0u;
    for(uint8_t c:bytes){
        v^=c;
        for(int i=0;i<8;i++)v=(v>>1)^(v&1?0xedb88320u:0u);
    }
    return ~v;
}
uint32_t word(std::string_view data,size_t n){
    uint32_t v=0;
    for(size_t i=0;i<4;i++)v=(v<<8)|uint8_t(data[n+i]);
    return v;
}
bool gif(std::string_view s,Memo& out){
    if(s.size()<13||s.substr(0,6)!="GIF89a")return false;
    const auto flags=uint8_t(s[10]);
    size_t i=13;
    if(flags&128)i+=6u<<(flags&7);
    // Comment extensions precede the image descriptor. Skip the loop
    // extension as sub-blocks too. No assumptions about the palette size.
    while(i+2<=s.size()&&s[i]==0x21){
        const bool comment=uint8_t(s[i+1])==0xfe;
        i+=2;
        std::string text;
        for(;;){
            if(i>=s.size())return false;
            const size_t n=uint8_t(s[i++]);
            if(!n)break;
            if(n>s.size()-i)return false;
            if(comment)text.append(s.substr(i,n));
            i+=n;
        }
        if(comment&&parse(text,out))return true;
    }
    return false;
}
}
bool parse(std::string_view text,Memo& out){
    if(text.empty()||text.size()>8192||text.find('\0')!=text.npos)return false;
    if(text.substr(0,3)=="\xef\xbb\xbf")text.remove_prefix(3);
    auto line=[&](){
        size_t end=text.find('\n');
        auto result=text.substr(0,end);
        text.remove_prefix(end==text.npos?text.size():end+1);
        if(!result.empty()&&result.back()=='\r')result.remove_suffix(1);
        return result;
    };
    const auto title=line(),note=line(),args=line();
    if(title.empty()||title.size()>1024||note.size()>880||args.size()>2048||
       args.substr(0,cue.size())!=cue||args.find(" --take=")==args.npos||
       args.find(" --frame=")==args.npos)return false;
    if(title.find('\r')!=text.npos||note.find('\r')!=text.npos)return false;
    if(args.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_= .,+")!=text.npos)return false;
    out={std::string(title),std::string(note),std::string(args),title.substr(0,8)=="GIF  /  "};
    return true;
}
bool png(std::string_view data){
    return data.size()>=33&&data.substr(0,8)==signature&&word(data,8)==13&&data.substr(12,4)=="IHDR";
}
std::vector<uint8_t> pngChunk(const std::string& text){
    if(text.empty()||text.size()>8192)return {};
    // Uncompressed UTF-8 iTXt chunk with empty language and translated key.
    std::string payload("iTXt");
    payload+=keyword;
    payload+=text;
    std::vector<uint8_t> block;
    auto put=[&](uint32_t v){
        for(int i=3;i>=0;i--)block.push_back(uint8_t(v>>(i*8)));
    };
    put(uint32_t(payload.size()-4));
    block.insert(block.end(),payload.begin(),payload.end());
    put(crc32(payload));
    return block;
}
bool readHeader(std::string_view data,Memo& out){
    data=data.substr(0,headerLimit);
    if(!png(data)){
        if(data.substr(0,6)=="GIF89a")return gif(data,out);
        return parse(data,out);
    }
    size_t i=33; // right after IHDR, before any pixels
    while(i+12<=data.size()){
        size_t size=word(data,i);
        if(size>data.size()-i-12)return false;
        auto type=data.substr(i+4,4);
        if(type=="IDAT"||type=="IEND")break;
        auto payload=data.substr(i+8,size);
        if(type=="iTXt"&&payload.substr(0,keyword.size())==keyword){
            if(word(data,i+8+size)!=crc32(data.substr(i+4,4+size)))return false;
            return parse(payload.substr(keyword.size()),out);
        }
        i+=size+12;
    }
    return false;
}
}
