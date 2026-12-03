#pragma once
#include "control.hpp"

namespace pharos {
enum Operation { SetLevel, SetKelvin, SetEnable, MasterOff, SavePreset, RecallPreset,
                 SetSchedule, SetClock, ArmSchedules, SetNightCap, SetReverse };
struct Command { Operation op; unsigned long a,b,c; };
inline bool legal(const Command &q) {
    switch(q.op) {
    case SetLevel: return q.a<3 && q.b<=1000 && !q.c;
    case SetKelvin:return q.a>=1800 && q.a<=4000 && !q.b && !q.c;
    case SetEnable:return q.a<3 && q.b<=1 && !q.c;
    case MasterOff:return !q.a && !q.b && !q.c;
    case SavePreset: case RecallPreset:return q.a<3 && !q.b && !q.c;
    case SetSchedule:return q.a<2 && q.b<1440 && q.c<=3; // 0 off; 1..3 preset
    case SetClock:return q.a>=26297280 && q.a<=68374079 && !q.b && !q.c; // 2020–2099
    case ArmSchedules:return q.a<=1 && !q.b && !q.c;
    case SetNightCap:return q.a<=200 && !q.b && !q.c;
    case SetReverse:return q.a<=3 && !q.b && !q.c;
    }
    return false;
}
inline bool apply(Control &ctl,const Command &q,uint32_t ms) {
    if (!legal(q)) return false;
    auto &cfg=ctl.cfg;
    if (q.op!=ArmSchedules) ctl.schedulesArmed=false;
    switch(q.op) {
    case SetLevel: cfg.scene.level[q.a]=q.b; break;
    case SetKelvin:cfg.scene.kelvin=q.a;break;
    case SetEnable:cfg.scene.mask=(cfg.scene.mask&~(1u<<q.a))|(q.b<<q.a);break;
    case MasterOff:ctl.power(false);break;
    case SavePreset:cfg.presets[q.a]=cfg.scene;break;
    case RecallPreset:cfg.scene=cfg.presets[q.a];break;
    case SetSchedule:cfg.schedules[q.a]={uint16_t(q.b),uint16_t(q.c?q.c-1:0),uint16_t(q.c!=0)};break;
    case SetClock:ctl.setClock(q.a,ms);break;
    case ArmSchedules:ctl.schedulesArmed=q.a && ctl.master && ctl.clockSet && ctl.fault==Healthy;break;
    case SetNightCap:cfg.nightCap=q.a;break;
    case SetReverse:cfg.reverse=q.a;break;
    }
    return true;
}
}
