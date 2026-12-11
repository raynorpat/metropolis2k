#include "sim/SimulationClock.h"
#include "sim/Heartbeat.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <memory>
#include <cstdio>
#include <tuple>
#include <type_traits>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL clock heartbeat:%d: %s (%s)\n",__LINE__,#c,error.c_str());return 1;}}while(0)
using namespace sc2k::sim;
static_assert(!std::is_copy_constructible_v<SimulationClock>&&!std::is_move_constructible_v<SimulationClock>);
auto IndependentFields(const HeartbeatRuntime& runtime)
{
    return std::make_tuple(runtime.modalLatch,runtime.countdown,runtime.appMode,runtime.trialParity,
        runtime.paletteEnabled,runtime.fastPaletteDirty,runtime.cyclePaletteDirty,runtime.audioCountdown,
        runtime.status,runtime.statusDirty,runtime.sessionFlag,runtime.mainFrameToken);
}
void Word(CityModel& city,unsigned index,unsigned value)
{for(int byte=3;byte>=0;--byte){city.misc[index*4+byte]=static_cast<std::uint8_t>(value);value>>=8;}}
int main()
{
    std::string error;auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();
    Word(*city,0,0x122);Word(*city,3,1950);Word(*city,4,0);Word(*city,1019,4);
    HeartbeatRuntime runtime;SimulationClock clock(runtime);CHECK(clock.Load(*city,error));
    Random random;EventSelectionRuntime location;HeartbeatEffects effects;
    HeartbeatInvocation first(1);CHECK(first.Advance(runtime,*city,*state,random,location,effects,error));
    CHECK(first.Stage()==HeartbeatStage::Complete&&runtime.ticks==1&&runtime.pending==1);
    CHECK(clock.TryStep()&&clock.ElapsedSteps()==1&&runtime.pending==0);
    CHECK(!clock.TryStep());clock.SetSpeed(Speed::Turtle);CHECK(runtime.speed==2);
    for(unsigned beat=2;beat<=8;++beat){
        if(beat%2){clock.Heartbeat();}
        else{HeartbeatInvocation invocation(beat);CHECK(invocation.Advance(runtime,*city,*state,random,location,effects,error));CHECK(invocation.Stage()==HeartbeatStage::Complete);}
        const bool due=clock.TryStep();CHECK(due==(beat==4||beat==8));
    }
    CHECK(clock.ElapsedSteps()==3&&runtime.ticks==0);
    runtime.paletteEnabled=1;HeartbeatInvocation blocked(9);
    CHECK(blocked.Advance(runtime,*city,*state,random,location,effects,error));
    CHECK(effects.callback&&effects.callback->kind==HeartbeatCallbackKind::Palette);
    clock.SetSpeed(Speed::Swallow);CHECK(runtime.speed==5);
    while(blocked.Stage()==HeartbeatStage::Waiting){CHECK(blocked.ResumeAfterCallback(error));CHECK(blocked.Advance(runtime,*city,*state,random,location,effects,error));}
    CHECK(clock.TryStep()&&clock.TryStep()&&runtime.pending==1);
    // Load validation is separate from publication; neither failure nor a
    // prepared token changes the live runtime/calendar before CommitLoad.
    Word(*city,3,2000);Word(*city,4,299);Word(*city,1019,2);
    const auto initialization=SimulationClock::PrepareLoad(*city,error);CHECK(initialization);
    CHECK(clock.Year()==1950&&clock.ElapsedSteps()==5&&runtime.speed==5&&runtime.pending==1);
    Word(*city,0,0x123);CHECK(!SimulationClock::PrepareLoad(*city,error)&&!clock.Load(*city,error));
    CHECK(clock.Year()==1950&&clock.ElapsedSteps()==5&&runtime.speed==5&&runtime.pending==1);
    Word(*city,0,0x122);
    runtime.modalLatch=0x80000000;runtime.countdown=0;runtime.appMode=0;runtime.trialParity=65535;
    runtime.paletteEnabled=1;runtime.fastPaletteDirty=0x12345678;runtime.cyclePaletteDirty=2;runtime.audioCountdown=9;
    runtime.status=0x55667788;runtime.statusDirty=0xffffffff;runtime.sessionFlag=0xa5a5;runtime.mainFrameToken=0x5678;
    HeartbeatInvocation expiry(10);
    // ResetApplication is the third boundary; all notice/context state remains
    // available while the calendar clock resets and a new city time is loaded.
    for(unsigned call=0;call<3;++call){
        CHECK(expiry.Advance(runtime,*city,*state,random,location,effects,error));CHECK(effects.callback);
        if(call<2)CHECK(expiry.ResumeAfterCallback(error));
    }
    CHECK(effects.callback->kind==HeartbeatCallbackKind::ResetApplication);
    const auto independent=IndependentFields(runtime);
    clock.Reset();CHECK(clock.Year()==1950&&clock.ElapsedSteps()==0&&runtime.ticks==0&&runtime.pending==0&&runtime.speed==3);
    CHECK(IndependentFields(runtime)==independent);
    clock.CommitLoad(*initialization);
    CHECK(clock.Year()==2000&&clock.Month()==11&&clock.Phase()==24&&runtime.speed==2);
    CHECK(IndependentFields(runtime)==independent);
    CHECK(expiry.ResumeAfterCallback(error)&&expiry.Advance(runtime,*city,*state,random,location,effects,error));
    CHECK(effects.callback->kind==HeartbeatCallbackKind::ReleaseNotice&&runtime.countdown==0xffffffff&&runtime.status==7&&runtime.statusDirty==1&&runtime.sessionFlag==0);
    CHECK(expiry.ResumeAfterCallback(error)&&expiry.Advance(runtime,*city,*state,random,location,effects,error));
    CHECK(expiry.Stage()==HeartbeatStage::Complete&&runtime.speed==2&&runtime.ticks==0&&runtime.pending==0);
    CHECK(!clock.TryStep());
    return 0;
}
