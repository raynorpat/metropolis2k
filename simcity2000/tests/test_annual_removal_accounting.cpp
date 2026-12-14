#include "annual_general_fixture.h"
#include "port_cluster_removal_fixture.h"
#include "port_cluster_removal_expected.h"
#include "tunnel_removal_fixture.h"
#include "tunnel_removal_expected.h"
#include "ordinary_removal_fixture.h"
#include <cstdio>
#include <utility>
using namespace sc2k::sim;
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL annual accounting:%d: %s (%s)\n",__LINE__,#c,error.c_str());return 1;}}while(0)
int AnnualRemovalAccounting(){
    {PortClusterFixture f(3);std::string error;const auto input=f.Input();auto w=GeneralAnnualFixture(*f.city,*f.state,f.random,f.runtime,input.x,input.y,error);CHECK(w);auto env=[&](){const auto e=f.Environment();return RemovalEnvironment{e.tile,e.redraw,0};};TerrainReconstructionTables terrain;
        CHECK(w->StartPlantRemoval(123,input.receiverZoom,env(),f.Catalog(),f.entities,error));if(w->PendingPlant()->EntryEffects().acquireBitmapBuffer)f.trace.Add(0);if(w->PendingPlant()->EntryEffects().entity.invalidateActive)f.trace.Add(5);
        for(unsigned n=0;w->PendingPlant()->Stage()!=RemovalStage::Complete;++n){CHECK(n<5);RemovalStepEffects step;CHECK(w->AdvancePlantRemoval(env(),{f.tiles,f.entities,f.names,f.sprites,f.metrics,terrain},step,error));f.trace.Step(std::get<PortClusterRemovalStepEffects>(step));
            if(w->PendingPlant()->Stage()==RemovalStage::Presenting){f.Present(w->Streams(),w->Redraw());CHECK(w->ResumePlantAfterPresent(error));}else if(w->PendingPlant()->Stage()==RemovalStage::Waiting){f.Wait(w->Streams(),w->Redraw());CHECK(w->ResumePlantAfterWait(error));}
        }
        CHECK(w->FinishPlantRemoval(error));*f.city=std::as_const(*w).City();*f.state=std::as_const(*w).State();f.random=std::as_const(*w).Streams();f.runtime=std::as_const(*w).Redraw();CHECK(f.Packet()==port_clusterRemovalExpected[3]);CHECK((w->Effects().removalDraws==std::array<std::uint32_t,3>({0,3,0})));
    }
    {TunnelFixture f(3);std::string error;const auto input=f.Input();auto w=GeneralAnnualFixture(*f.city,*f.state,f.random,f.runtime,input.x,input.y,error);CHECK(w);auto env=[&](){const auto e=f.Environment();return RemovalEnvironment{e.tile,e.redraw,0};};TerrainReconstructionTables terrain;BuildingCatalog catalog(std::nullopt,std::nullopt,std::nullopt);
        CHECK(w->StartPlantRemoval(123,input.receiverZoom,env(),catalog,f.entities,error));if(w->PendingPlant()->EntryEffects().acquireBitmapBuffer)f.trace.Add(0);if(w->PendingPlant()->EntryEffects().entity.invalidateActive)f.trace.Add(5);
        for(unsigned n=0;w->PendingPlant()->Stage()!=RemovalStage::Complete;++n){CHECK(n<5);RemovalStepEffects step;CHECK(w->AdvancePlantRemoval(env(),{f.tiles,f.entities,f.names,f.sprites,f.metrics,terrain},step,error));f.trace.Step(std::get<TunnelRemovalStepEffects>(step));
            if(w->PendingPlant()->Stage()==RemovalStage::Presenting){f.Present(w->Streams(),w->Redraw());CHECK(w->ResumePlantAfterPresent(error));}else if(w->PendingPlant()->Stage()==RemovalStage::Waiting){f.Wait(w->Streams(),w->Redraw());CHECK(w->ResumePlantAfterWait(error));}
        }
        CHECK(w->FinishPlantRemoval(error));*f.city=std::as_const(*w).City();*f.state=std::as_const(*w).State();f.random=std::as_const(*w).Streams();f.runtime=std::as_const(*w).Redraw();CHECK(f.Packet()==tunnelRemovalExpected[3]);CHECK((w->Effects().removalDraws==std::array<std::uint32_t,3>({0,4,0})));
    }
    // Two size2 frames:16 internal CRT calls. Suppress the four footprint draws,
    // then one FB overlay consumes CRT and one kind6 entity consumes feedback.
    // Three external callback draws must stay outside annual removal accounting.
    {OrdinaryFixture f(75);std::string error;const auto input=f.Input();auto w=GeneralAnnualFixture(*f.city,*f.state,f.random,f.runtime,input.x,input.y,error);CHECK(w);auto env=[&](){const auto e=f.Environment();return RemovalEnvironment{e.tile,e.redraw,0};};CHECK(w->StartPlantRemoval(123,input.receiverZoom,env(),f.Catalog(),f.entities,error));RemovalStepEffects step;
        for(unsigned frame=0;frame<2;++frame){CHECK(w->AdvancePlantRemoval(env(),f.Resources(),step,error)&&w->PendingPlant()->Stage()==RemovalStage::Presenting);CHECK(w->ResumePlantAfterPresent(error));CHECK(w->AdvancePlantRemoval(env(),f.Resources(),step,error)&&w->PendingPlant()->Stage()==RemovalStage::Waiting);if(frame==0)CHECK(w->ResumePlantAfterWait(error));}
        w->City().xtxt->fill(0);w->City().xthg->fill(0);(*w->City().xtxt)[20*128+20]=0xfb;(*w->City().xtxt)[21*128+20]=201;auto& records=*w->City().xthg;records[0]=6;records[3]=21;records[4]=20;
        f.sprites.horizontalDivisor.fill(1);f.sprites.verticalDivisor.fill(1);for(const auto& [x,y]:f.f.Cells())w->City().xter[x*128+y]=1;
        w->Redraw().dirty={-100000,-100000,100000,100000};w->Streams().Crt();w->Streams().Game(19);w->Streams().Feedback(7);
        Random expected(w->Streams().State());expected.Crt();expected.Feedback(2);auto e=env();e.redraw.view.hasBackingStore=e.redraw.view.hasBitmap=true;
        CHECK(w->ResumePlantAfterWait(error)&&w->AdvancePlantRemoval(e,f.Resources(),step,error));CHECK(w->PendingPlant()->Stage()==RemovalStage::Complete);
        const auto& ordinary=std::get<OrdinaryRemovalStepEffects>(step);CHECK(ordinary.footprint->crtDraws==0&&ordinary.redraw->redraw.overlay.crtDraws==1&&ordinary.redraw->redraw.overlay.feedbackDraws==1);
        CHECK((w->Effects().removalDraws==std::array<std::uint32_t,3>({0,17,1})));const auto actual=std::as_const(*w).Streams().State();CHECK(actual.crt==expected.State().crt&&actual.game==expected.State().game&&actual.feedback==expected.State().feedback);
        CHECK(w->FinishPlantRemoval(error));
    }
    return 0;
}
