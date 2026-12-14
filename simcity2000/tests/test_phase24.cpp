#include "sim/Phase24.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <cstdio>
#include <memory>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL phase24:%d: %s\n",__LINE__,#c);return 1;}}while(0)
using namespace sc2k::sim;
int main()
{
    auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();
    CityAdviceTables advice;advice.resources[0]=0x4000;advice.severeWeatherResources[2]=0x5002;
    NoticePriorities priorities{};NoticeInsertionInputs notices{priorities,0,0};
    EventSelectionRuntime runtime{123,-456};Random random({7,1,9});Phase24Effects effects;std::string error;
    state->weather.condition=11;state->events.active=0xffffffff;state->events.last=16;state->treasury=-123;
    CHECK(UpdatePhase24(*city,*state,random,runtime,1000000,advice,notices,EventDivisors{1,1,1,1},effects,error));
    CHECK(error.empty()&&state->events.pending==7&&effects.selection.queued==7);
    CHECK(effects.advice.code==-2&&effects.advice.statusResource==0x5002);
    CHECK(effects.status.activeEvent==0xffffffff&&effects.status.eventType==16&&effects.status.weather==11&&effects.status.treasury==-123);
    CHECK(effects.selection.crtDraws==3&&runtime.x>=1&&runtime.x<=126&&runtime.y>=1&&runtime.y<=126);
    CHECK(random.State().game==7&&random.State().feedback==9);
    CHECK(effects.events.size()==5);
    CHECK(effects.events[0].kind==Phase24EventKind::RefreshToolbar);
    CHECK(effects.events[1].kind==Phase24EventKind::RefreshPanel&&effects.events[1].value==0xf6);
    CHECK(effects.events[2].kind==Phase24EventKind::RefreshPanel&&effects.events[2].value==0x9d);
    CHECK(effects.events[3].kind==Phase24EventKind::SetAdvice&&effects.events[4].kind==Phase24EventKind::RefreshStatus);
    // Advice inserts a notice before the late event failure. Nothing may escape.
    state->weather.condition=0;state->events.pending=0;state->utilities.emplace();state->utilities->powerMetric=99;
    const auto oldNotices=state->messages.notices;const auto oldRandom=random.State();const auto oldRuntime=runtime;
    effects.events[0].value=999;
    CHECK(!UpdatePhase24(*city,*state,random,runtime,1000000,advice,notices,std::nullopt,effects,error));
    CHECK(!error.empty()&&state->events.pending==0&&effects.events[0].value==999&&effects.advice.code==-2);
    CHECK(random.State().crt==oldRandom.crt&&random.State().feedback==oldRandom.feedback&&random.State().game==oldRandom.game);
    CHECK(runtime.x==oldRuntime.x&&runtime.y==oldRuntime.y);
    for(unsigned i=0;i<9;++i)CHECK(state->messages.notices[i].words==oldNotices[i].words&&state->messages.notices[i].bytes==oldNotices[i].bytes);
    // A pending event bypasses event-table lookup, but still publishes advice.
    state->events.pending=42;
    CHECK(UpdatePhase24(*city,*state,random,runtime,1000000,advice,notices,std::nullopt,effects,error));
    CHECK(effects.advice.code==0&&effects.advice.statusResource==0x4000&&!effects.selection.queued);
    CHECK(state->messages.notices[0].words[0]==46&&state->events.pending==42);
    CHECK(runtime.x==oldRuntime.x&&runtime.y==oldRuntime.y&&random.State().crt==oldRandom.crt);
    // Native advice profile15 consumes a CRT draw before event validation.
    state=std::make_unique<SimulationState>();state->utilities.emplace();state->census.population=10000;
    state->accounts[10].amount=1000;state->accounts[0].amount=1000000;
    for(unsigned id:{0xd1u,0xd2u,0xd3u,0xd6u})state->buildingTileCounts[id]=9;
    random=Random({7,3,9});effects.events[0].value=888;
    CHECK(!UpdatePhase24(*city,*state,random,runtime,1000000,advice,notices,std::nullopt,effects,error));
    CHECK(random.State().crt==3&&effects.events[0].value==888&&state->messages.notices[0].words[0]==0);
    state->settings.eventSuppression=1;
    CHECK(UpdatePhase24(*city,*state,random,runtime,1000000,advice,notices,std::nullopt,effects,error));
    CHECK(effects.advice.code==9&&effects.advice.crtDraws==1&&effects.selection.crtDraws==0);
    CHECK(state->messages.notices[0].words[0]==55&&random.State().crt!=3);
    return 0;
}
