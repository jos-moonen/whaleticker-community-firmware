#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>
#include "coin_logo.h"

class Asset {
    std::vector<uint8_t> data;
    size_t pos = 0;
    unsigned failAt;
    unsigned calls = 0;
public:
    explicit Asset(const std::string& path, unsigned fail) : failAt(fail) {
        std::ifstream input(path, std::ios::binary);
        if (!input) throw std::runtime_error("cannot open test input");
        data.assign(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
    }
    size_t size() const { return data.size(); }
    bool seek(uint32_t offset) {
        if (offset > data.size()) return false;
        pos = offset;
        return true;
    }
    int read(uint8_t* out, size_t count) {
        if (++calls == failAt) return 0;
        size_t actual = std::min(count, data.size() - pos);
        std::copy(data.begin() + pos, data.begin() + pos + actual, out);
        pos += actual;
        return int(actual);
    }
};

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const std::string outFilename = argv[1];
    std::string file;
    while (std::getline(std::cin, file)) {
        const auto sep = file.find('|');
        const auto failAt = std::stoul(file.substr(0,sep));
        const auto name = file.substr(sep + 1);
        Asset asset(name, unsigned(failAt));
        constexpr int edge = 36;
        std::array<uint16_t,edge*edge> pixels{};
        std::array<uint8_t,edge*edge> mask{};
        const bool ok = whalelogo::drawBitmap(asset,
            [&](int x, int y, const uint16_t* row, int width) {
                if (width <= 0 || x < 12 || x + width > 48 || y < 10 || y > 45)
                    throw std::runtime_error("icon outside its 36 x 36 tile");
                for (int i=0; i<width; ++i) {
                    const size_t p=(y-10)*edge+x-12+i;
                    if (mask[p]) throw std::runtime_error("duplicate pixel");
                    pixels[p]=row[i];
                    mask[p]=1;
                }
            });
        std::ofstream out(outFilename, std::ios::binary | std::ios::app);
        out.put(char(ok)); out.write(reinterpret_cast<const char*>(mask.data()),mask.size());
        for (auto v:pixels) { out.put(char(v & 255)); out.put(char(v >> 8)); }
        if (!out) return 3;
    }
}
