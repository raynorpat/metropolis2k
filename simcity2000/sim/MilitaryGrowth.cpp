#include "sim/MilitaryGrowth.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "sim/DirtyRedraw.h"
#include "sim/MapLayers.h"
#include <memory>
namespace sc2k::sim {
std::optional<MilitaryGrowthSelection> SelectMilitaryGrowth(const SimulationState& state)
{
    const auto count=[&](unsigned i){const auto v=state.census.sectorCounts[i];return v<32768?int(v):int(v)-65536;};
    const auto mode=state.availability.specialAreaState;
    if(mode==2)return MilitaryGrowthSelection{static_cast<std::int16_t>(count(13)/12<count(3)/4?0xe8:0xef),0xe8};
    if(mode==3){
        const int target=(count(1)+count(2))/5;std::int16_t building;
        if(target<=count(3)/4)building=0xdd;
        else if(count(11)*2<target)building=0xe2;
        else if(count(5)*2<target)building=0xea;
        else if(count(12)<target)building=0xe7;
        else if(count(7)/2<target)building=0xe4;
        else if(count(8)/2<target)building=0xe5;
        else if(count(14)/4<target)building=0xf6;
        else building=0xef;
        return MilitaryGrowthSelection{building,std::nullopt};
    }
    if(mode==4){const int target=count(10);const std::int16_t building=target<=count(4)/4?0xe0:count(9)/4<target?0xf1:count(6)/3<target?0xe3:0xf2;
        return MilitaryGrowthSelection{building,0xe3};}
    return std::nullopt;
}
bool UpdateMilitaryGrowthTile(CityModel& city,SimulationState& state,Random& random,
    DirtyRedrawRuntime& runtime,std::int16_t x,std::int16_t y,
    const TileDirtyEnvironment& environment,const SpecialZoneResources& resources,
    TileDirtyEffects& effects,std::string& error)
{
    error.clear();const auto index=TileIndex(x,y);if(!index){error="Military growth requires owned tile coordinates";return false;}
    const auto mode=state.availability.specialAreaState;
    if((city.xzon[*index]&15)!=7||(mode!=2&&mode!=3&&mode!=4&&mode!=5)||(mode==5&&city.xbld[*index]==0xf9)){effects={};return true;}
    Random next(random.State());std::optional<MilitaryGrowthSelection> selection;
    if(mode==5)selection=MilitaryGrowthSelection{0xf9,std::nullopt};
    else{if((next.Crt()&3)!=0){random=next;effects={};return true;}selection=SelectMilitaryGrowth(state);}
    auto nextCity=std::make_unique<CityModel>(city);auto nextState=std::make_unique<SimulationState>(state);auto nextRuntime=runtime;TileDirtyEffects output;
    const auto place=[&](std::int16_t building,bool& accepted){TileDirtyEffects step;
        if(!PlaceSpecialZoneBuilding(*nextCity,*nextState,nextRuntime,{x,y,building,7},environment,resources,accepted,step,error))return false;
        output.activeInvalidations+=step.activeInvalidations;return true;};
    bool accepted;if(!place(selection->primary,accepted))return false;
    if(!accepted&&selection->fallback&&!place(*selection->fallback,accepted))return false;
    city=std::move(*nextCity);state=std::move(*nextState);random=next;runtime=nextRuntime;effects=output;return true;
}
}
