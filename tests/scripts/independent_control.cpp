#include "../../firmware/src/driver.hpp"
#include <cassert>
#include <cstdio>
using namespace pharos;
struct Fixture {
    bool closed=false, bus=true;
    Codes live{4095,4095,4095,4095};
    void gate(bool on) { if (on) assert(live==Codes{}); closed=on; }
    bool writeAndRead(Codes c) {
        if (!bus) return false;
        assert(c==Codes{} || closed);
        live=c;
        return true;
    }
};
int main() {
    Control lamp;
    lamp.power(true);
    assert(!lamp.master);
    lamp.temperature(25);
    lamp.power(true);
    lamp.cfg.scene.mask=7;
    unsigned cases=0;
    for(int k=1800;k<=4000;k+=10) {
        lamp.cfg.scene.kelvin=k;
        Codes prev{};
        for(int level=0;level<=1000;++level) {
            for(auto &v:lamp.cfg.scene.level) v=level;
            Codes out=lamp.target();
            for(unsigned i=0;i<4;++i) {
                assert(out[i]>=prev[i] && out[i]<=4095);
                assert(out[i]==0 || out[i]>=128);
                if(!level) assert(out[i]==0);
            }
            if(k==1800) assert(out[1]==0);
            if(k==4000) assert(out[0]==0);
            prev=out;
            ++cases;
        }
    }
    Fixture hw;
    Driver<Fixture> driver(hw);
    uint32_t start=0xfffffff0u;
    assert(driver.update(lamp,true,start));
    assert(hw.closed && hw.live==Codes{});
    assert(driver.update(lamp,true,start+49));
    assert(hw.live==Codes{});
    assert(driver.update(lamp,true,start+50));
    assert(hw.live!=Codes{});
    hw.bus=false;
    assert(!driver.update(lamp,true,start+51));
    assert(!hw.closed && !lamp.master && lamp.fault==Bus);
    hw.bus=true;
    assert(driver.update(lamp,true,start+52));
    assert(hw.live==Codes{} && !hw.closed);
    lamp.acknowledge();
    lamp.power(true);
    assert(driver.update(lamp,true,100));
    lamp.temperature(60);
    assert(driver.update(lamp,true,110));
    assert(!hw.closed && hw.live==Codes{} && !lamp.master);
    std::printf("%u mapping states, verified-zero relay sequencing, rollover, bus loss and hot inhibit passed\n",cases);
}
