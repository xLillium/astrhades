#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

// Portable review metadata. Read only a bounded header, never decompress
// dropped media or pass anything from the file to the command interpreter.
namespace vow::studio::review {
constexpr size_t headerLimit=16384;
struct Memo {
    std::string title,note,args;
    bool movie=false;
};
bool parse(std::string_view text,Memo& out);
bool readHeader(std::string_view data,Memo& out);
std::vector<uint8_t> pngChunk(const std::string& text);
bool png(std::string_view header);
}
