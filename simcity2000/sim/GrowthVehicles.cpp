#include "sim/GrowthVehicles.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "sim/MapLayers.h"
namespace sc2k::sim {
std::optional<std::int16_t> GrowthVehicleQuota(const SimulationState& state,std::uint8_t building)
{
    if(building==0xed)return static_cast<std::int16_t>(state.buildingTileCounts[0xed]/4);
    if(building==0xf8)return static_cast<std::int16_t>(state.buildingTileCounts[0xf8]/9);
    return std::nullopt;
}
bool UpdateGrowthVehicleTile(CityModel& city,const SimulationState& state,
    EntityCreationRuntime& vehicles,Random& random,std::int16_t x,std::int16_t y,
    const EntityTransportTables* tables,std::string& error)
{
    error.clear();const auto index=TileIndex(x,y);if(!index){error="Growth vehicle admission requires owned coordinates";return false;}
    const auto building=city.xbld[*index];if((city.xzon[*index]&15)!=0||building<0x1d)return true;
    if(building!=0xed&&building!=0xf8){error="Growth vehicle admission does not own this maintenance ID";return false;}
    Random next(random.State());next.Feedback(128);
    if((city.xbit[*index]&0x40)!=0&&next.Feedback(4)==0){
        const auto quota=GrowthVehicleQuota(state,building);
        const auto raw=building==0xed?vehicles.trains:vehicles.ferries;const int current=raw<32768?int(raw):int(raw)-65536;
        if(current<*quota){
            // These children publish only on validation success, so staging the
            // parent's random owner also rolls back both admission draws.
            if(building==0xed){if(!CreateTrainNear(city,vehicles,next,x,y,tables,error))return false;}
            else if(!CreateFerriesNear(city,vehicles,next,x,y,tables,error))return false;
        }
    }
    random=next;return true;
}
}
