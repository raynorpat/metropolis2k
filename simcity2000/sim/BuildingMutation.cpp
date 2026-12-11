#include "sim/BuildingMutation.h"
#include "sim/BuildingEdits.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "sim/MapLayers.h"
#include <algorithm>
#include <memory>
namespace sc2k::sim {
namespace {
std::int16_t Word(int value)
{
    const unsigned raw=static_cast<unsigned>(value)&65535u;
    return static_cast<std::int16_t>(raw<32768u?int(raw):int(raw)-65536);
}
struct Candidate
{
    Candidate(const CityModel& c,const SimulationState& s):city(c),state(s){}
    CityModel city;SimulationState state;
};
bool Anchors(CityModel& city,const SimulationState& state,int x,int y,int half,
    const std::optional<CornerMarkers>& corners,std::string& error)
{
    if(!corners||state.controls.rotation>=4){error="Growth anchors require corner markers and rotation0..3";return false;}
    const int xs[]={x,x+half,x+half,x},ys[]={y,y,y+half,y+half};
    for(unsigned i=0;i<4;++i){auto& zone=city.xzon[xs[i]*128+ys[i]];zone=static_cast<std::uint8_t>((zone&15)|static_cast<std::uint8_t>((*corners)[state.controls.rotation*4+i]));}
    return true;
}
bool Renew(CityModel& city,SimulationState& state,Random& random,GrowthBuildingInput in,
    const std::optional<GrowthBuildingTables>& tables,const std::optional<CornerMarkers>& corners,std::string& error)
{
    if(in.buildingClass<1||in.buildingClass>4||in.sector<0||in.sector>4){error="Growth building class/sector index is unverified";return false;}
    if(!tables){error="Growth building selection rules are unavailable";return false;}
    const int index=in.sector*4+in.buildingClass;std::int16_t replacement;
    if(in.buildingClass==1&&in.sector==0){
        const auto cell=TileToStatisticsIndex(in.x,in.y);
        if(!city.xval||!cell){error="Residential growth requires valid XVAL access";return false;}
        const auto band=std::min<unsigned>((*city.xval)[*cell]>>6,2);
        replacement=Word(tables->bases[1]+int(band*4)+(random.Crt()&3));
    }else{
        const auto draw=random.Crt();const int divisor=tables->variants[index];
        if(divisor==0){error="Growth building variant divisor is zero";return false;}
        replacement=Word(tables->bases[index]+int(draw)%divisor);
    }
    if(in.buildingClass==1){
        if(!ReplaceBuildingTile(city,state,in.x,in.y,replacement,error))return false;
        const auto cell=TileIndex(in.x,in.y);
        if(cell){city.xzon[*cell]|=0xf0;city.xbit[*cell]|=0xe0;}
        return true;
    }
    const int half=in.buildingClass/2;
    if(in.x<2||in.y<2||in.x>126-half||in.y>126-half)return true;
    for(int x=in.x;x<=in.x+half;++x)for(int y=in.y-half;y<=in.y;++y){
        if(!ReplaceBuildingTile(city,state,Word(x),Word(y),replacement,error))return false;
        city.xzon[x*128+y]&=15;city.xbit[x*128+y]|=0xe0;
    }
    return Anchors(city,state,in.x,in.y-half,half,corners,error);
}
void Publish(CityModel& city,SimulationState& state,Candidate& candidate)
{
    city=std::move(candidate.city);state=std::move(candidate.state);
}
}
bool RenewGrowthBuilding(CityModel& city,SimulationState& state,Random& random,
    GrowthBuildingInput input,const std::optional<GrowthBuildingTables>& tables,
    const std::optional<CornerMarkers>& corners,std::string& error)
{
    auto candidate=std::make_unique<Candidate>(city,state);Random next(random.State());
    if(!Renew(candidate->city,candidate->state,next,input,tables,corners,error))return false;
    Publish(city,state,*candidate);random=next;error.clear();return true;
}
bool AbandonGrowthBuilding(CityModel& city,SimulationState& state,Random& random,
    std::int16_t x,std::int16_t y,std::int16_t buildingClass,std::int32_t split,
    const std::optional<GrowthBuildingTables>& tables,const std::optional<CornerMarkers>& corners,std::string& error)
{
    if(buildingClass<1||buildingClass>4){error.clear();return true;}
    auto candidate=std::make_unique<Candidate>(city,state);Random next(random.State());
    const auto renew=[&](int px,int py,int cls){return Renew(candidate->city,candidate->state,next,{Word(px),Word(py),Word(cls),4},tables,corners,error);};
    if(split!=0){
        if(buildingClass==2){
            if(!renew(x,y,1)||!renew(x+1,y,1)||!renew(x+1,y-1,1))return false;
            y=Word(y-1);buildingClass=1;
        }else if(buildingClass==3)buildingClass=2;
        else if(buildingClass==4){
            constexpr int offsets[][2]={{0,0},{1,0},{2,0},{2,-1},{2,-2},{1,-2},{0,-2},{0,-1}};
            for(const auto& offset:offsets)if(!renew(x+offset[0],y+offset[1],1))return false;
            const auto draw=next.Crt();x=Word(x+(draw&1));y=Word(y-((draw&3)/2));buildingClass=3;
        }
    }
    if(!renew(x,y,buildingClass))return false;
    Publish(city,state,*candidate);random=next;error.clear();return true;
}
bool ConvertGrowthF7Block(CityModel& city,SimulationState& state,
    std::int16_t x,std::int16_t y,const std::optional<CornerMarkers>& corners,std::string& error)
{
    if(x<1||x>=127||y<1||y>=127){error.clear();return true;}
    auto candidate=std::make_unique<Candidate>(city,state);
    for(int px=x;px<=x+1;++px)for(int py=y-1;py<=y;++py){
        if(!ReplaceBuildingTile(candidate->city,candidate->state,Word(px),Word(py),0xf7,error))return false;
        candidate->city.xzon[px*128+py]=0;candidate->city.xbit[px*128+py]|=0xe0;
    }
    if(!Anchors(candidate->city,candidate->state,x,y-1,1,corners,error))return false;
    Publish(city,state,*candidate);error.clear();return true;
}
}
