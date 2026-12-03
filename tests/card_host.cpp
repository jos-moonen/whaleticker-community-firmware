#include "host_tft.h"
#include <cmath>
#include <limits>
#include <vector>
#include "coin_logo.h"
#include "price_screen.h"
#include <fstream>
#include <iterator>

#define LOG_FUNC
#define LOG_I_PRINTF(...)
#define LOG_PRINTF(...)
#define LOG_I_PRINTLN(...)
using std::min;
using __FlashStringHelper = char;
#include "format.inc"

struct File {
    std::vector<uint8_t> data;
    size_t pos=0;
    unsigned reads=0;
    bool opened=false;
    unsigned failAt=0;
    explicit operator bool() const { return opened; }
    size_t size() const { return data.size(); }
    bool seek(uint32_t offset) {
        if (offset > data.size()) return false;
        pos=offset;
        return true;
    }
    size_t read(uint8_t* out,size_t count) {
        if (++reads==failAt) return 0;
        size_t used=std::min(count,data.size()-pos);
        std::copy(data.begin()+pos,data.begin()+pos+used,out);
        pos+=used;
        return used;
    }
};
struct DeviceFS {
    const char* root=nullptr;
    unsigned opencount=0, failAt=0;
    bool missing=false;
    File open(const char* path,const char* mode) {
        if (strcmp(mode,"r") || !path || path[0]!='/' || strchr(path+1,'/')
                || strchr(path,'\\') || strstr(path,".."))
            std::abort();
        ++opencount;
        File f;
        if (missing) return f;
        std::ifstream in(std::string(root)+path,std::ios::binary);
        f.opened=bool(in); f.failAt=failAt;
        if (in) f.data.assign(std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>());
        return f;
    }
} SPIFFS;

struct Settings {
    enum class Mode { MULTIPLE_COINS, ONE_COIN, TWO_COINS };
    enum class ChartStyle { SIMPLE, OTHER };
    enum class SecondCurrencyShow { VALUE, MARKETCAP, VOLUME };
    enum class ChartPeriod { PERIOD_NONE, PERIOD_24_H, PERIOD_48_H, PERIOD_30_D, PERIOD_60_D };
    enum class Swap { INTERVAL_1, INTERVAL_2, INTERVAL_3, INTERVAL_4 };
    Mode modeValue = Mode::MULTIPLE_COINS;
    ChartStyle styleValue = ChartStyle::SIMPLE;
    SecondCurrencyShow second = SecondCurrencyShow::VALUE;
    CurrencySymbolPosition position = CurrencySymbolPosition::LEADING;
    String secondCurrency = "eur";
    ChartPeriod period = ChartPeriod::PERIOD_24_H;
    Mode mode() { return modeValue; }
    ChartStyle chartStyle() { return styleValue; }
    unsigned lastChange() { return 1; }
    unsigned numberCoins() { return 4; }
    Swap swapInterval() { return Swap::INTERVAL_1; }
    ChartPeriod chartPeriod() { return period; }
    SecondCurrencyShow secondCurrencyShow() { return second; }
    CompressNumberFormat smallDecimalNumberFormat() { return CompressNumberFormat::NORMAL; }
    NumberFormat numberFormat() { return NumberFormat::THOUSAND_DOT_DECIMAL_COMMA; }
    String currency() { return "eur"; }
    String currency2() { return secondCurrency; }
    String currencySymbol() { return "€"; }
    String currency2Symbol() { return "$"; }
    CurrencySymbolPosition currencySymbolPosition() { return position; }
    String symbol(unsigned i) {
        static const char* values[] = {"BTC","CHILLGUY","GALA","ARB"};
        return values[i];
    }
    String coin(unsigned i) {
        static const char* ids[]={"bitcoin","chill-guy","gala","arbitrum"};
        return ids[i];
    }
    String name(unsigned i) {
        static const char* names[] = {"Bitcoin","Just a chill guy","Gala","Arbitrum"};
        return names[i];
    }
} xSettings;
struct Gecko {
    double values[4] = {82450.20, .01842, .01284, .4216};
    double changes[4] = {2.84,-4.16,1.67,-.92};
    uint32_t fetched = 100;
    std::vector<double> hours[4], days[4];
    bool prefetchOk = true, priceOk = true, refetched = true, slow = false;
    uint32_t lastPriceFetch() { return fetched; }
    bool increaseIntervalDueToHTTP429() { return slow; }
    bool prefetch(unsigned coin, Settings::ChartPeriod) { return coin < 4 && prefetchOk; }
    bool price(unsigned i, double& value, double& second, double& change, double& cap, double& volume) {
        value=values[i]; second=12.34; change=changes[i]; cap=1234567.; volume=8982.;
        return priceOk;
    }
    const std::vector<double>& chart_48h(unsigned i, bool& fresh) { fresh=refetched; return hours[i]; }
    const std::vector<double>& chart_60d(unsigned i, bool& fresh) { fresh=refetched; return days[i]; }
} xGecko;
enum class Screen { OTHER, COIN };
struct Display {
    uint32_t m_current_coin_index=0, m_last_price_update=0, m_last_chart_update=0,
             m_last_seen_settings=0, m_last_coin_swap=0;
    bool m_shows_wifi_not_connected=false, m_last_on_screen_debug_update=false, m_previous_prefetch_failed=false;
    Settings::ChartPeriod m_last_chart_period=Settings::ChartPeriod::PERIOD_NONE;
    Screen m_last_screen=Screen::OTHER;
    void heartbeat() {}
    void wifiConnect() {}
    void renderTitle();
    void renderCoin();
    bool renderChart(Settings::ChartPeriod);
    void chartFailed();
    void nextCoinID();
    void showMultipleCoins();
};

uint32_t clockNow=100;
uint32_t millis_test() { return clockNow; }
HostTFT* panel;
#define xTft (*panel)
#include "methods.inc"

void frame(const char* label) { printf("frame %s\n", label); }
int main(int argc, char** argv) {
    if (argc != 2) return 2;
    SPIFFS.root=argv[1];
    HostTFT t(argv[1]);
    panel=&t;
    Display display;
#include "fixture.inc"
    return 0;
}
