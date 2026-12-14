#pragma once
#include "studio.hpp"
#include <fstream>
namespace vow::studio {
struct Recording {
    gif::Writer writer;
    wi::vector<uint8_t> pixels;
    std::ofstream out;
    std::filesystem::path temporary;
    std::string filename,description;
    int previous=0,width=0,height=0;
    bool readback=false;
    ~Recording();
};
}
