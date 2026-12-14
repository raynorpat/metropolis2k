#pragma once
namespace sc2k::sdl {
struct DemoClock {
    enum Event { None, Warning, Disaster, End };
    unsigned remaining=9000;
    Event Beat()
    {
        if (!remaining) return None;
        --remaining;
        if (!remaining) return End;
        if (remaining==1500) return Warning;
        if (remaining<1500 && remaining%100==0) return Disaster;
        return None;
    }
};
}
