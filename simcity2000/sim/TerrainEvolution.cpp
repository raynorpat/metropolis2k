#include "sim/TerrainEvolution.h"
#include "sim/BuildingEdits.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <memory>
#include <utility>

namespace sc2k::sim {
bool UpdateTerrainTiles(CityModel& city,SimulationState& state,Random& random,std::string& error)
{
    auto nextCity=std::make_unique<CityModel>(city);auto nextState=std::make_unique<SimulationState>(state);Random next(random.State());
    const auto publish=[&](){city=std::move(*nextCity);state=std::move(*nextState);random=next;error.clear();return true;};
    int x=next.Crt()&127u,y=next.Crt()&127u;
    const auto index=[](int a,int b){return static_cast<std::size_t>(a)*128+static_cast<std::size_t>(b);};
    const auto source=index(x,y);const auto cached=nextCity->xbld[source];
    const auto write=[&](int id){return ReplaceBuildingTile(*nextCity,*nextState,static_cast<std::int16_t>(x),
        static_cast<std::int16_t>(y),static_cast<std::int16_t>(id),error);};
    if(cached==5&&(next.Crt()&15u)==0&&!write(0))return false;
    if((nextCity->xbit[source]&4u)!=0)return publish();
    if((cached<6||cached>13)&&(next.Crt()&15u)!=0)return publish();
    if(cached>=6&&cached<12&&!write(cached+1))return false;
    switch(next.Crt()&3u){
    case 0:if(x<127)++x;break;
    case 1:if(x>0)--x;break;
    case 2:if(y<127)++y;break;
    case 3:if(y>0)--y;break;
    }
    const auto target=index(x,y);const auto current=nextCity->xbld[target];
    if((nextCity->xbit[target]&4u)==0&&current<12&&current!=5)
        if(!write(current>=6?current+1:6))return false;
    return publish();
}
}
