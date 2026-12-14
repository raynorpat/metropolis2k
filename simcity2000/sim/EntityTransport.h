#pragma once
#include "sim/EntityCreation.h"
#include "sim/OriginalTables.h"
namespace sc2k::sim {
//4476CA. Out-of-map/blocked markers are normal false results. Kind10 uses
// surface rails; all other raw words read XUND before the bridge alternative.
bool CanEntityUseTransport(const CityModel& city,std::int16_t x,std::int16_t y,
    std::int16_t kind,bool& usable,std::string& error);
//447AE8. One Game(2) draw, even on failure. Returns direction0..3 or-1.
// Errors preserve random and the caller's previous result.
bool FindEntityTransportDirection(const CityModel& city,Random& random,
    std::int16_t x,std::int16_t y,std::int16_t direction,std::int16_t kind,
    const EntityTransportTables* tables,std::int16_t& result,std::string& error);
// Complete4454AB/4453D9/445634/4455C4. All city/runtime/random changes publish
// together; native refusal commits reached draws, validation failure rolls back.
// No dirty/audio callback. Direct ferry allocates before tile access. Train
// deliberately retains the source's unchecked slot0 writes on pool exhaustion.
bool CreateFerry(CityModel& city,EntityCreationRuntime& vehicles,Random& random,
    std::int16_t x,std::int16_t y,std::string& error);
bool CreateFerriesNear(CityModel& city,EntityCreationRuntime& vehicles,Random& random,
    std::int16_t x,std::int16_t y,const EntityTransportTables* tables,std::string& error);
bool CreateTrain(CityModel& city,EntityCreationRuntime& vehicles,Random& random,
    std::int16_t x,std::int16_t y,const EntityTransportTables* tables,bool& created,std::string& error);
bool CreateTrainNear(CityModel& city,EntityCreationRuntime& vehicles,Random& random,
    std::int16_t x,std::int16_t y,const EntityTransportTables* tables,std::string& error);
}
