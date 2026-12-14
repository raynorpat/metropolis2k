#include "sim/GrowthMaintenance.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "growth_maintenance_fixture.h"
#include "growth_maintenance_tile_expected.h"
#include "growth_domain_expected.h"
#include "ordinary_removal_fixture.h"
#include "tunnel_removal_fixture.h"
#include <cstdio>
#include <stdexcept>
#include <utility>
#include <memory>
using namespace sc2k::sim;
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL growth maintenance:%d: %s (%s)\n",__LINE__,#c,error.c_str());return 1;}}while(0)
int GrowthRemovalNative();
int main(){
    if(GrowthRemovalNative())return 1;
    // Underground35 calls general removal without animation, but a tunnel
    // still has a real presentation boundary. No caller notice follows it.
    {
        TunnelFixture f(3);std::string error;const auto input=f.Input();const auto root=input.x*128+input.y;
        f.city->xzon[root]=0xba;(*f.city->xund)[root]=35;f.state->accounts[14].rate=0;f.random=Random({7,f.random.State().crt,0});
        auto op=GrowthMaintenanceOperation::Begin(*f.city,*f.state,f.random,f.runtime,{input.x,input.y},{123,false},error);CHECK(op);
        CHECK(op->Advance({std::nullopt,0,0},error)&&op->Stage()==GrowthMaintenanceStage::NeedsRemoval);CHECK(!op->PendingCenter()&&!op->PendingRemoval()->animated);
        auto env=[&](){const auto e=f.Environment();return RemovalEnvironment{e.tile,e.redraw,999};};BuildingCatalog catalog(std::nullopt,std::nullopt,std::nullopt);TerrainReconstructionTables terrain;
        CHECK(op->StartRemoval({123,false},input.receiverZoom,env(),catalog,f.entities,error));CHECK(op->Removal()->Route()==RemovalRoute::Tunnel);unsigned presents=0;
        for(unsigned n=0;op->Removal()->Stage()!=RemovalStage::Complete;++n){CHECK(n<8);RemovalStepEffects step;CHECK(op->AdvanceRemoval(env(),{f.tiles,f.entities,f.names,f.sprites,f.metrics,terrain},step,error));
            if(op->Removal()->Stage()==RemovalStage::Presenting){++presents;CHECK(op->ResumeAfterPresent(error));}
            else if(op->Removal()->Stage()==RemovalStage::Waiting){CHECK(op->ResumeAfterWait(error));}
        }
        CHECK(presents>0&&op->FinishRemoval(error)&&op->Stage()==GrowthMaintenanceStage::Complete);CHECK(!op->Effects().noticeCalled&&!op->Effects().undergroundWrite);CHECK(!op->Advance({std::nullopt,0,0},error));
        GrowthMaintenanceEffects published;CHECK(op->Commit(*f.city,*f.state,f.random,f.runtime,published,error));CHECK(!published.noticeCalled&&!published.undergroundWrite);
    }
    // Center can replace the selected highway with an ordinary building. The
    // actual general child owns its callbacks; only its completed return may
    // reach the caller's late notice insertion.
    for(unsigned noticeCase=0;noticeCase<4;++noticeCase){
        OrdinaryFixture f(75);std::string error;const auto input=f.Input();const auto root=input.x*128+input.y;
        f.city->xbld[root]=0x51;f.city->xzon[root]=0x80;f.state->accounts[12].rate=0;f.random=Random({7,f.f.seed,0});
        auto op=GrowthMaintenanceOperation::Begin(*f.city,*f.state,f.random,f.runtime,{input.x,input.y},{123,false},error);CHECK(op);
        CHECK(op->Advance({std::nullopt,0,0},error)&&op->Stage()==GrowthMaintenanceStage::NeedsCenter);
        op->City().xbld[root]=static_cast<std::uint8_t>(f.f.building);
        CHECK(op->ResumeAfterCenter(error));const auto request=op->PendingRemoval();CHECK(request&&request->animated&&request->receiver.receiverToken==123);
        auto env=[&](){const auto e=f.Environment();return RemovalEnvironment{e.tile,e.redraw,999};};
        CHECK(!op->StartRemoval({999,false},input.receiverZoom,env(),f.Catalog(),f.entities,error));CHECK(op->Stage()==GrowthMaintenanceStage::NeedsRemoval&&op->RemovalCallId()==0);
        BuildingCatalog missing(std::nullopt,std::nullopt,std::nullopt);CHECK(!op->StartRemoval({123,false},input.receiverZoom,env(),missing,f.entities,error));CHECK(op->Stage()==GrowthMaintenanceStage::NeedsRemoval&&op->RemovalCallId()==0&&std::as_const(*op).City().xbld[root]==f.f.building);
        CHECK(op->StartRemoval({123,false},input.receiverZoom,env(),f.Catalog(),f.entities,error));CHECK(op->Removal()->Route()==RemovalRoute::Ordinary&&op->RemovalCallId()==1&&op->RemovalDepth()==1);
        CHECK(!op->FinishRemoval(error));
        for(unsigned n=0;op->Removal()->Stage()!=RemovalStage::Complete;++n){CHECK(n<12);RemovalStepEffects step;CHECK(op->AdvanceRemoval(env(),f.Resources(),step,error));
            if(op->Removal()->Stage()==RemovalStage::Presenting){f.Present(op->Streams(),op->Runtime());CHECK(op->ResumeAfterPresent(error));}
            else if(op->Removal()->Stage()==RemovalStage::Waiting){f.Wait(op->Streams(),op->Runtime(),op->City(),op->State());op->State().messages.notices[0].words={72,100};CHECK(op->ResumeAfterWait(error));}
        }
        CHECK(f.trace.waits>0&&op->Effects().removalDraws[1]>0&&!op->Effects().noticeCalled);
        CHECK(op->FinishRemoval(error)&&op->Stage()==GrowthMaintenanceStage::Ready&&!op->Removal());CHECK(!op->FinishRemoval(error));
        GrowthMaintenanceEffects published;CHECK(!op->Commit(*f.city,*f.state,f.random,f.runtime,published,error)&&f.city->xbld[root]==0x51);
        NoticePriorities priorities{};priorities[39]=101;
        const bool ok=op->Advance({noticeCase==0?std::optional<NoticePriorities>(priorities):std::nullopt,noticeCase==2?1u:0u,noticeCase==3?1u:0u},error);
        if(noticeCase==1){CHECK(!ok&&op->Stage()==GrowthMaintenanceStage::Failed);CHECK(!op->Commit(*f.city,*f.state,f.random,f.runtime,published,error)&&f.city->xbld[root]==0x51);bool sealed=false;try{std::as_const(*op).City();}catch(const std::logic_error&){sealed=true;}CHECK(sealed);}
        else{CHECK(ok&&op->Stage()==GrowthMaintenanceStage::Complete&&op->Effects().noticeCalled);const auto& queue=std::as_const(*op).State().messages.notices;CHECK(queue[0].words[0]==(noticeCase==0?39:72));if(noticeCase==0)CHECK(queue[0].words[1]==101&&queue[1].words[0]==72);CHECK(op->Commit(*f.city,*f.state,f.random,f.runtime,published,error)&&published.noticeCalled);}
    }
    static_assert(std::size(growthMaintenanceTileExpected)==2196);
    for(unsigned profile=0;profile<std::size(growthMaintenanceTileExpected);++profile){GrowthMaintenanceFixture f(profile);std::string error;const auto root=f.f.x*128+f.f.y;const auto buildings=f.city->xbld,bits=f.city->xbit,zones=f.city->xzon;const auto under=*f.city->xund;const auto counts=f.state->buildingTileCounts;
        auto op=GrowthMaintenanceOperation::Begin(*f.city,*f.state,f.random,f.runtime,{static_cast<std::int16_t>(f.f.x),static_cast<std::int16_t>(f.f.y)},{0x2002000,false},error);CHECK(op);
        bool denied=false;try{op->State();}catch(const std::logic_error&){denied=true;}CHECK(denied);CHECK(op->Advance({std::nullopt,0,0},error));const auto& read=std::as_const(*op);const auto& effects=op->Effects();
        unsigned route=effects.undergroundWrite?3:0;std::uint32_t view=0,x=0,y=0,animated=0;
        if(op->Stage()==GrowthMaintenanceStage::NeedsCenter){route=1;const auto p=op->PendingCenter();CHECK(p&&!op->PendingRemoval());x=(*p)[0];y=(*p)[1];}
        else if(op->Stage()==GrowthMaintenanceStage::NeedsRemoval){route=2;const auto p=op->PendingRemoval();CHECK(p&&!op->PendingCenter());view=p->receiver.receiverToken;x=p->x;y=p->y;animated=p->animated;}
        else CHECK(op->Stage()==GrowthMaintenanceStage::Complete);
        // Native per-tile projection excludes the full-pass corner/F7/view
        // prologue and ISA-only trace. Every compared argument comes from the
        // actual pending effect; no entry/call/write receipt is synthesized.
        GrowthMaintenanceHash h;h.Add(route,1);h.Add((*read.City().xund)[root],1);h.Add(read.State().support.native004B301C,2);const auto streams=read.Streams().State();h.Add(streams.crt,4);h.Add(streams.feedback,4);h.Add(effects.admissionDraws[1],1);h.Add(effects.admissionDraws[2],1);for(auto n:{view,x,y,animated})h.Add(n,4);
        if(h.value!=growthMaintenanceTileExpected[profile]){std::fprintf(stderr,"Native growth maintenance%u expected%08X actual%08X\n",profile,growthMaintenanceTileExpected[profile],h.value);return 1;}
        CHECK(read.City().xbld==buildings&&read.City().xbit==bits&&read.City().xzon==zones&&read.State().buildingTileCounts==counts&&streams.game==7);auto expectedUnder=under;expectedUnder[root]=static_cast<std::uint8_t>(route==3?0:f.f.under);CHECK(*read.City().xund==expectedUnder);
        CHECK(read.Runtime().dirty.left==11&&read.Runtime().dirty.top==22&&read.Runtime().dirty.right==33&&read.Runtime().dirty.bottom==44&&read.Runtime().shadowMode==0xdeadbeef);CHECK(effects.admissionDraws[0]==0&&!effects.noticeCalled);
        CHECK(*f.city->xund==under&&f.state->support.native004B301C==f.f.count&&f.random.State().crt==f.f.seed&&f.random.State().feedback==f.f.feedback);
        GrowthMaintenanceEffects published;published.noticeCalled=true;
        if(op->Stage()==GrowthMaintenanceStage::Complete){CHECK(op->Commit(*f.city,*f.state,f.random,f.runtime,published,error));CHECK(*f.city->xund==expectedUnder&&f.random.State().crt==streams.crt&&f.random.State().feedback==streams.feedback);CHECK(!op->Commit(*f.city,*f.state,f.random,f.runtime,published,error));}
        else CHECK(!op->Commit(*f.city,*f.state,f.random,f.runtime,published,error)&&published.noticeCalled);
    }
    // Native admitted classification chooses the owning helper. A rejected
    // admission still reaches ED/metadata suffixes in the original caller;
    // excluded helper domains never consume THIS component's admission.
    for(unsigned id=0;id<256;++id)for(unsigned reject=0;reject<2;++reject){std::string error;auto c=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();c->xbld[16*128+28]=static_cast<std::uint8_t>(id);c->xzon[16*128+28]=0x80;c->xbit[16*128+28]=0x40;Random r({7,0,static_cast<std::uint16_t>(reject?2:0)});DirtyRedrawRuntime rt;
        const auto owner=growthDomainExpected[id*2].owner;const bool selected=owner==0||owner==1||owner==5;auto op=GrowthMaintenanceOperation::Begin(*c,*state,r,rt,{16,28},{0x2002000,false},error);
        CHECK(bool(op)==selected&&r.State().feedback==(reject?2:0)&&c->xbld[16*128+28]==id);
        if(selected){CHECK(op->Advance({std::nullopt,0,0},error));const auto& expected=growthDomainExpected[id*2+reject];CHECK(op->Effects().admissionDraws[2]==expected.feedback&&std::as_const(*op).Streams().State().feedback==expected.state);CHECK(op->Stage()==(owner==5&&!reject?GrowthMaintenanceStage::NeedsCenter:GrowthMaintenanceStage::Complete));}
    }
    for(unsigned admitted=0;admitted<2;++admitted){std::string error;auto c=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();c->xzon[16*128+28]=0xba;Random r({7,11,static_cast<std::uint16_t>(admitted?0:2)});DirtyRedrawRuntime rt;auto op=GrowthMaintenanceOperation::Begin(*c,*state,r,rt,{16,28},{0,false},error);CHECK(op);const bool ok=op->Advance({std::nullopt,0,0},error);CHECK(ok==!admitted&&r.State().crt==11&&!c->xund);CHECK(op->Stage()==(admitted?GrowthMaintenanceStage::Failed:GrowthMaintenanceStage::Complete));if(!admitted)CHECK(!std::as_const(*op).City().xund&&std::as_const(*op).Streams().State().feedback==4);
    }
    std::string error;auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();city->xbld[16*128+28]=0x51;state->accounts[12].rate=0;Random random({7,0,0});DirtyRedrawRuntime runtime;
    auto op=GrowthMaintenanceOperation::Begin(*city,*state,random,runtime,{16,28},{0x2002000,false},error);CHECK(op);CHECK(op->Advance({std::nullopt,0,0},error));CHECK(op->Stage()==GrowthMaintenanceStage::NeedsCenter);CHECK((op->PendingCenter()==std::optional<std::array<std::int16_t,2>>({16,28})));CHECK(random.State().crt==0&&city->xbld[16*128+28]==0x51);
}
