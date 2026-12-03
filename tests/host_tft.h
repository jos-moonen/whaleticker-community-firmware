// Host counterpart of the small TFT surface used by the firmware renderer.
// Loads its metrics directly from the shipped NotoSans VLW files.
#pragma once
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#define F(v) v
class String : public std::string {
public:
    using std::string::string;
    using std::string::operator=;
    using std::string::operator+=;
    String() = default;
    String(const std::string& value) : std::string(value) {}
    String(char value) : std::string(1, value) {}
    explicit String(unsigned value) : std::string(std::to_string(value)) {}
    explicit String(int value) : std::string(std::to_string(value)) {}
    void remove(size_t begin) { erase(begin); }
    void remove(size_t begin, size_t count) { erase(begin, count); }
    bool isEmpty() const { return empty(); }
    int indexOf(const String& part) const {
        const auto pos = find(part);
        return pos == npos ? -1 : static_cast<int>(pos);
    }
    String& operator+=(uint8_t value) { append(std::to_string(value)); return *this; }
    bool endsWith(const String& suffix) const {
        return size() >= suffix.size() && compare(size() - suffix.size(), suffix.size(), suffix) == 0;
    }
    bool equalsIgnoreCase(const String& other) const {
        String a(*this), b(other);
        a.toUpperCase(); b.toUpperCase();
        return a == b;
    }
    void replace(char old, char replacement) { std::replace(begin(), end(), old, replacement); }
    void replace(const String& old, const String& replacement) {
        size_t pos = 0;
        while (!old.empty() && (pos = find(old, pos)) != npos) {
            std::string::replace(pos, old.size(), replacement);
            pos += replacement.size();
        }
    }
    char charAt(size_t pos) const { return pos < size() ? at(pos) : 0; }
    void toUpperCase() {
        for (auto& ch : *this) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    }
    String substring(size_t start, size_t end) const { return substr(start, end - start); }
};

struct Glyph {
    int code, height, width, advance, dy, dx;
};

class HostTFT {
    const char* dataDirectory;
    bool swap = false;
    String fontName;
    Glyph glyphs[512];
    int glyphCount = 0, space = 0, line = 0;
    int x = 0, y = 0;
    uint16_t foreground = 0xffff, background = 0;

    static int readInt(FILE* f) {
        uint8_t bytes[4];
        if (fread(bytes, 1, 4, f) != 4) std::abort();
        return static_cast<int32_t>((uint32_t(bytes[0]) << 24) | (uint32_t(bytes[1]) << 16)
                                  | (uint32_t(bytes[2]) << 8) | bytes[3]);
    }
    static unsigned codepoint(const unsigned char*& pos) {
        unsigned value = *pos++;
        if (value < 0x80) return value;
        const unsigned mask = value < 0xe0 ? 31 : (value < 0xf0 ? 15 : 7);
        value &= mask;
        while ((*pos & 0xc0) == 0x80) value = (value << 6) | (*pos++ & 63);
        return value;
    }
public:
    explicit HostTFT(const char* root) : dataDirectory(root) {}
    bool getSwapBytes() const { return swap; }
    void setSwapBytes(bool value) { swap = value; }
    void pushImage(int x,int y,int w,int h,const uint16_t* pixels) {
        if (!swap || h != 1 || w < 1 || w > 36 || x < 12 || y < 10
                || x+w > 48 || y >= 46) std::abort();
        for (int i=0; i<w; ++i) drawPixel(x+i,y,pixels[i]);
    }
    uint16_t color565(uint8_t r, uint8_t g, uint8_t b) {
        return ((r & 0xf8) << 8) | ((g & 0xfc) << 3) | (b >> 3);
    }
    void loadFont(const String& name) {
        fontName = name;
        const std::string file = std::string(dataDirectory) + "/" + name.c_str() + ".vlw";
        FILE* f = fopen(file.c_str(), "rb");
        if (!f) { fprintf(stderr, "Missing firmware font: %s\n", file.c_str()); std::abort(); }
        glyphCount = readInt(f);
        if (glyphCount <= 0 || glyphCount > 512) std::abort();
        for (int i = 0; i < 3; ++i) readInt(f);
        const int ascent = readInt(f), descent = readInt(f);
        int maxDescent = descent;
        for (int i = 0; i < glyphCount; ++i) {
            glyphs[i] = {readInt(f), readInt(f), readInt(f), readInt(f), readInt(f), readInt(f)};
            readInt(f);
            const auto& g = glyphs[i];
            if ((g.code > 32 && g.code < 160 && g.code != 127) || g.code > 255)
                maxDescent = std::max(maxDescent, g.height - g.dy);
        }
        fclose(f);
        line = ascent + maxDescent;
        space = (ascent + descent) * 2 / 7;
    }
    void unloadFont() { fontName.clear(); glyphCount = 0; }
    int fontHeight() const { return line; }
    int textWidth(const String& value) const {
        if (fontName.empty()) std::abort();
        int width = 0;
        auto pos = reinterpret_cast<const unsigned char*>(value.c_str());
        while (*pos) {
            const auto ch = codepoint(pos);
            if (ch == 32) { width += space; continue; }
            int i = 0;
            while (i < glyphCount && unsigned(glyphs[i].code) != ch) ++i;
            if (i == glyphCount) { width += space + 1; continue; }
            const auto& g = glyphs[i];
            if (!width && g.dx < 0) width -= g.dx;
            width += *pos ? g.advance : g.dx + g.width;
        }
        return width;
    }
    void setCursor(int left, int top) { x = left; y = top; }
    void setTextColor(uint16_t fg, uint16_t bg) { foreground = fg; background = bg; }
    void setTextColor(uint16_t fg) { setTextColor(fg, fg); }
    void print(const String& s) {
        printf("text\t%d\t%d\t%u\t%u\t%d\t%s\t%s\n", x, y, foreground, background,
               textWidth(s), fontName.c_str(), s.c_str());
        x += textWidth(s);
    }
    void fillRect(int x, int y, int w, int h, uint16_t c) {
        printf("rect %d %d %d %d %u\n", x, y, w, h, c);
    }
    void drawLine(int x, int y, int x2, int y2, uint16_t c) {
        printf("line %d %d %d %d %u\n", x, y, x2, y2, c);
    }
    void drawFastVLine(int x, int y, int h, uint16_t c) { fillRect(x, y, 1, h, c); }
    void drawFastHLine(int x, int y, int w, uint16_t c) { fillRect(x, y, w, 1, c); }
    void drawPixel(int x, int y, uint16_t c) { fillRect(x, y, 1, 1, c); }
    void fillCircle(int x, int y, int r, uint16_t c) {
        printf("circle %d %d %d %u\n", x, y, r, c);
    }
    void fillRoundRect(int x, int y, int w, int h, int r, uint16_t c) {
        printf("round %d %d %d %d %d %u\n", x, y, w, h, r, c);
    }
    void fillTriangle(int x, int y, int x1, int y1, int x2, int y2, uint16_t c) {
        printf("triangle %d %d %d %d %d %d %u\n", x, y, x1, y1, x2, y2, c);
    }
};
