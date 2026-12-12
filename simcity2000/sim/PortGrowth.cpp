#include "sim/PortGrowth.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "sim/DirtyRedraw.h"
#include "sim/MapLayers.h"
#include <memory>
namespace sc2k::sim {
std::optional<PortGrowthSelection> SelectPortGrowth(const SimulationState& state,std::uint16_t zone)
{
    const auto count=[&](unsigned i){return int(state.buildingTileCounts[i]);};
    if(zone==8){
        const int target=(count(0xdd)+count(0xde))/5;std::int16_t building;
        if(target<=count(0xee)/4)building=0xdd;
        else if(count(0xe1)*2<target)building=0xe1;
        else if(count(0xea)*2<target)building=0xea;
        else if(count(0xe6)<target)building=0xe6;
        else if(count(0xe4)/2<target)building=0xe4;
        else if(count(0xe5)/2<target)building=0xe5;
        else if(count(0xf6)/4<target)building=0xf6;
        else building=0xee;
        return PortGrowthSelection{building,std::nullopt};
    }
    if(zone==9){const int target=count(0xe0);const std::int16_t building=target<=count(0xf2)/4?0xe0:count(0xf0)/4<target?0xf0:count(0xe3)/3<target?0xe3:0xf2;
        return PortGrowthSelection{building,0xe3};}
    return std::nullopt;
}
bool UpdatePortGrowthTile(CityModel& city,SimulationState& state,
    EntityCreationRuntime& vehicles,Random& random,DirtyRedrawRuntime& runtime,
    std::int16_t x,std::int16_t y,const TileDirtyEnvironment& environment,
    const SpecialZoneResources& resources,EntityCreationEffects& effects,std::string& error)
{
    error.clear();const auto index=TileIndex(x,y);if(!index){error="Port growth requires owned tile coordinates";return false;}
    const unsigned zone=city.xzon[*index]&15;const auto old=city.xbld[*index];
    if(zone!=8&&zone!=9){effects={};return true;}
    Random next(random.State());const auto noEffect=[&](){random=next;effects={};return true;};
    enum class Operation{Placement,Ship,Plane,Helicopter};auto operation=Operation::Placement;std::int16_t orientation=0;
    if((next.Crt()&3)!=0){
        if(zone==9){if(old!=0xe0||(next.Crt()&3)!=0)return noEffect();operation=Operation::Ship;}
        else{
            if(old!=0xdd||next.Crt()%30!=0||(city.xbit[*index]&0x40)==0)return noEffect();
            operation=next.Crt()%10<4?Operation::Helicopter:Operation::Plane;
            orientation=bool(state.controls.rotation&1)!=bool(city.xbit[*index]&0x02)?2:0;
        }
    }
    auto nextCity=std::make_unique<CityModel>(city);auto nextState=std::make_unique<SimulationState>(state);
    auto nextVehicles=vehicles;auto nextRuntime=runtime;EntityCreationEffects output;
    if(operation==Operation::Placement){const auto selection=SelectPortGrowth(*nextState,static_cast<std::uint16_t>(zone));
        const auto place=[&](std::int16_t building,bool& accepted){TileDirtyEffects step;
            if(!PlaceSpecialZoneBuilding(*nextCity,*nextState,nextRuntime,{x,y,building,static_cast<std::uint16_t>(zone)},environment,resources,accepted,step,error))return false;
            output.activeInvalidations+=step.activeInvalidations;return true;};
        bool accepted;if(!place(selection->primary,accepted))return false;
        if(!accepted&&selection->fallback&&!place(*selection->fallback,accepted))return false;
    }else if(operation==Operation::Ship){if(!CreateShip(*nextCity,nextVehicles,next,x,y,output,error))return false;}
    else if(operation==Operation::Helicopter){if(!CreateHelicopter(*nextCity,nextVehicles,next,nextRuntime,x,y,environment.view,resources.entities,output,error))return false;}
    else if(!CreateAirplane(*nextCity,nextVehicles,next,nextRuntime,x,y,orientation,environment.view,resources.entities,output,error))return false;
    city=std::move(*nextCity);state=std::move(*nextState);vehicles=nextVehicles;random=next;runtime=nextRuntime;effects=output;return true;
}
}
