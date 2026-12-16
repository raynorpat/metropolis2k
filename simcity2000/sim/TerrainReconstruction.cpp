#include "sim/TerrainReconstruction.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/MapLayers.h"
#include "sim/BuildingEdits.h"
#include "sim/UndergroundEdits.h"
#include <memory>
namespace sc2k::sim {
struct TerrainReconstructionAccess
{
    static TerrainReconstructionContinuation Capture(std::int16_t x,std::int16_t y,std::uint8_t building,std::uint32_t view)
    {return TerrainReconstructionContinuation(x,y,building,view);}
    static void Consume(TerrainReconstructionContinuation& value){value.pending_=false;}
};
namespace {
std::int16_t Word(int value)
{
    const auto raw=static_cast<std::uint16_t>(value);return static_cast<std::int16_t>(raw<32768?int(raw):int(raw)-65536);
}
bool Tail(CityModel& city,SimulationState& state,std::int16_t x,std::int16_t y,unsigned cached,
    const TerrainReconstructionEnvironment& environment,const TerrainReconstructionTables& tables,std::string& error)
{
    const auto index=static_cast<unsigned>(x*128+y);
    auto candidate=std::make_unique<CityModel>(city);auto metadata=std::make_unique<SimulationState>(state);
    if(environment.appMode!=0&&cached!=5)
        if(!ReplaceBuildingTile(*candidate,*metadata,x,y,0,error))return false;
    if(!candidate->xund){error="Terrain reconstruction requires retained XUND";return false;}
    if((*candidate->xund)[index]!=0)
        if(!ReplaceUndergroundTile(*candidate,*metadata,x,y,0,error))return false;
    const auto ground=candidate->altm[index]&31;unsigned mask=0;
    for(unsigned i=0;i<8;++i){
        const auto neighbour=TileIndex(Word(x+tables.dx[i]),Word(y+tables.dy[i]));
        if(neighbour&&ground<(candidate->altm[*neighbour]&31))mask|=tables.bits[i];
    }
    const auto raw=tables.shapes[mask];const int shape=raw<128?int(raw):int(raw)-256;
    if(shape!=0)candidate->xzon[index]&=0xf0;
    auto level=static_cast<unsigned>(candidate->altm[index]&31);
    if(shape==50){
        ++level;candidate->altm[index]=static_cast<std::uint16_t>((candidate->altm[index]&0xffe0u)|level);
    }
    if(static_cast<int>(level)<environment.waterLevel){
        candidate->xbit[index]|=4;
        candidate->altm[index]=static_cast<std::uint16_t>((static_cast<std::uint32_t>(static_cast<std::uint16_t>(environment.waterLevel))<<5)|(candidate->altm[index]&0xfc1fu));
        if(candidate->xbld[index]!=5)
            if(!ReplaceBuildingTile(*candidate,*metadata,x,y,0,error))return false;
        candidate->xter[index]=shape==50?16:static_cast<std::uint8_t>(shape+(environment.waterLevel-static_cast<int>(level)==1?32:16));
    }else{
        candidate->xbit[index]&=0xfb;candidate->xter[index]=shape==50?0:static_cast<std::uint8_t>(shape);
    }
    city.altm=std::move(candidate->altm);city.xbld=std::move(candidate->xbld);city.xzon=std::move(candidate->xzon);
    city.xter=std::move(candidate->xter);city.xbit=std::move(candidate->xbit);city.xund=std::move(candidate->xund);
    state.buildingTileCounts=metadata->buildingTileCounts;state.census.sectorCounts=metadata->census.sectorCounts;
    state.support.native004B301C=metadata->support.native004B301C;error.clear();return true;
}
}
TerrainReconstructionResult BeginTerrainReconstruction(CityModel& city,SimulationState& state,
    std::int16_t x,std::int16_t y,const TerrainReconstructionEnvironment& environment,
    const TerrainReconstructionTables& tables,std::string& error)
{
    const auto index=TileIndex(x,y);
    if(!index){error.clear();return {TerrainReconstructionStatus::Complete,{}};}
    const auto cached=city.xbld[*index];
    if(cached>12){
        TerrainReconstructionResult result;result.status=TerrainReconstructionStatus::NeedsRemoval;
        result.removal=TerrainReconstructionAccess::Capture(x,y,cached,environment.activeViewToken);error.clear();return result;
    }
    return {Tail(city,state,x,y,cached,environment,tables,error)?TerrainReconstructionStatus::Complete:TerrainReconstructionStatus::Failed,{}};
}
bool ContinueTerrainReconstruction(CityModel& city,SimulationState& state,
    TerrainReconstructionContinuation& continuation,const TerrainReconstructionEnvironment& environment,
    const TerrainReconstructionTables& tables,std::string& error)
{
    if(!continuation.Pending()){error="Terrain reconstruction continuation is not pending";return false;}
    if(!Tail(city,state,continuation.X(),continuation.Y(),continuation.OriginalBuilding(),environment,tables,error))return false;
    TerrainReconstructionAccess::Consume(continuation);return true;
}
}
