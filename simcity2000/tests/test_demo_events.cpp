#include "sim/EventSelection.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "demo_events_expected.h"
#include <memory>
#include <cstdio>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL demo events:%d: %s (%s)\n",__LINE__,#c,error.c_str());return 1;}}while(0)
using namespace sc2k::sim;
struct Hash
{
    unsigned value=2166136261u;
    void Add(unsigned v,unsigned size){for(unsigned i=0;i<size;++i)value=(value^((v>>(8*i))&255))*16777619u;}
};
void Fixture(unsigned profile,CityModel& city,SimulationState& state,Random& random,EventSelectionRuntime& location)
{
    unsigned seed=demoEventSeeds[profile%19],feedback=0,variant=0;
    int cb=1,cd=1,dd=1,cx=64,cy=64;unsigned support=1,suppressed=0xffffffff,pending=0x8000;
    if(profile>=19&&profile<38){cb=cd=dd=0;support=0;variant=1;}
    else if(profile>=38&&profile<57){cb=-1;cd=-32768;dd=-1;support=0x80000000;feedback=1;variant=7;}
    else if(profile>=57&&profile<76){cb=-32768;cd=-1;dd=-32768;support=0xffffffff;feedback=65535;variant=6;cx=32767;cy=-32768;}
    else if(profile>=76&&profile<108){const unsigned i=profile-76,seeds[]={0,1,16390,32768};seed=demoEventSeeds[4];feedback=seeds[i/8];variant=i%8+1;}
    else if(profile>=124){seed=profile==126?58:170;variant=profile==124?1:profile==125?9:0;}
    else if(profile>=108){const unsigned i=profile-108;const int edges[]={-32768,-1,0,32767};seed=demoEventSeeds[i<8?12:15];cx=edges[i%4];cy=edges[(i/4)%4];suppressed=0;pending=65535;}
    random=Random({7,seed,static_cast<std::uint16_t>(feedback)});location={0x12345678,-987654321};
    state.buildingTileCounts[0xcb]=static_cast<std::int16_t>(cb);state.buildingTileCounts[0xcd]=static_cast<std::int16_t>(cd);state.buildingTileCounts[0xdd]=static_cast<std::int16_t>(dd);
    state.support.native004B20C0=support;state.viewport.centreX=static_cast<std::int16_t>(cx);state.viewport.centreY=static_cast<std::int16_t>(cy);
    state.settings.eventSuppression=suppressed;state.events.pending=static_cast<std::uint16_t>(pending);
    state.events.active=0xa5a5a5a5;state.events.last=0x5a5a;
    city.xplt.emplace();auto& plane=*city.xplt;plane.fill(0);
    if(variant==0){plane[10*64+20]=200;plane[30*64+40]=220;}
    else if(variant==2||variant==3)plane[10*64+20]=variant==2?149:150;
    else if(variant==4)plane[10*64+20]=plane[30*64+40]=200;
    else if(variant==5||variant==6)plane[variant==5?0:4095]=255;
    else if(variant==7)for(unsigned x=0;x<64;++x)for(unsigned y=0;y<64;++y)plane[x*64+y]=static_cast<std::uint8_t>(150+(x*7+y*11)%106);
    else if(variant==8)plane.fill(255);
    else if(variant==9){plane[10*64+20]=200;plane[20*64]=220;}
}
unsigned Input(const CityModel& city,const SimulationState& state,RandomState streams,EventSelectionRuntime location)
{
    Hash h;h.Add(streams.crt,4);h.Add(streams.feedback,2);
    for(unsigned kind:{0xcb,0xcd,0xdd})h.Add(state.buildingTileCounts[kind],2);
    h.Add(state.support.native004B20C0,4);h.Add(state.viewport.centreX,2);h.Add(state.viewport.centreY,2);
    h.Add(state.settings.eventSuppression,4);h.Add(state.events.pending,2);h.Add(location.x,4);h.Add(location.y,4);
    for(auto b:*city.xplt)h.Add(b,1);return h.value;
}
unsigned Output(const SimulationState& state,RandomState streams,EventSelectionRuntime location,const EventSelectionEffects& effects)
{
    Hash h;h.Add(streams.crt,4);h.Add(streams.feedback,4);h.Add(effects.crtDraws,4);h.Add(effects.feedbackDraws,4);
    h.Add(state.settings.eventSuppression,4);h.Add(state.events.pending,2);h.Add(location.x,4);h.Add(location.y,4);return h.value;
}
int main()
{
    auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();
    std::string error;Random random;EventSelectionRuntime location{123,-456};EventSelectionEffects effects;
    state->settings.eventSuppression=0xffffffff;state->events.pending=65535;
    // First CRT sample selects4, requiring XPLT even with saved suppression and
    // an existing pending event. Failed attempts preserve all public owners.
    unsigned seed=0;
    for(;;++seed){Random probe({7,seed,9});if(probe.Crt()%19==4)break;}
    random=Random({7,seed,9});const auto saved=random.State();effects.crtDraws=99;effects.queued=17;
    CHECK(!GenerateDemoEvent(*city,*state,random,location,effects,error));
    CHECK(random.State().crt==saved.crt&&random.State().game==7&&random.State().feedback==9);
    CHECK(location.x==123&&location.y==-456&&state->events.pending==65535&&state->settings.eventSuppression==0xffffffff);
    CHECK(effects.crtDraws==99&&effects.queued==17);
    // A rejected category has already consumed CRT before the missing owner.
    random=Random({7,58,9});
    CHECK(!GenerateDemoEvent(*city,*state,random,location,effects,error));
    CHECK(random.State().crt==58&&location.x==123&&location.y==-456&&effects.crtDraws==99);
    city->xplt.emplace();state->buildingTileCounts[0xcb]=state->buildingTileCounts[0xcd]=state->buildingTileCounts[0xdd]=1;
    state->support.native004B20C0=1;
    CHECK(GenerateDemoEvent(*city,*state,random,location,effects,error));
    CHECK(state->settings.eventSuppression==0&&effects.queued==state->events.pending&&effects.crtDraws>1);
    for(unsigned profile=0;profile<sizeof(demoEventExpected)/sizeof(demoEventExpected[0]);++profile){
        Fixture(profile,*city,*state,random,location);
        CHECK(Input(*city,*state,random.State(),location)==demoEventExpected[profile][0]);
        const auto pollution=*city->xplt;
        CHECK(GenerateDemoEvent(*city,*state,random,location,effects,error));
        CHECK(Output(*state,random.State(),location,effects)==demoEventExpected[profile][1]);
        CHECK(effects.queued==state->events.pending&&random.State().game==7&&*city->xplt==pollution);
        CHECK(state->events.active==0xa5a5a5a5&&state->events.last==0x5a5a);
        if(profile==124||profile==125)CHECK(state->events.pending==9&&location.x==-1&&location.y==-987654321);
    }
    return 0;
}
