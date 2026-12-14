#include "sim/RemovalRedraw.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <memory>
#include <utility>
namespace sc2k::sim {
namespace {
std::int16_t Word(int value)
{
    const auto raw=static_cast<std::uint16_t>(value);
    return static_cast<std::int16_t>(raw<32768?int(raw):int(raw)-65536);
}
}
bool UpdateRemovalRedraw(CityModel& city,SimulationState& state,Random& random,
    DirtyRedrawRuntime& runtime,RemovalRedrawInput input,
    const TileDirtyEnvironment& tileEnvironment,const DirtyRedrawEnvironment& redrawEnvironment,
    const TileDirtyTables& tiles,const EntityDirtyTables& entities,
    const NeighbourNameRecords& names,const EntitySpriteTables& sprites,
    const std::vector<MarkerSpriteMetrics>& metrics,RemovalRedrawEffects& effects,std::string& error)
{
    if(input.size>4){error="Removal redraw requires footprint size0..4";return false;}
    auto nextRuntime=runtime;RemovalRedrawEffects output;
    const auto dirty=[&](int x,int y){
        TileDirtyEffects result;
        if(!UpdateTileDirtyRegion(city,Word(x),Word(y),nextRuntime,tileEnvironment,tiles,entities,metrics,result,error))return false;
        output.activeInvalidations+=result.activeInvalidations;return true;
    };
    const int x=input.x,y=input.y,size=input.size;
    for(int i=x;i<x+size;++i)
        for(int offset=1;offset<=4;++offset)
            if(!dirty(i-offset,y-offset))return false;
    for(int j=y;j<y+size;++j)
        for(int offset=1;offset<=4;++offset)
            if(!dirty(x-offset,j-offset))return false;
    for(int i=x;i<x+size;++i)
        for(int j=y;j<y+size;++j)
            if(!dirty(i,j))return false;
    auto candidate=std::make_unique<CityModel>(city);
    auto nextState=std::make_unique<SimulationState>(state);Random next(random.State());
    if(!UpdateDirtyRedraw(*candidate,*nextState,next,nextRuntime,redrawEnvironment,names,sprites,metrics,output.redraw,error))return false;
    // Only the redraw-owned model fields can change. Preserve live clock and
    // other session owners instead of replacing the whole simulation state.
    city.xtxt=std::move(candidate->xtxt);state.labels=std::move(nextState->labels);
    random=next;runtime=nextRuntime;effects=std::move(output);error.clear();return true;
}
}
