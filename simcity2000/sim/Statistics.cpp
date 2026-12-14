#include "sim/Statistics.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/MapLayers.h"
#include "sim/OriginalTables.h"
#include "sim/Coverage.h"
#include "sim/TerrainSupport.h"
#include <algorithm>
#include <cstdlib>
#include <memory>
#include <utility>

namespace sc2k::sim {
namespace {
std::int16_t Narrow(int value)
{
    const auto bits=static_cast<std::uint16_t>(value);
    return static_cast<std::int16_t>(bits<32768 ? int(bits) : int(bits)-65536);
}
int Read(const StatisticsScratch& scratch,ScratchView view,int x,int y)
{
    return *scratch.Read(view,x,y);
}
void Pollution(CityModel& city,SimulationState& state,StatisticsScratch& scratch,const StatisticsTables& tables)
{
    for(int x=0;x<64;++x) for(int y=0;y<64;++y) {
        int value=(*city.xplt)[x*64+y]+(*city.xtrf)[x*64+y]/5;
        for(int dx=0;dx<2;++dx) for(int dy=0;dy<2;++dy) {
            const auto id=city.xbld[(2*x+dx)*128+2*y+dy];
            if(id>=0x70) value+=tables.buildingPollution[id-0x70];
            if(id==5) value+=200;
        }
        scratch.Write(ScratchView::Coarse64,x,y,Narrow(value));
    }
    const auto base=Narrow(int(state.feedback.waterCapacityPredicate)-state.feedback.pollutionIndustryModifier+
        4+((state.settings.policies&0x80000) ? 1 : 0));
    state.statistics.pollution=0;
    for(int x=0;x<64;++x) for(int y=0;y<64;++y) {
        int value=Read(scratch,ScratchView::Coarse64,x,y)*2;
        auto divisor=static_cast<std::int16_t>(std::max(1,int(base)));
        for(const auto point:{std::pair<int,int>{x-1,y},{x+1,y},{x,y-1},{x,y+1}}) {
            if(point.first<0 || point.first>=64 || point.second<0 || point.second>=64) continue;
            value+=Read(scratch,ScratchView::Coarse64,point.first,point.second);divisor=Narrow(divisor+1);
        }
        value=std::min(255,value/divisor);
        (*city.xplt)[x*64+y]=static_cast<std::uint8_t>(value);
        state.statistics.pollution+=static_cast<std::uint32_t>(value);
    }
}
int TerrainAverage(const StatisticsScratch& scratch,int x,int y,bool industrial)
{
    const auto horizontal=industrial ? ScratchView::Secondary32 : ScratchView::Primary32;
    int sum=Read(scratch,horizontal,x,y),count=1;
    if(x>0) {sum+=Read(scratch,ScratchView::Primary32,x-1,y);++count;}
    if(x<31) {sum+=Read(scratch,ScratchView::Primary32,x+1,y);++count;}
    if(y>0) {sum+=Read(scratch,horizontal,x,y-1);++count;}
    if(y<31) {sum+=Read(scratch,horizontal,x,y+1);++count;}
    return sum/count;
}
void LandValue(CityModel& city,SimulationState& state,const StatisticsScratch& scratch,const StatisticsTables& tables)
{
    state.statistics.landValue=0;
    for(int x=0;x<64;++x) for(int y=0;y<64;++y) {
        const auto cell=x*64+y;
        if(!(city.xbit[x*128+y]&8)) {(*city.xval)[cell]=0;continue;}
        auto zone=city.xzon[(2*x)*128+2*y]&15;
        if(zone==0) zone=city.xzon[(2*x+1)*128+2*y+1]&15;
        const bool industrial=zone==5 || zone==6;
        auto value=TerrainAverage(scratch,x/2,y/2,industrial);
        const int location=64-std::abs(state.viewport.centreX/2-x)-std::abs(state.viewport.centreY/2-y);
        const auto population=(*city.xpop)[(x/2)*32+y/2];
        const auto pollution=(*city.xplt)[cell],crime=(*city.xcrm)[cell];
        if(zone==3 || zone==4) value+=std::max(0,location)-pollution/4-crime/3+population/3;
        else if(industrial) value+=(zone==6 ? 21 : 0)+std::max(0,location/4)-pollution/16-crime/4;
        else value+=(population<64 ? 21 : 0)+std::max(0,location/2)-pollution/5-crime/3;
        const auto id=city.xbld[(2*x)*128+2*y];
        if(id>=0x70 && tables.landValueStates[id-0x70]==2) value-=value/2;
        value=std::clamp(value,0,255);(*city.xval)[cell]=static_cast<std::uint8_t>(value);
        state.statistics.landValue+=static_cast<std::uint32_t>(value);
    }
}
void Density(CityModel& city,StatisticsScratch& scratch,const StatisticsTables& tables)
{
    for(int x=0;x<32;++x) for(int y=0;y<32;++y) scratch.Write(ScratchView::Primary32,x,y,0);
    for(int x=1;x<127;++x) for(int y=1;y<127;++y) {
        const auto id=city.xbld[x*128+y];int contribution=0;
        if(id>=0x70 && id<=0xc5) contribution=tables.buildingDensity[id-0x70];
        else if(id>=0xc6) contribution=(id>=0xfb && id<=0xfe) ? 12 : 2;
        scratch.Write(ScratchView::Primary32,x/4,y/4,Narrow(Read(scratch,ScratchView::Primary32,x/4,y/4)+contribution));
    }
    for(int x=0;x<32;++x) for(int y=0;y<32;++y) {
        const auto cell=x*32+y;const auto previous=(*city.xpop)[cell];
        const int density=std::min(255,Read(scratch,ScratchView::Primary32,x,y)*4);
        (*city.xpop)[cell]=static_cast<std::uint8_t>(density);
        const int change=(Narrow((Narrow(density)-previous)*8+128)+(*city.xrog)[cell]*7)/8;
        (*city.xrog)[cell]=static_cast<std::uint8_t>(std::clamp(change,0,255));
    }
}
void Crime(CityModel& city,SimulationState& state,StatisticsScratch& scratch)
{
    for(int x=0;x<64;++x) for(int y=0;y<64;++y) {
        int value=0;
        if(city.xbit[x*128+y]&8) {
            const auto cell=(x/2)*32+y/2;
            value=(*city.xpop)[cell]-(*city.xval)[x*64+y]/4-(*city.xplc)[cell]/2+
                ((state.settings.policies&4) ? 16 : 0);
        }
        scratch.Write(ScratchView::Coarse64,x,y,Narrow(value));
    }
    state.statistics.crime=0;
    for(int x=0;x<64;++x) for(int y=0;y<64;++y) {
        int value=Read(scratch,ScratchView::Coarse64,x,y),count=1;
        for(const auto point:{std::pair<int,int>{x-1,y},{x+1,y},{x,y-1},{x,y+1}}) {
            if(point.first<0 || point.first>=64 || point.second<0 || point.second>=64) continue;
            value+=Read(scratch,ScratchView::Coarse64,point.first,point.second);++count;
        }
        value=std::clamp(value/count,0,255);(*city.xcrm)[x*64+y]=static_cast<std::uint8_t>(value);
        state.statistics.crime+=static_cast<std::uint32_t>(value);
    }
}
}
bool RefreshStatistics(CityModel& city,SimulationState& state,StatisticsScratch& scratch,std::string& error)
{
    if(!city.xtrf || !city.xplt || !city.xval || !city.xcrm || !city.xplc || !city.xfir || !city.xpop || !city.xrog) {
        error="Statistics requires all eight loaded statistics planes";return false;
    }
    if(!state.utilities) {error="Statistics requires initialized active-tile ownership";return false;}
    const auto tables=OriginalStatisticsTables();
    if(!tables) {error="Statistics requires verified original tables";return false;}
    auto candidate=std::make_unique<CityModel>(city);
    auto metadata=std::make_unique<SimulationState>(state);
    auto work=std::make_unique<StatisticsScratch>(scratch);
    Pollution(*candidate,*metadata,*work,*tables);
    std::uint32_t sumX=0,sumY=0,count=1;
    for(int x=0;x<128;++x) for(int y=0;y<128;++y) {
        if(candidate->xbld[x*128+y]<0x70) continue;
        work->Write(ScratchView::Full128,x,y,40);candidate->xbit[x*128+y]&=0xf7;
        sumX+=x;sumY+=y;++count;
    }
    metadata->viewport.centreX=static_cast<std::int16_t>((sumX/(count*2))*2);
    metadata->viewport.centreY=static_cast<std::int16_t>((sumY/(count*2))*2);
    metadata->utilities->activeTiles=AccumulateTerrainSupport(*candidate,*work);
    LandValue(*candidate,*metadata,*work,*tables);
    // These two suboperations have disjoint outputs and do not read one another.
    // Coverage retains its own native policy/station interleaving within the scan.
    if(!RebuildCoverage(*candidate,*metadata,error)) return false;
    Density(*candidate,*work,*tables);
    Crime(*candidate,*metadata,*work);
    city.xbit=candidate->xbit;city.xplt=candidate->xplt;city.xval=candidate->xval;city.xcrm=candidate->xcrm;
    city.xplc=candidate->xplc;city.xfir=candidate->xfir;city.xpop=candidate->xpop;city.xrog=candidate->xrog;
    state=std::move(*metadata);scratch=std::move(*work);error.clear();return true;
}
}
