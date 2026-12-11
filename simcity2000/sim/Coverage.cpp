#include "sim/Coverage.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/BuildingCatalog.h"
#include "sim/Funding.h"
#include <algorithm>

namespace sc2k::sim {
namespace {
std::int16_t Narrow(int value)
{
    const auto bits=static_cast<std::uint16_t>(value);
    return static_cast<std::int16_t>(bits<32768 ? int(bits) : int(bits)-65536);
}
void Spread(std::array<std::uint8_t,1024>& map,int x,int y,std::int16_t strength)
{
    const auto add=[&](int dx,int dy,int value) {
        const int nx=x+dx,ny=y+dy;
        if(nx<0 || nx>=32 || ny<0 || ny>=32) return;
        auto& cell=map[nx*32+ny];
        cell=static_cast<std::uint8_t>(std::clamp(int(Narrow(cell+value)),0,255));
    };
    add(0,0,strength);
    auto value=Narrow(int(strength)*4/5);
    add(-1,0,value);add(1,0,value);add(0,-1,value);add(0,1,value);
    value=Narrow(int(value)*3/4);
    add(-1,-1,value);add(1,-1,value);add(-1,1,value);add(1,1,value);
    value=Narrow(int(value)*2/3);
    for(int dx:{-2,2}) for(int dy=-1;dy<=1;++dy) add(dx,dy,value);
    for(int dy:{-2,2}) for(int dx=-1;dx<=1;++dx) add(dx,dy,value);
    value=Narrow(value/2);
    for(int dx:{-3,3}) for(int dy=-1;dy<=1;++dy) add(dx,dy,value);
    for(int dy:{-3,3}) for(int dx=-1;dx<=1;++dx) add(dx,dy,value);
    add(-2,-2,value);add(-2,2,value);add(2,-2,value);add(2,2,value);
}
}
bool RebuildCoverage(CityModel& city,const SimulationState& state,std::string& error)
{
    if(!city.xplc || !city.xfir) {error="Coverage requires XPLC and XFIR";return false;}
    city.xplc->fill(0);city.xfir->fill(0);
    for(int x=1;x<127;++x) for(int y=1;y<127;++y) {
        const auto id=city.xbld[x*128+y];const auto cell=(x/4)*32+y/4;
        if(id>=0x70 && id<=0xc5) {
            if((state.settings.policies&0x800) && (*city.xplc)[cell]<254) (*city.xplc)[cell]+=2;
            if((state.settings.policies&0x10) && (*city.xfir)[cell]<254) (*city.xfir)[cell]+=2;
        } else if(const auto station=BuildingCatalog::CoverageSource(city,x,y)) {
            if(station->kind==CoverageStationKind::Police)
                Spread(*city.xplc,station->x,station->y,PoliceStrength(state,station->powered));
            else Spread(*city.xfir,station->x,station->y,FireStrength(state,station->powered));
        }
    }
    error.clear();return true;
}
}
