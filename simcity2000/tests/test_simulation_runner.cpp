#include "tools/SimulationRunner.h"
#include "tools/GameplayEncoding.h"
#include "tools/HeadlessSimulationHost.h"
#include <algorithm>
#include <climits>
#include <cstdio>
#include <memory>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL runner:%d: %s (%s)\n",__LINE__,#c,error.c_str());return 1;}}while(0)
using namespace sc2k::sim;
using namespace sc2k::tools;
void Word(CityModel& city,unsigned index,std::uint32_t value){for(int b=3;b>=0;--b){city.misc[index*4+b]=static_cast<std::uint8_t>(value);value>>=8;}}
std::unique_ptr<CityModel> City(unsigned steps=274){
    auto c=std::make_unique<CityModel>();Word(*c,0,0x122);Word(*c,3,1950);Word(*c,4,steps);Word(*c,5,1000000);Word(*c,7,1);Word(*c,1019,4);Word(*c,1020,1);Word(*c,25,6);Word(*c,26,15);Word(*c,912,4);
    c->xtrf.emplace();c->xplt.emplace();c->xval.emplace();c->xcrm.emplace();c->xplc.emplace();c->xfir.emplace();c->xpop.emplace();c->xrog.emplace();c->xmic.emplace();c->xthg.emplace();c->xtxt.emplace();c->xund.emplace();return c;
}
SimulationRunRequest Request(unsigned ticks){
    SimulationRunRequest r;r.ticks=ticks;r.buildIdentity="synthetic-runner-test-v1";
    r.artifacts={{"city",std::string(64,'0')},{"sprites-special",std::string(64,'1')},{"sprites-large",std::string(64,'2')},{"sprites-smallmed",std::string(64,'3')}};return r;
}
void Script(SimulationRunRequest& r,std::initializer_list<DecisionRecord> records){r.decisions=DecisionScript{records};r.artifacts["decision-script"]=std::string(64,'4');}
std::optional<CanonicalBytes> Reference(const CityModel& city,const HeadlessNumericProfile& profile,unsigned ticks,std::optional<std::uint32_t> answer,std::string& error){
    SimulationSession s;if(!s.Load(city,profile.Inputs(),error))return std::nullopt;
    HeadlessSimulationHost host(profile.Environment());Phase0CallbackDriver driver(s,host);s.SetSpeed(Speed::Swallow);if(ticks)s.Heartbeat();
    for(unsigned tick=0;tick<ticks;++tick){auto next=driver.Advance();unsigned guard=0;
        while(next&&(next->status==AdvanceStatus::NeedsCallback||next->status==AdvanceStatus::NeedsDecision)&&++guard<200){
            if(next->decision){if(!answer||!s.ResolveDecision(next->decision->id,*answer,error))return std::nullopt;}
            else if(driver.DispatchPending(error)!=Phase0DispatchStatus::Handled)return std::nullopt;
            next=driver.Advance();
        }
        if(!next||!next->completed){error=next?next->error:"driver replaced root";return std::nullopt;}
    }
    return EncodeSessionGameplay(s,error);
}
int main(){try{
    std::string error;HeadlessNumericProfile profile({7,11,9},std::vector<MarkerSpriteMetrics>(1500,{8,8}),std::uint8_t{0});auto city=City();
    auto invalid=Request(0);invalid.ticks=0xffffffffu;CHECK(!RunSimulation(*city,profile,invalid,error)&&!error.empty());
    if(!CompiledTableManifestSha256()){CHECK(!RunSimulation(*city,profile,Request(0),error)&&!error.empty());std::puts("SKIP table-backed runner trajectories: compiled original tables unavailable");return 0;}
    for(unsigned count:{0u,1u,25u}){
        const auto run=RunSimulation(*city,profile,Request(count),error);
        if(!run||run->outcome!=ReportOutcome::RequestedComplete)std::fprintf(stderr,"requested %u: outcome=%u completed=%u reason=%s\n",count,run?static_cast<unsigned>(run->outcome):99,run?run->completed:0,run?run->stopReason.c_str():error.c_str());
        CHECK(run&&run->outcome==ReportOutcome::RequestedComplete&&run->completed==count&&run->requested==count&&!run->attempt);
        const auto state=DecodeGameplayState(run->gameplay,error);CHECK(state&&state->calendar.steps==274+count);
        CHECK(run->initialRandom.game==7&&run->initialRandom.crt==11&&run->initialRandom.feedback==9);
        CHECK(run->configuration.at("policy")==HeadlessNumericProfile::Policy&&run->artifacts.at("table-manifest")==*CompiledTableManifestSha256());
        CHECK(SerializeSimulationReport(*run,error));
        CHECK(run->metadata.at("heartbeats")==std::to_string(count?1:0));
        const auto reference=Reference(*city,profile,count,std::nullopt,error);CHECK(reference&&*reference==run->gameplay);
    }
    // Preserve the native zero-divisor failure; never relabel 24 ticks as25.
    auto invalidEventCity=City();Word(*invalidEventCity,7,0);
    auto eventPrefix=RunSimulation(*invalidEventCity,profile,Request(24),error);
    auto eventFailure=RunSimulation(*invalidEventCity,profile,Request(25),error);
    CHECK(eventPrefix&&eventFailure&&eventFailure->outcome==ReportOutcome::Failed&&eventFailure->completed==24&&eventFailure->attempt->step==299&&eventFailure->gameplay==eventPrefix->gameplay);
    CHECK(eventFailure->stopReason=="Event selection reached a zero native divisor");
    auto normal=RunSimulation(*city,profile,Request(25),error);auto noTrace=Request(25);noTrace.traceLimit=0;
    auto bounded=RunSimulation(*city,profile,noTrace,error);CHECK(normal&&bounded&&bounded->trace.empty()&&bounded->traceTotal>0&&normal->gameplay==bounded->gameplay);
    const auto a=SerializeSimulationReport(*normal,error),b=SerializeSimulationReport(*bounded,error);CHECK(a&&b&&CompareSimulationReports(*a,*b,error)==ReportComparison::Equal);
    CHECK(normal->traceTotal==normal->trace.size()&&bounded->traceTotal==normal->traceTotal);
    CHECK(normal->trace.size()>=32);
    for(unsigned cap:{1u,2u,8u,32u}){
        auto limited=Request(25);limited.traceLimit=cap;const auto run=RunSimulation(*city,profile,limited,error);
        CHECK(run&&run->traceTotal==normal->traceTotal&&run->trace==std::vector<std::string>(normal->trace.begin(),normal->trace.begin()+cap));
    }
    const auto phase23=std::find(normal->trace.begin(),normal->trace.end(),"tick.commit:298:23");
    CHECK(phase23!=normal->trace.end()&&normal->trace.end()-phase23>=5);
    CHECK(phase23[1]=="phase23.panel:128"&&phase23[2]=="phase23.panel:160"&&phase23[3]=="phase23.panel:152"&&phase23[4]=="tick.commit:299:24");
    // More than one callback still commits and counts exactly one tick.
    city=City(74);Word(*city,911,1);Word(*city,1020,0);Word(*city,1025,1);
    auto callbacks=RunSimulation(*city,profile,Request(1),error);CHECK(callbacks&&callbacks->completed==1&&callbacks->traceTotal>1);
    auto reference=Reference(*city,profile,1,std::nullopt,error);CHECK(reference&&*reference==callbacks->gameplay);
    // Phase22 actual decision suspension, matching answer, and numerical rollback.
    city=City(21);Word(*city,8,3);Word(*city,1035,(*OriginalMilestoneThresholds())[3]+1);city->xbld.fill(6);city->altm.fill(10);
    auto missing=RunSimulation(*city,profile,Request(1),error);CHECK(missing&&missing->outcome==ReportOutcome::NeedsDecision&&missing->completed==0&&missing->attempt->decisionId&&missing->attempt->step==22);
    auto future=Request(1);Script(future,{{47,7}});auto mismatch=RunSimulation(*city,profile,future,error);CHECK(mismatch&&mismatch->outcome==ReportOutcome::NeedsDecision&&mismatch->gameplay==missing->gameplay);
    auto matched=Request(1);Script(matched,{{22,7}});auto resolved=RunSimulation(*city,profile,matched,error);
    CHECK(resolved&&resolved->outcome==ReportOutcome::RequestedComplete&&resolved->completed==1&&resolved->configuration.at("decisions.consumed")=="22:7"&&resolved->configuration.at("decisions.remaining.count")=="0");
    reference=Reference(*city,profile,1,7,error);CHECK(reference&&*reference==resolved->gameplay);
    city->xund.reset();Script(matched,{{22,6}});auto rejected=RunSimulation(*city,profile,matched,error);
    CHECK(rejected&&rejected->outcome==ReportOutcome::Failed&&rejected->completed==0&&rejected->configuration.at("decisions.consumed")=="22:6");
    CHECK(rejected->attempt->decisionId&&rejected->attempt->pendingKind=="special-area-offer");
    auto initial=RunSimulation(*city,profile,Request(0),error);CHECK(initial&&initial->gameplay==rejected->gameplay);
    // Detect stale/missed/unused entries at the exact committed boundary.
    city=City(22);auto stale=Request(1);Script(stale,{{22,7}});auto staleRun=RunSimulation(*city,profile,stale,error);CHECK(staleRun&&staleRun->outcome==ReportOutcome::Failed&&staleRun->completed==0&&staleRun->attempt->hostBoundary&&staleRun->attempt->step==22);
    auto missed=Request(2);Script(missed,{{23,7}});auto missedRun=RunSimulation(*city,profile,missed,error);CHECK(missedRun&&missedRun->outcome==ReportOutcome::Failed&&missedRun->completed==1&&missedRun->attempt->hostBoundary&&missedRun->attempt->step==23);
    for(unsigned count:{0u,1u}){auto unused=Request(count);Script(unused,{{100,7}});auto run=RunSimulation(*city,profile,unused,error);CHECK(run&&run->outcome==ReportOutcome::Failed&&run->completed==count&&run->attempt->hostBoundary);}
    auto duplicate=Request(0);Script(duplicate,{{22,7},{22,0}});CHECK(!RunSimulation(*city,profile,duplicate,error));
    auto emptyScript=Request(0);Script(emptyScript,{});CHECK(RunSimulation(*city,profile,emptyScript,error));emptyScript.artifacts.erase("decision-script");CHECK(!RunSimulation(*city,profile,emptyScript,error));
    // A stopping tick wins even when it meets the requested count exactly.
    city=City(21);Word(*city,5,static_cast<std::uint32_t>(-100001));
    auto terminal=Request(1);Script(terminal,{{100,7}});auto ending=RunSimulation(*city,profile,terminal,error);
    CHECK(ending&&ending->outcome==ReportOutcome::Terminal&&ending->completed==1&&ending->attempt->completed&&ending->attempt->stopCode==2&&ending->configuration.at("decisions.remaining.count")=="1");
    city=City(INT_MAX);auto clock=Request(1);Script(clock,{{0,7}});auto limit=RunSimulation(*city,profile,clock,error);CHECK(limit&&limit->outcome==ReportOutcome::ClockLimit&&limit->completed==0&&limit->attempt->step==INT_MAX);
    auto zeroLimit=RunSimulation(*city,profile,Request(0),error);CHECK(zeroLimit&&zeroLimit->outcome==ReportOutcome::RequestedComplete);
    // A reached missing root byte fails after the prior tick, with rollback.
    city=City(1);city->xbit.fill(0x80);city->xbld[1]=0xc9;city->xbld[0]=0x70;city->xzon[0]=0x82;city->xbld[128]=0x1d;
    HeadlessNumericProfile absent({7,11,9},std::vector<MarkerSpriteMetrics>(1500,{8,8}),std::nullopt);
    auto prefix=RunSimulation(*city,absent,Request(1),error),root=RunSimulation(*city,absent,Request(3),error);
    CHECK(prefix&&root&&root->outcome==ReportOutcome::MissingInput&&root->completed==1&&root->attempt->step==3&&root->gameplay==prefix->gameplay);
    auto rootZero=RunSimulation(*city,profile,Request(3),error);CHECK(rootZero&&rootZero->outcome==ReportOutcome::RequestedComplete);
    invalid=Request(0);invalid.artifacts["table-manifest"]=std::string(64,'f');CHECK(!RunSimulation(*city,profile,invalid,error));
    return 0;
}catch(const std::exception& e){std::fprintf(stderr,"runner test exception: %s\n",e.what());return 1;}}
