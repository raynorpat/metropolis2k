#include "sim/BuildingMutation.h"
#include "sim/BuildingEdits.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "sim/MapLayers.h"
#include "sim/Growth.h"
#include <algorithm>
#include <memory>
#include <initializer_list>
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
bool Split(CityModel& city,SimulationState& state,Random& random,std::int16_t x,
    std::int16_t y,const std::optional<GrowthBuildingTables>& tables,std::string& error)
{
    const auto index=TileIndex(x,y);
    if(!index){error="Growth split origin is outside the verified map";return false;}
    const auto marker=city.xzon[*index]&0xf0;unsigned corner;
    switch(marker){case 0x10:corner=0;break;case 0x20:corner=1;break;case 0x40:corner=2;break;case 0x80:corner=3;break;
    default:error="Growth split anchor would read an undefined native orientation";return false;}
    const auto orientation=(corner-unsigned(state.controls.rotation))&3;
    if(orientation==0||orientation==1)y=Word(y+1);
    if(orientation==1||orientation==2)x=Word(x-1);
    for(const auto& offset:std::array<std::array<int,2>,4>{{{0,0},{1,0},{1,-1},{0,-1}}})
        if(!Renew(city,state,random,{Word(x+offset[0]),Word(y+offset[1]),1,4},tables,std::nullopt,error))return false;
    return true;
}
bool HasExpansionRoadCorner(const CityModel& city,int x,int y)
{
    const auto matches=[&](int px,int py,std::initializer_list<int> ids){
        const auto index=TileIndex(px,py);return index&&std::find(ids.begin(),ids.end(),city.xbld[*index])!=ids.end();
    };
    if(x>0&&y<=126&&matches(x-1,y+1,{0x23,0x27,0x28,0x2b}))return true;
    if(x>0&&y>2&&matches(x-1,y-3,{0x24,0x28,0x29,0x2b}))return true;
    if(x<125&&y>2&&matches(x+3,y-3,{0x25,0x29,0x2a,0x2b}))return true;
    return x<125&&y<127&&matches(x+3,y+1,{0x26,0x2a,0x27,0x2b});
}
bool Expand(CityModel& city,SimulationState& state,Random& random,GrowthExpansionInput in,
    const std::optional<GrowthBuildingTables>& tables,const std::optional<CornerMarkers>& corners,std::string& error)
{
    const auto renew=[&](int x,int y,int cls){return Renew(city,state,random,{Word(x),Word(y),Word(cls),3},tables,corners,error);};
    if(in.buildingClass==0)return renew(in.x,in.y,1);
    if(in.buildingClass==2)return renew(in.x,in.y,3);
    const auto origin=TileIndex(in.x,in.y);
    if(!origin){error="Growth expansion altitude origin is outside the verified map";return false;}
    const auto height=static_cast<std::int16_t>(city.altm[*origin]&31);
    const auto eligible=[&](int x,int y,int ceiling){return IsGrowthExpansionCandidate(city,Word(x),Word(y),height,in.zone,Word(ceiling));};
    if(in.buildingClass==1){
        unsigned mask=0;int x=in.x,y=in.y;
        if(eligible(x+1,y,0x8c))mask|=1;
        if(eligible(x,y+1,0x8c))mask|=4;
        if(eligible(x+1,y+1,0x8c))mask|=2;
        if(mask==7)return renew(x,y+1,2);
        if(eligible(x,y-1,0x8c))mask|=0x10;
        if(eligible(x+1,y-1,0x8c))mask|=8;
        if((mask&0x19)==0x19)return renew(x,y,2);
        --x;
        if(eligible(x,y,0x8c))mask|=0x40;
        if(eligible(x,y+1,0x8c))mask|=0x20;
        if((mask&0x64)==0x64)return renew(x,y+1,2);
        if(eligible(x,y-1,0x8c))mask|=0x80;
        if((mask&0xd0)==0xd0)return renew(x,y,2);
        return true;
    }
    constexpr int ring[][2]={{0,0},{0,-1},{0,-2},{1,-2},{2,-2},{2,-1},{2,0},{1,0}};
    for(unsigned candidate=0;candidate<4;++candidate){
        const int x=in.x-int(candidate&1),y=in.y+int(candidate/2);bool accepted=true;
        for(const auto& offset:ring)if(!eligible(x+offset[0],y+offset[1],0xae)){accepted=false;break;}
        if(!accepted||!HasExpansionRoadCorner(city,x,y))continue;
        for(const auto& offset:ring){const auto px=Word(x+offset[0]),py=Word(y+offset[1]);
            if(city.xbld[int(px)*128+py]>0x8b&&!Split(city,state,random,px,py,tables,error))return false;
        }
        return renew(x,y,4);
    }
    return true;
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
bool SplitGrowthFootprint(CityModel& city,SimulationState& state,Random& random,
    std::int16_t x,std::int16_t y,const std::optional<GrowthBuildingTables>& tables,std::string& error)
{
    auto candidate=std::make_unique<Candidate>(city,state);Random next(random.State());
    if(!Split(candidate->city,candidate->state,next,x,y,tables,error))return false;
    Publish(city,state,*candidate);random=next;error.clear();return true;
}
bool ExpandGrowthBuilding(CityModel& city,SimulationState& state,Random& random,
    GrowthExpansionInput input,const std::optional<GrowthBuildingTables>& tables,
    const std::optional<CornerMarkers>& corners,std::string& error)
{
    if(input.buildingClass<0||input.buildingClass>3){error.clear();return true;}
    auto candidate=std::make_unique<Candidate>(city,state);Random next(random.State());
    if(!Expand(candidate->city,candidate->state,next,input,tables,corners,error))return false;
    Publish(city,state,*candidate);random=next;error.clear();return true;
}
}
