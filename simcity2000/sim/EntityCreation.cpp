#include "sim/EntityCreation.h"
#include "sim/Random.h"
#include "sim/DirtyRedraw.h"
#include "sim/MapLayers.h"
#include <memory>

namespace sc2k::sim {
namespace {
int Word(int value)
{
    const auto raw=static_cast<std::uint16_t>(value);
    return raw<32768?int(raw):int(raw)-65536;
}
}
std::uint16_t FindFreeEntitySlot(const std::array<std::uint8_t,kXthgSize>& records)
{
    for(std::uint16_t slot=1;slot<40;++slot)
        if(records[slot*12]==0)return slot;
    return 0;
}
std::uint8_t EntityHeading(std::int16_t x,std::int16_t y,
    std::int16_t destinationX,std::int16_t destinationY)
{
    const int dx=Word(int(destinationX)-x),dy=Word(int(destinationY)-y);
    const int ax=dx<0?Word(-dx):dx,ay=dy<0?Word(-dy):dy;
    if(ax<(ay+1)/2)return dy<0?0:4;
    if(dx<0){
        if(ay<(ax+1)/2)return 6;
        return dy<0?7:5;
    }
    if(ay<(ax+1)/2)return 2;
    return dy<0?1:3;
}
namespace {
bool CreateAircraft(CityModel& city,EntityCreationRuntime& vehicles,Random& random,
    DirtyRedrawRuntime& dirty,std::int16_t x,std::int16_t y,std::int16_t orientation,
    bool helicopter,const EntityDirtyEnvironment& environment,const EntityDirtyTables* tables,
    EntityCreationEffects& effects,std::string& error)
{
    error.clear();const auto index=TileIndex(x,y);
    if(!index){error="Aircraft creation requires owned source coordinates";return false;}
    if(!city.xtxt){error="Aircraft creation requires retained XTXT";return false;}
    const auto noEffect=[&](){effects={};return true;};
    const auto count=helicopter?vehicles.helicopters:vehicles.airplanes;
    if((*city.xtxt)[*index]>=201||vehicles.native004D1864!=0||Word(count)>=(helicopter?1:2))return noEffect();
    if(!city.xthg){error="Aircraft creation requires retained XTHG";return false;}
    const auto slot=FindFreeEntitySlot(*city.xthg);if(slot==0)return noEffect();
    auto candidate=std::make_unique<CityModel>(city);auto nextVehicles=vehicles;auto nextDirty=dirty;Random next(random.State());
    auto* r=candidate->xthg->data()+slot*12;r[0]=helicopter?2:1;r[6]=r[7]=8;
    if(helicopter){
        r[1]=2;r[3]=static_cast<std::uint8_t>(x);r[4]=static_cast<std::uint8_t>(y);
        r[8]=static_cast<std::uint8_t>(next.Crt()&127);r[9]=static_cast<std::uint8_t>(next.Crt()&127);
        r[5]=r[2]=0;r[10]=(*candidate->xtxt)[*index];
        ++nextVehicles.helicopters;nextVehicles.helicopterTimer=0;
    }else if(next.Crt()%10<5){
        const auto side=next.Crt()&3;const auto position=static_cast<std::uint8_t>(next.Crt()%100+10);
        if(side==0){r[3]=0;r[4]=position;r[1]=3;}
        else if(side==1){r[3]=position;r[4]=0;r[1]=5;}
        else if(side==2){r[3]=127;r[4]=position;r[1]=7;}
        else{r[3]=position;r[4]=127;r[1]=1;}
        r[5]=16;r[2]=static_cast<std::uint8_t>(int(orientation)*16+3);
        r[8]=static_cast<std::uint8_t>(orientation==0?x:int(x)-16);
        r[9]=static_cast<std::uint8_t>(orientation==0?int(y)+16:y);
        const auto spawn=r[3]*128+r[4];r[10]=(*candidate->xtxt)[spawn];
        (*candidate->xtxt)[spawn]=static_cast<std::uint8_t>(int(slot)-0x37);++nextVehicles.airplanes;
    }else{
        r[3]=static_cast<std::uint8_t>(x);r[4]=static_cast<std::uint8_t>(y);r[8]=r[9]=20;
        r[1]=static_cast<std::uint8_t>(orientation);r[5]=r[2]=0;r[10]=(*candidate->xtxt)[*index];++nextVehicles.airplanes;
    }
    if(helicopter||r[5]==0)(*candidate->xtxt)[*index]=static_cast<std::uint8_t>(int(slot)-0x37);
    EntityDirtyEffects output;
    if(!UpdateEntityDirtyRegion(*candidate,slot,nextDirty,environment,tables,output,error))return false;
    city=std::move(*candidate);vehicles=nextVehicles;random=next;dirty=nextDirty;effects={output.invalidateActive?1u:0u,false};return true;
}
}
bool CreateAirplane(CityModel& city,EntityCreationRuntime& vehicles,Random& random,
    DirtyRedrawRuntime& dirty,std::int16_t x,std::int16_t y,std::int16_t orientation,
    const EntityDirtyEnvironment& environment,const EntityDirtyTables* tables,
    EntityCreationEffects& effects,std::string& error)
{
    return CreateAircraft(city,vehicles,random,dirty,x,y,orientation,false,environment,tables,effects,error);
}
bool CreateHelicopter(CityModel& city,EntityCreationRuntime& vehicles,Random& random,
    DirtyRedrawRuntime& dirty,std::int16_t x,std::int16_t y,
    const EntityDirtyEnvironment& environment,const EntityDirtyTables* tables,
    EntityCreationEffects& effects,std::string& error)
{
    return CreateAircraft(city,vehicles,random,dirty,x,y,0,true,environment,tables,effects,error);
}
bool CreateShip(CityModel& city,EntityCreationRuntime& vehicles,Random& random,
    std::int16_t destinationX,std::int16_t destinationY,
    EntityCreationEffects& effects,std::string& error)
{
    error.clear();if(Word(vehicles.ships)>=1){effects={};return true;}
    Random next(random.State());const auto side=next.Crt()&3;int x=0,y=0;bool found=false;
    for(int i=0;i<128;++i){const int a=side==0?2:side==1?126:i,b=side==2?2:side==3?126:i;
        if(city.xter[a*128+b]==0x10){x=a;y=b;found=true;}}
    const auto noCreation=[&](){random=next;effects={};return true;};
    if(!found)return noCreation();
    if(!city.xtxt){error="Ship creation requires retained XTXT";return false;}
    if((*city.xtxt)[x*128+y]>=201)return noCreation();
    if(!city.xthg){error="Ship creation requires retained XTHG";return false;}
    const auto slot=FindFreeEntitySlot(*city.xthg);if(slot==0)return noCreation();
    // No fallible owner remains: preserve untouched bytes8/9/11, set the native
    // record/coordinates, then report sound0x205 before final counter/marker work.
    auto* r=city.xthg->data()+slot*12;r[0]=3;
    r[1]=EntityHeading(static_cast<std::int16_t>(x),static_cast<std::int16_t>(y),destinationX,destinationY);
    r[3]=static_cast<std::uint8_t>(x);r[4]=static_cast<std::uint8_t>(y);r[6]=r[7]=8;r[5]=1;r[10]=(*city.xtxt)[x*128+y];r[2]=0;
    vehicles.shipX=static_cast<std::int16_t>(x);vehicles.shipY=static_cast<std::int16_t>(y);
    effects={0,true};++vehicles.ships;(*city.xtxt)[x*128+y]=static_cast<std::uint8_t>(int(slot)-0x37);random=next;return true;
}
}
