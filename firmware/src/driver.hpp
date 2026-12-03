#pragma once
#include "control.hpp"

namespace pharos {
// All methods execute on one control task. A broken bus opens the hardware
// gate before another write. Rearm requires a physical acknowledgement.
template<class Hardware> class Driver {
    Hardware &hw;
    Codes written{};
    bool enabled=false,proved=false;
public:
    explicit Driver(Hardware &hardware):hw(hardware){}
    bool reset() {
        hw.gate(false);enabled=false;written={};proved=hw.writeAndRead(written);
        return proved;
    }
    bool update(Control &ctl,bool audit) {
        if (!ctl.master || ctl.fault!=Healthy) {
            if ((enabled || !proved || audit) && !reset()) {ctl.trip(Bus);return false;}
            return true;
        }
        Codes next=ramp(written,ctl.target());
        if (next!=written || audit || !proved) {
            if (!hw.writeAndRead(next)) {
                hw.gate(false);enabled=false;proved=false;ctl.trip(Bus);return false;
            }
            proved=true;written=next;
        }
        const bool light=written!=Codes{};
        if (enabled!=light) {hw.gate(light);enabled=light;}
        return true;
    }
    const Codes &codes() const {return written;}
};
}
