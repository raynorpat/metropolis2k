#include "annual_plant_test_driver.h"
#include "sim/Phase0.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "sim/BuildingCatalog.h"
#include "phase0_expected.h"
#include <cstdio>
#include <memory>
#include <utility>
#include <type_traits>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL phase0:%d: %s (%s)\n",__LINE__,#c,error.c_str());return 1;}}while(0)
using namespace sc2k::sim;
int NativePhase0(unsigned profile)
{
    std::string error;auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();
    city->xmic.emplace();city->xtxt.emplace();city->xthg.emplace();state->utilities.emplace();
    unsigned slot=1;for(unsigned kind:{0xc9u,0xe9u,0xf4u,0xd7u,0xd2u,0xd8u})(*city->xmic)[slot++*8]=static_cast<std::uint8_t>(kind);
    (*city->xmic)[9]=50;(*city->xtxt)[17*128+29]=52;
    for(int dx=0;dx<4;++dx)for(int dy=0;dy<4;++dy)city->xbld[(17+dx)*128+29-dy]=0xc9;
    state->buildingTileCounts[0xc9]=state->buildingTileCounts[0xd8]=16;
    state->buildingTileCounts[0xd7]=state->buildingTileCounts[0xd2]=1;
    state->census.population=3000;state->statistics.crime=1000;state->policeStrengthModifier=1;
    state->utilities->native004B1200=0x12345;state->treasury=1000;state->census.scanTotals.fill(37);
    const std::int16_t pattern[]={-2,-1,0,1,2,32767,-32768};SettlementFactors factors;
    for(unsigned i=0;i<16;++i){
        factors[i]=pattern[i%7];auto& a=state->accounts[i];a.amount=(i+1)*3;a.rate=i+2;
        const unsigned bits=i*123456789u+25;a.accrual=bits<=0x7fffffffu?static_cast<int>(bits):-1-static_cast<int>(0xffffffffu-bits);
    }
    state->settlementLatch=profile==0?0:0x80000000u;state->settings.automaticBudget=profile==1||profile==8?1:0;
    state->settings.newspaperSubscription=profile==4?1:0;state->settings.newspaperSelection=2;
    const int target=profile==0?25:profile==4?75:300;
    Phase0Calendar calendar{target,static_cast<std::int16_t>(target/25%12),static_cast<std::int16_t>((target/25%12+1)%12/3),static_cast<std::int16_t>(target/300)};
    Random random({7,11,9});AnnualMicroRuntime annual{0,""};DirtyRedrawRuntime redraw;
    redraw.dirty={0,-1000,0,0};redraw.diagonalBounds={1000,1000,0,0};
    auto work=Phase0Operation::Begin(*city,*state,random,annual,redraw,calendar,error);CHECK(work);
    const NoticeInsertionInputs notices{std::nullopt,1,0};std::vector<unsigned> calls;unsigned waits=0,segments=0;
    while(work->Stage()!=Phase0Stage::Complete){
        CHECK(++segments<100);
        switch(work->Stage()){
        case Phase0Stage::Ready:CHECK(work->Advance(profile==1||profile==8?std::nullopt:std::optional<bool>{profile==2},error));break;
        case Phase0Stage::NeedsTitle:calls.push_back(10);CHECK(work->ResumeAfterCallback(error));break;
        case Phase0Stage::NeedsBudgetPrepare:calls.push_back(20);CHECK(work->ResumeAfterCallback(error));break;
        case Phase0Stage::NeedsBudgetStop:
            calls.push_back(21);if(profile>=5&&profile<=7){auto streams=work->Streams().State();const std::uint16_t seeds[]={2,0x8000,0x8001};streams.feedback=seeds[profile-5];work->Streams()=Random(streams);}
            CHECK(work->ResumeAfterCallback(error));break;
        case Phase0Stage::NeedsBudgetMusic:{
            calls.push_back(22);const unsigned selected[]={10016,10005,10010};CHECK(work->PendingMusic()==(profile>=5&&profile<=7?selected[profile-5]:10002));CHECK(work->ResumeAfterCallback(error));break;
        }
        case Phase0Stage::NeedsBudgetDialog:
            calls.push_back(23);if(profile==4){work->Month()=3;work->Steps()=200;}
            CHECK(work->ResumeAfterCallback(error));break;
        case Phase0Stage::NeedsBudgetFinish:calls.push_back(24);CHECK(work->ResumeAfterCallback(error));break;
        case Phase0Stage::NeedsFinance:{
            CHECK(work->StartFinance(error));auto finance=work->Finance();CHECK(finance.Advance(factors,notices,error));
            if(finance.Stage()==MonthlyFinanceStage::NeedsTitle){
                calls.push_back(1);work->State().treasury=1000;
                CHECK(finance.ResumeAfterCallback(error)&&finance.StartAnnual({123,false},error)&&finance.AdvanceAnnual(std::nullopt,notices,error));
                CHECK(finance.Annual()->Stage()==AnnualMicroStage::NeedsPlantRemoval);
                BuildingSizes sizes;sizes.fill(4);CornerMarkers corners;corners.fill(0xf0);
                BuildingCatalog catalog(sizes,corners,std::nullopt);TileDirtyTables tiles;EntityDirtyTables entities;
                NeighbourNameRecords names{};EntitySpriteTables sprites;std::vector<MarkerSpriteMetrics> metrics(1500,{8,8});
                TerrainReconstructionTables terrain;RemovalResources resources{tiles,entities,names,sprites,metrics,terrain};RemovalEnvironment env;
                env.tile.view.clip={-10000,-10000,10000,10000};CHECK(finance.StartPlantRemoval(123,0,env,catalog,entities,error));OrdinaryRemovalStepEffects step;
                for(unsigned frame=0;frame<4;++frame){
                    CHECK(AdvanceCapturedPlant(finance,env,resources,step,error)&&step.frame);++waits;
                    if(profile==8&&waits==1){work->Month()=7;work->State().settings.newspaperSubscription=1;work->State().census.scanTotals.fill(91);}
                    CHECK(finance.ResumePlantAfterWait(error));
                }
                CHECK(AdvanceCapturedPlant(finance,env,resources,step,error)&&finance.FinishPlantRemoval(error));
                CHECK(finance.AdvanceAnnual(std::nullopt,notices,error)&&finance.FinishAnnual(error)&&finance.Advance(std::nullopt,notices,error));
            }
            CHECK(work->FinishFinance(error));
            if(profile==8)CHECK(work->State().census.scanTotals[0]==91&&work->Month()==7&&work->State().settings.newspaperSubscription==1);
            break;
        }
        case Phase0Stage::NeedsNewspaperConstruct:calls.push_back(30);work->State().settings.newspaperSelection=0xffff;CHECK(work->ResumeAfterCallback(error));break;
        case Phase0Stage::NeedsNewspaperShow:calls.push_back(31);CHECK(work->PendingNewspaperSelection()==-1);work->Month()=7;work->Steps()=225;CHECK(work->ResumeAfterCallback(error));break;
        case Phase0Stage::NeedsNewspaperDestroy:calls.push_back(32);work->Steps()=300;CHECK(work->ResumeAfterCallback(error));break;
        default:CHECK(false);
        }
    }
    CHECK(state->census.scanTotals[0]==37&&calendar.steps==target);Phase0Effects effects;
    CHECK(work->Commit(*city,*state,random,annual,redraw,calendar,effects,error));
    unsigned hash=2166136261u;
    const auto add=[&](unsigned value,unsigned bytes=4){for(unsigned i=0;i<bytes;++i)hash=(hash^((value>>(i*8))&255))*16777619u;};
    for(unsigned row=0;row<150;++row){const auto* p=city->xmic->data()+row*8;add(p[0],1);add(p[1],1);for(unsigned offset=2;offset<8;offset+=2){add(p[offset+1],1);add(p[offset],1);}}
    for(auto v:city->xbld)add(v,1);for(auto v:*city->xtxt)add(v,1);for(auto v:state->buildingTileCounts)add(v,2);
    for(auto v:{random.State().crt,state->census.population,static_cast<unsigned>(state->treasury),state->feedback.native004B20C4,state->utilities->native004B1200})add(v);
    add(state->policeStrengthModifier,2);add(state->feedback.native004B3030,2);
    const auto& finance=effects.finance;add(finance.annual.draws[1]+finance.annual.removalDraws[1]+finance.ledger.crtDraws);add(waits);add(static_cast<unsigned>(finance.annual.notices.size()));
    for(const auto& n:finance.annual.notices){add(n.id);add(n.parameter);}
    for(const auto& a:state->accounts){for(auto v:a.amountHistory)add(v);for(auto v:a.rateHistory)add(v);add(a.amount);add(a.rate);add(a.accrual);}
    add(calendar.month,2);for(auto v:{state->settlementLatch,state->settings.automaticBudget,state->settings.policies,unsigned(random.State().feedback),random.State().game})add(v);
    for(const auto& n:state->messages.notices){for(auto v:n.words)add(v,2);for(auto v:n.bytes)add(v,1);}
    add(static_cast<unsigned>(calls.size()));for(auto v:calls)add(v);
    for(auto v:state->census.scanTotals)add(v);add(calendar.steps);add(calendar.season,2);add(calendar.elapsedYears,2);add(effects.music.has_value());add(effects.music.value_or(0));
    if(hash!=Phase0Expected[profile])std::fprintf(stderr,"phase0 profile%u actual %08X expected %08X\n",profile,hash,Phase0Expected[profile]);
    CHECK(hash==Phase0Expected[profile]);return 0;
}
int main()
{
    for(unsigned profile=0;profile<9;++profile)if(NativePhase0(profile)!=0)return 1;
    std::string error;auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();
    state->settings.eventSuppression=1;state->census.scanTotals.fill(37);
    Random random({7,11,9});AnnualMicroRuntime annual{0,"USA"};DirtyRedrawRuntime redraw;
    const std::array<std::uint32_t,8> emptyScan{};
    Phase0Calendar calendar{25,1,0,0};const NoticeInsertionInputs notices{std::nullopt,1,0};
    auto work=Phase0Operation::Begin(*city,*state,random,annual,redraw,calendar,error);CHECK(work);
    CHECK(work->Advance(std::nullopt,error)&&work->Stage()==Phase0Stage::NeedsTitle);
    CHECK(work->ResumeAfterCallback(error)&&work->Advance(std::nullopt,error));
    CHECK(work->Stage()==Phase0Stage::NeedsFinance&&work->StartFinance(error));
    auto finance=work->Finance();CHECK(finance.Advance(std::nullopt,notices,error));
    CHECK(work->FinishFinance(error)&&work->Advance(std::nullopt,error)&&work->Stage()==Phase0Stage::Complete);
    CHECK(state->census.scanTotals[0]==37);Phase0Effects effects;
    CHECK(work->Commit(*city,*state,random,annual,redraw,calendar,effects,error));
    CHECK(state->census.scanTotals==emptyScan&&calendar.month==1);
    // Title can enable the budget gate. Modal callbacks and the numeric music
    // draw run in source order; the post-finance month selects the newspaper.
    calendar={75,3,1,0};state->settings.newspaperSubscription=1;state->settings.newspaperSelection=2;
    state->census.scanTotals.fill(99);
    work=Phase0Operation::Begin(*city,*state,random,annual,redraw,calendar,error);CHECK(work);
    CHECK(work->Advance(std::nullopt,error));work->State().settlementLatch=1;
    CHECK(work->ResumeAfterCallback(error));CHECK(!work->Advance(std::nullopt,error));
    CHECK(work->Advance(false,error)&&work->Stage()==Phase0Stage::NeedsBudgetPrepare);
    CHECK(work->ResumeAfterCallback(error)&&work->Stage()==Phase0Stage::NeedsBudgetStop);
    Random expected(random.State());const unsigned music[]={10016,10005,10002,10010};
    const auto selected=music[expected.Feedback(4)];
    CHECK(work->ResumeAfterCallback(error)&&work->Stage()==Phase0Stage::NeedsBudgetMusic);
    CHECK(work->PendingMusic()==selected&&work->Streams().State().feedback==expected.State().feedback);
    CHECK(work->ResumeAfterCallback(error)&&work->Stage()==Phase0Stage::NeedsBudgetDialog);
    work->Steps()=200;work->Month()=3;
    CHECK(work->ResumeAfterCallback(error)&&work->Stage()==Phase0Stage::NeedsBudgetFinish);
    CHECK(work->ResumeAfterCallback(error)&&work->Stage()==Phase0Stage::NeedsFinance);
    CHECK(work->StartFinance(error)&&work->Finance().Advance(std::nullopt,notices,error));
    CHECK(work->FinishFinance(error)&&work->Advance(std::nullopt,error));
    CHECK(work->Stage()==Phase0Stage::NeedsNewspaperConstruct);
    work->State().settings.newspaperSelection=0xffff;
    CHECK(work->ResumeAfterCallback(error)&&work->PendingNewspaperSelection()==-1);
    CHECK(work->Stage()==Phase0Stage::NeedsNewspaperShow);
    work->Month()=7;work->Steps()=225;
    CHECK(work->ResumeAfterCallback(error)&&work->Stage()==Phase0Stage::NeedsNewspaperDestroy);
    work->Steps()=300;
    CHECK(work->ResumeAfterCallback(error)&&work->Advance(std::nullopt,error));
    CHECK(work->Commit(*city,*state,random,annual,redraw,calendar,effects,error));
    CHECK(calendar.month==0&&calendar.season==0&&calendar.elapsedYears==1&&calendar.steps==300);
    CHECK(state->census.scanTotals==emptyScan&&effects.budgetFeedbackDraws==1);
    CHECK(!work->Commit(*city,*state,random,annual,redraw,calendar,effects,error));
    return 0;
}
