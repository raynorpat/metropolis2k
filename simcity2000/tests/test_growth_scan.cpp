#include "sim/GrowthScan.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "sim/BuildingCatalog.h"
#include <cstdio>
#include <memory>
#include <utility>
using namespace sc2k::sim;
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL growth scan:%d: %s (%s)\n",__LINE__,#c,error.c_str());return 1;}}while(0)
int GrowthScanNative();
int GrowthScanRemovalNative();
int GrowthScanSpecialNative();
int GrowthScanChangedContext();
int main(){
    if(GrowthScanChangedContext())return 1;
    if(GrowthScanNative())return 1;
    if(GrowthScanRemovalNative())return 1;
    if(GrowthScanSpecialNative())return 1;
    std::string error;auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();Random random({7,30091,64});EntityCreationRuntime vehicles;DirtyRedrawRuntime runtime;runtime.dirty={11,22,33,44};
    const std::array<std::uint16_t,4> masks{0x10,0x20,0x40,0x80};
    CHECK(!GrowthScanOperation::Begin(*city,*state,random,vehicles,runtime,{128,0},{123,false},std::nullopt,error));
    state->controls.rotation=4;CHECK(!GrowthScanOperation::Begin(*city,*state,random,vehicles,runtime,{128,0},{123,false},masks,error));state->controls.rotation=2;
    for(unsigned phase=0;phase<16;++phase){
        auto op=GrowthScanOperation::Begin(*city,*state,random,vehicles,runtime,{static_cast<std::int16_t>(phase/4),static_cast<std::int16_t>(phase%4)},{123,false},masks,error);CHECK(op);CHECK(op->Context().cornerMask==0x40&&op->Context().receiver.receiverToken==123);
        unsigned count=0;while(op->Stage()==GrowthScanStage::Ready){const auto p=op->Current();CHECK(p&&(*p)[0]==int(phase/4+4*(count/32))&&(*p)[1]==int(phase%4+4*(count%32)));GrowthScanTileEffects effects;CHECK(op->Advance({}, {},effects,error));++count;CHECK(runtime.dirty.top==22);}
        CHECK(count==1024&&op->Stage()==GrowthScanStage::Complete&&op->Summary().tiles==1024&&op->Summary().maintenanceInvocations==0);CHECK(std::as_const(*op).Runtime().dirty.top==-1000);CHECK(op->Commit(*city,*state,random,vehicles,runtime,error));CHECK(!op->Commit(*city,*state,random,vehicles,runtime,error));runtime.dirty.top=22;
    }
    // No supplied scratch is needed on a skipped or unpowered RCI path; an
    // actual powered search must fail before inventing its native stack byte.
    city->xbld[0]=0x70;city->xzon[0]=0x82;GrowthRciResources rci;rci.zones=ZoneBuildingTables{};rci.zones->growthClasses.fill(4);
    CHECK(UpdateRciGrowthTile(*city,*state,random,0,0,{0x80,false,std::nullopt},rci,error));city->xbit[0]=0x40;const auto seed=random.State().crt;
    CHECK(!UpdateRciGrowthTile(*city,*state,random,0,0,{0x80,false,std::nullopt},rci,error)&&random.State().crt==seed);
    {
        auto c=std::make_unique<CityModel>();auto s=std::make_unique<SimulationState>();c->xtxt.emplace();c->xund.emplace();c->xtrf.emplace();s->utilities.emplace();
        for(int y:{0,8,12}){c->xbld[y]=0x70;c->xzon[y]=0x82;}c->xbld[4]=0x1d;c->xzon[4]=2;c->xbld[1]=c->xbld[13]=0x1d;c->xbit[0]=c->xbit[12]=0x40;
        GrowthScanResources rules;rules.rci.zones=ZoneBuildingTables{};rules.rci.zones->growthClasses.fill(4);rules.rci.zones->states.fill(2);rules.rci.zones->scanWeights.fill(44);rules.rci.transport=GrowthTransportTables{};rules.rci.transport->dx={-1,0,1,0};rules.rci.transport->dy={0,-1,0,1};
        std::vector<std::array<int,3>> bindings;GrowthScanEnvironment e;e.transportRootCost=[&](std::int16_t x,std::int16_t y)->std::optional<std::uint8_t>{const auto n=bindings.size();if(n>=2)return std::nullopt;const auto value=static_cast<std::uint8_t>(n?0xa5:0);bindings.push_back({x,y,value});return value;};
        Random r({7,30091,0});EntityCreationRuntime v;DirtyRedrawRuntime d;auto op=GrowthScanOperation::Begin(*c,*s,r,v,d,{0,0},{123,false},std::array<std::uint16_t,4>{0x80,0x20,0x40,0x10},error);CHECK(op);
        while(op->Stage()!=GrowthScanStage::Complete){GrowthScanTileEffects effects;CHECK(op->Advance(e,rules,effects,error));}CHECK((bindings==std::vector<std::array<int,3>>({{0,0,0},{0,12,0xa5}})));CHECK(op->Commit(*c,*s,r,v,d,error)&&s->census.scanTotals[7]==132);
    }
    {
        auto c=std::make_unique<CityModel>();auto s=std::make_unique<SimulationState>();c->xbld[3*128+3]=0x1d;c->xzon[127*128+127]=10;Random r({7,0,0});EntityCreationRuntime v;DirtyRedrawRuntime d;d.dirty={11,22,33,44};const auto buildings=c->xbld;
        auto op=GrowthScanOperation::Begin(*c,*s,r,v,d,{3,3},{123,false},masks,error);CHECK(op);GrowthScanTileEffects effects;CHECK(op->Advance({}, {},effects,error)&&std::as_const(*op).City().xbld[3*128+3]!=0x1d);
        while(op->Current()!=std::optional<std::array<std::int16_t,2>>({127,127}))CHECK(op->Advance({}, {},effects,error));CHECK(std::as_const(*op).Runtime().dirty.top==22);
        CHECK(!op->Advance({}, {},effects,error)&&op->Stage()==GrowthScanStage::Failed);CHECK(!op->Commit(*c,*s,r,v,d,error)&&c->xbld==buildings&&r.State().crt==0&&d.dirty.top==22);
    }
    {
        auto c=std::make_unique<CityModel>();auto s=std::make_unique<SimulationState>();c->xbld[0]=c->xbld[8]=0x51;c->xbld[4]=0x70;c->xzon[4]=0x21;Random r({7,0,0});EntityCreationRuntime v;DirtyRedrawRuntime d;d.dirty.top=22;
        auto op=GrowthScanOperation::Begin(*c,*s,r,v,d,{0,0},{123,false},masks,error);CHECK(op);std::vector<std::array<std::uint64_t,2>> keys;BuildingCatalog catalog(std::nullopt,std::nullopt,std::nullopt);EntityDirtyTables entities;TileDirtyTables tiles;NeighbourNameRecords names{};EntitySpriteTables sprites;std::vector<MarkerSpriteMetrics> metrics;TerrainReconstructionTables terrain;GrowthScanEnvironment e{{},{},{std::nullopt,1,0}};
        while(op->Stage()!=GrowthScanStage::Complete){
            GrowthScanTileEffects effects;CHECK(op->Advance(e,{},effects,error));if(op->Stage()!=GrowthScanStage::Maintenance)continue;
            CHECK(op->Maintenance()->Stage()==GrowthMaintenanceStage::NeedsCenter);const auto p=*op->Maintenance()->PendingCenter();op->City().xbld[p[0]*128+p[1]]=0;op->State().controls.rotation=1;CHECK(op->Context().cornerMask==0x10&&op->ResumeAfterCenter(error));
            RemovalEnvironment env;env.activeViewToken=999;CHECK(op->StartRemoval({123,false},2,env,catalog,entities,error));keys.push_back({op->MaintenanceInvocation(),op->Maintenance()->RemovalCallId()});RemovalStepEffects step;CHECK(op->AdvanceRemoval(env,{tiles,entities,names,sprites,metrics,terrain},step,error)&&op->Maintenance()->Removal()->Stage()==RemovalStage::Complete);CHECK(op->FinishRemoval(error));
        }
        CHECK((keys==std::vector<std::array<std::uint64_t,2>>({{1,1},{2,1}})));CHECK(op->Commit(*c,*s,r,v,d,error)&&c->xbld[4]==0x70&&s->controls.rotation==1&&d.dirty.top==-1000);
    }
}
