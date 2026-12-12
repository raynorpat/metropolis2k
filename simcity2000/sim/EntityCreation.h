#pragma once
#include "sim/CityModel.h"
#include "sim/DirtyRegion.h"

namespace sc2k::sim {
class Random;
// Native frame runtime, not saved-city counts inferred from XTHG. The frame
// owner resets/rebuilds these counters; creation only applies native increments.
struct EntityCreationRuntime
{
    std::uint16_t airplanes=0,helicopters=0,ships=0,native004D1864=0;
    std::uint32_t helicopterTimer=0;
    std::int16_t shipX=0,shipY=0; //004CFF5C/60.
    std::uint16_t ferries=0,trains=0; //004D1860/68, signed comparison words.
};
struct EntityCreationEffects
{
    std::uint32_t activeInvalidations=0; // Whole active window, erase=false.
    bool shipSound=false; // Single41EA6F request0x205; return ignored.
};
//00442CAD: inspect kind byte0 in records1..39, return first free slot or0.
// This does not reserve/clear a record; slot0 is never selected.
std::uint16_t FindFreeEntitySlot(const std::array<std::uint8_t,kXthgSize>& records);

//0044389C: native eight-way heading, including zero-vector result3 and signed16
// displacement/absolute wrapping. No map bounds are imposed by this primitive.
std::uint8_t EntityHeading(std::int16_t x,std::int16_t y,
    std::int16_t destinationX,std::int16_t destinationY);

// Complete native creation callbacks. Aircraft require in-map source coordinates
// for their initial XTXT read. Ship destinations are unrestricted signed words.
// Reached XTHG/geometry owners are lazy; errors preserve city/runtime/random/
// dirty/effects together. Unwritten record bytes remain intact. No movement or
// counter recount is performed. Only aircraft call entity dirty geometry.
bool CreateAirplane(CityModel& city,EntityCreationRuntime& vehicles,Random& random,
    DirtyRedrawRuntime& dirty,std::int16_t x,std::int16_t y,std::int16_t orientation,
    const EntityDirtyEnvironment& environment,const EntityDirtyTables* tables,
    EntityCreationEffects& effects,std::string& error);
bool CreateHelicopter(CityModel& city,EntityCreationRuntime& vehicles,Random& random,
    DirtyRedrawRuntime& dirty,std::int16_t x,std::int16_t y,
    const EntityDirtyEnvironment& environment,const EntityDirtyTables* tables,
    EntityCreationEffects& effects,std::string& error);
bool CreateShip(CityModel& city,EntityCreationRuntime& vehicles,Random& random,
    std::int16_t destinationX,std::int16_t destinationY,
    EntityCreationEffects& effects,std::string& error);
}
