#include "sim/OrdinaryRemovalPrefix.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/MapLayers.h"
namespace sc2k::sim {
bool ApplyOrdinaryRemovalPrefix(const CityModel& city,SimulationState& state,
    OrdinaryRemovalPrefixInput input,OrdinaryRemovalPrefixEffects& effects,std::string& error)
{
    OrdinaryRemovalPrefixEffects output;
    const auto original=input.originalBuilding;
    int feature=-1;
    if(original==0xf3)feature=0;
    else if(original==0xd0)feature=1;
    else if(original==0xdb)feature=2;
    else if(original==0xff)feature=3;
    if(feature>=0)output.availability=SetAvailabilityFeature(state,static_cast<std::int16_t>(feature),1);
    if(original==0xd7){
        const auto tile=TileIndex(input.x,input.y);
        if(!tile||!city.xtxt){error="Ordinary removal D7 prefix requires owned XTXT at resolved origin";return false;}
        const unsigned text=(*city.xtxt)[*tile];
        if(text>=51&&text<201){
            if(!city.xmic){error="Ordinary removal D7 prefix requires reached XMIC record";return false;}
            const auto record=(text-51)*8;
            if((*city.xmic)[record]==0xd7){
                const auto shift=(*city.xmic)[record+4]&31;
                const auto delta=static_cast<std::uint16_t>(std::uint32_t{0xffff}<<shift);
                state.feedback.sectorMask=static_cast<std::uint16_t>(state.feedback.sectorMask+delta);
                output.sectorAdjusted=true;
            }
        }
    }
    effects=output;error.clear();return true;
}
}
