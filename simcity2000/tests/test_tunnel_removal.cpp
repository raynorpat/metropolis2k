#include "sim/TunnelRemoval.h"
#include "tunnel_removal_fixture.h"
#include "tunnel_removal_expected.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <cstdio>
#include <memory>
#include <stdexcept>
using namespace sc2k::sim;
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL tunnel:%d: %s (%s)\n",__LINE__,#c,error.c_str());return 1;}}while(0)
int main()
{
    static_assert(std::size(tunnelRemovalExpected)==194,"Complete native tunnel corpus required");
    for(unsigned profile=0;profile<std::size(tunnelRemovalExpected);++profile){TunnelFixture f(profile);std::string error;const auto original=f.city->xbld;
        auto operation=TunnelRemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,f.Input(),f.Environment(),f.entities,error);CHECK(operation);
        if(profile==0){CHECK(!operation->ResumeAfterPresent(error)&&!operation->ResumeAfterWait(error));for(unsigned owner=0;owner<4;++owner){bool sealed=false;try{if(owner==0)operation->City();else if(owner==1)operation->State();else if(owner==2)operation->Streams();else operation->Runtime();}catch(const std::logic_error&){sealed=true;}CHECK(sealed);}}
        if(operation->EntryEffects().acquireBitmapBuffer)f.trace.Add(0);if(operation->EntryEffects().entity.invalidateActive)f.trace.Add(5);
        TunnelRemovalStepEffects step;CHECK(operation->Advance(f.Environment(),f.Resources(),step,error));CHECK(operation->Stage()==TunnelRemovalStage::Presenting&&step.crtDraws==4&&step.requests.size()==2);f.trace.Step(step);
        CHECK(operation->Runtime().rasterClip.left==0&&operation->Runtime().rasterClip.top==0&&operation->Runtime().rasterClip.right==0&&operation->Runtime().rasterClip.bottom==0);
        CHECK(operation->Runtime().bufferBound&&operation->Runtime().shadowMode==0xdeadbeef);
        if(profile==193){CHECK(operation->Runtime().dirty.top==2);bool prepared=false;for(const auto& e:step.events)if(e.kind==TunnelRemovalEventKind::PrepareRaster){CHECK(e.rectangle&&e.rectangle->top==70);prepared=true;}CHECK(prepared);}
        CHECK(operation->City().xbit==f.city->xbit&&operation->City().xund==f.city->xund&&operation->City().xtxt==f.city->xtxt&&operation->City().xthg==f.city->xthg);
        if(profile==0){TunnelRemovalStepEffects untouched;untouched.crtDraws=77;CHECK(!operation->Advance(f.Environment(),f.Resources(),untouched,error)&&untouched.crtDraws==77);CHECK(!operation->Commit(*f.city,*f.state,f.random,f.runtime,error));CHECK(!operation->ResumeAfterWait(error));}
        f.Present(operation->Streams(),operation->Runtime());CHECK(operation->ResumeAfterPresent(error));
        CHECK(operation->Advance(f.Environment(),f.Resources(),step,error));f.trace.Step(step);
        if(f.f.animated){CHECK(operation->Stage()==TunnelRemovalStage::Waiting);if(profile==3){CHECK(!operation->ResumeAfterPresent(error));CHECK(!operation->Commit(*f.city,*f.state,f.random,f.runtime,error));}f.Wait(operation->Streams(),operation->Runtime());CHECK(operation->ResumeAfterWait(error));CHECK(operation->Advance(f.Environment(),f.Resources(),step,error));f.trace.Step(step);}
        CHECK(operation->Stage()==TunnelRemovalStage::Complete&&f.city->xbld==original);CHECK(operation->Commit(*f.city,*f.state,f.random,f.runtime,error));
        if(f.Packet()!=tunnelRemovalExpected[profile]){std::fprintf(stderr,"Native tunnel%u expected%08X actual%08X\n",profile,tunnelRemovalExpected[profile],f.Packet());return 1;}
        CHECK(f.random.State().game==7&&f.random.State().feedback==9);CHECK(!operation->Commit(*f.city,*f.state,f.random,f.runtime,error));
    }
    for(unsigned control=0;control<10;++control){TunnelFixture f(0);std::string error;auto input=f.Input();
        if(control<4){if(control==0)input.x=-1;else if(control==1)input.x=128;else if(control==2)input.y=-1;else input.y=128;}
        else if(control<8){const unsigned ids[]={0,0x1d,0x43,0x6b};f.city->xbld[f.f.x*128+f.f.y]=static_cast<std::uint8_t>(ids[control-4]);}
        else{input.receiverZoom=3;input.animated=control==9;}
        const auto before=f.Packet();CHECK(!TunnelRemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,input,f.Environment(),f.entities,error));CHECK(!error.empty()&&f.Packet()==before);
    }
    for(unsigned control=0;control<4;++control){TunnelFixture f(0);std::string error;auto input=f.Input();
        if(control<2){f.city->xbld.fill(0);input.x=control==0?17:127;input.y=control==0?127:17;f.city->xbld[input.x*128+input.y]=control==0?0x42:0x41;f.city->xbld[18*128]=0x3f;}
        else if(control==2)(*f.city->xtxt)[f.f.tx*128+f.f.ty]=241;
        else f.metrics[395].present=false; // Original case0 selects393 then395.
        const auto before=f.Packet();auto operation=TunnelRemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,input,f.Environment(),f.entities,error);CHECK(operation);
        TunnelRemovalStepEffects previous;previous.crtDraws=77;previous.requests.push_back({88,12,13,true});previous.events.push_back({TunnelRemovalEventKind::Sound,0,0,99,{}});
        CHECK(!operation->Advance(f.Environment(),f.Resources(),previous,error));CHECK(operation->Stage()==TunnelRemovalStage::Failed&&previous.crtDraws==77&&previous.requests.size()==1&&previous.events[0].value==99);
        if(control<2)CHECK(error.find("scan")!=std::string::npos);CHECK(f.Packet()==before&&!operation->Commit(*f.city,*f.state,f.random,f.runtime,error));
        bool sealed=false;try{static_cast<const TunnelRemovalOperation&>(*operation).City();}catch(const std::logic_error&){sealed=true;}CHECK(sealed);
    }
    // Actual successful numeric surface redraw after presentation, with a fresh
    // marker and all three streams changed by the presentation callback.
    {TunnelFixture f(0);std::string error;auto operation=TunnelRemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,f.Input(),f.Environment(),f.entities,error);CHECK(operation);
        TunnelRemovalStepEffects step;CHECK(operation->Advance(f.Environment(),f.Resources(),step,error));
        // The source is visible to the redraw but outside the terminal's dirty
        // walk. MarkerFB is not an owned entity slot for TileDirty itself.
        (*operation->City().xtxt)[f.f.x*128+f.f.y]=0xfb;operation->Streams().Crt();operation->Streams().Game(19);operation->Streams().Feedback(7);Random expected(operation->Streams().State());expected.Crt();
        auto environment=f.Environment();environment.redraw.view.hasBackingStore=environment.redraw.view.hasBitmap=true;
        CHECK(operation->ResumeAfterPresent(error));CHECK(operation->Advance(environment,f.Resources(),step,error));CHECK(step.redraw&&step.redraw->redraw.selection.stage==DirtyRedrawStage::Draw&&step.redraw->redraw.overlay.crtDraws==1);
        CHECK(operation->Commit(*f.city,*f.state,f.random,f.runtime,error));CHECK(f.random.State().crt==expected.State().crt&&f.random.State().game==expected.State().game&&f.random.State().feedback==expected.State().feedback);
        CHECK(!f.runtime.bufferBound&&f.runtime.rasterClip.right==0);
    }
    // A separate post-presentation failure cannot publish callback edits or
    // replace the preceding real Present effects with a partial redraw.
    {TunnelFixture f(0);std::string error;const auto before=f.Packet();auto operation=TunnelRemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,f.Input(),f.Environment(),f.entities,error);CHECK(operation);
        TunnelRemovalStepEffects step;CHECK(operation->Advance(f.Environment(),f.Resources(),step,error));const auto events=step.events.size();
        operation->Streams().Crt();operation->State().settings.newspaperExtra=321;(*operation->City().xtxt)[f.f.tx*128+f.f.ty]=241;
        CHECK(operation->ResumeAfterPresent(error));CHECK(!operation->Advance(f.Environment(),f.Resources(),step,error));CHECK(operation->Stage()==TunnelRemovalStage::Failed);
        CHECK(step.crtDraws==4&&step.requests.size()==2&&step.events.size()==events&&step.events.back().kind==TunnelRemovalEventKind::Present);
        CHECK(f.Packet()==before&&f.state->settings.newspaperExtra!=321&&!operation->Commit(*f.city,*f.state,f.random,f.runtime,error));
    }
}
