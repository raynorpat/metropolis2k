#include "sim/AnnualMicro.h"
#include "sim/BuildingCatalog.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "annual_removal_expected.h"
#include <cstdio>
#include <memory>
#include <utility>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL annual removal:%d: %s (%s)\n",__LINE__,#c,error.c_str());return 1;}}while(0)
using namespace sc2k::sim;
unsigned OwnerHash(const CityModel& city,const SimulationState& state,const Random& random)
{
    unsigned hash=2166136261u;
    const auto add=[&](unsigned value,unsigned bytes=4){for(unsigned i=0;i<bytes;++i)hash=(hash^((value>>(i*8))&255))*16777619u;};
    for(unsigned row=0;row<150;++row){const auto* p=city.xmic->data()+row*8;add(p[0],1);add(p[1],1);
        for(unsigned offset=2;offset<8;offset+=2){add(p[offset+1],1);add(p[offset],1);}}
    for(auto v:city.xbld)add(v,1);for(auto v:*city.xtxt)add(v,1);for(auto v:state.buildingTileCounts)add(v,2);
    for(auto v:{random.State().crt,state.census.population,static_cast<unsigned>(state.treasury),state.feedback.native004B20C4,state.utilities->native004B1200})add(v);
    add(state.policeStrengthModifier,2);add(state.feedback.native004B3030,2);return hash;
}
int NativeComposition(unsigned profile)
{
    std::string error;auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();
    city->xmic.emplace();city->xtxt.emplace();city->xthg.emplace();state->utilities.emplace();
    (*city->xmic)[8]=0xc9;(*city->xmic)[9]=50;
    unsigned slot=2;for(unsigned kind:{0xe9u,0xf4u,0xd7u,0xd2u,0xd8u})(*city->xmic)[slot++*8]=static_cast<std::uint8_t>(kind);
    (*city->xtxt)[17*128+29]=52;
    for(int dx=0;dx<4;++dx)for(int dy=0;dy<4;++dy)city->xbld[(17+dx)*128+29-dy]=0xc9;
    state->buildingTileCounts[0xc9]=16;state->buildingTileCounts[0xd7]=state->buildingTileCounts[0xd2]=1;
    state->buildingTileCounts[0xd8]=16;state->census.population=3000;state->statistics.crime=1000;
    state->policeStrengthModifier=1;state->utilities->native004B1200=0x12345;
    for(auto& a:state->accounts)a.rate=80;
    Random random({7,11,9});AnnualMicroRuntime runtime{0,""};DirtyRedrawRuntime redraw;
    redraw.dirty={0,-1000,0,0};redraw.diagonalBounds={1000,1000,0,0};
    auto work=AnnualMicroOperation::Begin(*city,*state,random,runtime,redraw,{123,false},error);CHECK(work);
    const NoticeInsertionInputs notices{std::nullopt,1,0};CHECK(work->Advance(std::nullopt,notices,error));
    CHECK(OwnerHash(work->City(),work->State(),work->Streams())==AnnualRemovalEntry[profile]);
    BuildingSizes sizes;sizes.fill(4);CornerMarkers corners;corners.fill(0xf0);BuildingCatalog catalog(sizes,corners,std::nullopt);
    TileDirtyTables tiles;EntityDirtyTables entities;NeighbourNameRecords names{};EntitySpriteTables sprites;
    std::vector<MarkerSpriteMetrics> metrics(1500,{8,8});PlantRemovalResources resources{tiles,entities,names,sprites,metrics};
    PlantRemovalEnvironment env;env.tile.view.clip={-10000,-10000,10000,10000};
    CHECK(work->StartPlantRemoval(123,0,env,catalog,entities,error));PlantRemovalStepEffects step;
    for(unsigned frame=0;frame<4;++frame){
        CHECK(work->AdvancePlantRemoval(env,resources,step,error)&&step.frame);
        if(profile&&frame==0){
            work->State().census.population=100000;work->State().utilities->native004B1200=0x9876;
            work->State().treasury=777;work->State().policeStrengthModifier=1000;
            work->State().buildingTileCounts[0xfe]=2256;work->State().buildingTileCounts[0xd8]=320;
        }
        CHECK(work->ResumePlantAfterWait(error));
    }
    CHECK(work->AdvancePlantRemoval(env,resources,step,error));
    CHECK(OwnerHash(std::as_const(*work).City(),std::as_const(*work).State(),std::as_const(*work).Streams())==AnnualRemovalReturn[profile]);
    CHECK(work->FinishPlantRemoval(error));
    CHECK(work->Advance(std::nullopt,notices,error));AnnualMicroEffects effects;
    CHECK(work->Commit(*city,*state,random,runtime,redraw,effects,error));
    unsigned hash=OwnerHash(*city,*state,random);
    const auto add=[&](unsigned value,unsigned bytes=4){for(unsigned i=0;i<bytes;++i)hash=(hash^((value>>(i*8))&255))*16777619u;};
    add(effects.draws[1]+effects.removalDraws[1]);add(4);add(static_cast<unsigned>(effects.notices.size()));
    for(const auto& n:effects.notices){add(n.id);add(n.parameter);}
    if(hash!=AnnualRemovalExpected[profile])std::fprintf(stderr,"profile%u actual %08X expected %08X\n",profile,hash,AnnualRemovalExpected[profile]);
    CHECK(hash==AnnualRemovalExpected[profile]);return 0;
}
int CallbackDecisions()
{
    std::string error;auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();
    city->xmic.emplace();city->xtxt.emplace();state->utilities.emplace();
    (*city->xmic)[8]=0xc9;(*city->xmic)[9]=50;(*city->xtxt)[17*128+29]=52;
    state->settings.newspaperExtra=1;Random random({7,11,9});
    AnnualMicroRuntime runtime{123,"USA"};DirtyRedrawRuntime redraw;
    NoticePriorities priorities{};const NoticeInsertionInputs notices{priorities,0,0};
    PlantRenewalCosts costs{};costs[0]=1000;costs[1]=9000;
    // Newspaper can replace owners. Selection must use current XTXT and age,
    // while the cost index remains the original C9 even if kind changes.
    auto work=AnnualMicroOperation::Begin(*city,*state,random,runtime,redraw,{123,false},error);CHECK(work);
    CHECK(work->Advance(costs,notices,error)&&work->Stage()==AnnualMicroStage::NeedsNewspaper);
    CHECK(work->PendingNotice()->id==36&&work->PendingNotice()->parameter==0);
    work->City().xtxt.emplace();(*work->City().xtxt)[23*128+31]=52;
    (*work->City().xmic)[8]=0xca;work->State().settings.eventSuppression=1;work->State().treasury=1500;
    CHECK(work->ResumeAfterCallback(error)&&!work->PendingNotice());
    CHECK(work->Advance(costs,notices,error)&&work->Stage()==AnnualMicroStage::Complete);
    CHECK(std::as_const(*work).State().treasury==500&&(*std::as_const(*work).City().xmic)[9]==0);
    CHECK(state->treasury==0&&(*city->xmic)[9]==50);
    // A renewed record after newspaper must skip lookup/removal entirely.
    work=AnnualMicroOperation::Begin(*city,*state,random,runtime,redraw,{123,false},error);CHECK(work);
    CHECK(work->Advance(costs,notices,error));(*work->City().xmic)[9]=0;work->City().xtxt.reset();
    CHECK(work->ResumeAfterCallback(error)&&work->Advance(costs,notices,error));
    CHECK(work->Stage()==AnnualMicroStage::Complete);
    // Relocation is observed before Center; after Center the selected location
    // and removal decision remain fixed, even if money/settings/age change.
    work=AnnualMicroOperation::Begin(*city,*state,random,runtime,redraw,{123,false},error);CHECK(work);
    CHECK(work->Advance(costs,notices,error));work->City().xtxt.emplace();
    (*work->City().xtxt)[23*128+31]=52;work->State().settings.autoGoto=1;
    CHECK(work->ResumeAfterCallback(error)&&work->Advance(costs,notices,error));
    CHECK(work->Stage()==AnnualMicroStage::NeedsCenter);
    CHECK((*work->PendingLocation())[0]==23&&(*work->PendingLocation())[1]==31);
    work->State().settings.eventSuppression=1;work->State().treasury=100000;(*work->City().xmic)[9]=0;
    work->City().xtxt.emplace();(*work->City().xtxt)[41*128+43]=52;
    CHECK(work->ResumeAfterCallback(error)&&work->Stage()==AnnualMicroStage::NeedsPlantRemoval);
    CHECK((*work->PendingLocation())[0]==23&&(*work->PendingLocation())[1]==31);
    BuildingSizes sizes;sizes.fill(4);CornerMarkers corners;corners.fill(0xf0);
    BuildingCatalog catalog(sizes,corners,std::nullopt);EntityDirtyTables entities;PlantRemovalEnvironment env;
    // Center changed the selected tile to an unsupported route: reject rather
    // than clearing the slot or treating the callback as a successful removal.
    work->City().xbld[23*128+31]=0xd1;
    CHECK(!work->StartPlantRemoval(123,0,env,catalog,entities,error));
    CHECK(work->Stage()==AnnualMicroStage::NeedsPlantRemoval&&(*work->City().xmic)[8]==0xc9);
    // The native locator's packed zero result is a sentinel, including a real
    // matching record at (0,0); it does not select a later match.
    (*city->xtxt)[0]=52;state->settings.newspaperExtra=0;
    work=AnnualMicroOperation::Begin(*city,*state,random,runtime,redraw,{123,false},error);CHECK(work);
    CHECK(work->Advance(costs,notices,error)&&work->Stage()==AnnualMicroStage::Complete);
    CHECK((*std::as_const(*work).City().xmic)[8]==0xc9);
    // D7 recomputes regional counts after callbacks, independently of the
    // annual entry cache retained by the later FB..FE rows.
    (*city->xmic)[16]=0xd7;state->settings.newspaperExtra=1;
    state->census.population=1000;state->buildingTileCounts[0xd7]=1;
    work=AnnualMicroOperation::Begin(*city,*state,random,runtime,redraw,{123,false},error);CHECK(work);
    CHECK(work->Advance(costs,notices,error)&&work->Stage()==AnnualMicroStage::NeedsNewspaper);
    (*work->City().xmic)[9]=0;work->State().buildingTileCounts[0xfe]=2256;
    CHECK(work->ResumeAfterCallback(error)&&work->Advance(costs,notices,error));
    Random expected({7,11,9});expected.Crt();const auto demand=4200+(expected.Crt()&255);
    const auto& output=*std::as_const(*work).City().xmic;
    CHECK(unsigned(output[18])*256+output[19]==demand);
    return 0;
}
int main()
{
    for(unsigned profile=0;profile<2;++profile)if(NativeComposition(profile)!=0)return 1;
    if(CallbackDecisions()!=0)return 1;
    std::string error;auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();
    city->xmic.emplace();city->xtxt.emplace();city->xthg.emplace();state->utilities.emplace();
    (*city->xmic)[8]=0xc9;(*city->xmic)[9]=50;(*city->xmic)[16]=0xe9;(*city->xmic)[24]=0xf4;
    (*city->xtxt)[17*128+29]=52;
    for(int dx=0;dx<4;++dx)for(int dy=0;dy<4;++dy)city->xbld[(17+dx)*128+29-dy]=0xc9;
    state->buildingTileCounts[0xc9]=16;state->buildingTileCounts[0xe9]=10;
    state->utilities->native004B1200=0x12345;state->census.population=3000;
    Random random({7,11,9});AnnualMicroRuntime runtime{123,"USA"};DirtyRedrawRuntime redraw;
    redraw.dirty={0,-1000,0,0};redraw.diagonalBounds={1000,1000,0,0};
    auto work=AnnualMicroOperation::Begin(*city,*state,random,runtime,redraw,{123,false},error);CHECK(work);
    const NoticeInsertionInputs notices{std::nullopt,1,0};
    CHECK(work->Advance(std::nullopt,notices,error)&&work->Stage()==AnnualMicroStage::NeedsPlantRemoval);
    CHECK((*city->xmic)[9]==50&&random.State().crt==11&&city->xbld[17*128+29]==0xc9);
    CHECK(!work->Advance(std::nullopt,notices,error)&&!work->FinishPlantRemoval(error));
    BuildingSizes sizes;sizes.fill(4);CornerMarkers corners;corners.fill(0xf0);BuildingCatalog catalog(sizes,corners,std::nullopt);
    TileDirtyTables tiles;EntityDirtyTables entities;NeighbourNameRecords names{};EntitySpriteTables sprites;
    std::vector<MarkerSpriteMetrics> metrics(1500,{8,8});PlantRemovalResources resources{tiles,entities,names,sprites,metrics};
    PlantRemovalEnvironment env;env.tile.view.clip={-10000,-10000,10000,10000};
    CHECK(!work->StartPlantRemoval(124,0,env,catalog,entities,error));
    CHECK(work->StartPlantRemoval(123,0,env,catalog,entities,error));
    PlantRemovalStepEffects step;
    for(unsigned frame=0;frame<4;++frame){
        CHECK(work->AdvancePlantRemoval(env,resources,step,error)&&step.frame);
        CHECK(work->PendingPlant()->Stage()==PlantRemovalStage::Waiting);
        if(frame==0){
            // All callback writes target the actual child's current owners.
            // Replacing XMIC also checks annual's post-return reacquisition.
            const auto replacement=*work->City().xmic;work->City().xmic.emplace(replacement);
            (*work->City().xmic)[0]=0xab;work->State().utilities->native004B1200=0x9876;
            work->State().census.population=100000;work->State().treasury=777;
            work->Runtime().native004D1794=456;
            CHECK((*city->xmic)[0]==0&&state->census.population==3000&&runtime.native004D1794==123);
        }
        CHECK(!work->FinishPlantRemoval(error)&&work->ResumePlantAfterWait(error));
    }
    CHECK(work->AdvancePlantRemoval(env,resources,step,error)&&step.footprint&&step.redraw);
    CHECK(work->PendingPlant()->Stage()==PlantRemovalStage::Complete);
    // Tag52 is reserved by footprint cleanup: annual's explicit post-call byte
    // clear is still required, rather than assuming the child removed XMIC.
    CHECK((*std::as_const(*work).City().xmic)[8]==0xc9);
    CHECK(work->FinishPlantRemoval(error)&&work->Stage()==AnnualMicroStage::Ready);
    CHECK((*work->City().xmic)[8]==0&&!work->FinishPlantRemoval(error));
    CHECK(work->Advance(std::nullopt,notices,error)&&work->Stage()==AnnualMicroStage::Complete);
    AnnualMicroEffects effects;CHECK(work->Commit(*city,*state,random,runtime,redraw,effects,error));
    CHECK((*city->xmic)[8]==0&&(*city->xmic)[22]==0x98&&(*city->xmic)[23]==0x76);
    CHECK((*city->xmic)[0]==0xab&&state->treasury==777&&runtime.native004D1794==456);
    CHECK((*city->xmic)[28]==0&&(*city->xmic)[29]==60); // entry population/50, not current population
    CHECK(state->buildingTileCounts[0xc9]==0&&state->utilities->native004B1200==0);
    CHECK(effects.draws[1]==4&&effects.removalDraws[1]==144);
    Random expected({7,11,9});for(unsigned i=0;i<148;++i)expected.Crt();CHECK(random.State().crt==expected.State().crt);
    CHECK(!work->Commit(*city,*state,random,runtime,redraw,effects,error));
    // Failure after all real frames and mutation still cannot publish roots.
    (*city->xmic)[8]=0xc9;(*city->xmic)[9]=50;(*city->xtxt)[17*128+29]=52;
    for(int dx=0;dx<4;++dx)for(int dy=0;dy<4;++dy)city->xbld[(17+dx)*128+29-dy]=0xc9;
    state->buildingTileCounts[0xc9]=16;const auto before=random.State().crt;
    work=AnnualMicroOperation::Begin(*city,*state,random,runtime,redraw,{123,false},error);CHECK(work);
    CHECK(work->Advance(std::nullopt,notices,error)&&work->StartPlantRemoval(123,0,env,catalog,entities,error));
    for(unsigned frame=0;frame<4;++frame){
        CHECK(work->AdvancePlantRemoval(env,resources,step,error)&&work->ResumePlantAfterWait(error));
    }
    work->City().xmic.reset();
    CHECK(work->AdvancePlantRemoval(env,resources,step,error));
    CHECK(!work->FinishPlantRemoval(error)&&work->Stage()==AnnualMicroStage::Failed);
    CHECK(!work->Commit(*city,*state,random,runtime,redraw,effects,error));
    CHECK((*city->xmic)[8]==0xc9&&city->xbld[17*128+29]==0xc9&&random.State().crt==before);
    return 0;
}
