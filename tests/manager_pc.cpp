#include <cassert>
#include <cstdint>
#include <string>
using boolean=bool;

struct DynamicText {
    std::string value;
    bool allocationFails=false;
    void operator=(const char* text) {value = allocationFails || !text ? "" : text;}
    bool operator==(const char* text) const {return value==(text?text:"");}
    bool operator!=(const char* text) const {return !(*this==text);}
    std::size_t length() const {return value.size();}
};
struct FakeWifi {
    int disconnects=0;
    bool isConnected() const {return true;}
    void softAPdisconnect(bool radioOff) {assert(radioOff); ++disconnects;}
} WiFi;
unsigned millis(){return 100;}
struct WiFiManager {
    DynamicText _apName, _apPassword;
    bool configPortalActive=false,_disableSTA=false,_disableSTAConn=false;
    bool connect=false,abort=false,started=false,apReady=true,networkPortal=false;
    unsigned _configPortalStart=0;
    void _begin(){} void _end(){} void WiFi_Disconnect(){} void WiFi_enableSTA(bool){}
    bool validApPassword();
    const char* getDefaultAPName(){return "placeholder";}
    bool startAP(){started=true;return apReady;}
    void WiFiSetCountry(){}
    bool startConfigPortal(const char* apName,const char* apPassword);
};
#include "manager_paths.inc"

int main(){
    for (bool failName:{false,true}) {
        WiFiManager m;
        m._apName.allocationFails=failName;
        m._apPassword.allocationFails=!failName;
        assert(!m.startConfigPortal("WT-123","ABCDEFGHJKLM"));
        assert(!m.started && !m.configPortalActive && !m.networkPortal);
    }
    WiFiManager bad;
    assert(!bad.startConfigPortal("WT-123","short"));
    assert(!bad.started && !bad.networkPortal);
    WiFiManager offline;
    offline.apReady=false;
    assert(!offline.startConfigPortal("WT-123","ABCDEFGHJKLM"));
    assert(offline.started && !offline.configPortalActive && !offline.networkPortal);
    assert(WiFi.disconnects==1);
    WiFiManager good;
    assert(good.startConfigPortal("WT-123","ABCDEFGHJKLM"));
    assert(good.started && good.networkPortal && good._apPassword=="ABCDEFGHJKLM");
}
