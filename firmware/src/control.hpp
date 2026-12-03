#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace pharos {
using Codes = std::array<uint16_t,4>;
enum Zone { Ambient, Beacon, Ember };
enum Fault { Healthy, Sensor, Hot, Bus, Storage, Thermostat };
struct Scene {
    uint16_t level[3] = {220,120,120};
    uint16_t kelvin = 2100, mask = 1;
    bool valid() const {
        return level[0]<=1000 && level[1]<=1000 && level[2]<=1000 &&
               kelvin>=1800 && kelvin<=4000 && mask<=7;
    }
};
struct Schedule { uint16_t minute=0, preset=0, enabled=0; };
struct Config {
    uint16_t version=1;
    Scene scene, presets[3];
    Schedule schedules[2];
    uint16_t nightCap=100, reverse=0;
    bool valid() const {
        if (version!=1 || !scene.valid() || nightCap>200 || reverse>3) return false;
        for (auto &s : presets) if (!s.valid()) return false;
        for (auto &s : schedules) if (s.minute>=1440 || s.preset>=3 || s.enabled>1) return false;
        return true;
    }
};
static_assert(sizeof(Config)==58,"Update persistence format/version on layout changes");
inline uint32_t crc(const Config &cfg) {
    uint32_t sum=~0u;
    const auto *p=reinterpret_cast<const uint8_t*>(&cfg);
    for (size_t i=0;i<sizeof(cfg);++i) {
        sum^=p[i];
        for (unsigned b=0;b<8;++b) sum=(sum>>1)^((sum&1)?0xedb88320u:0u);
    }
    return ~sum;
}
inline bool parseNumber(const char *str, unsigned long maximum, unsigned long &result) {
    if (!str || !*str) return false;
    unsigned long number=0;
    for (;*str;++str) {
        if (*str<'0' || *str>'9') return false;
        unsigned digit=unsigned(*str-'0');
        if (digit>maximum || number>(maximum-digit)/10) return false;
        number=10*number+digit;
    }
    result=number;
    return true;
}
inline int bound(int value,int lo,int hi) { return std::max(lo,std::min(hi,value)); }
class Encoder {
    int old,partial=0;
public:
    explicit Encoder(int initial=3):old(initial){}
    int sample(int pins) {
        static const int8_t gray[]={0,-1,1,0,1,0,0,-1,-1,0,0,1,0,1,-1,0};
        if ((old^pins)==3) partial=0;
        else partial+=gray[(old<<2)|pins];
        old=pins;
        if (std::abs(partial)<4) return 0;
        int step=partial/4; partial=0; return step;
    }
};
class Button {
    bool raw=false,stable=false,longSent=false;
    uint32_t change=0,press=0;
public:
    // Returns 1 on short release, 2 on long press, never both.
    int sample(bool down,uint32_t ms) {
        if (raw!=down) {raw=down;change=ms;}
        if (raw!=stable && ms-change>=25) {
            stable=raw;
            if (stable) {press=ms;longSent=false;}
            else if (!longSent) return 1;
        }
        if (stable && !longSent && ms-press>=850) {longSent=true; return 2;}
        return 0;
    }
};
inline uint16_t analogCode(float fraction,int floor) {
    if (fraction<=0) return 0;
    return uint16_t(bound(int(std::lround(fraction*4095)),floor,4095));
}
class Control {
    uint32_t anchor=0,anchorMinute=0,lastTime=0;
    bool seenTime=false;
    uint32_t lastFired[2]={0,0};
public:
    Config cfg;
    bool master=false,night=false,clockSet=false,schedulesArmed=false;
    Zone selected=Ambient;
    Fault fault=Healthy;
    float temp=NAN;
    unsigned faults=0;
    void trip(Fault reason) {
        if (fault==Healthy) {fault=reason;++faults;}
        master=false;schedulesArmed=false;
    }
    void temperature(float c) {
        temp=c;
        if (!std::isfinite(c) || c < -15 || c > 110) trip(Sensor);
        else if (c>=55) trip(Hot);
    }
    bool acknowledge() {
        if (!std::isfinite(temp)||temp< -15||temp>=40) return false;
        fault=Healthy;master=false;return true;
    }
    void power(bool on) {
        master=on && fault==Healthy && std::isfinite(temp) && temp<55;
        schedulesArmed=false;
    }
    void localTurn(bool roof,int steps) {
        if (!steps) return;
        schedulesArmed=false;
        if (cfg.reverse&(roof?1:2)) steps=-steps;
        if (roof || selected!=Ambient) {
            auto &level=cfg.scene.level[selected];level=bound(level+steps*20,0,1000);
        } else cfg.scene.kelvin=bound(cfg.scene.kelvin+steps*50,1800,4000);
    }
    void setClock(uint32_t minute,uint32_t ms) {
        clockSet=true;anchor=ms;anchorMinute=minute;
        schedulesArmed=false;lastTime=minute;seenTime=true;
    }
    uint32_t clock(uint32_t ms) {
        // Keep anchor within 60 s so millis() rollover remains harmless.
        uint32_t delta=(ms-anchor)/60000;
        anchor+=delta*60000;anchorMinute+=delta;
        return anchorMinute;
    }
    void schedule(uint32_t ms) {
        if (!clockSet) return;
        uint32_t m=clock(ms);
        if (seenTime && lastTime==m) return;
        bool adjacent=seenTime && m==lastTime+1;
        seenTime=true;lastTime=m;
        if (!adjacent || !master || !schedulesArmed || fault!=Healthy) return;
        for (int i=0;i<2;++i) {
            const auto &s=cfg.schedules[i];
            if (!s.enabled || m%1440!=s.minute || lastFired[i]>=m) continue;
            lastFired[i]=m;
            cfg.scene=cfg.presets[s.preset];
            if (s.minute<420 || s.minute>=1320)
                for (auto &level:cfg.scene.level) level=std::min(level,cfg.nightCap);
        }
    }
    Codes target() const {
        Codes result{};
        if (!master || fault!=Healthy || !std::isfinite(temp)) return result;
        float derate=std::min(1.f,std::max(0.f,(55-temp)/10));
        auto drive=[&](Zone z) {
            if (night ? z!=Ember : !(cfg.scene.mask&(1<<z))) return 0.f;
            float x=cfg.scene.level[z]*0.001f;
            if (night) x=std::min(x,cfg.nightCap*0.001f);
            return x*x*derate;
        };
        float cool=(1.f/1800-1.f/cfg.scene.kelvin)/(1.f/1800-1.f/4000);
        cool=std::max(0.f,std::min(1.f,cool));
        float ambient=drive(Ambient);
        // The floor applies to aggregate brightness. Drop sub-floor mixed
        // branches to avoid a spurious colour flash near pure endpoints.
        if (ambient>0) ambient=std::max(ambient,128.f/4095);
        auto mix=[](float fraction,float share){
            return fraction*4095<128 && share<0.5f?uint16_t(0):analogCode(fraction,128);
        };
        result[0]=mix(ambient*(1-cool),1-cool);
        result[1]=mix(ambient*cool*(587.f/933),cool);
        result[2]=analogCode(drive(Beacon),128); result[3]=analogCode(drive(Ember),32);
        return result;
    }
};
// Slew in DAC codes at 50 Hz. A zone moves directly between zero and
// its first supported steady code. Hardware master/fault off bypasses fade.
inline Codes ramp(Codes old,const Codes &target) {
    for (size_t i=0;i<4;++i) {
        int delta=int(target[i])-old[i];
        int value=old[i]+bound(delta,-120,120);
        int floor=i==3?32:128;
        old[i]=value && value<floor?(target[i]?floor:0):value;
    }
    return old;
}
} // namespace pharos
