#include "annual_plant_test_driver.h"
#include <stdexcept>
#include "sim/MonthlyFinance.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "sim/BuildingCatalog.h"
#include "monthly_finance_expected.h"
#include <cstdio>
#include <memory>
#include <utility>
#include <type_traits>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL monthly finance:%d: %s (%s)\n",__LINE__,#c,error.c_str());return 1;}}while(0)
using namespace sc2k::sim;
static_assert(std::is_same_v<decltype(std::declval<MonthlyFinanceOperation&>().Annual()),const AnnualMicroOperation*>);
int NativeFinance(unsigned profile)
{
    std::string error;auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();
    city->xmic.emplace();city->xtxt.emplace();city->xthg.emplace();state->utilities.emplace();
    unsigned slot=1;for(unsigned kind:{0xc9u,0xe9u,0xf4u,0xd7u,0xd2u,0xd8u})(*city->xmic)[slot++*8]=static_cast<std::uint8_t>(kind);
    (*city->xmic)[9]=50;(*city->xtxt)[17*128+29]=52;
    for(int dx=0;dx<4;++dx)for(int dy=0;dy<4;++dy)city->xbld[(17+dx)*128+29-dy]=0xc9;
    state->buildingTileCounts[0xc9]=state->buildingTileCounts[0xd8]=16;
    state->buildingTileCounts[0xd7]=state->buildingTileCounts[0xd2]=1;
    state->census.population=3000;state->statistics.crime=1000;state->policeStrengthModifier=1;
    state->utilities->native004B1200=0x12345;state->treasury=1000;
    const std::int16_t pattern[]={-2,-1,0,1,2,32767,-32768};SettlementFactors factors;
    for(unsigned i=0;i<16;++i){
        factors[i]=pattern[i%7];auto& a=state->accounts[i];a.amount=(i+1)*3;a.rate=i+2;
        const unsigned bits=i*123456789u+25;a.accrual=bits<=0x7fffffffu?static_cast<int>(bits):-1-static_cast<int>(0xffffffffu-bits);
    }
    if(profile==9){factors.fill(1);for(auto& a:state->accounts)a.accrual=0;state->accounts[0].accrual=1200;state->treasury=2147483647;}
    state->settlementLatch=profile==1?0:0x80000000u;std::int16_t month=profile==0?1:0;
    AnnualMicroRuntime runtime{0,""};DirtyRedrawRuntime redraw;Random random({7,11,9});
    redraw.dirty={0,-1000,0,0};redraw.diagonalBounds={1000,1000,0,0};
    auto work=MonthlyFinanceOperation::Begin(*city,*state,random,runtime,redraw,month);
    const NoticeInsertionInputs notices{std::nullopt,1,0};CHECK(work->Advance(factors,notices,error));
    if(profile==9)CHECK(static_cast<unsigned>(work->State().treasury)==2147483747u);
    std::vector<unsigned> callbacks;unsigned waits=0;
    if(work->Stage()==MonthlyFinanceStage::NeedsTitle){
        callbacks.push_back(1);
        if(profile==3||profile==7||profile==8){work->State().treasury=-10;work->State().settings.automaticBudget=0x80000000u;}
        if(profile==4){work->Month()=3;work->State().settlementLatch=7;work->State().treasury=1000;}
        if(profile==5)(*work->City().xmic)[9]=0;
        CHECK(work->ResumeAfterCallback(error));const unsigned receiver=profile==4?456:123;
        CHECK(work->StartAnnual({receiver,false},error)&&work->AdvanceAnnual(std::nullopt,notices,error));
        if(work->Annual()->Stage()==AnnualMicroStage::NeedsPlantRemoval){
            BuildingSizes sizes;sizes.fill(4);CornerMarkers corners;corners.fill(0xf0);
            BuildingCatalog catalog(sizes,corners,std::nullopt);TileDirtyTables tiles;EntityDirtyTables entities;
            NeighbourNameRecords names{};EntitySpriteTables sprites;std::vector<MarkerSpriteMetrics> metrics(1500,{8,8});
            TerrainReconstructionTables terrain;RemovalResources resources{tiles,entities,names,sprites,metrics,terrain};RemovalEnvironment env;
            env.tile.view.clip={-10000,-10000,10000,10000};
            if(profile==4)CHECK(!work->StartPlantRemoval(123,0,env,catalog,entities,error));
            CHECK(work->StartPlantRemoval(receiver,0,env,catalog,entities,error));bool denied=false;try{work->Month();}catch(const std::logic_error&){denied=true;}CHECK(denied);OrdinaryRemovalStepEffects step;
            for(unsigned frame=0;frame<4;++frame){
                CHECK(AdvanceCapturedPlant(*work,env,resources,step,error)&&step.frame);++waits;
                if(profile==4&&waits==1)work->Month()=11;
                if(profile==6&&waits==1){work->State().treasury=-10;work->State().settings.automaticBudget=0x80000000u;}
                if(profile==7&&waits==1){work->State().treasury=1000;work->State().settings.automaticBudget=0;}
                CHECK(work->ResumePlantAfterWait(error));
            }
            CHECK(AdvanceCapturedPlant(*work,env,resources,step,error)&&work->FinishPlantRemoval(error));
            CHECK(work->AdvanceAnnual(std::nullopt,notices,error));
        }
        CHECK(work->FinishAnnual(error)&&work->Advance(std::nullopt,notices,error));
        if(work->Stage()==MonthlyFinanceStage::NeedsDisableAutoBudget){
            callbacks.push_back(2);
            if(profile==3||profile==8){work->State().treasury=1000;work->State().settings.automaticBudget=99;}
            CHECK(work->ResumeAfterCallback(error)&&work->State().settings.automaticBudget==0);
            callbacks.push_back(3);if(profile==3||profile==8)work->State().settings.automaticBudget=2;
            CHECK(work->ResumeAfterCallback(error));callbacks.push_back(0x124);
            if(profile==3||profile==8){work->Month()=11;work->State().accounts[0].amount=11;work->State().accounts[0].rate=13;}
            if(profile==8){work->Streams()=Random({7,3,9});work->State().treasury=2147483647;work->State().settings.eventSuppression=0;}
            CHECK(work->ResumeAfterCallback(error));
            const NoticeInsertionInputs fresh{profile==8?std::optional<NoticePriorities>{NoticePriorities{}}:std::nullopt,profile==8?0u:1u,0};
            CHECK(work->Advance(std::nullopt,fresh,error));
        }
    }
    MonthlyFinanceEffects effects;CHECK(work->Commit(*city,*state,random,runtime,redraw,month,effects,error));
    unsigned hash=2166136261u;
    const auto add=[&](unsigned value,unsigned bytes=4){for(unsigned i=0;i<bytes;++i)hash=(hash^((value>>(i*8))&255))*16777619u;};
    for(unsigned row=0;row<150;++row){const auto* p=city->xmic->data()+row*8;add(p[0],1);add(p[1],1);
        for(unsigned offset=2;offset<8;offset+=2){add(p[offset+1],1);add(p[offset],1);}}
    for(auto v:city->xbld)add(v,1);for(auto v:*city->xtxt)add(v,1);for(auto v:state->buildingTileCounts)add(v,2);
    for(auto v:{random.State().crt,state->census.population,static_cast<unsigned>(state->treasury),state->feedback.native004B20C4,state->utilities->native004B1200})add(v);
    add(state->policeStrengthModifier,2);add(state->feedback.native004B3030,2);
    auto invocations=effects.annual.notices;if(effects.ledger.selectedPolicy)invocations.push_back({41,*effects.ledger.selectedPolicy});
    add(effects.annual.draws[1]+effects.annual.removalDraws[1]+effects.ledger.crtDraws);add(waits);add(static_cast<unsigned>(invocations.size()));
    for(const auto& n:invocations){add(n.id);add(n.parameter);}
    for(const auto& a:state->accounts){for(auto v:a.amountHistory)add(v);for(auto v:a.rateHistory)add(v);add(a.amount);add(a.rate);add(a.accrual);}
    add(month,2);for(auto v:{state->settlementLatch,state->settings.automaticBudget,state->settings.policies,unsigned(random.State().feedback),random.State().game})add(v);
    for(const auto& n:state->messages.notices){for(auto v:n.words)add(v,2);for(auto v:n.bytes)add(v,1);}
    add(static_cast<unsigned>(callbacks.size()));for(auto v:callbacks)add(v);
    if(hash!=MonthlyFinanceExpected[profile])std::fprintf(stderr,"finance%u actual %08X expected %08X\n",profile,hash,MonthlyFinanceExpected[profile]);
    CHECK(hash==MonthlyFinanceExpected[profile]);return 0;
}
int main()
{
    for(unsigned profile=0;profile<10;++profile)if(NativeFinance(profile)!=0)return 1;
    std::string error;auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();
    city->xmic.emplace();city->xtxt.emplace();state->utilities.emplace();
    state->settings.eventSuppression=1;state->settlementLatch=0x80000000u;
    state->accounts[0].accrual=25;state->accounts[1].accrual=-25;state->accounts[2].accrual=999;
    state->accounts[0].amount=3;state->accounts[0].rate=7;
    SettlementFactors factors{};factors[0]=1;factors[1]=-1;
    Random random({7,11,9});AnnualMicroRuntime runtime{0,"USA"};DirtyRedrawRuntime redraw;std::int16_t month=1;
    const NoticeInsertionInputs notices{std::nullopt,1,0};MonthlyFinanceEffects effects;
    // A non-January invocation must not demand settlement resources or XMIC.
    city->xmic.reset();auto work=MonthlyFinanceOperation::Begin(*city,*state,random,runtime,redraw,month);
    CHECK(work->Advance(std::nullopt,notices,error)&&work->Stage()==MonthlyFinanceStage::Complete);
    CHECK(work->Commit(*city,*state,random,runtime,redraw,month,effects,error));
    CHECK(state->settlementLatch==0x80000000u&&state->accounts[0].accrual==46&&!effects.settled);
    city->xmic.emplace();state->accounts[0].accrual=25;month=0;
    work=MonthlyFinanceOperation::Begin(*city,*state,random,runtime,redraw,month);
    CHECK(!work->Advance(std::nullopt,notices,error));CHECK(state->accounts[0].accrual==25);
    work=MonthlyFinanceOperation::Begin(*city,*state,random,runtime,redraw,month);
    CHECK(work->Advance(factors,notices,error)&&work->Stage()==MonthlyFinanceStage::NeedsTitle);
    CHECK(work->State().treasury==4&&work->State().settlementLatch==0);
    for(const auto& a:work->State().accounts)CHECK(a.accrual==0);
    CHECK(state->treasury==0&&state->settlementLatch==0x80000000u);
    CHECK(!work->FinishAnnual(error)&&!work->Commit(*city,*state,random,runtime,redraw,month,effects,error));
    // Title callback edits are visible to the actual annual child; the selected
    // January branch remains selected even if month/latch then change.
    work->Month()=3;work->State().treasury=-10;work->State().settings.automaticBudget=0x80000000u;
    (*work->City().xmic)[8]=0xe9;work->State().utilities->native004B1200=0x12345;
    CHECK(work->ResumeAfterCallback(error)&&work->Stage()==MonthlyFinanceStage::NeedsAnnual);
    CHECK(work->StartAnnual({123,false},error));
    CHECK(work->AdvanceAnnual(std::nullopt,notices,error));
    CHECK(work->FinishAnnual(error));
    CHECK((*work->City().xmic)[14]==0x23&&(*work->City().xmic)[15]==0x45);
    CHECK(work->Advance(std::nullopt,notices,error)&&work->Stage()==MonthlyFinanceStage::NeedsDisableAutoBudget);
    // Once selected, menu completion clears the current setting even if the
    // menu callback changes treasury and the setting again.
    work->State().treasury=1000;work->State().settings.automaticBudget=99;
    CHECK(work->ResumeAfterCallback(error)&&work->State().settings.automaticBudget==0);
    CHECK(work->Stage()==MonthlyFinanceStage::NeedsRefreshViews);
    work->State().settings.automaticBudget=2;
    CHECK(work->ResumeAfterCallback(error)&&work->Stage()==MonthlyFinanceStage::NeedsLowFundsMessage);
    work->Month()=11;work->State().accounts[0].amount=11;work->State().accounts[0].rate=13;
    CHECK(work->ResumeAfterCallback(error)&&work->Advance(std::nullopt,notices,error));
    CHECK(work->Stage()==MonthlyFinanceStage::Complete);
    CHECK(work->Commit(*city,*state,random,runtime,redraw,month,effects,error));
    CHECK(state->accounts[0].amountHistory[11]==11&&state->accounts[0].accrual==143);
    CHECK(state->treasury==1000&&state->settings.automaticBudget==2&&state->settlementLatch==1&&effects.settled);
    CHECK(!work->Commit(*city,*state,random,runtime,redraw,month,effects,error));
    // The ledger receives new insertion inputs after callbacks. A late reached
    // missing table cannot publish earlier settlement or actual annual changes.
    state->settlementLatch=1;month=0;const auto oldCrt=random.State().crt;
    const auto oldCash=state->treasury;const auto oldAccrual=state->accounts[0].accrual;
    work=MonthlyFinanceOperation::Begin(*city,*state,random,runtime,redraw,month);
    CHECK(work->Advance(factors,notices,error));work->State().treasury=-1;work->State().settings.automaticBudget=1;
    CHECK(work->ResumeAfterCallback(error)&&work->StartAnnual({123,false},error));
    CHECK(work->AdvanceAnnual(std::nullopt,notices,error)&&work->FinishAnnual(error));
    CHECK(work->Advance(std::nullopt,notices,error)&&work->ResumeAfterCallback(error));
    CHECK(work->ResumeAfterCallback(error)&&work->Stage()==MonthlyFinanceStage::NeedsLowFundsMessage);
    work->State().treasury=2147483647;work->State().settings.eventSuppression=0;work->Streams()=Random({7,3,9});
    CHECK(work->ResumeAfterCallback(error));const NoticeInsertionInputs missing{std::nullopt,0,0};
    CHECK(!work->Advance(std::nullopt,missing,error)&&work->Stage()==MonthlyFinanceStage::Failed);
    CHECK(!work->Commit(*city,*state,random,runtime,redraw,month,effects,error));
    CHECK(state->treasury==oldCash&&state->accounts[0].accrual==oldAccrual&&state->settlementLatch==1&&random.State().crt==oldCrt&&month==0);
    CHECK(OriginalSettlementFactors().has_value()==OriginalGraphMinima().has_value());
    return 0;
}
