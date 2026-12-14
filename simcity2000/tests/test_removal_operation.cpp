#include "sim/RemovalOperation.h"
#include "sim/BuildingCatalog.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "removal_dispatch_expected.h"
#include "ordinary_removal_fixture.h"
#include "ordinary_removal_expected.h"
#include "tunnel_removal_fixture.h"
#include "tunnel_removal_expected.h"
#include "port_cluster_removal_fixture.h"
#include "port_cluster_removal_expected.h"
#include "bridge_chain_fixture.h"
#include "bridge_chain_expected.h"
#include <cstdio>
#include <stdexcept>
#include <utility>
#include <memory>
using namespace sc2k::sim;
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL removal:%d: %s (%s)\n",__LINE__,#c,error.c_str());return 1;}}while(0)
struct Hash {unsigned value=2166136261u;void Add(unsigned n,unsigned bytes){for(unsigned i=0;i<bytes;++i)value=(value^((n>>(i*8))&255))*16777619u;}};
template<class E> RemovalEnvironment Environment(const E& e){return {e.tile,e.redraw,0x2003000};}
RemovalInput Input(TunnelRemovalInput i){return {i.x,i.y,i.receiverZoom,i.animated,i.mainReceiver};}
RemovalInput Input(PortClusterRemovalInput i){return {i.x,i.y,i.receiverZoom,i.animated,i.mainReceiver};}
void SyncChainState(SimulationState& state,const ChainFixture& f){const auto e=f.Environment();state.controls.mode=e.terrain.appMode;state.waterLevel=e.terrain.waterLevel;}
int main(){
    // Representative full native packets verify facade transport and host
    // boundary mapping; the leaf tests retain exhaustive body coverage.
    for(unsigned profile:{0u,9u,21u,33u,45u,57u,69u,81u,93u,105u,117u,129u,141u,153u,165u,177u,189u,201u,213u,216u,219u,220u,221u,222u,223u}){
        OrdinaryFixture f(profile);std::string error;const auto before=f.city->xbld;auto op=RemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,f.Input(),Environment(f.Environment()),f.Catalog(),f.entities,error);CHECK(op&&op->Route()==RemovalRoute::Ordinary);
        if(op->EntryEffects().acquireBitmapBuffer)f.trace.Add(0);if(op->EntryEffects().entity.invalidateActive)f.trace.Add(5);
        for(unsigned n=0;op->Stage()!=RemovalStage::Complete;++n){CHECK(n<20);RemovalStepEffects step;CHECK(op->Advance(Environment(f.Environment()),f.Resources(),step,error));CHECK(std::holds_alternative<OrdinaryRemovalStepEffects>(step));f.trace.Step(std::get<OrdinaryRemovalStepEffects>(step));
            if(op->Stage()==RemovalStage::Presenting){f.Present(op->Streams(),op->Runtime());CHECK(op->ResumeAfterPresent(error));}
            else if(op->Stage()==RemovalStage::Waiting){f.Wait(op->Streams(),op->Runtime(),op->City(),op->State());CHECK(op->ResumeAfterWait(error));}
            else if(op->Stage()==RemovalStage::Frontend){f.Frontend(op->City(),op->State(),op->Streams(),op->Runtime());CHECK(op->ResumeAfterFrontend(error));}
        }
        CHECK(f.city->xbld==before);CHECK(op->Commit(*f.city,*f.state,f.random,f.runtime,error));CHECK(f.Packet()==ordinaryRemovalExpected[profile]);
    }
    for(unsigned profile:{0u,3u,36u,37u,48u,51u,96u,97u,98u,99u,100u,101u}){
        PortClusterFixture f(profile);std::string error;auto input=Input(f.Input());auto op=RemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,input,Environment(f.Environment()),f.Catalog(),f.entities,error);CHECK(op&&op->Route()==RemovalRoute::Port);
        if(op->EntryEffects().acquireBitmapBuffer)f.trace.Add(0);if(op->EntryEffects().entity.invalidateActive)f.trace.Add(5);TerrainReconstructionTables terrain;
        for(unsigned n=0;op->Stage()!=RemovalStage::Complete;++n){CHECK(n<5);RemovalStepEffects step;CHECK(op->Advance(Environment(f.Environment()),{f.tiles,f.entities,f.names,f.sprites,f.metrics,terrain},step,error));f.trace.Step(std::get<PortClusterRemovalStepEffects>(step));
            if(op->Stage()==RemovalStage::Presenting){f.Present(op->Streams(),op->Runtime());CHECK(op->ResumeAfterPresent(error));}
            else if(op->Stage()==RemovalStage::Waiting){f.Wait(op->Streams(),op->Runtime());CHECK(op->ResumeAfterWait(error));}
        }
        CHECK(op->Commit(*f.city,*f.state,f.random,f.runtime,error));CHECK(f.Packet()==port_clusterRemovalExpected[profile]);
    }
    for(unsigned profile:{0u,3u,45u,48u,51u,93u,96u,99u,141u,144u,147u,189u,192u,193u}){
        TunnelFixture f(profile);std::string error;BuildingCatalog catalog(std::nullopt,std::nullopt,std::nullopt);TerrainReconstructionTables terrain;
        auto op=RemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,Input(f.Input()),Environment(f.Environment()),catalog,f.entities,error);CHECK(op&&op->Route()==RemovalRoute::Tunnel);
        if(op->EntryEffects().acquireBitmapBuffer)f.trace.Add(0);if(op->EntryEffects().entity.invalidateActive)f.trace.Add(5);
        for(unsigned n=0;op->Stage()!=RemovalStage::Complete;++n){CHECK(n<5);RemovalStepEffects step;CHECK(op->Advance(Environment(f.Environment()),{f.tiles,f.entities,f.names,f.sprites,f.metrics,terrain},step,error));f.trace.Step(std::get<TunnelRemovalStepEffects>(step));
            if(n==0)CHECK(op->Stage()==RemovalStage::Presenting);
            if(op->Stage()==RemovalStage::Presenting){f.Present(op->Streams(),op->Runtime());CHECK(op->ResumeAfterPresent(error));}
            else if(op->Stage()==RemovalStage::Waiting){f.Wait(op->Streams(),op->Runtime());CHECK(op->ResumeAfterWait(error));}
        }
        CHECK(op->Commit(*f.city,*f.state,f.random,f.runtime,error));CHECK(f.Packet()==tunnelRemovalExpected[profile]);
    }
    for(unsigned profile:{0u,3u,24u,27u,48u,51u,72u,96u,108u,132u,156u,168u,169u,170u,171u,178u,179u,180u,181u,182u,183u,184u,185u,186u,187u}){
        ChainFixture f(profile);std::string error;SyncChainState(*f.state,f);const auto before=f.city->xbld;f.trace.Root(*f.city,f.f.x,f.f.y,f.f.animated,f.f.receiver);
        auto op=RemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,{static_cast<std::int16_t>(f.f.x),static_cast<std::int16_t>(f.f.y),static_cast<std::uint16_t>(f.f.receiver),f.f.animated,false},Environment(f.Environment()),f.Catalog(),f.entities,error);CHECK(op&&op->Route()==RemovalRoute::Bridge);f.trace.Entry(op->EntryEffects().acquireBitmapBuffer,op->EntryEffects().entity);
        for(unsigned n=0;op->Stage()!=RemovalStage::Complete;++n){CHECK(n<30);RemovalStepEffects step;CHECK(op->Advance(Environment(f.Environment()),{f.tiles,f.entities,f.names,f.sprites,f.metrics,f.terrain},step,error));f.trace.Bridge(std::get<BridgeRemovalStepEffects>(step));
            if(op->Stage()==RemovalStage::Waiting){f.Wait(op->Streams(),op->Runtime());SyncChainState(op->State(),f);CHECK(op->ResumeAfterWait(error));}
            else if(op->Stage()==RemovalStage::NestedRemoval){const auto& request=op->PendingRemoval();const auto x=request.X(),y=request.Y();const auto e=f.Environment(true);CHECK(request.ViewToken()==0x2003000);f.trace.Root(op->City(),x,y,true,e.tile.view.zoom);
                auto child=RemovalOperation::Begin(op->City(),op->State(),op->Streams(),op->Runtime(),{x,y,static_cast<std::uint16_t>(e.tile.view.zoom),true,false},Environment(e),f.Catalog(),f.entities,error);CHECK(child&&child->Route()==RemovalRoute::Ordinary);f.trace.Entry(child->EntryEffects().acquireBitmapBuffer,child->EntryEffects().entity);
                for(unsigned k=0;child->Stage()!=RemovalStage::Complete;++k){CHECK(k<20);RemovalStepEffects childStep;CHECK(child->Advance(Environment(f.Environment(true)),{f.tiles,f.entities,f.names,f.sprites,f.metrics,f.terrain},childStep,error));const auto& ordinary=std::get<OrdinaryRemovalStepEffects>(childStep);
                    PlantRemovalStepEffects legacy;legacy.frame=ordinary.frame;f.trace.Plant(legacy);
                    for(const auto& event:ordinary.events)if(event.kind==OrdinaryRemovalEventKind::Sound)f.trace.EventAt(6,0,0,event.value);else if(event.kind==OrdinaryRemovalEventKind::Wait)f.trace.EventAt(11,0,0,event.value);else CHECK(event.kind==OrdinaryRemovalEventKind::Redraw);
                    if(ordinary.footprint)f.trace.draws+=ordinary.footprint->crtDraws;if(ordinary.redraw)f.trace.Redraw(*ordinary.redraw);
                    if(child->Stage()==RemovalStage::Presenting)CHECK(child->ResumeAfterPresent(error));
                    else if(child->Stage()==RemovalStage::Waiting){f.Wait(child->Streams(),child->Runtime());SyncChainState(child->State(),f);CHECK(child->ResumeAfterWait(error));}
                }
                CHECK(child->Commit(op->City(),op->State(),op->Streams(),op->Runtime(),error));SyncChainState(op->State(),f);
                if(profile==168||profile==187){const auto under=op->City().xund;const auto buildings=op->City().xbld;const auto crt=op->Streams().State().crt;op->City().xund.reset();CHECK(!op->ResumeAfterNestedRemoval(Environment(f.Environment()),f.terrain,error));CHECK(op->Stage()==RemovalStage::ChildReturnPending);bool rejected=false;try{op->PendingRemoval();}catch(const std::logic_error&){rejected=true;}CHECK(rejected);CHECK(op->City().xbld==buildings&&op->Streams().State().crt==crt);op->City().xund=under;}
                CHECK(op->ResumeAfterNestedRemoval(Environment(f.Environment()),f.terrain,error));
            }
        }
        CHECK(f.city->xbld==before);CHECK(op->Commit(*f.city,*f.state,f.random,f.runtime,error));
        if(f.Packet()!=bridgeChainExpected[profile]){std::fprintf(stderr,"Unified chain%u expected%08X actual%08X\n",profile,bridgeChainExpected[profile],f.Packet());return 1;}
    }

    {ChainFixture f(168);std::string error;SyncChainState(*f.state,f);auto env=Environment(f.Environment());env.activeViewToken=0x11111111;
        auto op=RemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,{static_cast<std::int16_t>(f.f.x),static_cast<std::int16_t>(f.f.y),static_cast<std::uint16_t>(f.f.receiver),f.f.animated,false},env,f.Catalog(),f.entities,error);CHECK(op);
        bool reached=false;for(unsigned n=0;n<30&&!reached;++n){env=Environment(f.Environment());env.activeViewToken=0x22222222;RemovalStepEffects step;CHECK(op->Advance(env,{f.tiles,f.entities,f.names,f.sprites,f.metrics,f.terrain},step,error));
            if(op->Stage()==RemovalStage::Waiting){f.Wait(op->Streams(),op->Runtime());SyncChainState(op->State(),f);CHECK(op->ResumeAfterWait(error));}
            else if(op->Stage()==RemovalStage::NestedRemoval){CHECK(op->PendingRemoval().ViewToken()==0x22222222);reached=true;}
        }CHECK(reached);
    }
    // Kind5/6 subtract length on EVERY entry call. Immediate diagonal bounds
    // distinguish one prefix from a duplicated prefix even with identical rects.
    for(unsigned profile:{164u,165u}){OrdinaryFixture f(profile);std::string error;const auto kind=1+profile%16;
        auto op=RemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,f.Input(),Environment(f.Environment()),f.Catalog(),f.entities,error);CHECK(op&&op->EntryEffects().entity.invalidateActive);
        CHECK(std::as_const(*op).Runtime().diagonalBounds[1]==static_cast<std::uint16_t>(46-int(kind*13+17)-3));
    }
    // Outside classifier root is a real native zero; an unsafe reached +X
    // neighbor is unavailable and cannot fall through to ordinary removal.
    for(bool unsafe:{false,true}){auto c=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();c->xthg.emplace();Random random;DirtyRedrawRuntime runtime;std::string error;BuildingSizes sizes;sizes.fill(2);CornerMarkers corners;corners.fill(0xf0);BuildingCatalog catalog(sizes,corners,std::nullopt);EntityDirtyTables entities;
        const int x=unsafe?127:0,y=unsafe?20:0;c->xbld[x*128+y]=0x70;
        if(unsafe){c->xbld[x*128+y-1]=0x49;c->xzon[x*128+y-1]=0xf0;}
        auto op=RemovalOperation::Begin(*c,*state,random,runtime,{static_cast<std::int16_t>(x),static_cast<std::int16_t>(y),0,false,false},{},catalog,entities,error);
        if(unsafe)CHECK(!op);else CHECK(op&&op->Route()==RemovalRoute::Ordinary);
    }
    {ChainFixture f(0);std::string error;f.city->xbld.fill(0);f.city->xbld[127*128+28]=0x51;f.city->xbit[127*128+28]=2;const auto before=f.Packet();
        auto op=RemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,{127,28,0,false,false},Environment(f.Environment()),f.Catalog(),f.entities,error);CHECK(op);
        for(unsigned owner=0;owner<4;++owner){bool rejected=false;try{if(owner==0)op->City();else if(owner==1)op->State();else if(owner==2)op->Streams();else op->Runtime();}catch(const std::logic_error&){rejected=true;}CHECK(rejected);}
        CHECK(!op->ResumeAfterPresent(error)&&!op->ResumeAfterWait(error)&&!op->ResumeAfterFrontend(error));
        RemovalStepEffects step=TunnelRemovalStepEffects{};std::get<TunnelRemovalStepEffects>(step).crtDraws=77;
        CHECK(!op->Advance(Environment(f.Environment()),{f.tiles,f.entities,f.names,f.sprites,f.metrics,f.terrain},step,error));CHECK(op->Stage()==RemovalStage::Failed&&std::get<TunnelRemovalStepEffects>(step).crtDraws==77);
        CHECK(f.Packet()==before&&!op->Commit(*f.city,*f.state,f.random,f.runtime,error));bool sealed=false;try{std::as_const(*op).City();}catch(const std::logic_error&){sealed=true;}CHECK(sealed);
    }
    // Native prefix stops immediately before the selected route body. Every
    // byte ID, table size0..4 and five classifier contexts share these inputs.
    for(unsigned group=0;group<25;++group){Hash hash;const auto size=group/5,pattern=group%5;
        for(unsigned id=0;id<256;++id){
            auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();city->xthg.emplace();Random random({7,11,9});DirtyRedrawRuntime runtime;std::string error;
            const auto root=64*128+64;city->xbld[root]=static_cast<std::uint8_t>(id);city->xzon[root]=pattern<2?0xf0:0;city->xbit[root]=pattern==1?4:pattern==3?2:0;
            city->xbit[root+1]=pattern==3?2:0;if(pattern>=3)city->xbld[root-1]=0x6a;
            runtime.dirty={11,22,33,44};runtime.diagonalBounds={1000,1000,0,0};
            BuildingSizes sizes;sizes.fill(static_cast<std::int16_t>(size));CornerMarkers corners;corners.fill(0xf0);BuildingCatalog catalog(sizes,corners,std::nullopt);EntityDirtyTables entities;
            auto op=RemovalOperation::Begin(*city,*state,random,runtime,{64,64,0,false,false},{},catalog,entities,error);CHECK(op);
            const auto& read=std::as_const(*op);hash.Add(static_cast<unsigned>(op->Route()),1);hash.Add(op->EntryEffects().acquireBitmapBuffer,1);hash.Add(op->EntryEffects().entity.invalidateActive,1);
            const auto& r=read.Runtime();for(auto n:{r.dirty.left,r.dirty.top,r.dirty.right,r.dirty.bottom})hash.Add(n,4);for(auto n:r.diagonalBounds)hash.Add(n,2);hash.Add(read.Streams().State().crt,4);
            CHECK(city->xbld[root]==id&&random.State().crt==11&&op->Stage()==RemovalStage::Ready);
        }
        if(hash.value!=removalDispatchExpected[group]){std::fprintf(stderr,"Native dispatch group%u expected%08X actual%08X\n",group,removalDispatchExpected[group],hash.value);return 1;}
    }

    for(unsigned id=0;id<6;++id){
    auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();Random random({7,11,9});DirtyRedrawRuntime runtime;std::string error;city->xbld[17*128+29]=static_cast<std::uint8_t>(id);city->name=std::string(4096,'x');
    state->events.native004B341C=65535;state->controls.rotation=65535;BuildingCatalog catalog(std::nullopt,std::nullopt,std::nullopt);EntityDirtyTables entities;
    auto op=RemovalOperation::Begin(*city,*state,random,runtime,{17,29,65535,true,false},{},catalog,entities,error);CHECK(op&&op->Route()==RemovalRoute::Noop&&op->EntryEffects().acquireBitmapBuffer&&!op->EntryEffects().entity.invalidateActive);
    TileDirtyTables tiles;NeighbourNameRecords names{};EntitySpriteTables sprites;std::vector<MarkerSpriteMetrics> metrics;TerrainReconstructionTables terrain;RemovalStepEffects step;
    bool denied=false;try{op->City();}catch(const std::logic_error&){denied=true;}CHECK(denied);CHECK(std::as_const(*op).City().xbld[17*128+29]==id);
    CHECK(op->Advance({},{tiles,entities,names,sprites,metrics,terrain},step,error));CHECK(op->Stage()==RemovalStage::Complete&&std::holds_alternative<std::monostate>(step));CHECK(op->Commit(*city,*state,random,runtime,error));CHECK(!op->Commit(*city,*state,random,runtime,error));
    }
}
