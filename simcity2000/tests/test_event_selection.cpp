#include "sim/EventSelection.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "event_selection_expected.h"
#include <cstdio>
#include <memory>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL event selection:%d: %s\n",__LINE__,#c);return 1;}}while(0)
using namespace sc2k::sim;
struct Hash
{
    unsigned value=2166136261u;
    void Add(unsigned bits,unsigned bytes){for(unsigned b=0;b<bytes;++b)value=(value^((bits>>(8*b))&255))*16777619u;}
};
void Fixture(const EventFixture& f,CityModel& city,SimulationState& state)
{
    state.settings.eventSuppression=f.suppressed;state.events.pending=f.pending;state.controls.difficulty=f.difficulty;
    state.weather.condition=f.weather;state.weather.supportA=f.eligibility;state.census.population=f.population;
    state.support.native004B31F8=f.abandonment;state.support.native004B20C0=f.supportA;state.support.native004B3FF8=f.supportB;
    state.viewport.centreX=f.centreX;state.viewport.centreY=f.centreY;
    state.buildingTileCounts[0xcb]=f.countCB;state.buildingTileCounts[0xcd]=f.countCD;state.buildingTileCounts[0xdd]=f.countDD;
    state.accounts[2].amount=f.amount;city.xplt.emplace();auto& plane=*city.xplt;
    if(f.plane==0){plane[10*64+20]=200;plane[30*64+40]=220;}
    else if(f.plane==2||f.plane==3)plane[10*64+20]=f.plane==2?149:150;
    else if(f.plane==4)plane[10*64+20]=plane[30*64+40]=200;
    else if(f.plane==5||f.plane==6)plane[f.plane==5?0:4095]=255;
    else if(f.plane==7)for(unsigned x=0;x<64;++x)for(unsigned y=0;y<64;++y)plane[x*64+y]=static_cast<std::uint8_t>(150+(x*7+y*11)%106);
    else if(f.plane==8)plane.fill(255);
}
unsigned InputHash(const EventFixture& f,const CityModel& city,const EventDivisors& divisors)
{
    Hash h;h.Add(f.suppressed,4);h.Add(f.pending,2);h.Add(f.difficulty,2);h.Add(static_cast<unsigned>(f.steps),4);
    h.Add(static_cast<unsigned>(f.x),4);h.Add(static_cast<unsigned>(f.y),4);h.Add(f.crt,4);h.Add(f.feedback,2);h.Add(f.weather,1);h.Add(f.eligibility,1);
    for(auto v:{f.population,f.abandonment,f.supportA,f.supportB})h.Add(v,4);
    for(auto v:{f.centreX,f.centreY,f.countCB,f.countCD,f.countDD})h.Add(static_cast<unsigned>(v),2);h.Add(static_cast<unsigned>(f.amount),4);
    for(auto v:divisors)h.Add(static_cast<unsigned>(v),2);for(auto v:*city.xplt)h.Add(v,1);return h.value;
}
unsigned OutputHash(const SimulationState& state,RandomState random,const EventSelectionRuntime& location,const EventSelectionEffects& effects)
{
    Hash h;for(auto v:{random.crt,static_cast<unsigned>(random.feedback),effects.crtDraws,effects.feedbackDraws})h.Add(v,4);
    h.Add(state.events.pending,2);h.Add(static_cast<unsigned>(location.x),4);h.Add(static_cast<unsigned>(location.y),4);
    h.Add(effects.queued.has_value(),1);h.Add(effects.queued.value_or(0),2);return h.value;
}
int main()
{
    const auto original=OriginalEventDivisors();
#ifdef SC2K_DEMO_DIR
    CHECK(original);
#else
    CHECK(!original);
#endif
    for(const auto& f:kEventFixtures){
        if(f.original&&!original)continue;
        auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();Fixture(f,*city,*state);
        const auto divisors=f.original?*original:f.divisors;CHECK(InputHash(f,*city,divisors)==f.input);
        Random random({7,f.crt,f.feedback});EventSelectionRuntime location{f.x,f.y};EventSelectionEffects effects{77,88,99};std::string error;
        const auto before=OutputHash(*state,random.State(),location,effects);const auto pollution=*city->xplt;
        const bool result=UpdateEventSelection(*city,*state,random,location,f.steps,divisors,effects,error);
        if(f.failure){CHECK(!result&&!error.empty());CHECK(OutputHash(*state,random.State(),location,effects)==before);}
        else {CHECK(result&&error.empty());CHECK(OutputHash(*state,random.State(),location,effects)==f.output);}
        CHECK(random.State().game==7&&*city->xplt==pollution);
    }
    auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();
    EventSelectionRuntime location{123,-456};EventSelectionEffects effects;Random random({7,1,9});std::string error;
    state->settings.eventSuppression=0x80000000;state->controls.difficulty=65535;
    CHECK(UpdateEventSelection(*city,*state,random,location,1000000,std::nullopt,effects,error));
    CHECK(!effects.queued&&effects.crtDraws==0&&location.x==123&&location.y==-456&&random.State().crt==1);
    state->settings.eventSuppression=0;state->controls.difficulty=0;state->weather.condition=11;
    CHECK(UpdateEventSelection(*city,*state,random,location,1000000,EventDivisors{1,1,1,1},effects,error));
    CHECK(state->events.pending==7&&effects.queued==7&&effects.crtDraws==3&&effects.feedbackDraws==0);
    CHECK(location.x>=1&&location.x<=126&&location.y>=1&&location.y<=126);
    state->controls.difficulty=65535;city->xplt.reset();
    CHECK(UpdateEventSelection(*city,*state,random,location,1000000,std::nullopt,effects,error));
    CHECK(!effects.queued&&effects.crtDraws==0); // Existing pending bypasses all missing inputs.
    state->events.pending=0;CHECK(!UpdateEventSelection(*city,*state,random,location,1000000,EventDivisors{1,1,1,1},effects,error));
    state->controls.difficulty=0;CHECK(!UpdateEventSelection(*city,*state,random,location,1000000,std::nullopt,effects,error));
    state->events.active=0xffffffff;state->weather.condition=11;
    CHECK(UpdateEventSelection(*city,*state,random,location,1000000,EventDivisors{1,1,1,1},effects,error));
    CHECK(effects.queued==7&&state->events.active==0xffffffff);
    state=std::make_unique<SimulationState>();state->weather.condition=9;
    random=Random({7,6,9});effects={77,88,99};location={123,-456};
    const auto noMap=OutputHash(*state,random.State(),location,effects);
    CHECK(!UpdateEventSelection(*city,*state,random,location,1000000,EventDivisors{1,1,1,1},effects,error));
    CHECK(OutputHash(*state,random.State(),location,effects)==noMap&&random.State().game==7);
    return 0;
}
