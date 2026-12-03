#pragma once

#include <cmath>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// 240 × 240 ST7789. The caller supplies the measured values and localized
// labels. Each public drawing function owns a separate horizontal strip.
namespace whaleui {
constexpr uint16_t rgb(unsigned r, unsigned g, unsigned b) {
    return ((r & 248u) << 8) | ((g & 252u) << 3) | (b >> 3);
}
constexpr uint16_t background = rgb(0,0,0);
constexpr uint16_t white = rgb(243,246,237);
constexpr uint16_t muted = rgb(163,182,185);
constexpr uint16_t grid = rgb(48,66,74);
constexpr uint16_t up = rgb(112,229,179);
constexpr uint16_t down = rgb(255,150,126);

namespace detail {
inline uint16_t tint(uint16_t base, uint16_t overlay, unsigned percent) {
    const unsigned keep = 100 - percent;
    const unsigned r = ((base >> 11) * keep + (overlay >> 11) * percent + 50) / 100;
    const unsigned g = (((base >> 5) & 63) * keep + ((overlay >> 5) & 63) * percent + 50) / 100;
    const unsigned b = ((base & 31) * keep + (overlay & 31) * percent + 50) / 100;
    return (r << 11) | (g << 5) | b;
}

inline uint16_t trendColor(int direction) {
    return direction > 0 ? up : direction < 0 ? down : muted;
}

// CoinGecko may return a lower-case symbol even if the caller displays it
// in upper case. Compare ASCII ticker symbols without allocating a copy.
inline bool symbolIs(const String& symbol, const char* upper) {
    const char* s = symbol.c_str();
    while (*s && *upper) {
        const char c = *s >= 'a' && *s <= 'z' ? char(*s - 'a' + 'A') : *s;
        if (c != *upper) return false;
        ++s;
        ++upper;
    }
    return !*s && !*upper;
}

enum class Coin { Bitcoin, Chillguy, Gala, Arbitrum, Other };
inline Coin coinFor(const String& symbol, const char* id) {
    if (symbolIs(symbol, "BTC") && (!id || !strcmp(id,"bitcoin"))) return Coin::Bitcoin;
    if (symbolIs(symbol, "CHILLGUY") && (!id || !strcmp(id,"chill-guy"))) return Coin::Chillguy;
    if (symbolIs(symbol, "GALA") && (!id || !strcmp(id,"gala"))) return Coin::Gala;
    if (symbolIs(symbol, "ARB") && (!id || !strcmp(id,"arbitrum"))) return Coin::Arbitrum;
    return Coin::Other;
}
inline uint16_t accentFor(Coin coin) {
    switch (coin) {
        case Coin::Bitcoin: return rgb(247,178,88);
        case Coin::Chillguy: return rgb(186,171,223);
        case Coin::Gala: return rgb(164,219,242);
        case Coin::Arbitrum: return rgb(105,171,248);
        default: return rgb(142,204,192);
    }
}

struct Vertex { int8_t x,y; };
template<class T, size_t N>
void polygon(T& t, const Vertex (&points)[N], uint16_t color) {
    for (size_t i = 1; i + 1 < N; ++i) {
        t.fillTriangle(points[0].x, points[0].y, points[i].x, points[i].y,
                       points[i+1].x, points[i+1].y, color);
    }
}
template<class T>
void icon(T& t, Coin coin, uint16_t accent) {
    const uint16_t disc = tint(background, accent, 17);
    t.fillCircle(30, 28, 18, disc);
    switch (coin) {
        case Coin::Bitcoin:
            // Two counters and two short stems remain visible at 36 px.
            t.fillRect(23, 18, 8, 3, accent);
            t.fillRect(25, 19, 3, 17, accent);
            t.fillCircle(31, 23, 5, accent);
            t.fillCircle(32, 31, 6, accent);
            t.fillRect(28, 21, 4, 4, disc);
            t.fillRect(28, 29, 6, 4, disc);
            t.fillRect(23, 34, 9, 3, accent);
            for (int x = 26; x <= 30; x += 4) {
                t.fillRect(x, 15, 2, 4, accent);
                t.fillRect(x, 36, 2, 4, accent);
            }
            break;
        case Coin::Chillguy: {
            const Vertex head[] = {{18,23},{24,17},{31,17},{35,20},{37,24},{41,25},
                                   {40,30},{36,33},{27,35},{22,32}};
            const Vertex ear[] = {{20,21},{23,19},{24,24},{22,30},{20,31},{18,28}};
            const Vertex nose[] = {{35,24},{41,24},{41,27},{37,28}};
            polygon(t,head,rgb(219,194,152));
            polygon(t,ear,rgb(150,119,84));
            polygon(t,nose,rgb(23,35,43));
            t.drawLine(28,24,31,24,background);
            t.drawLine(30,31,34,31,background);
            t.drawLine(34,31,37,29,background);
            break;
        }
        case Coin::Gala:
        case Coin::Arbitrum: {
            const Vertex hex[] = {{30,15},{41,21},{41,33},{30,40},{18,33},{18,21}};
            for (unsigned i = 0; i < 6; ++i) {
                const Vertex a = hex[i], b = hex[(i+1) % 6];
                t.drawLine(a.x,a.y,b.x,b.y,accent);
                t.drawLine(a.x+1,a.y,b.x+1,b.y,accent);
            }
            if (coin == Coin::Gala) {
                t.drawLine(18,21,30,28,accent);
                t.drawLine(30,28,41,21,accent);
                t.drawLine(30,28,30,39,accent);
                t.drawLine(23,19,35,25,accent);
            } else {
                const Vertex a[] = {{20,31},{28,19},{32,19},{23,34}};
                const Vertex b[] = {{27,34},{32,26},{35,29},{30,37}};
                const Vertex c[] = {{34,34},{37,29},{40,32},{36,35}};
                polygon(t,a,rgb(232,244,252));
                polygon(t,b,accent);
                polygon(t,c,rgb(38,118,189));
            }
            break;
        }
        default:
            break;
    }
}

template<class T>
void label(T& t, const String& value, int x, int y, uint16_t color, uint16_t bg = background) {
    t.setTextColor(color,bg);
    t.setCursor(x,y);
    t.print(value);
}

// Give unlisted coins the same colour each time, including after a reboot.
// Different tokens using the same display symbol can have different colours.
inline uint16_t identityAccent(const char* identity) {
    uint32_t hash = 2166136261u;
    while (*identity) {
        hash ^= static_cast<uint8_t>(*identity++);
        hash *= 16777619u;
    }
    const unsigned hue = hash % 1536u;
    const unsigned sector = hue / 256u;
    const unsigned rise = 94 + (hue % 256u) * 142u / 255u;
    const unsigned fall = 330 - rise;
    switch (sector) {
        case 0: return rgb(236,rise,94);
        case 1: return rgb(fall,236,94);
        case 2: return rgb(94,236,rise);
        case 3: return rgb(94,fall,236);
        case 4: return rgb(rise,94,236);
        default: return rgb(236,94,fall);
    }
}

inline unsigned initials(const char* text, char (&out)[3]) {
    unsigned count = 0;
    while (*text && count < 2) {
        const char c = *text++;
        if (c >= 'a' && c <= 'z') out[count++] = char(c - 'a' + 'A');
        else if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) out[count++] = c;
    }
    out[count] = 0;
    return count;
}

template<class T>
void monogram(T& t, const char* symbol, const char* identity, uint16_t accent) {
    const uint16_t inner = tint(background,accent,20);
    // A media read can fail after painting some scanlines. Clear those too.
    t.fillRect(12,10,36,36,background);
    t.fillCircle(30,28,18,accent);
    t.fillCircle(30,28,16,inner);
    char letters[3];
    if (!initials(symbol,letters) && !initials(identity,letters)) strcpy(letters,"?");
    t.loadFont(F("NotoSans-Regular15"));
    const String text(letters);
    label(t,text,30 - t.textWidth(text) / 2,19,white,inner);
    t.unloadFont();
}

// Names may be longer than the screen or use UTF-8. Never print a partial
// multibyte character. Amounts use a different policy: never clip a digit.
template<class T>
String shortName(T& t, const String& value, int width) {
    if (t.textWidth(value) <= width) return value;
    String text = value;
    const int dots = t.textWidth("...");
    while (text.length() && t.textWidth(text) + dots > width) {
        size_t pos = text.length() - 1;
        while (pos && (uint8_t(text.c_str()[pos]) & 0xC0) == 0x80) --pos;
        text.remove(pos);
    }
    text += "...";
    return text;
}

template<class T>
void amount(T& t, const String& value, int y) {
    t.loadFont(F("NotoSans-Condensed50"));
    if (t.textWidth(value) > 216) {
        t.unloadFont();
        t.loadFont(F("NotoSans-ExtraCondensed50"));
    }
    if (t.textWidth(value) > 216) {
        t.unloadFont();
        t.loadFont(F("NotoSans-Condensed30"));
    }
    if (t.textWidth(value) > 216) {
        t.unloadFont();
        t.loadFont(F("NotoSans-ExtraCondensed25"));
    }
    if (value.length() && t.textWidth(value) <= 216)
        label(t,value,11,y,white);
    else
        label(t,String("--"),11,y,muted);
    t.unloadFont();
}
} // namespace detail

template<class T>
void header(T& t, const String& symbol, const String& name, unsigned page, unsigned pages,
            const char* id = nullptr, bool (*loadLogo)(const char*, const char*) = nullptr) {
    using namespace detail;
    // A redraw starts a new header. Clear old WiFi/status glyphs before the
    // caller paints the current ones in the unused top-right corner.
    t.fillRect(0,0,240,52,background);
    t.drawFastHLine(12,51,216,grid);
    const Coin coin = coinFor(symbol,id);
    const char* identity = id && *id ? id : symbol.c_str();
    const uint16_t accent = coin == Coin::Other ? identityAccent(identity) : accentFor(coin);
    if (coin != Coin::Other) icon(t,coin,accent);
    else if (!loadLogo || !id || !loadLogo(id,symbol.c_str())) monogram(t,symbol.c_str(),identity,accent);
    const unsigned dots = pages < 10 ? pages : 10;
    const int pitch = dots > 6 ? 6 : 9;
    const int dotsX = 213 - int(dots)*pitch;
    t.loadFont(F("NotoSans-Regular20"));
    label(t,shortName(t,symbol,dotsX-59),56,10,white);
    t.unloadFont();
    t.loadFont(F("NotoSans-Regular15"));
    label(t,shortName(t,name,155),56,30,muted);
    t.unloadFont();
    if (pages && page < pages) {
        // All ten configurable slots can be represented at once.
        const unsigned offset = page < dots ? 0 : page - dots + 1;
        for (unsigned i = 0; i < dots; ++i)
            t.fillRoundRect(dotsX+int(i)*pitch,21,pitch-2,4,2,offset+i==page ? accent : grid);
    }
}

template<class T>
void price(T& t, const String& amount, const String& changeText, int direction,
           const String& changePeriod, const String& secondary) {
    using namespace detail;
    t.fillRect(0,52,240,85,background);
    // The comma in the 50 px font descends 44 px below the cursor.
    // Leave room above the percentage chip even with a second currency.
    detail::amount(t,amount,secondary.length() ? 52 : 56);
    t.loadFont(F("NotoSans-Regular15"));
    if (changeText.length()) {
        const int changeWidth = t.textWidth(changeText);
        const uint16_t trend = trendColor(direction);
        const uint16_t chip = tint(background,trend,15);
        const int chipY = secondary.length() ? 99 : 104;
        // A pathological number must not spill into the period label.
        const bool fits = changeWidth <= 165;
        const int chipWidth = 28 + (fits ? changeWidth : t.textWidth("--"));
        t.fillRoundRect(12,chipY,chipWidth,21,5,chip);
        const int cy = chipY + 10;
        if (direction > 0) t.fillTriangle(19,cy+3,23,cy-4,27,cy+3,trend);
        else if (direction < 0) t.fillTriangle(19,cy-3,27,cy-3,23,cy+4,trend);
        else t.drawFastHLine(19,cy,9,trend);
        label(t,fits ? changeText : String("--"),32,chipY+1,trend,chip);
        const int x = 12 + chipWidth + 7;
        label(t,shortName(t,changePeriod,228-x),x,chipY+1,muted);
    }
    if (secondary.length()) {
        const String text = t.textWidth(secondary) <= 216 ? secondary : String("--");
        label(t,text,12,120,muted);
    }
    t.unloadFont();
}

template<class T, class Number>
void chart(T& t, const Number* values, size_t count, const String& highLabel,
           const String& lowLabel, const String& startLabel, const String& endLabel,
           const String& noData, int direction) {
    using namespace detail;
    constexpr int left = 12, maxRight = 180, top = 142, bottom = 207, base = 212;
    t.fillRect(0,137,240,103,background);
    t.loadFont(F("NotoSans-Regular15"));
    bool valid = values && count >= 2;
    double lo = valid ? values[0] : 0, hi = lo;
    for (size_t i = 0; valid && i < count; ++i) {
        const double v = values[i];
        valid = std::isfinite(v);
        if (v < lo) lo = v;
        if (v > hi) hi = v;
    }
    if (!valid) {
        label(t,shortName(t,noData,216),left,166,muted);
        t.unloadFont();
        return;
    }
    const String highText = t.textWidth(highLabel) <= 130 ? highLabel : String("--");
    const String lowText = t.textWidth(lowLabel) <= 130 ? lowLabel : String("--");
    const int highWidth = t.textWidth(highText), lowWidth = t.textWidth(lowText);
    const int labelWidth = highWidth > lowWidth ? highWidth : lowWidth;
    // Leave room for complete axis values even at nonstandard precision.
    const int requested = 229 - labelWidth - 7;
    const int right = requested < maxRight ? requested : maxRight;
    const int width = right - left;
    int16_t contour[maxRight-left+1];
    const bool hugeRange = !std::isfinite(hi-lo);
    const double span = hugeRange ? hi*0.5-lo*0.5 : hi-lo;
    auto scaled = [&](size_t i) -> double {
        if (hi == lo) return (top+bottom)*0.5;
        const double n = hugeRange ? double(values[i])*0.5 - lo*0.5 : double(values[i])-lo;
        return bottom - (bottom-top)*(n/span);
    };
    for (int x = 0; x <= width; ++x) {
        const double index = (double(x)/width)*(count-1);
        const size_t a = static_cast<size_t>(index);
        const size_t b = a < count-1 ? a+1 : a;
        contour[x] = static_cast<int16_t>(std::lround(scaled(a)+(scaled(b)-scaled(a))*(index-a)));
    }
    const uint16_t trend = trendColor(direction);
    // Scan-convert a single 338-byte contour into horizontal runs. Writing
    // one SPI span per run keeps gradients inexpensive without a framebuffer.
    for (int y = top; y <= base; ++y) {
        const uint16_t shade = tint(background,trend,3+(base-y)*27/(base-top));
        int x = 0;
        while (x <= width) {
            while (x <= width && contour[x] > y) ++x;
            const int start = x;
            while (x <= width && contour[x] <= y) ++x;
            if (x > start) t.drawFastHLine(left+start,y,x-start,shade);
        }
    }
    for (int row = 0; row < 3; ++row) {
        const int y = row == 1 ? 175 : (row == 0 ? top : bottom);
        for (int x = left; x < right; x += 5) t.drawFastHLine(x,y,2,grid);
    }
    for (int x = 1; x <= width; ++x) {
        t.drawLine(left+x-1,contour[x-1],left+x,contour[x],trend);
        t.drawLine(left+x-1,contour[x-1]+1,left+x,contour[x]+1,trend);
    }
    t.fillCircle(right,contour[width],4,background);
    t.fillCircle(right,contour[width],2,trend);
    label(t,highText,229-t.textWidth(highText),137,muted);
    label(t,lowText,229-t.textWidth(lowText),198,muted);
    const String endText = shortName(t,endLabel,width/2);
    const int endX = right+2-t.textWidth(endText);
    label(t,shortName(t,startLabel,endX-left-5),left,218,muted);
    label(t,endText,endX,218,muted);
    t.unloadFont();
}
} // namespace whaleui
