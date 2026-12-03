#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <functional>
#include <iostream>
#include <string>
#include <vector>
#include "portal_code.h"
#include "display_qr.h"

#define F(v) (v)
#define WIFI_OFF 0
#define WIFI_STA 1
#define WL_CONNECTED 3
#define TFT_WHITE 65535
#define TFT_BLACK 0
#define TFT_RED 0xF800
#define LOG_FUNC
#define LOG_I_PRINT(...) ((void)0)
#define LOG_I_PRINTF(...) ((void)0)
#define LOG_I_PRINTLN(...) ((void)0)
#define LOG_PRINTLN(...) ((void)0)
#define LOG_PRINT(...) ((void)0)
#define FOR_UPDATE_FILE "update"
#define VERSION_BEFORE_UPDATE_FILE "before"
#include "pre.h"
using String=std::string;
void delay(int) {}
struct Metrics {int resets=0, callbacks=0, starts=0, rng=0; bool saved=false, wasSaved=false, update=false, stalled=false, unable=false, station=true, stored=false; String apCode;};
Metrics state;
struct RST {};
struct Esp {
    void restart() {++state.resets; throw RST();}
    uint8_t* random(uint8_t* b, size_t n) {
        ++state.rng;
        for(size_t i=0;i<n;++i) b[i]=state.stalled?0xff:uint8_t(i*81+state.rng);
        return state.unable?nullptr:b;
    }
} ESP;
struct IP {String toString(){return "255.255.255.255";}};
struct Wifi {
    int modeValue=0;
    void disconnect() {} void forceSleepBegin(){} void forceSleepWake(){} void persistent(bool){}
    void mode(int m) {modeValue=state.station?m:0;} int getMode() {return modeValue;}
    int status(){return WL_CONNECTED;} void begin(const char*,const char*){} void hostname(const String&){}
    String hostname(){return "WT-16777215";} String macAddress(){return ""; } IP localIP(){return {};}
} WiFi;
struct File { void print(const char* v) {assert(std::string(v)==VERSION);} void close(){} String readString(){return VERSION;} };
struct Fs {
    bool exists(const char* p) {return state.update && std::string(p)==FOR_UPDATE_FILE;}
    void remove(const char* p) {assert(std::string(p)==FOR_UPDATE_FILE || std::string(p)==VERSION_BEFORE_UPDATE_FILE);}
    File open(const char* p,const char*){assert(std::string(p)==VERSION_BEFORE_UPDATE_FILE); return {}; }
} SPIFFS;
struct JsonStore {bool has(const char*){return state.wasSaved;} bool get(const char*,String& s){s="test";return state.wasSaved;} void remove(const char*){}};
JsonStore xSecrets; String xHostname="WT-16777215";
struct Settings {static void handlePowerupSequenceForResetEnd(){}};
struct LCD {
    std::array<unsigned char,240*240> pixels{};
    struct Line {int x,y; String font,value;};
    std::vector<Line> lines;
    String font;
    int x=0,y=0;
    void fillScreen(int color) {pixels.fill(color?255:0); lines.clear();}
    void setTextColor(int,int){}
    void loadFont(const String& f){font=f;} void unloadFont(){font.clear();}
    void setCursor(int xx,int yy){x=xx;y=yy;lines.push_back({x,y,font,""});}
    void print(const String& s){assert(!lines.empty());lines.back().value+=s;}
    void fillRect(int x1,int y1,int w,int h,int col) {
        assert(x1>=0 && y1>=0 && x1+w<=240 && y1+h<=240);
        for(int yy=y1;yy<y1+h;++yy) std::fill_n(pixels.begin()+yy*240+x1,w,col?255:0);
    }
    void save(const char* base) {
        std::ofstream pgm(String(base)+".pgm",std::ios::binary);
        pgm<<"P5\n240 240\n255\n";pgm.write((const char*)pixels.data(),pixels.size());
        std::ofstream txt(String(base)+".tsv");
        for (auto &l:lines) txt<<l.x<<'\t'<<l.y<<'\t'<<l.font<<'\t'<<l.value<<'\n';
    }
} xTft;
struct Display {
    enum class Screen {NONE,AP_QR,UPDATE_QR,SETTINGS_QR}; Screen m_last_screen=Screen::NONE;
    void showAPQR(const char*); void showUpdateQR(const char*); void showSettingsQR();
    void showPrepareUpdate(bool){} void showUpdated(){} void showNotUpdated(){}
} xDisplay;
#include "screen_methods.inc"
struct WiFiManager {
    std::function<void(WiFiManager*)> onAP;
    void setWiFiAutoReconnect(bool){} void setDebugOutput(bool value){assert(!value);}
    void setAPCallback(std::function<void(WiFiManager*)> cb){onAP=cb;}
    void setSaveConfigCallback(std::function<void()>){}
    bool getWiFiIsSaved(){return state.saved;}
    void setMenu(const char**,int){}
    bool startConfigPortal(const char* ssid,const char* pw) {
        ++state.starts;
        assert(ssid==xHostname);
        state.apCode=pw;
        assert(state.apCode.size()==12);
        ++state.callbacks;onAP(this);return true;
    }
    bool autoConnect(const char* ssid,const char* pw){return state.saved || startConfigPortal(ssid,pw);}
};
#include "wifi_utils.inc"
void shownCode(){
    int matches=0;
    for (auto &l:xTft.lines) if(l.value=="Code: "+state.apCode) ++matches;
    assert(matches==1);
}
int main(){
    assert(std::string(VERSION) == "v2.8.3-en");
    portal::Code out;
    std::strcpy(out,"old");
    assert(!portal::makeCode(out,[](uint8_t*,size_t){return false;}) && !*out);
    assert(!portal::makeCode(out,[](uint8_t* p,size_t n){std::memset(p,0,n);return true;}) && !*out);
    const String chars="23456789ABCDEFGHJKLMNPQRSTUVWXYZ";
    for(unsigned offset=0;offset<256;++offset) {
        assert(portal::makeCode(out,[offset](uint8_t* p,size_t n){for(size_t i=0;i<n;++i)p[i]=uint8_t(offset+i);return true;}));
        assert(std::strlen(out)==12);
        for(size_t i=0;i<12;++i) assert(out[i]==chars[(offset+i)&31]);
    }
    handleWifi();
    assert(state.callbacks==1 && state.starts==1 && state.rng==1);
    shownCode(); xTft.save("connect");
    const String first=state.apCode;
    handleWifi();
    assert(state.callbacks==2 && state.rng==2 && state.apCode!=first);
    shownCode();
    state.update=true;
    handleWifi();
    assert(state.starts==3 && state.rng==3);
    shownCode(); xTft.save("update");
    xDisplay.showSettingsQR(); xTft.save("settings");
    xDisplay.showUpdateQR("WWWWWWWWWWWW"); xTft.save("widest");
    std::string oversized(54,'X');
    assert(!drawTickerQR<3>(xTft,oversized.c_str(),54));
    assert(!drawTickerQR<2>(xTft,"",75));
    assert(!drawTickerQR<2>(xTft,"content",76));
    for(bool update: {true,false}){
        for(int fault: {0,1,2}) {
            state={};state.update=update;
            state.unable=fault==0;state.stalled=fault==1;state.station=fault!=2;
            try {handleWifi();assert(false);} catch (RST&) {}
            assert(state.resets==1 && state.starts==0 && state.callbacks==0);
        }
    }
    state={};state.wasSaved=true;handleWifi();
    assert(state.rng==0 && state.starts==0);
    state={};state.saved=true;handleWifi();assert(state.starts==0);
    std::cout<<"Portal code, setup, update, stored Wi-Fi, fail-closed paths passed.\n";
}
