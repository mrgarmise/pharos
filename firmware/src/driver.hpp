#pragma once
#include "control.hpp"

namespace pharos {
template<class Hardware> class Driver {
    enum class Phase { Open, Settling, Running };
    Hardware &hw;
    Phase phase = Phase::Open;
    Codes written{};
    uint32_t closedAt = 0;
    bool zeroVerified = false;

    bool fail(Control &ctl) {
        hw.gate(false);
        phase = Phase::Open;
        zeroVerified = false;
        ctl.trip(Bus);
        return false;
    }
public:
    explicit Driver(Hardware &hardware) : hw(hardware) {}
    bool reset() {
        hw.gate(false);
        phase = Phase::Open;
        written = {};
        zeroVerified = hw.writeAndRead(written);
        return zeroVerified;
    }
    bool update(Control &ctl, bool audit, uint32_t now) {
        const Codes target = ctl.target();
        if (target == Codes{}) {
            if ((phase != Phase::Open || !zeroVerified || audit) && !reset())
                return fail(ctl);
            return true;
        }
        if (phase == Phase::Open) {
            if (!reset()) return fail(ctl);
            hw.gate(true);
            phase = Phase::Settling;
            closedAt = now;
            return true;
        }
        if (phase == Phase::Settling) {
            if (now - closedAt < 50) return true;
            phase = Phase::Running;
        }
        const Codes next = ramp(written, target);
        if (next != written || audit) {
            if (!hw.writeAndRead(next)) return fail(ctl);
            written = next;
        }
        return true;
    }
    bool isOpen() const { return phase == Phase::Open; }
    const Codes &codes() const { return written; }
};
}
