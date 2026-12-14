#include "sim/AnnualMicro.h"
#include "bridge_chain_fixture.h"
#include "bridge_chain_expected.h"
#include "annual_nested_removal_expected.h"
#include <cstdio>
#include <stdexcept>
#include <utility>
#include <vector>
using namespace sc2k::sim;
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL annual general:%d profile%u: %s (%s)\n",__LINE__,profile,#c,error.c_str());return 1;}}while(0)
RemovalEnvironment Environment(const ChainFixture& f,bool child=false){const auto e=f.Environment(child);return {e.tile,e.redraw,e.terrain.activeViewToken};}
void SyncState(AnnualMicroOperation& w,const ChainFixture& f){const auto e=f.Environment();w.State().controls.mode=e.terrain.appMode;w.State().waterLevel=e.terrain.waterLevel;}
void OrdinaryTrace(ChainTrace& trace,const OrdinaryRemovalStepEffects& s){
    PlantRemovalStepEffects frame;frame.frame=s.frame;trace.Plant(frame);
    if(s.footprint)trace.draws+=s.footprint->crtDraws;
    for(const auto& e:s.events)switch(e.kind){
    case OrdinaryRemovalEventKind::Sound:trace.EventAt(6,0,0,e.value);break;
    case OrdinaryRemovalEventKind::Wait:trace.EventAt(11,0,0,e.value);break;
    case OrdinaryRemovalEventKind::Terrain:trace.EventAt(2,e.x,e.y);break;
    case OrdinaryRemovalEventKind::Redraw:trace.Redraw(*s.redraw);break;
    }

}
int Composition(unsigned profile){
    ChainFixture f(profile<188?profile:168);std::string error;
    if(profile>=188){f.f.seed=profile*0x9e3779b9u+0x1234567u;f.random=Random({7,f.f.seed,9});
        if(profile==188){f.sizes[0]=2;const int cells[][5]={{16,28,0x70,0,2},{16,27,0x61,0xf0,4},{14,27,0xc9,0xf0,2}};for(const auto& c:cells){const auto i=c[0]*128+c[1];f.city->xbld[i]=static_cast<std::uint8_t>(c[2]);f.city->xzon[i]=static_cast<std::uint8_t>(c[3]);f.city->xbit[i]=static_cast<std::uint8_t>(c[4]);}}
        else{f.sizes[0xc9-0x70]=1;f.city->xbld[24*128+28]=0xc9;f.city->xzon[24*128+28]=0xf2;f.city->xbit[24*128+28]=2;}
    }
    // A real Center boundary replaces the nominal plant with the exact native
    // component fixture and seeds its private owners. The enclosing annual root
    // remains untouched. Native plant/annual composition is covered separately.
    auto city=std::make_unique<CityModel>(*f.city);auto state=std::make_unique<SimulationState>(*f.state);city->xmic.emplace();(*city->xmic)[8]=0xc9;(*city->xmic)[9]=50;(*city->xtxt)[f.f.x*128+f.f.y]=52;state->utilities.emplace();state->settings.autoGoto=1;
    const auto roots=city->xbld;auto work=AnnualMicroOperation::Begin(*city,*state,f.random,{0,""},f.runtime,{123,false},error);CHECK(work);CHECK(work->Advance(std::nullopt,{std::nullopt,1,0},error)&&work->Stage()==AnnualMicroStage::NeedsCenter);
    work->City()=*f.city;work->City().xmic.emplace();(*work->City().xmic)[8]=0xc9;work->State()=*f.state;work->State().utilities.emplace();work->Streams()=f.random;work->Redraw()=f.runtime;SyncState(*work,f);
    CHECK(work->ResumeAfterCallback(error));f.trace.Root(work->City(),f.f.x,f.f.y,f.f.animated,f.f.receiver);
    CHECK(work->StartPlantRemoval(123,static_cast<std::uint16_t>(f.f.receiver),Environment(f),f.Catalog(),f.entities,error));CHECK(work->RemovalCallId()==1&&work->RemovalView()->receiverToken==123);
    f.trace.Entry(work->PendingPlant()->EntryEffects().acquireBitmapBuffer,work->PendingPlant()->EntryEffects().entity);
    std::vector<std::uint64_t> bindings{1};std::vector<unsigned> waits(2);std::vector<std::uint64_t> entries{1},returns;std::optional<decltype(f.city->xund)> repair;unsigned maxDepth=1;
    for(unsigned steps=0;work->Stage()==AnnualMicroStage::Removing;++steps){CHECK(steps<100);const auto depth=work->RemovalDepth();const auto id=work->RemovalCallId();CHECK(bindings.back()==id);const auto stage=work->PendingPlant()->Stage();maxDepth=std::max(maxDepth,static_cast<unsigned>(depth));
        if(stage==RemovalStage::Ready){for(unsigned owner=0;owner<5;++owner){bool denied=false;try{if(owner==0)work->City();else if(owner==1)work->State();else if(owner==2)work->Streams();else if(owner==3)work->Redraw();else work->Runtime();}catch(const std::logic_error&){denied=true;}CHECK(denied);}
            RemovalStepEffects effects;CHECK(work->AdvancePlantRemoval(Environment(f,depth>1),{f.tiles,f.entities,f.names,f.sprites,f.metrics,f.terrain},effects,error));
            if(const auto* bridge=std::get_if<BridgeRemovalStepEffects>(&effects))f.trace.Bridge(*bridge);else if(const auto* ordinary=std::get_if<OrdinaryRemovalStepEffects>(&effects))OrdinaryTrace(f.trace,*ordinary);else CHECK(false);
        }else if(stage==RemovalStage::Presenting){CHECK(work->ResumePlantAfterPresent(error));}
        else if(stage==RemovalStage::Waiting){f.Wait(work->Streams(),work->Redraw());SyncState(*work,f);if(waits.size()<=id)waits.resize(static_cast<std::size_t>(id)+1);++waits[id];
            if(((profile==168||profile==187)&&depth==2||profile==188&&depth==3)&&waits[id]==4){repair=work->City().xund;work->City().xund.reset();}
            CHECK(work->ResumePlantAfterWait(error));
        }else if(stage==RemovalStage::NestedRemoval){
            const auto& request=work->PendingPlant()->PendingRemoval();const auto x=request.X(),y=request.Y();const auto token=request.ViewToken();auto env=Environment(f,true);env.activeViewToken=0x3004000; // currently active D differs from captured C
            CHECK(!work->StartNestedRemoval({token+1,false},static_cast<std::uint16_t>(env.tile.view.zoom),env,f.Catalog(),f.entities,error));CHECK(work->RemovalCallId()==id&&work->RemovalDepth()==depth);
            const auto crt=std::as_const(*work).Streams().State().crt;BuildingCatalog missing(std::nullopt,std::nullopt,std::nullopt);
            CHECK(!work->StartNestedRemoval({token,false},static_cast<std::uint16_t>(env.tile.view.zoom),env,missing,f.entities,error));CHECK(work->RemovalCallId()==id&&work->RemovalDepth()==depth&&std::as_const(*work).Streams().State().crt==crt);
            f.trace.Root(work->City(),x,y,true,env.tile.view.zoom);
            CHECK(work->StartNestedRemoval({token,false},static_cast<std::uint16_t>(env.tile.view.zoom),env,f.Catalog(),f.entities,error));CHECK(work->RemovalDepth()==depth+1&&work->RemovalCallId()>entries.back()&&work->RemovalView()->receiverToken==token);
            bindings.push_back(work->RemovalCallId());entries.push_back(work->RemovalCallId());f.trace.Entry(work->PendingPlant()->EntryEffects().acquireBitmapBuffer,work->PendingPlant()->EntryEffects().entity);
        }else if(stage==RemovalStage::Complete){
            if(depth>1){CHECK(!work->FinishPlantRemoval(error));const auto target=*work->RemovalReturnView();CHECK(!work->FinishNestedRemoval({target.receiverToken+1,target.mainReceiver},Environment(f,depth>2),f.terrain,error));CHECK(work->RemovalCallId()==id&&work->RemovalDepth()==depth);
                // Consume this call's tail and retire only its own bitmap binding.
                returns.push_back(id);bindings.pop_back();const auto ok=work->FinishNestedRemoval(target,Environment(f,depth>2),f.terrain,error);CHECK(work->RemovalDepth()==depth-1&&work->RemovalCallId()==bindings.back());
                if(!ok){CHECK(repair&&work->PendingPlant()->Stage()==RemovalStage::ChildReturnPending&&work->RemovalDepth()==depth-1);CHECK(work->RemovalReturnView()->receiverToken==target.receiverToken);bool sealed=false;try{work->PendingPlant()->PendingRemoval();}catch(const std::logic_error&){sealed=true;}CHECK(sealed);
                    CHECK(!work->FinishPlantRemoval(error)&&!work->StartNestedRemoval({0x2003000,false},0,Environment(f),f.Catalog(),f.entities,error));const auto crt=work->Streams().State().crt;work->City().xund=*repair;
                    CHECK(work->FinishNestedRemoval(target,Environment(f),f.terrain,error));CHECK(std::as_const(*work).Streams().State().crt==crt);repair.reset();
                }
            }else{
                CHECK(city->xbld==roots);CHECK(work->FinishPlantRemoval(error)&&work->RemovalDepth()==0&&work->RemovalCallId()==0);bindings.pop_back();
                *f.city=std::as_const(*work).City();*f.state=std::as_const(*work).State();f.random=std::as_const(*work).Streams();f.runtime=std::as_const(*work).Redraw();
                const auto expected=profile<188?bridgeChainExpected[profile]:annualNestedRemovalExpected[profile-188];
                if(f.Packet()!=expected){std::fprintf(stderr,"native general%u expected%08X actual%08X\n",profile,expected,f.Packet());return 1;}
                CHECK(work->Effects().removalDraws[1]==f.trace.draws);CHECK(city->xbld==roots);
            }
        }else CHECK(false);
    }
    CHECK(bindings.empty()&&work->Stage()==AnnualMicroStage::Ready&&(*work->City().xmic)[8]==0);
    if(profile==188)CHECK(maxDepth==3&&entries==std::vector<std::uint64_t>({1,2,3})&&returns==std::vector<std::uint64_t>({3,2}));
    if(profile==189)CHECK(maxDepth==2&&entries==std::vector<std::uint64_t>({1,2,3})&&returns==std::vector<std::uint64_t>({2,3}));
    return 0;
}
int AnnualRemovalAccounting();int Phase0GeneralRemoval();
int main(){if(AnnualRemovalAccounting()||Phase0GeneralRemoval())return 1;for(unsigned p:{168u,169u,170u,171u,178u,179u,186u,187u,188u,189u})try{if(Composition(p))return 1;}catch(const std::exception& e){std::fprintf(stderr,"general profile%u exception: %s\n",p,e.what());return 1;}}
