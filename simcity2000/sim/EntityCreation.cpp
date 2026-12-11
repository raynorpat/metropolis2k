#include "sim/EntityCreation.h"

namespace sc2k::sim {
namespace {
int Word(int value)
{
    const auto raw=static_cast<std::uint16_t>(value);
    return raw<32768?int(raw):int(raw)-65536;
}
}
std::uint16_t FindFreeEntitySlot(const std::array<std::uint8_t,kXthgSize>& records)
{
    for(std::uint16_t slot=1;slot<40;++slot)
        if(records[slot*12]==0)return slot;
    return 0;
}
std::uint8_t EntityHeading(std::int16_t x,std::int16_t y,
    std::int16_t destinationX,std::int16_t destinationY)
{
    const int dx=Word(int(destinationX)-x),dy=Word(int(destinationY)-y);
    const int ax=dx<0?Word(-dx):dx,ay=dy<0?Word(-dy):dy;
    if(ax<(ay+1)/2)return dy<0?0:4;
    if(dx<0){
        if(ay<(ax+1)/2)return 6;
        return dy<0?7:5;
    }
    if(ay<(ax+1)/2)return 2;
    return dy<0?1:3;
}
}
