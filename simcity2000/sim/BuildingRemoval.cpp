#include "sim/BuildingRemoval.h"
#include "sim/BuildingEdits.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/MapLayers.h"
#include "sim/Random.h"
#include <memory>
#include <utility>
namespace sc2k::sim {
namespace {
bool ClearMetadata(CityModel& city,SimulationState& state,unsigned text,std::string& error)
{
    // Native0043F7A7.51..60 are reserved, not ordinary XMIC/label records.
    if(text>=201&&text<241){
        if(!city.xthg){error="Footprint removal requires reached XTHG metadata";return false;}
        (*city.xthg)[(text-201)*12+10]=0;
    }else if(text>=61&&text<201){
        if(!city.xmic){error="Footprint removal requires reached XMIC metadata";return false;}
        (*city.xmic)[(text-51)*8]=0;state.labels[text][0]=0;
    }else if(text>0&&text<51)state.labels[text][0]=0;
    return true;
}
bool MarkedTransport(unsigned building)
{
    return (building>=0x1d&&building<0x2c)||(building>=0x3f&&building<0x47)||
        building==0x4b||building==0x4c||(building>=0x5d&&building<0x61);
}
}
bool RemoveFootprintTiles(CityModel& city,SimulationState& state,Random& random,
    FootprintRemovalInput input,FootprintRemovalEffects& effects,std::string& error)
{
    if(input.size>4){error="Footprint removal size is outside the verified0..4 interval";return false;}
    auto candidate=std::make_unique<CityModel>(city);auto nextState=std::make_unique<SimulationState>(state);
    Random next(random.State());FootprintRemovalEffects output;
    for(int dx=0;dx<input.size;++dx)for(int dy=0;dy<input.size;++dy){
        const int x=input.x+dx,y=input.y-dy;const auto tile=TileIndex(x,y);if(!tile)continue;
        std::int16_t replacement=0;
        if(candidate->xter[*tile]==0){replacement=static_cast<std::int16_t>((next.Crt()&3)+1);++output.crtDraws;}
        if(!ReplaceBuildingTile(*candidate,*nextState,static_cast<std::int16_t>(x),static_cast<std::int16_t>(y),replacement,error))return false;
        ++output.tiles;candidate->xbit[*tile]&=0x3d;candidate->xzon[*tile]&=0x0f;
        if(!candidate->xtxt){error="Footprint removal requires reached XTXT";return false;}
        const auto text=(*candidate->xtxt)[*tile];
        if(text!=0&&(text<241||text==250)){
            if(text<201||text==250)(*candidate->xtxt)[*tile]=0;
            if(!ClearMetadata(*candidate,*nextState,text,error))return false;
            if(text==250){
                if(MarkedTransport(input.originalBuilding)){
                    if(!nextState->utilities){error="Footprint removal requires the marked transport counter";return false;}
                    auto& count=nextState->utilities->markedTransportTiles;count=static_cast<std::uint16_t>(count-1u);
                }else nextState->native004B2FF0=static_cast<std::uint16_t>(nextState->native004B2FF0-1u);
            }
        }
    }
    city.xbld=std::move(candidate->xbld);city.xbit=std::move(candidate->xbit);city.xzon=std::move(candidate->xzon);
    city.xtxt=std::move(candidate->xtxt);city.xmic=std::move(candidate->xmic);city.xthg=std::move(candidate->xthg);
    state.buildingTileCounts=nextState->buildingTileCounts;state.census.sectorCounts=nextState->census.sectorCounts;
    state.labels=std::move(nextState->labels);state.native004B2FF0=nextState->native004B2FF0;state.utilities=nextState->utilities;
    random=next;effects=output;error.clear();return true;
}
}
