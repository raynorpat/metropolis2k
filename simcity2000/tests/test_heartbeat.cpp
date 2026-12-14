#include "sim/Heartbeat.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "heartbeat_expected.h"
#include <memory>
#include <cstdio>
#include <map>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL heartbeat:%d: %s (%s)\n",__LINE__,#c,error.c_str());return 1;}}while(0)
using namespace sc2k::sim;
struct Hash
{
    unsigned value=2166136261u;
    void Add(std::uint64_t v,unsigned size){for(unsigned i=0;i<size;++i)value=(value^static_cast<unsigned>((v>>(8*i))&255))*16777619u;}
};
void Snapshot(Hash& hash,const HeartbeatRuntime& r,const SimulationState& state,RandomState streams,
    EventSelectionRuntime point,unsigned crt,unsigned feedback)
{
    const std::uint32_t values[]={r.ticks,r.modalLatch,r.countdown,r.appMode,r.speed,r.trialParity,
        r.paletteEnabled,r.fastPaletteDirty,r.cyclePaletteDirty,r.pending,r.audioCountdown,r.status,r.statusDirty,r.sessionFlag,r.mainFrameToken};
    for(auto v:values)hash.Add(v,4);
    hash.Add(state.settings.newspaperExtra,4);hash.Add(state.settings.eventSuppression,4);hash.Add(state.events.pending,2);
    hash.Add(streams.crt,4);hash.Add(streams.feedback,2);hash.Add(static_cast<unsigned>(point.x),4);hash.Add(static_cast<unsigned>(point.y),4);
    hash.Add(crt,4);hash.Add(feedback,4);
}
void Mutate(HeartbeatRuntime& r,SimulationState& state,Random& random,HeartbeatCallbackKind kind,unsigned value,unsigned variant)
{
    if(variant>=3){
        const bool reached=(variant==3&&kind==HeartbeatCallbackKind::Palette&&value==0)||(variant==4&&kind==HeartbeatCallbackKind::Palette&&value==1)||
            (variant==5&&kind==HeartbeatCallbackKind::RefreshStatus)||(variant==6&&kind==HeartbeatCallbackKind::ReleaseNotice&&value==0x51);
        if(reached){r.appMode=2;r.ticks=3;r.speed=2;r.pending=0x80000000;r.trialParity=1;r.audioCountdown=0;r.paletteEnabled=0;r.cyclePaletteDirty=0;}
        return;
    }
    switch(kind){
    case HeartbeatCallbackKind::PrepareNotice:r.countdown=1499;r.ticks=7;r.appMode=2;break;
    case HeartbeatCallbackKind::ShowNotice:
        r.ticks=15;r.appMode=value==0x51?2:0;r.countdown=value==0x51?1600:0;r.paletteEnabled=1;r.fastPaletteDirty=2;r.cyclePaletteDirty=1;state.settings.newspaperExtra=123;break;
    case HeartbeatCallbackKind::ResetApplication:r.sessionFlag=77;r.countdown=44;r.mainFrameToken=0x9876;break;
    case HeartbeatCallbackKind::ReleaseNotice:
        if(value==0x51){r.appMode=2;r.countdown=1400;state.settings.newspaperExtra=456;auto streams=random.State();streams.crt=26;random=Random(streams);}
        else{r.status=0x5555;r.ticks=31;}break;
    case HeartbeatCallbackKind::RefreshStatus:r.appMode=2;r.paletteEnabled=1;r.ticks=8;break;
    case HeartbeatCallbackKind::Palette:
        if(value==0){r.paletteEnabled=0;r.cyclePaletteDirty=1;r.fastPaletteDirty=77;r.appMode=2;r.speed=2;r.ticks=3;r.pending=65535;r.trialParity=1;}
        else{r.appMode=1;r.ticks=4;r.cyclePaletteDirty=55;r.pending=0x80000000;r.audioCountdown=1;}break;
    case HeartbeatCallbackKind::AudioTransition:r.appMode=2;r.speed=3;r.ticks=3;r.pending=0x80000000;r.trialParity=65535;r.audioCountdown=9;break;
    }
}
struct TraceContext
{
    HeartbeatRuntime& runtime;CityModel& city;SimulationState& state;Random& random;EventSelectionRuntime& location;std::string& error;
    unsigned variant=0,crt=0,feedback=0;Hash hash;std::map<std::uint64_t,unsigned> notices;
    void Record(unsigned kind,unsigned value,unsigned owner,std::uint64_t token)
    {
        hash.Add(kind,1);hash.Add(value,4);hash.Add(owner,4);hash.Add(token,8);
        Snapshot(hash,runtime,state,random.State(),location,crt,feedback);
    }
};
int Run(HeartbeatInvocation& invocation,std::uint64_t token,TraceContext& trace)
{
    auto& error=trace.error;unsigned steps=0;
    for(;;){
        HeartbeatEffects effects;
        CHECK(++steps<32&&invocation.Advance(trace.runtime,trace.city,trace.state,trace.random,trace.location,effects,error));
        if(effects.event){trace.crt+=effects.event->crtDraws;trace.feedback+=effects.event->feedbackDraws;}
        if(!effects.callback){CHECK(invocation.Stage()==HeartbeatStage::Complete);trace.Record(7,0,0,token);return 0;}
        const auto& c=*effects.callback;CHECK(c.invocationToken==token&&invocation.Stage()==HeartbeatStage::Waiting);
        trace.Record(static_cast<unsigned>(c.kind),c.value,c.ownerToken,c.invocationToken);
        if(c.kind==HeartbeatCallbackKind::PrepareNotice){CHECK(trace.notices.emplace(token,c.value).second);}
        if(c.kind==HeartbeatCallbackKind::ShowNotice||c.kind==HeartbeatCallbackKind::ReleaseNotice){CHECK(trace.notices.count(token)&&trace.notices[token]==c.value);}
        if(c.kind==HeartbeatCallbackKind::ReleaseNotice)trace.notices.erase(token);
        if(trace.variant!=0&&trace.variant!=2)Mutate(trace.runtime,trace.state,trace.random,c.kind,c.value,trace.variant);
        if(trace.variant==2&&c.kind==HeartbeatCallbackKind::ShowNotice&&token==1){HeartbeatInvocation nested(2);CHECK(Run(nested,2,trace)==0);}
        CHECK(invocation.ResumeAfterCallback(error));
    }
}
int main()
{
    auto city=std::make_unique<CityModel>();city->xplt.emplace();auto state=std::make_unique<SimulationState>();
    state->buildingTileCounts[0xcb]=1;Random random({7,26,9});EventSelectionRuntime location{12,34};
    std::string error;HeartbeatRuntime runtime;runtime.countdown=1501;runtime.appMode=1;
    HeartbeatInvocation outer(1);HeartbeatEffects effects;
    CHECK(outer.Advance(runtime,*city,*state,random,location,effects,error));
    CHECK(outer.Stage()==HeartbeatStage::Waiting&&effects.callback&&effects.callback->kind==HeartbeatCallbackKind::PrepareNotice&&effects.callback->value==0x51);
    CHECK(runtime.ticks==1&&runtime.countdown==1500&&runtime.modalLatch==0);
    CHECK(!outer.Advance(runtime,*city,*state,random,location,effects,error));
    CHECK(outer.ResumeAfterCallback(error)&&outer.Advance(runtime,*city,*state,random,location,effects,error));
    CHECK(effects.callback->kind==HeartbeatCallbackKind::ShowNotice&&runtime.modalLatch==1&&runtime.status==16);
    // A delivered nested heartbeat does not decrement the latched countdown,
    // but still invokes the actual generator and changes the working streams.
    HeartbeatInvocation nested(2);HeartbeatEffects nestedEffects;
    CHECK(nested.Advance(runtime,*city,*state,random,location,nestedEffects,error));
    CHECK(nested.Stage()==HeartbeatStage::Complete&&nestedEffects.event&&nestedEffects.event->queued==9);
    CHECK(runtime.countdown==1500&&runtime.ticks==2&&state->events.pending==9);
    state->settings.newspaperExtra=123;
    CHECK(outer.ResumeAfterCallback(error)&&outer.Advance(runtime,*city,*state,random,location,effects,error));
    CHECK(effects.callback->kind==HeartbeatCallbackKind::ReleaseNotice&&runtime.modalLatch==0&&runtime.status==0xffffffff&&state->settings.newspaperExtra==0);
    CHECK(outer.ResumeAfterCallback(error)&&outer.Advance(runtime,*city,*state,random,location,effects,error));
    CHECK(outer.Stage()==HeartbeatStage::Complete&&effects.event);
    CHECK(!outer.ResumeAfterCallback(error)&&!outer.Advance(runtime,*city,*state,random,location,effects,error));
    for(unsigned profile=0;profile<sizeof(heartbeatExpected)/sizeof(heartbeatExpected[0]);++profile){
        const auto& fixture=heartbeatExpected[profile];const auto* v=fixture.values;
        runtime={v[0],v[1],v[2],static_cast<std::uint16_t>(v[3]),static_cast<std::uint16_t>(v[4]),static_cast<std::uint16_t>(v[5]),
            v[6],v[7],v[8],v[9],v[10],v[11],v[12],v[13],v[14]};
        *state=SimulationState{};state->settings.newspaperExtra=123;state->settings.eventSuppression=0xffffffff;state->events.pending=0x8000;
        state->buildingTileCounts[0xcb]=state->buildingTileCounts[0xcd]=state->buildingTileCounts[0xdd]=1;
        state->support.native004B20C0=1;state->viewport.centreX=state->viewport.centreY=64;
        city->xplt->fill(0);(*city->xplt)[10*64+20]=200;random=Random({7,26,1});location={123,-456};
        Hash input;Snapshot(input,runtime,*state,random.State(),location,0,0);CHECK(input.value==fixture.input);
        HeartbeatInvocation invocation(1);TraceContext trace{runtime,*city,*state,random,location,error,fixture.variant};
        if(Run(invocation,1,trace)!=0){std::fprintf(stderr,"heartbeat profile%u\n",profile);return 1;}
        if(trace.hash.value!=fixture.trace){std::fprintf(stderr,"heartbeat profile%u actual%08X expected%08X\n",profile,trace.hash.value,fixture.trace);return 1;}
        CHECK(trace.notices.empty()&&random.State().game==7);
    }
    // After a completed Release callback, missing generator ownership is
    // retryable without replaying resource/dialog callbacks or incrementing ticks.
    runtime={};runtime.countdown=1500;runtime.appMode=0;random=Random({7,7,1});city->xplt.reset();
    HeartbeatInvocation retry(3);
    for(unsigned i=0;i<3;++i){CHECK(retry.Advance(runtime,*city,*state,random,location,effects,error));CHECK(effects.callback);CHECK(retry.ResumeAfterCallback(error));}
    CHECK(effects.callback->kind==HeartbeatCallbackKind::ReleaseNotice);
    Hash before;Snapshot(before,runtime,*state,random.State(),location,0,0);
    CHECK(!retry.Advance(runtime,*city,*state,random,location,effects,error));
    Hash after;Snapshot(after,runtime,*state,random.State(),location,0,0);CHECK(before.value==after.value);
    CHECK(retry.Stage()==HeartbeatStage::Ready&&effects.callback->kind==HeartbeatCallbackKind::ReleaseNotice);
    CHECK(!retry.ResumeAfterCallback(error));city->xplt.emplace();
    CHECK(retry.Advance(runtime,*city,*state,random,location,effects,error));
    CHECK(retry.Stage()==HeartbeatStage::Complete&&!effects.callback&&effects.event&&runtime.ticks==1);
    return 0;
}
