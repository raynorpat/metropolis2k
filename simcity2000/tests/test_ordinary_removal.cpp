#include "sim/OrdinaryRemoval.h"
#include "port_cluster_removal_fixture.h"
#include "ordinary_removal_fixture.h"
#include "ordinary_removal_expected.h"
#include <cstdio>
#include <stdexcept>
using namespace sc2k::sim;
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL ordinary:%d: %s (%s)\n",__LINE__,#c,error.c_str());return 1;}}while(0)
int main(){
    static_assert(std::size(ordinaryRemovalExpected)==224,"Complete native ordinary corpus required");
    for(unsigned profile=0;profile<std::size(ordinaryRemovalExpected);++profile){OrdinaryFixture f(profile);std::string error;const auto before=f.city->xbld;auto catalog=f.Catalog();
        auto op=OrdinaryRemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,f.Input(),f.Environment(),catalog,f.entities,error);CHECK(op);
        if(op->EntryEffects().acquireBitmapBuffer)f.trace.Add(0);if(op->EntryEffects().entity.invalidateActive)f.trace.Add(5);
        OrdinaryRemovalStepEffects step;
        for(unsigned advances=0;op->Stage()!=OrdinaryRemovalStage::Complete;++advances){CHECK(advances<20);CHECK(op->Advance(f.Environment(),f.Resources(),step,error));f.trace.Step(step);
            if(op->Stage()==OrdinaryRemovalStage::Presenting){f.Present(op->Streams(),op->Runtime());CHECK(op->ResumeAfterPresent(error));}
            else if(op->Stage()==OrdinaryRemovalStage::Waiting){f.Wait(op->Streams(),op->Runtime(),op->City(),op->State());CHECK(op->ResumeAfterWait(error));}
            else if(op->Stage()==OrdinaryRemovalStage::Frontend){f.Frontend(op->City(),op->State(),op->Streams(),op->Runtime());CHECK(op->ResumeAfterFrontend(error));}
        }
        CHECK(step.redraw&&step.redraw->redraw.selection.stage==DirtyRedrawStage::ResourcesUnavailable&&step.redraw->redraw.selection.initializeRequested);
        CHECK(step.redraw->redraw.events.size()==1&&step.redraw->redraw.events[0].kind==DirtyRedrawEventKind::InitializationRequested);
        CHECK(f.city->xbld==before);CHECK(op->Commit(*f.city,*f.state,f.random,f.runtime,error));
        if(f.Packet()!=ordinaryRemovalExpected[profile]){std::fprintf(stderr,"Native ordinary%u expected%08X actual%08X\n",profile,ordinaryRemovalExpected[profile],f.Packet());return 1;}
        CHECK(f.random.State().game==7&&f.random.State().feedback==9);
    }

    for(unsigned animated=0;animated<2;++animated){PortClusterFixture f(0);std::string error;f.city->xbld.fill(0);f.city->xbld[17*128+17]=0xff;f.city->xzon[17*128+17]=0xf7;
        BuildingSizes sizes;sizes.fill(1);BuildingCatalog catalog(sizes,std::nullopt,std::nullopt);auto p=f.Environment();OrdinaryRemovalEnvironment e{p.tile,p.redraw};
        auto r=f.Resources();TerrainReconstructionTables terrain;OrdinaryRemovalResources resources{r.tiles,r.entities,r.names,r.sprites,r.metrics,terrain};
        auto op=OrdinaryRemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,{17,17,0,animated!=0,false},e,catalog,f.entities,error);CHECK(op);
        OrdinaryRemovalStepEffects step;CHECK(op->Advance(e,resources,step,error));
        if(animated){CHECK(op->Stage()==OrdinaryRemovalStage::Presenting&&step.frame&&step.frame->crtDraws==2);CHECK(op->City().xbld[17*128+17]==0xff);CHECK(op->ResumeAfterPresent(error));CHECK(op->Advance(e,resources,step,error));CHECK(op->Stage()==OrdinaryRemovalStage::Waiting);CHECK(op->ResumeAfterWait(error));CHECK(op->Advance(e,resources,step,error));}
        CHECK(op->Stage()==OrdinaryRemovalStage::Frontend&&step.prefix&&step.prefix->availability);CHECK(op->City().xbld[17*128+17]==0xff);
        op->State().availability.masks[5]=0x12345678;op->City().xbld[17*128+17]=0xca;op->City().xter[17*128+17]=1;
        CHECK(op->ResumeAfterFrontend(error));CHECK(op->Advance(e,resources,step,error));CHECK(op->Stage()==OrdinaryRemovalStage::Complete&&step.footprint&&step.redraw);
        CHECK(op->Commit(*f.city,*f.state,f.random,f.runtime,error));CHECK(f.city->xbld[17*128+17]==0&&f.state->availability.masks[5]==0x12345678);CHECK(!op->Commit(*f.city,*f.state,f.random,f.runtime,error));
    }
    for(unsigned control=0;control<2;++control){PortClusterFixture f(0);std::string error;f.city->xbld.fill(0);f.city->xbld[17*128+17]=control?0x49:6;f.city->xzon[17*128+17]=2;f.city->altm[17*128+17]=5;f.city->xter[17*128+17]=control?0:17;
        if(control)for(int x=16;x<=17;++x)for(int y=16;y<=17;++y){f.city->altm[x*128+y]=5;f.city->xter[x*128+y]=0;}
        auto catalog=f.Catalog();auto p=f.Environment();OrdinaryRemovalEnvironment e{p.tile,p.redraw};auto r=f.Resources();TerrainReconstructionTables terrain;OrdinaryRemovalResources resources{r.tiles,r.entities,r.names,r.sprites,r.metrics,terrain};
        auto op=OrdinaryRemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,{17,17,0,true,false},e,catalog,f.entities,error);CHECK(op);OrdinaryRemovalStepEffects step;
        CHECK(op->Advance(e,resources,step,error));CHECK(op->ResumeAfterPresent(error));CHECK(op->Advance(e,resources,step,error));CHECK(op->Stage()==OrdinaryRemovalStage::Waiting);
        op->State().waterLevel=control?0:9;op->State().controls.mode=control?1:0;
        CHECK(op->ResumeAfterWait(error));CHECK(op->Advance(e,resources,step,error));
        if(control){CHECK(op->Stage()==OrdinaryRemovalStage::Presenting);CHECK(op->ResumeAfterPresent(error));CHECK(op->Advance(e,resources,step,error));CHECK(op->ResumeAfterWait(error));CHECK(op->Advance(e,resources,step,error));}
        CHECK(op->Commit(*f.city,*f.state,f.random,f.runtime,error));
        if(control==0)CHECK((f.city->xbit[17*128+17]&4)&&((f.city->altm[17*128+17]>>5)&31)==9);
        else CHECK(f.city->xbld[17*128+17]==0);
    }

    // Two exact frame boundaries: Present precedes first-frame sound and both
    // waits; Ready/Complete owners are sealed and publication is single-use.
    {OrdinaryFixture f(75);std::string error;auto catalog=f.Catalog();auto op=OrdinaryRemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,f.Input(),f.Environment(),catalog,f.entities,error);CHECK(op);
        CHECK(!op->ResumeAfterPresent(error)&&!op->ResumeAfterWait(error)&&!op->ResumeAfterFrontend(error));
        for(unsigned owner=0;owner<4;++owner){bool sealed=false;try{if(owner==0)op->City();else if(owner==1)op->State();else if(owner==2)op->Streams();else op->Runtime();}catch(const std::logic_error&){sealed=true;}CHECK(sealed);}
        OrdinaryRemovalStepEffects step;
        for(unsigned frame=0;frame<2;++frame){CHECK(op->Advance(f.Environment(),f.Resources(),step,error));CHECK(step.frame&&step.frame->requests.size()==4&&!step.frame->events.empty()&&step.frame->events.back().kind==RemovalExplosionEventKind::Present);
            for(const auto& e:step.frame->events)CHECK(e.kind!=RemovalExplosionEventKind::Sound&&e.kind!=RemovalExplosionEventKind::Wait);
            CHECK(op->Runtime().rasterClip.left==0&&op->Runtime().rasterClip.bottom==0&&op->Runtime().shadowMode==0xdeadbeef&&op->Runtime().bufferBound);
            const auto count=step.frame->events.size();CHECK(!op->Advance(f.Environment(),f.Resources(),step,error)&&step.frame->events.size()==count);CHECK(!op->ResumeAfterWait(error)&&!op->ResumeAfterFrontend(error)&&!op->Commit(*f.city,*f.state,f.random,f.runtime,error));
            CHECK(op->ResumeAfterPresent(error));CHECK(op->Advance(f.Environment(),f.Resources(),step,error));CHECK(op->Stage()==OrdinaryRemovalStage::Waiting&&step.events.size()==(frame?1:2));
            if(frame==0)CHECK(step.events[0].kind==OrdinaryRemovalEventKind::Sound&&step.events[0].value==504);CHECK(step.events.back().kind==OrdinaryRemovalEventKind::Wait&&step.events.back().value==100);
            CHECK(!op->ResumeAfterPresent(error)&&!op->ResumeAfterFrontend(error));CHECK(op->ResumeAfterWait(error));
        }
        CHECK(op->Advance(f.Environment(),f.Resources(),step,error));CHECK(op->Stage()==OrdinaryRemovalStage::Complete&&step.footprint&&step.redraw);CHECK(op->Commit(*f.city,*f.state,f.random,f.runtime,error));CHECK(!op->Commit(*f.city,*f.state,f.random,f.runtime,error));
    }
    // A failed redraw after a real frontend return preserves the preceding
    // prefix effects and every root packet field, despite private edits.
    {OrdinaryFixture f(204);std::string error;auto input=f.Input();input.animated=false;auto catalog=f.Catalog();const auto before=f.Packet();const auto newspaper=f.state->settings.newspaperExtra;
        auto op=OrdinaryRemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,input,f.Environment(),catalog,f.entities,error);CHECK(op);OrdinaryRemovalStepEffects step;CHECK(op->Advance(f.Environment(),f.Resources(),step,error));CHECK(op->Stage()==OrdinaryRemovalStage::Frontend&&step.prefix&&step.prefix->availability);
        const auto count=step.prefix->availability->count;CHECK(count>0);const auto mask=step.prefix->availability->events[count-1].mask5;
        (*op->City().xtxt)[f.f.x*128+f.f.y]=241;op->Streams().Crt();op->State().settings.newspaperExtra=777;
        CHECK(op->ResumeAfterFrontend(error));CHECK(!op->Advance(f.Environment(),f.Resources(),step,error));CHECK(op->Stage()==OrdinaryRemovalStage::Failed&&step.prefix&&step.prefix->availability&&step.prefix->availability->count==count&&step.prefix->availability->events[count-1].mask5==mask);
        CHECK(f.Packet()==before&&f.state->settings.newspaperExtra==newspaper&&!op->Commit(*f.city,*f.state,f.random,f.runtime,error));bool sealed=false;try{static_cast<const OrdinaryRemovalOperation&>(*op).City();}catch(const std::logic_error&){sealed=true;}CHECK(sealed);
    }
    // Successful numeric surface redraw after callback owner edits. Clear
    // marker/entity fixtures and suppress footprint draws to isolate FB's CRT.
    {OrdinaryFixture f(75);std::string error;auto catalog=f.Catalog();auto op=OrdinaryRemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,f.Input(),f.Environment(),catalog,f.entities,error);CHECK(op);OrdinaryRemovalStepEffects step;
        for(unsigned frame=0;frame<2;++frame){CHECK(op->Advance(f.Environment(),f.Resources(),step,error));CHECK(op->ResumeAfterPresent(error));CHECK(op->Advance(f.Environment(),f.Resources(),step,error));
            if(frame==0){CHECK(op->ResumeAfterWait(error));continue;}
            op->City().xtxt->fill(0);op->City().xthg->fill(0);(*op->City().xtxt)[20*128+20]=0xfb;for(const auto& [x,y]:f.f.Cells())op->City().xter[x*128+y]=1;
            op->Runtime().dirty={-100000,-100000,100000,100000};op->Streams().Crt();op->Streams().Game(19);op->Streams().Feedback(7);op->State().settings.newspaperExtra=333;
        }
        Random expected(op->Streams().State());expected.Crt();auto environment=f.Environment();environment.redraw.view.hasBackingStore=environment.redraw.view.hasBitmap=true;
        CHECK(op->ResumeAfterWait(error));CHECK(op->Advance(environment,f.Resources(),step,error));CHECK(step.redraw&&step.redraw->redraw.selection.stage==DirtyRedrawStage::Draw&&step.redraw->redraw.overlay.crtDraws==1&&step.footprint->crtDraws==0);
        const DirtyRedrawEventKind ordered[]={DirtyRedrawEventKind::AcquireBuffer,DirtyRedrawEventKind::PrepareRaster,DirtyRedrawEventKind::AcquireDC,DirtyRedrawEventKind::Fill,DirtyRedrawEventKind::ReleaseDC,DirtyRedrawEventKind::Draw,DirtyRedrawEventKind::Cleanup,DirtyRedrawEventKind::ReleaseBuffer,DirtyRedrawEventKind::Invalidate};
        CHECK(step.redraw->redraw.events.size()==std::size(ordered));for(unsigned i=0;i<std::size(ordered);++i)CHECK(step.redraw->redraw.events[i].kind==ordered[i]);
        CHECK(op->Commit(*f.city,*f.state,f.random,f.runtime,error));CHECK(f.random.State().crt==expected.State().crt&&f.random.State().game==expected.State().game&&f.random.State().feedback==expected.State().feedback&&f.state->settings.newspaperExtra==333);CHECK(!f.runtime.bufferBound&&f.runtime.rasterClip.right==0);
    }
    for(unsigned control=0;control<9;++control){OrdinaryFixture f(24);std::string error;auto input=f.Input();auto catalog=f.Catalog();
        if(control<4){if(control==0)input.x=-1;else if(control==1)input.x=128;else if(control==2)input.y=-1;else input.y=128;}
        else if(control<8){const unsigned ids[]={0,0x3f,0xdd,0x51};f.city->xbld[f.f.x*128+f.f.y]=static_cast<std::uint8_t>(ids[control-4]);}
        else{f.city->xbld[16*128+28]=0x49;f.city->xzon[16*128+28]=0xf0;f.city->xbit[16*128+28]=4;}
        const auto before=f.Packet();CHECK(!OrdinaryRemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,input,f.Environment(),catalog,f.entities,error));CHECK(f.Packet()==before&&!error.empty());
    }
    // Reached vs unused input validation: unanimated raw zoom and size0 FB are
    // accepted, but a reached outside projection and animated frames reject.
    for(unsigned control=0;control<4;++control){OrdinaryFixture f(control==1?223:control==2?221:0);std::string error;auto input=f.Input();auto catalog=f.Catalog();if(control<2){input.receiverZoom=65535;input.animated=control==1;}else input.animated=true;
        if(control==1){BuildingSizes sizes;sizes.fill(0);catalog=BuildingCatalog(sizes,std::nullopt,std::nullopt);f.city->xtxt.reset();f.city->xmic.reset();}
        if(control==3)input.receiverZoom=3;auto op=OrdinaryRemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,input,f.Environment(),catalog,f.entities,error);
        if(control>=2)CHECK(!op);else{CHECK(op);if(control==1)CHECK(static_cast<const OrdinaryRemovalOperation&>(*op).Runtime().dirty.top==0);OrdinaryRemovalStepEffects step;CHECK(op->Advance(f.Environment(),f.Resources(),step,error));CHECK(op->Stage()==OrdinaryRemovalStage::Complete&&!step.frame);}
    }

}
