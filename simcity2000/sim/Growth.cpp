#include "sim/Growth.h"
#include "sim/CityModel.h"
#include "sim/MapLayers.h"
#include <array>
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "sim/TraversalQueue.h"
#include "sim/BuildingMutation.h"
#include "sim/BuildingEdits.h"
#include "sim/Funding.h"
#include <memory>
namespace sc2k::sim {
namespace {
constexpr std::array<std::array<int,2>,24> growthOffsets{{
    {0,1},{1,0},{0,-1},{-1,0},{0,2},{2,0},{0,-2},{-2,0},
    {0,3},{3,0},{0,-3},{-3,0},{1,1},{-1,1},{1,-1},{-1,-1},
    {2,1},{-2,1},{2,-1},{-2,-1},{1,2},{-1,2},{1,-2},{-1,-2}}};
int SignedWord(int value)
{
    const auto raw=static_cast<unsigned>(value)&65535u;
    return raw<32768u?int(raw):int(raw)-65536;
}
bool Road(unsigned id)
{
    return (id>=0x1d&&id<=0x2b)||(id>=0x3f&&id<=0x46)||id==0x4b||id==0x4c||(id>=0x5d&&id<=0x60);
}
bool Rail(unsigned id)
{
    return (id>=0x2c&&id<=0x3e)||(id>=0x45&&id<=0x48)||(id>=0x6c&&id<=0x6f)||id==0x4d||id==0x4e;
}
bool Highway(unsigned id){return (id>=0x51&&id<=0x5c)||id==0x6a||id==0x6b;}
bool Bridge(unsigned id){return (id>=0x61&&id<=0x6b)||(id>=0x49&&id<=0x50);}
bool Underground(unsigned id){return (id>0&&id<0x10)||id==0x23||id==0x1f||id==0x20||id==0x22;}
}
bool HasGrowthPowerAccess(const CityModel& city,std::int16_t x,std::int16_t y)
{
    const auto powered=[&](int px,int py){
        const auto index=TileIndex(px,py);
        return index&&(city.xbit[*index]&0x40)!=0;
    };
    return powered(x,y)||(x>=2&&powered(x-1,y))||(y>=2&&powered(x,y-1))||
        (x<127&&powered(x+1,y))||(y<127&&powered(x,y+1));
}
bool HasNearbyGrowthTransport(const CityModel& city,std::int16_t x,std::int16_t y)
{
    //00448BAA writes these pairs in order; the last two use point constructors.
    for(const auto& offset:growthOffsets){
        const auto index=TileIndex(SignedWord(x+offset[0]),SignedWord(y+offset[1]));
        if(!index)continue;
        const auto id=city.xbld[*index];
        if((id>=0x1d&&id<=0x2b)||(id>=0x3f&&id<=0x46)||id==0x4b||id==0x4c||
           (id>=0x5d&&id<=0x60)||id==0xec||id==0xed||id==0xe9)return true;
    }
    return false;
}
bool FindGrowthTransport(CityModel& city,SimulationState& state,Random& random,
    const GrowthTransportInput& input,const std::optional<GrowthTransportTables>& tables,
    bool& connected,std::string& error)
{
    if(!tables||!city.xtrf||!city.xtxt||!city.xund||!state.utilities){error="Growth transport requires rules, XTRF, XTXT, XUND and utilities";return false;}
    if(input.zone<0||input.zone>=14){error="Growth transport zone index is unverified";return false;}
    int mode=-1;detail::TilePoint point{};
    for(const auto& offset:growthOffsets){
        point={SignedWord(input.x+offset[0]),SignedWord(input.y+offset[1])};
        const auto index=TileIndex(point.x,point.y);if(!index)continue;
        const auto id=city.xbld[*index];
        if(Road(id))mode=0;else if(id==0xec)mode=8;else if(id==0xed)mode=10;else if(id==0xe9)mode=11;
        if(mode>=0)break;
    }
    if(mode<0){connected=false;error.clear();return true;}
    auto traffic=*city.xtrf;Random next(random.State());
    detail::TraversalQueue path;path.Reset(point);
    std::array<std::uint8_t,513> modes{},masks{};
    std::array<std::uint8_t,512> costs{};costs[0]=input.rootBacktrackCost;
    unsigned depth=1;std::uint16_t mask=15,cost=0;
    modes[1]=static_cast<std::uint8_t>(mode);masks[1]=15;
    const unsigned stride=(next.Crt()&1)*2+1;
    auto limit=input.limit;
    if(input.load==1){const int quarter=limit>=0?limit/4:-((-int(limit)+3)/4);limit=static_cast<std::int16_t>(SignedWord(limit-quarter));}
    bool found=false;
    while(SignedWord(cost)<limit){
        bool moved=false;unsigned direction=next.Crt()&3;detail::TilePoint target{};
        for(unsigned attempt=0;attempt<4&&!moved;++attempt){
            direction=(direction+stride)&3;
            if(!(mask&(1u<<direction)))continue;
            mask=static_cast<std::uint16_t>(mask-(1u<<direction));
            target={SignedWord(point.x+tables->dx[direction]),SignedWord(point.y+tables->dy[direction])};
            const auto index=TileIndex(target.x,target.y);
            if(!index){if((*city.xtxt)[point.x*128+point.y]==0xfa)found=moved=true;continue;}
            const auto id=city.xbld[*index];
            const auto advance=[&](unsigned amount,int nextMode){cost=static_cast<std::uint16_t>(cost+amount);mode=nextMode;moved=true;};
            const auto destination=[&](){return (tables->zoneMasks[input.zone]&(1u<<(city.xzon[*index]&15)))!=0;};
            switch(mode){
            case 0:case 4:{
                const bool fast=mode==4;
                if(destination()){found=moved=true;break;}
                if(id>=0x3f&&id<=0x42)advance(fast?2:3,fast?6:2);
                else if(Highway(id))advance(fast?2:3,fast?7:3);
                else if(id>=0x5d&&id<=0x60)advance(2,fast?5:1);
                else if(Road(id))advance(fast?2:3,mode);
                else if(id==0xec)advance(4,fast?9:8);
                else if(id==0xed)advance(4,10);
                else if(id==0xe9)advance(4,11);
                else if(id>0xfa){found=moved=true;}
                break;}
            case 1:case 5:
                if(Bridge(id))advance(1,mode);
                else if(id>=0x5d&&id<=0x60)advance(1,mode==1?0:4);
                break;
            case 2:case 6:
                if(city.altm[*index]&0x7c00)advance(mode==2?3:2,mode);
                else if(Road(id))advance(mode==2?3:2,mode==2?0:4);
                break;
            case 3:case 7:
                if(Highway(id))advance(mode==3?3:2,mode);
                else if(Road(id))advance(mode==3?3:2,mode==3?0:4);
                break;
            case 8:case 9:
                if(destination()){found=moved=true;break;}
                if(id==0xec||(mode==9&&id==0xed))advance(4,mode);
                else if(Road(id))advance(mode==8?2:3,mode==8?4:0);
                break;
            case 10:
                if(id==0xed)advance(4,10);
                else if(Rail(id))advance(1,12);
                break;
            case 11:
                if(Underground((*city.xund)[*index]))advance(1,13);
                break;
            case 12:
                if(id==0xed)advance(4,9);
                else if(Rail(id))advance(1,12);
                else if(id>0xfa){found=moved=true;}
                break;
            case 13:
                if(id==0xe9)advance(4,9);
                else if(Underground((*city.xund)[*index]))advance(1,13);
                break;
            }
        }
        if(moved){
            if(found)break;
            if(depth>=512){error="Growth transport exceeds native mode stack capacity";return false;}
            point=target;masks[depth]=static_cast<std::uint8_t>(mask);path.Push(point);
            mask=mode==3||mode==7?static_cast<std::uint16_t>(1u<<direction):mode==11?15:tables->continuationMasks[direction];
            ++depth;masks[depth]=static_cast<std::uint8_t>(mask);modes[depth]=static_cast<std::uint8_t>(mode);costs[depth-1]=static_cast<std::uint8_t>(cost);
        }else{
            do{
                --depth;
                if(depth>0){path.PopBack();point=path.Back();mode=modes[depth];cost=costs[depth-1];mask=masks[depth];}
            }while(mask==0&&depth>0);
            if(depth==0)cost=static_cast<std::uint16_t>(limit);
        }
    }
    bool usedUnderground=false,usedRail=false,usedBus=false;
    if(found&&input.load>0&&!path.Empty()){
        do{
            point=path.PopBack();--depth;mode=modes[depth+1];
            usedUnderground|=mode==11;usedRail|=mode==10;usedBus|=mode==8;
            if(mode==0||mode==1||mode==3){
                auto& cell=traffic[(point.x/2)*64+point.y/2];
                const auto amount=static_cast<std::uint16_t>(input.load+cell);
                cell=static_cast<std::uint8_t>(amount>255?255:amount);
            }
        }while(!path.Empty());
    }
    auto& utilities=*state.utilities;
    if(usedUnderground)utilities.native004B1200+=input.load;
    if(usedRail)utilities.native004B11A4+=input.load;
    if(usedBus)utilities.native004B11A0+=input.load;
    *city.xtrf=traffic;random=next;connected=found;error.clear();return true;
}
bool IsGrowthExpansionCandidate(const CityModel& city,std::int16_t x,std::int16_t y,
    std::int16_t height,std::uint16_t zone,std::int16_t ceiling)
{
    const auto index=TileIndex(x,y);if(!index)return false;
    const auto id=city.xbld[*index];
    return (city.altm[*index]&31)==height&&(city.xzon[*index]&15)==zone&&
        id<ceiling&&!Road(id)&&!Rail(id);
}
namespace {
struct RciAdmission {unsigned zone;std::uint8_t zoneByte,state;int buildingClass;};
std::optional<RciAdmission> PrepareRci(const CityModel& city,std::int16_t x,std::int16_t y,
    const GrowthRciContext& context,const GrowthRciResources& resources,std::string& error)
{
    error.clear();const auto index=TileIndex(x,y);
    if(!index){error="RCI tile origin is outside the verified map";return std::nullopt;}
    const auto zoneByte=city.xzon[*index];const unsigned zone=zoneByte&15;
    if(zone<1||zone>6)return std::nullopt;
    const auto id=city.xbld[*index];unsigned tableIndex=0;int cls=0;
    if(id<0x70){if(id>=0x1d||!HasNearbyGrowthTransport(city,x,y))return std::nullopt;}
    else{
        if(!(context.cachedCornerMask&zoneByte&0xf0))return std::nullopt;
        if(id>0xc5){error="RCI growth lookup exceeds the verified building interval";return std::nullopt;}
        tableIndex=id-0x70;
    }
    if(!resources.zones){error="RCI growth requires class/state rules";return std::nullopt;}
    if(id>=0x70)cls=resources.zones->growthClasses[tableIndex]; // Vacant candidates force class0, not class[0].
    if(cls<0||cls>4){error="RCI growth class is outside the verified weight interval";return std::nullopt;}
    return RciAdmission{zone,zoneByte,resources.zones->states[tableIndex],cls};
}
bool DecideRci(CityModel& city,SimulationState& state,Random& random,std::int16_t x,
    std::int16_t y,const RciAdmission& tile,const GrowthRciContext& context,
    const GrowthRciResources& resources,std::string& error)
{
    const int cls=tile.buildingClass,sector=int(tile.zone-1)/2;int growth=0,decline=4000;
    if(HasGrowthPowerAccess(city,x,y)){
        bool connected;
        if(!FindGrowthTransport(city,state,random,{x,y,static_cast<std::int16_t>(tile.zone),static_cast<std::int16_t>(cls),100,context.transportRootBacktrackCost},resources.transport,connected,error))return false;
        if(connected){growth=SignedWord(int(state.census.demand[sector])+2000);decline=SignedWord(4000-growth);}
    }
    const auto renew=[&](){return RenewGrowthBuilding(city,state,random,{x,y,static_cast<std::int16_t>(cls),static_cast<std::int16_t>(sector)},resources.buildings,resources.corners,error);};
    if(cls>0&&tile.state==0){
        state.census.scanTotals[tile.zone]+=resources.zones->scanWeights[cls];
        if(int(random.Crt())<decline/cls){const auto split=random.Crt()&1;
            return AbandonGrowthBuilding(city,state,random,x,y,static_cast<std::int16_t>(cls),split,resources.buildings,resources.corners,error);}
    }
    if(tile.state==1){
        const int draw=random.Crt();
        if(cls==0){error="RCI construction threshold has a zero class divisor";return false;}
        if(draw<16384/cls){
            if(context.cachedF7Gate&&(cls&2)&&tile.zone<3)return ConvertGrowthF7Block(city,state,x,y,resources.corners,error);
            return renew();
        }
    }
    if(tile.state==2){
        state.census.scanTotals[7]+=resources.zones->scanWeights[cls];
        if(cls==0){error="RCI recovery threshold has a zero class divisor";return false;}
        const int draw=random.Crt();
        if(draw<(growth*15)/cls)return renew();
        return true;
    }
    if(cls==4||((tile.zoneByte&1)&&cls>0))return true;
    if(tile.zone<=4&&cls>0){
        if(!city.xval){error="RCI promotion requires XVAL";return false;}
        const auto value=(*city.xval)[(int(x)/2)*64+int(y)/2];
        if((cls==1&&value<32)||(cls==2&&value<96)||(cls==3&&value<192))return true;
    }
    if(int(random.Crt())<(growth*3)/(cls+1))
        return ExpandGrowthBuilding(city,state,random,{x,y,static_cast<std::int16_t>(cls),static_cast<std::uint16_t>(tile.zone)},resources.buildings,resources.corners,error);
    return true;
}
}
bool UpdateRciGrowthTile(CityModel& city,SimulationState& state,Random& random,
    std::int16_t x,std::int16_t y,const GrowthRciContext& context,
    const GrowthRciResources& resources,std::string& error)
{
    const auto tile=PrepareRci(city,x,y,context,resources,error);
    if(!tile)return error.empty();
    auto nextCity=std::make_unique<CityModel>(city);auto nextState=std::make_unique<SimulationState>(state);Random next(random.State());
    if(!DecideRci(*nextCity,*nextState,next,x,y,*tile,context,resources,error))return false;
    city=std::move(*nextCity);state=std::move(*nextState);random=next;error.clear();return true;
}
bool UpdateGrowthRoadRailBridgeWear(CityModel& city,SimulationState& state,Random& random,
    std::int16_t x,std::int16_t y,std::string& error)
{
    error.clear();const auto index=TileIndex(x,y);
    if(!index){error="Growth transport wear requires owned coordinates";return false;}
    const auto id=city.xbld[*index];
    if((city.xzon[*index]&15)!=0||id<0x1d)return true;
    const bool road=Road(id),rail=!road&&Rail(id),bridge=!road&&!rail&&Bridge(id)&&!Highway(id);
    if(!road&&!rail&&!bridge){error="Growth wear requires a road, rail or small-bridge path";return false;}
    Random next(random.State());
    if(next.Feedback(128)!=0){random=next;return true;}
    const auto account=road?10:rail?13:11;
    const auto rule=bridge?MaintenanceRule::EvenCoordinates:MaintenanceRule::Ordinary;
    auto decision=MaintenanceFunding(state.accounts[account].rate,rule,x,y,0);
    if(decision==MaintenanceDecision::DrawRequired)
        decision=MaintenanceFunding(state.accounts[account].rate,rule,x,y,0,next.Crt());
    if(decision==MaintenanceDecision::Preserve){random=next;return true;}
    auto nextCity=std::make_unique<CityModel>(city);auto nextState=std::make_unique<SimulationState>(state);
    if(bridge){
        constexpr int offsets[][2]={{0,0},{1,0},{0,1},{1,1}};
        for(const auto& offset:offsets){const auto px=static_cast<std::int16_t>(x+offset[0]),py=static_cast<std::int16_t>(y+offset[1]);
            const auto replacement=(nextCity->xbit[px*128+py]&4)?0:(next.Crt()&3)+1;
            if(!ReplaceBuildingTile(*nextCity,*nextState,px,py,static_cast<std::int16_t>(replacement),error))return false;
        }
    }else{
        if(!ReplaceBuildingTile(*nextCity,*nextState,x,y,static_cast<std::int16_t>((next.Crt()&3)+1),error))return false;
        nextCity->xbit[*index]&=0x7f;
    }
    city=std::move(*nextCity);state=std::move(*nextState);random=next;return true;
}
}
