#include "sim/PortClusterRemoval.h"
#include "sim/BuildingCatalog.h"
#include "tunnel_removal_fixture.h"
#include "port_cluster_removal_fixture.h"
#include "port_cluster_removal_expected.h"
#include <cstdio>
#include <stdexcept>
using namespace sc2k::sim;
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL port:%d: %s (%s)\n",__LINE__,#c,error.c_str());return 1;}}while(0)
int main(){
    static_assert(std::size(port_clusterRemovalExpected)==102,"Complete native port corpus required");
    for(unsigned profile=0;profile<std::size(port_clusterRemovalExpected);++profile){
        PortClusterFixture f(profile);std::string error;const auto original=f.city->xbld;auto catalog=f.Catalog();
        auto op=PortClusterRemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,f.Input(),f.Environment(),catalog,f.entities,error);CHECK(op);
        if(op->EntryEffects().acquireBitmapBuffer)f.trace.Add(0);if(op->EntryEffects().entity.invalidateActive)f.trace.Add(5);
        PortClusterRemovalStepEffects step;CHECK(op->Advance(f.Environment(),f.Resources(),step,error));f.trace.Step(step);
        if(f.f.animated){CHECK(op->Stage()==PortClusterRemovalStage::Presenting);f.Present(op->Streams(),op->Runtime());CHECK(op->ResumeAfterPresent(error));CHECK(op->Advance(f.Environment(),f.Resources(),step,error));f.trace.Step(step);
            CHECK(op->Stage()==PortClusterRemovalStage::Waiting);f.Wait(op->Streams(),op->Runtime());CHECK(op->ResumeAfterWait(error));CHECK(op->Advance(f.Environment(),f.Resources(),step,error));f.trace.Step(step);}
        CHECK(op->Stage()==PortClusterRemovalStage::Complete&&f.city->xbld==original);CHECK(op->Commit(*f.city,*f.state,f.random,f.runtime,error));
        if(f.Packet()!=port_clusterRemovalExpected[profile]){std::fprintf(stderr,"Native port%u expected%08X actual%08X\n",profile,port_clusterRemovalExpected[profile],f.Packet());return 1;}
    }

    {PortClusterFixture f(3);std::string error;f.state->controls.rotation=65535;auto catalog=f.Catalog();auto environment=f.Environment();environment.tile.rotation=65535;
        auto op=PortClusterRemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,f.Input(),environment,catalog,f.entities,error);CHECK(op);
        PortClusterRemovalStepEffects step;CHECK(op->Advance(environment,f.Resources(),step,error));CHECK(op->Stage()==PortClusterRemovalStage::Presenting);
    }
    {PortClusterFixture f(0);std::string error;BuildingSizes sizes;sizes.fill(0);BuildingCatalog catalog(sizes,std::nullopt,std::nullopt);auto input=f.Input();input.animated=false;f.state->controls.rotation=65535;
        auto op=PortClusterRemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,input,f.Environment(),catalog,f.entities,error);CHECK(op);
    }
    BuildingSizes sizes;sizes.fill(1);CornerMarkers corners{};corners.fill(0xf0);
    BuildingCatalog catalog(sizes,corners,std::nullopt);
    for(unsigned family=0;family<2;++family)for(unsigned animated=0;animated<2;++animated){
        TunnelFixture f(0);std::string error;f.city->xbld.fill(0);f.city->xzon.fill(0);f.city->xbit.fill(0);f.city->xtxt->fill(0);
        const unsigned base=family?0xdf:0xdd;
        for(int x=16;x<19;++x)for(int y=16;y<19;++y){auto i=x*128+y;f.city->xbld[i]=base+(x+y)%2;f.city->xzon[i]=0xe7;f.city->xbit[i]=0xff;f.city->xter[i]=37;}
        const auto original=f.city->xbld;const auto terrain=f.city->xter;const auto altitude=f.city->altm;
        PortClusterRemovalInput input{17,17,0,animated!=0,false};auto e=f.Environment();
        PortClusterRemovalEnvironment environment{e.tile,e.redraw};auto r=f.Resources();PortClusterRemovalResources resources{r.tiles,r.entities,r.names,r.sprites,r.metrics};
        auto op=PortClusterRemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,input,environment,catalog,f.entities,error);CHECK(op);
        PortClusterRemovalStepEffects step;CHECK(op->Advance(environment,resources,step,error));
        unsigned writes=0;for(const auto& event:step.events)if(event.kind==PortClusterRemovalEventKind::TileWrite)++writes;
        CHECK(writes>9);CHECK(step.crtDraws==writes*((family?0:1)+2*animated));CHECK(step.requests.size()==writes*animated);
        CHECK(f.city->xbld==original);
        if(animated){CHECK(op->Stage()==PortClusterRemovalStage::Presenting);CHECK(op->Runtime().rasterClip.right==0);CHECK(op->ResumeAfterPresent(error));CHECK(op->Advance(environment,resources,step,error));CHECK(op->Stage()==PortClusterRemovalStage::Waiting);CHECK(op->ResumeAfterWait(error));CHECK(op->Advance(environment,resources,step,error));}
        CHECK(op->Stage()==PortClusterRemovalStage::Complete);CHECK(op->Commit(*f.city,*f.state,f.random,f.runtime,error));CHECK(!op->Commit(*f.city,*f.state,f.random,f.runtime,error));
        CHECK(f.city->altm==altitude&&f.city->xter==terrain);
        for(int x=16;x<19;++x)for(int y=16;y<19;++y){auto i=x*128+y;CHECK(f.city->xbld[i]<(family?1:5));CHECK(family||f.city->xbld[i]>0);CHECK(f.city->xbit[i]==0x3d&&f.city->xzon[i]==7);}
    }
    // Unsafe south read must not alias the next column; failed private work
    // cannot replace roots or the previously published effects.
    for(unsigned family=0;family<2;++family){PortClusterFixture f(0);std::string error;f.city->xbld.fill(0);f.city->xbld[17*128+127]=static_cast<std::uint8_t>(0xdd+2*family);f.city->xbld[18*128]=static_cast<std::uint8_t>(0xdd+2*family);
        auto input=f.Input();input.x=17;input.y=127;auto catalog=f.Catalog();const auto before=f.Packet();
        auto op=PortClusterRemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,input,f.Environment(),catalog,f.entities,error);CHECK(op);
        PortClusterRemovalStepEffects step;step.crtDraws=77;CHECK(!op->Advance(f.Environment(),f.Resources(),step,error));CHECK(step.crtDraws==77&&error.find("neighbor")!=std::string::npos);CHECK(op->Stage()==PortClusterRemovalStage::Failed&&f.Packet()==before);CHECK(!op->Commit(*f.city,*f.state,f.random,f.runtime,error));
        bool sealed=false;try{static_cast<const PortClusterRemovalOperation&>(*op).City();}catch(const std::logic_error&){sealed=true;}CHECK(sealed);
    }
    // A signed -1 classification admits the port route (native corpus size2).
    // A genuine13 classification belongs to the earlier bridge-chain route.
    {PortClusterFixture f(30);std::string error;BuildingSizes sizes;sizes.fill(2);CornerMarkers corners;for(unsigned i=0;i<16;++i)corners[i]=static_cast<std::uint16_t>(0x10<<(i%4));BuildingCatalog catalog(sizes,corners,std::nullopt);
        f.city->xzon[17*128+17]=0x87;f.city->xbld[17*128+16]=0x49;f.city->xzon[17*128+16]=0xf0;f.city->xbit[17*128+16]=4;
        CHECK(!PortClusterRemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,f.Input(),f.Environment(),catalog,f.entities,error));CHECK(error.find("bridge")!=std::string::npos);
    }
    // Host callbacks change all owners; final redraw uses the fresh environment
    // and can successfully draw/consume an overlay CRT value of its own.
    {PortClusterFixture f(3);std::string error;auto catalog=f.Catalog();auto op=PortClusterRemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,f.Input(),f.Environment(),catalog,f.entities,error);CHECK(op);
        PortClusterRemovalStepEffects step;CHECK(op->Advance(f.Environment(),f.Resources(),step,error));
        (*op->City().xtxt)[20*128+20]=0xfb;op->Streams().Crt();op->Streams().Game(19);op->Streams().Feedback(7);Random expected(op->Streams().State());expected.Crt();
        auto e=f.Environment();e.redraw.view.hasBackingStore=e.redraw.view.hasBitmap=true;
        CHECK(op->ResumeAfterPresent(error));CHECK(op->Advance(e,f.Resources(),step,error));CHECK(op->ResumeAfterWait(error));CHECK(op->Advance(e,f.Resources(),step,error));
        CHECK(step.redraw&&step.redraw->redraw.selection.stage==DirtyRedrawStage::Draw&&step.redraw->redraw.overlay.crtDraws==1);CHECK(op->Commit(*f.city,*f.state,f.random,f.runtime,error));CHECK(f.random.State().crt==expected.State().crt&&f.random.State().game==expected.State().game&&f.random.State().feedback==expected.State().feedback);
    }
    {PortClusterFixture f(3);std::string error;auto catalog=f.Catalog();const auto before=f.Packet();auto op=PortClusterRemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,f.Input(),f.Environment(),catalog,f.entities,error);CHECK(op);
        PortClusterRemovalStepEffects step;CHECK(op->Advance(f.Environment(),f.Resources(),step,error));CHECK(op->ResumeAfterPresent(error));CHECK(op->Advance(f.Environment(),f.Resources(),step,error));const auto count=step.events.size();
        (*op->City().xtxt)[17*128+17]=241;op->Streams().Crt();CHECK(op->ResumeAfterWait(error));CHECK(!op->Advance(f.Environment(),f.Resources(),step,error));CHECK(op->Stage()==PortClusterRemovalStage::Failed&&step.events.size()==count&&step.events.back().kind==PortClusterRemovalEventKind::Wait);CHECK(f.Packet()==before&&!op->Commit(*f.city,*f.state,f.random,f.runtime,error));
    }
    for(unsigned control=0;control<9;++control){PortClusterFixture f(0);std::string error;auto input=f.Input();auto catalog=f.Catalog();
        if(control<4){if(control==0)input.x=-1;else if(control==1)input.x=128;else if(control==2)input.y=-1;else input.y=128;}
        else if(control<7)f.city->xbld[17*128+17]=static_cast<std::uint8_t>(control==4?0:control==5?0xdc:0xe1);
        else{input.receiverZoom=65535;input.animated=control==7;}
        auto op=PortClusterRemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,input,f.Environment(),catalog,f.entities,error);
        if(control<8)CHECK(!op);else{CHECK(op);PortClusterRemovalStepEffects step;CHECK(op->Advance(f.Environment(),f.Resources(),step,error));CHECK(op->Stage()==PortClusterRemovalStage::Complete);}
    }

    {PortClusterFixture f(3);std::string error;auto catalog=f.Catalog();f.city->xbld[18*128+17]=0xdf;
        auto op=PortClusterRemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,f.Input(),f.Environment(),catalog,f.entities,error);CHECK(op);
        CHECK(!op->ResumeAfterPresent(error)&&!op->ResumeAfterWait(error));
        for(unsigned owner=0;owner<4;++owner){bool sealed=false;try{if(owner==0)op->City();else if(owner==1)op->State();else if(owner==2)op->Streams();else op->Runtime();}catch(const std::logic_error&){sealed=true;}CHECK(sealed);}
        PortClusterRemovalStepEffects step;CHECK(op->Advance(f.Environment(),f.Resources(),step,error));CHECK(op->City().xbld[18*128+17]==0xdf);
        const auto count=step.events.size();CHECK(!op->Advance(f.Environment(),f.Resources(),step,error)&&step.events.size()==count);CHECK(!op->ResumeAfterWait(error)&&!op->Commit(*f.city,*f.state,f.random,f.runtime,error));
        op->City().xbld[17*128+17]=0xe0; // A callback edit must survive; no body replay.
        CHECK(op->ResumeAfterPresent(error));CHECK(op->Advance(f.Environment(),f.Resources(),step,error));CHECK(op->Stage()==PortClusterRemovalStage::Waiting);
        CHECK(!op->ResumeAfterPresent(error));CHECK(op->ResumeAfterWait(error));CHECK(op->Advance(f.Environment(),f.Resources(),step,error));CHECK(op->Commit(*f.city,*f.state,f.random,f.runtime,error));CHECK(f.city->xbld[17*128+17]==0xe0);
    }

}
