#pragma once
#include "sim/CityModel.h"

namespace sc2k::sim {
//00442CAD: inspect kind byte0 in records1..39, return first free slot or0.
// This does not reserve/clear a record; slot0 is never selected.
std::uint16_t FindFreeEntitySlot(const std::array<std::uint8_t,kXthgSize>& records);

//0044389C: native eight-way heading, including zero-vector result3 and signed16
// displacement/absolute wrapping. No map bounds are imposed by this primitive.
std::uint8_t EntityHeading(std::int16_t x,std::int16_t y,
    std::int16_t destinationX,std::int16_t destinationY);
}
