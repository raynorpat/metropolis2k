#include "tools/SimulationReport.h"
#include "tools/GameplayEncoding.h"
#include <cstdio>
#include <climits>
#include <functional>
#include <memory>
#define CHECK(c) do { if (!(c)) { std::fprintf(stderr,"FAIL report:%d: %s (%s)\n",__LINE__,#c,error.c_str()); return 1; } } while(0)
using namespace sc2k::tools;
int main(int argc,char** argv)
{
    std::string error;
    auto state=std::make_unique<DecodedGameplayState>();
    state->state.census.population=12345;state->state.treasury=-123;
    state->city.xpop.emplace().back()=91;
    SimulationReport report;
    report.engineContract="m1-session-25phase-v1";report.buildIdentity="synthetic-build";report.policy="synthetic-policy";
    report.artifacts={{"city",std::string(64,'a')},{"table-manifest",std::string(64,'b')}};
    report.configuration={{"annual.locale","USA"},{"root-cost","0"}};
    report.metadata={{"city-path","city folder/\xe5\x9f\x8e\xe5\xb8\x82.sc2"},{"speed","5"}};
    report.metadata["escaping"]=std::string(1,char{34})+char{92}+char{10}+char{0};
    report.start=state->calendar;report.initialRandom=state->random;
    report.gameplay=EncodeGameplayState(state->View());
    auto json=SerializeSimulationReport(report,error);CHECK(json && error.empty());
    CHECK(json->find("\"population\": 12345")!=std::string::npos);
    CHECK(json->find("\"treasury\": -123")!=std::string::npos);
    if(argc==2&&std::string(argv[1])=="--emit-fixture"){
        CHECK(std::fwrite(json->data(),1,json->size(),stdout)==json->size());return 0;
    }
    auto parsed=ParseSimulationReport(*json,error);CHECK(parsed && error.empty());
    CHECK(parsed->gameplay==report.gameplay && parsed->metadata==report.metadata);
    CHECK(SerializeSimulationReport(*parsed,error)==json);
    CHECK(CompareSimulationReports(*json,*json,error)==ReportComparison::Equal && error.empty());
    const auto changedJson=[&](const std::function<void(SimulationReport&)>& edit){auto changed=report;edit(changed);return SerializeSimulationReport(changed,error);};
    auto diagnostic=changedJson([](auto& r){r.metadata["speed"]="2";r.traceLimit=1;r.traceTotal=2;r.trace={"one event"};});
    CHECK(diagnostic && diagnostic!=json);
    CHECK(CompareSimulationReports(*json,*diagnostic,error)==ReportComparison::Equal);
    for(const std::function<void(SimulationReport&)> edit:std::initializer_list<std::function<void(SimulationReport&)>>{
        [](auto& r){r.configuration["root-cost"]="165";},
        [](auto& r){r.artifacts["city"]=std::string(64,'c');},
        [](auto& r){r.engineContract="changed-contract";},
        [](auto& r){r.buildIdentity="changed-build";},
        [](auto& r){r.policy="changed-policy";},
        [](auto& r){r.initialRandom.game=7;},
        [](auto& r){r.outcome=ReportOutcome::Failed;r.stopReason="unused script entry";r.attempt.emplace();r.attempt->hostBoundary=true;}
    }) {
        auto other=changedJson(edit);CHECK(other);
        CHECK(CompareSimulationReports(*json,*other,error)==ReportComparison::Different && !error.empty());
    }
    auto gameplay=std::make_unique<DecodedGameplayState>();gameplay->state.treasury=7;
    auto changed=report;changed.gameplay=EncodeGameplayState(gameplay->View());auto other=SerializeSimulationReport(changed,error);CHECK(other);
    CHECK(CompareSimulationReports(*json,*other,error)==ReportComparison::Different);
    for(auto field:{std::string("\"population\": 12345"),std::string("\"treasury\": -123"),std::string("\"game\": 1"),std::string("\"year\": 1950")}) {
        auto bad=*json;auto at=bad.find(field);CHECK(at!=std::string::npos);bad[at+field.size()-1]^=1;
        CHECK(!ParseSimulationReport(bad,error) && !error.empty());
        CHECK(CompareSimulationReports(*json,bad,error)==ReportComparison::Invalid);
    }
    for(auto bad:{std::string{},json->substr(0,json->size()-1),*json+"garbage"})CHECK(!ParseSimulationReport(bad,error));
    auto bad=*json;const auto payload=bad.find("\"record_hex\": \"")+15;CHECK(payload<bad.size());bad[payload]='z';CHECK(!ParseSimulationReport(bad,error));
    bad=*json;const auto digest=bad.find("\"record_sha256\": \"")+18;CHECK(digest<bad.size());bad[digest]=bad[digest]=='0'?'1':'0';CHECK(!ParseSimulationReport(bad,error));
    for(const std::function<void(SimulationReport&)> edit:std::initializer_list<std::function<void(SimulationReport&)>>{
        [](auto& r){r.artifacts.erase("table-manifest");},
        [](auto& r){r.outcome=ReportOutcome::NeedsDecision;r.stopReason="choice";r.attempt.emplace();},
        [](auto& r){r.outcome=ReportOutcome::Terminal;r.stopReason="terminal";r.attempt.emplace();},
        [](auto& r){r.outcome=ReportOutcome::ClockLimit;r.stopReason="limit";r.attempt.emplace();},
        [](auto& r){r.outcome=ReportOutcome::Failed;r.stopReason="tick failed";r.attempt.emplace();},
        [](auto& r){r.completed=1;},[](auto& r){r.requested=1;},
        [](auto& r){r.artifacts["city"]="bad hash";},[](auto& r){r.engineContract="";},
        [](auto& r){r.policy="";},[](auto& r){r.metadata["invalid"]=std::string(1,char(0xff));},
        [](auto& r){r.traceLimit=0;r.traceTotal=1;r.trace={"unrecordable"};},
        [](auto& r){r.outcome=ReportOutcome::Failed;r.stopReason="failed";},
        [](auto& r){r.outcome=static_cast<ReportOutcome>(255);},
        [](auto& r){r.start.phase=3;},[](auto& r){r.gameplay.push_back(0);}
    })CHECK(!changedJson(edit));
    const auto summaryAt=json->find("\"summary\": ");CHECK(summaryAt!=std::string::npos);
    for(auto field:{std::string("\"game\": 1"),std::string("\"year\": 1950"),std::string("\"sum\": 91"),std::string("\"size\": 1024")}){
        auto tampered=*json;const auto at=tampered.find(field,summaryAt);CHECK(at!=std::string::npos);tampered[at+field.size()-1]^=1;
        CHECK(!ParseSimulationReport(tampered,error));
    }
    for(auto name:{"configuration_sha256","gameplay_sha256"}){
        auto tampered=*json;const auto key=std::string("\"")+name+"\": \"";auto at=tampered.find(key);CHECK(at!=std::string::npos);at+=key.size();
        tampered[at]=tampered[at]=='0'?'1':'0';CHECK(!ParseSimulationReport(tampered,error));
    }
    CHECK(json->find("\"XPOP\": {\"size\": 1024, \"sum\": 91")!=std::string::npos);
    // A valid terminal tick is complete but must never be labeled requested success.
    state->calendar.steps=22;state->calendar.phase=22;
    state->phase22.emplace();state->phase22->terminal.requestedAppState=7;state->phase22->terminal.pendingAppChange=1;
    changed=report;changed.requested=22;changed.completed=22;changed.gameplay=EncodeGameplayState(state->View());
    changed.outcome=ReportOutcome::Terminal;changed.stopReason="bankruptcy";changed.attempt.emplace();changed.attempt->step=22;changed.attempt->phase=22;changed.attempt->completed=true;changed.attempt->stopCode=2;
    other=SerializeSimulationReport(changed,error);CHECK(other && ParseSimulationReport(*other,error));
    changed.attempt->stopCode=1;CHECK(!SerializeSimulationReport(changed,error));changed.attempt->stopCode=2;
    changed.outcome=ReportOutcome::RequestedComplete;changed.attempt.reset();
    auto success=SerializeSimulationReport(changed,error);CHECK(success);
    CHECK(CompareSimulationReports(*success,*other,error)==ReportComparison::Different);
    changed=report;changed.requested=22;changed.completed=21;state->calendar.steps=21;state->calendar.phase=21;changed.gameplay=EncodeGameplayState(state->View());
    changed.outcome=ReportOutcome::NeedsDecision;changed.stopReason="missing decision";changed.attempt.emplace();changed.attempt->step=22;changed.attempt->phase=22;
    changed.attempt->decisionId=1;changed.attempt->pendingKind="special-area-offer";
    other=SerializeSimulationReport(changed,error);CHECK(other && ParseSimulationReport(*other,error));
    changed.attempt->callbackId=9;CHECK(!SerializeSimulationReport(changed,error));changed.attempt->callbackId.reset();
    changed.attempt->operationId=8;CHECK(!SerializeSimulationReport(changed,error));changed.attempt->operationId.reset();
    changed.attempt->decisionId.reset();CHECK(!SerializeSimulationReport(changed,error));changed.attempt->decisionId=1;
    changed.attempt->step=23;CHECK(!SerializeSimulationReport(changed,error));changed.attempt->step=22;
    changed.attempt->phase=21;CHECK(!SerializeSimulationReport(changed,error));
    state->calendar.steps=INT_MAX;state->calendar.year=1950+INT_MAX/300;state->calendar.month=INT_MAX/25%12;state->calendar.phase=INT_MAX%25;state->calendar.season=((state->calendar.month+1)%12)/3;
    changed=report;changed.requested=1;changed.start=state->calendar;changed.gameplay=EncodeGameplayState(state->View());
    changed.outcome=ReportOutcome::ClockLimit;changed.stopReason="clock saturated";changed.attempt.emplace();changed.attempt->step=INT_MAX;changed.attempt->phase=INT_MAX%25;
    other=SerializeSimulationReport(changed,error);CHECK(other && ParseSimulationReport(*other,error));
    return 0;
}
