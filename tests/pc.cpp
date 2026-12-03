// Desktop-only shims. The Python runner inserts unmodified production code at each marker.
using uint32_t = unsigned int;
namespace std { template<typename T> struct numeric_limits { static T max(){return ~T(0);} }; }
#define F(v) v
#define LOG_FUNC
#define LOG_PRINTF(...)
#define LOG_I_PRINTF(...)
#define LOG_I_PRINTLN(...)
struct String {
    char text[192] = {};
    String(const char* s=""){unsigned i=0; while(s[i] && i+1<sizeof text) {text[i]=s[i]; ++i;} }
    bool operator==(const char* q)const {unsigned i=0; while(text[i]&&text[i]==q[i])++i;return text[i]==q[i];}
    String operator+(const char* s)const {String sum=*this; unsigned i=0,j=0;while(sum.text[i])++i;
        while(s[j] && i+1<sizeof text)sum.text[i++]=s[j++];sum.text[i]=0;return sum;}
    const char* c_str()const{return text;}
    bool isEmpty()const{return !*text;}
};
const char *old="http://cointhing.barn53.com/proxy", *tls="https://cointhing.barn53.com/proxy";
const char *publicAPI="https://api.coingecko.com",*proAPI="https://pro-api.coingecko.com";
const char* testServer="";
struct File {String readString(){return testServer;} void close(){}};
struct FakeFS {bool exists(const char*){return *testServer;} File open(const char*,const char*){return {};} } SPIFFS;
#define FAKE_GECKO_SERVER_FILE "fake-test-server"
struct Settings {
    enum class Swap {INTERVAL_1,INTERVAL_2,INTERVAL_3,INTERVAL_4};
    enum class ChartPeriod {PERIOD_NONE,PERIOD_24_H};
    static String s_proxy_server;
    static String getGeckoServer(bool,bool);
    static bool hasProxyServer();
    static void setProxyServer(const String&);
    static String& getProxyServer();
    unsigned lastChange(){return 1;} unsigned numberCoins(){return 4;}
    Swap swapInterval(){return Swap::INTERVAL_1;} ChartPeriod chartPeriod(){return ChartPeriod::PERIOD_24_H;}
} xSettings;
String Settings::s_proxy_server;
// @settings
struct Fetcher {bool ok;unsigned n;
    template<class D> bool read(const char* url,D&,D&) {++n;return ok && String(url)=="fixture/proxy.json";}
} xHttpJson;
struct Doc {struct Field {const char* v; const char* operator|(const char* d){return v?v:d;}};
    const char* value; Field operator[](const char* key){return {String(key)=="proxy"?value:nullptr};}};
void ingestBoot(bool responseOk,const char* value){
    xHttpJson.ok=responseOk; xHttpJson.n=0; String url("fixture"); Doc doc{value},filter{};
    // @boot
}
struct FixtureServer {String echo; const char* value;
    bool hasArg(const char* s){return String(s)=="proxy" && value;}
    const char* arg(const char*){return value;}
    void send(int code,const char* type,const char* what){if(code==200 && String(type)=="text/plain")echo=what;}
} server;
void delay(int){}
void ingestWeb(const char* input){
    server.echo=""; server.value=input;
    // @web
}
uint32_t clockNow=1;
uint32_t millis_test(){return clockNow;}
// @interval
struct Gecko {
    bool m_had_problems_with_proxy=false,m_on_proxy=false,m_on_pro_api=false;
    unsigned m_http_403_count=0,m_http_429_count=0;
    bool failFetch=false,slow=false; unsigned fetches=0,lastFetched=99;
    bool increaseIntervalDueToHTTP429() {return slow;}
    bool prefetch(uint32_t coin,Settings::ChartPeriod) {++fetches;lastFetched=coin;return !failFetch;}
    String getGeckoServer();
} xGecko;
// @choose
enum class Screen {OTHER,COIN};
struct Display {
    bool m_previous_prefetch_failed=false; Screen m_last_screen=Screen::OTHER;
    uint32_t m_last_seen_settings=0,m_current_coin_index=0,m_last_coin_swap=0,m_last_chart_update=0;
    Settings::ChartPeriod m_last_chart_period=Settings::ChartPeriod::PERIOD_NONE;
    unsigned titles=0,charts=0,prices=0,lastTitle=99; bool chartError=false;
    void renderTitle(){++titles;lastTitle=m_current_coin_index;}
    void heartbeat(){} void wifiConnect(){} void renderCoin(){++prices;}
    bool renderChart(Settings::ChartPeriod){++charts;m_last_chart_update=millis_test();return true;}
    void chartFailed(){chartError=true;} void nextCoinID(); void showMultipleCoins();
};
// @next
// @rotate

// Each check is called in a freshly instantiated module; independent result bits compare true host behaviour.
extern "C" int check(unsigned n){
    if(n==0){ingestBoot(true,old);return xHttpJson.n==1 && Settings::getProxyServer()==tls;}
    if(n==1){ingestWeb(old);return server.echo==old && Settings::getProxyServer()==tls;}
    if(n==2){ingestBoot(true,tls);return Settings::getProxyServer()==tls;}
    if(n==3){ingestWeb(tls);return server.echo==tls && Settings::getProxyServer()==tls;}
    if(n==4){ingestWeb("http://different.invalid/path");return Settings::getProxyServer()=="http://different.invalid/path";}
    if(n==5){ingestBoot(true,tls);ingestBoot(false,old);return Settings::getProxyServer()==tls;}
    if(n==6){ingestBoot(true,nullptr);return !Settings::hasProxyServer() && xGecko.getGeckoServer()==publicAPI;}
    if(n==7){ingestBoot(true,old);return xGecko.getGeckoServer()==publicAPI;}
    if(n==8){ingestBoot(true,old);xGecko.m_http_403_count=1;return xGecko.getGeckoServer()==tls;}
    if(n==9){ingestBoot(true,old);xGecko.m_http_429_count=1;return xGecko.getGeckoServer()==tls;}
    if(n==10){ingestWeb(old);xGecko.m_http_429_count=1;xGecko.m_on_pro_api=true;return xGecko.getGeckoServer()==proAPI;}
    if(n==11){ingestWeb(old);xGecko.m_http_403_count=1;xGecko.m_had_problems_with_proxy=true;return xGecko.getGeckoServer()==publicAPI;}
    if(n==12){ingestWeb(old);xGecko.m_on_pro_api=true;testServer="fixture";return xGecko.getGeckoServer()=="fixture";}
    if(n==13){Display d;
        for(unsigned i=0;i<5;++i){
            clockNow=1+i*10000; d.showMultipleCoins();
            if(d.titles!=i+1 || d.lastTitle!=i%4 || d.charts!=i+1 || d.prices!=i+1)return 0;
        }return !d.chartError;}
    if(n==14){Display d; d.showMultipleCoins();clockNow=10000;d.showMultipleCoins();return d.titles==1 && d.charts==1 && d.prices==2 && xGecko.fetches==1;}
    if(n==15){Display d; d.showMultipleCoins();clockNow=10001;xGecko.failFetch=true;d.showMultipleCoins();
        if(d.titles!=1||d.charts!=1||d.prices!=1||d.lastTitle!=0||xGecko.lastFetched!=1)return 0;
        ++clockNow;xGecko.failFetch=false;d.showMultipleCoins();return d.titles==2 && d.charts==2 && d.prices==2 && d.lastTitle==1 && xGecko.fetches==3;}
    if(n==16){Display d;xGecko.slow=true;d.showMultipleCoins();clockNow=10001;d.showMultipleCoins();
        if(d.lastTitle!=0||xGecko.fetches!=1)return 0;clockNow=15001;d.showMultipleCoins();return d.lastTitle==1&&xGecko.fetches==2;}
    if(n==17){const char* values[]={"http://cointhing.barn53.com/proxy/","HTTP://COINTHING.BARN53.COM/proxy",
        "http://cointhing.barn53.com:80/proxy","http://cointhing.barn53.com/proxy?test=1","http://cointhing.barn53.com/proxy2","http://cointhing.barn53.com.example/proxy",""};
        for(const char* v:values){ingestWeb(v);if(!(server.echo==v) || !(Settings::getProxyServer()==v))return 0;}return 1;}
    return -1;
}
