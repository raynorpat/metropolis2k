#include "sim/BridgeRemoval.h"
#include "sim/BridgeSegment.h"
#include "sim/BuildingCatalog.h"
#include "sim/BuildingEdits.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "sim/MapLayers.h"
#include <stdexcept>

namespace sc2k::sim {
namespace {
std::int16_t Word(int v){const auto n=static_cast<std::uint16_t>(v);return static_cast<std::int16_t>(n<32768?int(n):int(n)-65536);}
bool Highway(unsigned id){return(id>=0x51&&id<=0x5c)||id==0x6a||id==0x6b;}
enum class Phase { Backward,Leading,LeadingClear,LeadingCorners,StartSpans,Forward,Trailing,TrailingCorners,AnimationEnd,Postlude };
}
struct BridgeRemovalOperation::Impl
{
    CityModel city;SimulationState state;Random random;DirtyRedrawRuntime runtime;
    BridgeRemovalInput input;BridgeRemovalEntryEffects entry;
    BridgeRemovalStage stage=BridgeRemovalStage::Ready;Phase phase=Phase::Backward;
    std::int16_t x=0,y=0,dx=0,dy=0;std::uint8_t size=0,original=0;
    unsigned corner=0;bool sound=false;
    std::optional<TerrainReconstructionContinuation> pending;
    void Working()const{if(stage!=BridgeRemovalStage::Waiting&&stage!=BridgeRemovalStage::NestedRemoval&&stage!=BridgeRemovalStage::ChildReturnPending)throw std::logic_error("Bridge mutable owners require a dispatched wait or child boundary");}
    void Readable()const{if(stage==BridgeRemovalStage::Failed||stage==BridgeRemovalStage::Committed)throw std::logic_error("Bridge owners are unavailable");}
};
BridgeRemovalOperation::BridgeRemovalOperation():impl_(std::make_unique<Impl>()){}
BridgeRemovalOperation::~BridgeRemovalOperation()=default;
std::unique_ptr<BridgeRemovalOperation> BridgeRemovalOperation::Begin(const CityModel& city,const SimulationState& state,
    const Random& random,const DirtyRedrawRuntime& runtime,BridgeRemovalInput input,const BridgeRemovalEnvironment& environment,
    const BuildingCatalog& catalog,const EntityDirtyTables& entities,std::string& error)
{
    const auto index=TileIndex(input.x,input.y);
    if(!index){error="Bridge removal requires owned input coordinates";return {};}
    const auto original=city.xbld[*index];const auto origin=catalog.QueryRemovalOrigin(city,input.x,input.y,state.controls.rotation);
    if(original<6||!origin||(origin->size!=1&&origin->size!=2)||(origin->size==1&&!Highway(original))){error="Removal input is outside the bridge-chain route";return {};}
    auto operation=std::unique_ptr<BridgeRemovalOperation>(new BridgeRemovalOperation);auto& next=*operation->impl_;
    next.city=city;next.state=state;next.random=random;next.runtime=runtime;next.input=input;next.original=original;next.size=static_cast<std::uint8_t>(origin->size);
    next.x=Word(origin->x);next.y=Word(origin->y);
    if(!UpdateEntityDirtyRegion(next.city,state.events.native004B341C,next.runtime,environment.tile.view,entities,next.entry.entity,error))return {};
    bool horizontal=false;
    if(next.size==2){
        const auto query=QueryBridgeSegment(next.city,next.x,Word(next.y-1));
        if(!query||*query<=12){error="Resolved size2 input does not admit a bridge chain";return {};}
        --next.y;horizontal=(*query&1)==0;
    }else if(const auto tile=TileIndex(next.x,next.y))horizontal=(next.city.xbit[*tile]&2)!=0;
    if(input.animated&&input.receiverZoom>2){error="Bridge animation requires receiver zoom0..2";return {};}
    next.dx=horizontal?next.size:0;next.dy=horizontal?0:next.size;error.clear();return operation;
}
BridgeRemovalStage BridgeRemovalOperation::Stage()const{return impl_->stage;}
const BridgeRemovalEntryEffects& BridgeRemovalOperation::EntryEffects()const{return impl_->entry;}
const TerrainReconstructionContinuation& BridgeRemovalOperation::PendingRemoval()const
{if(impl_->stage!=BridgeRemovalStage::NestedRemoval||!impl_->pending)throw std::logic_error("No pending bridge child");return *impl_->pending;}
CityModel& BridgeRemovalOperation::City(){impl_->Working();return impl_->city;}
SimulationState& BridgeRemovalOperation::State(){impl_->Working();return impl_->state;}
Random& BridgeRemovalOperation::Streams(){impl_->Working();return impl_->random;}
DirtyRedrawRuntime& BridgeRemovalOperation::Runtime(){impl_->Working();return impl_->runtime;}
const CityModel& BridgeRemovalOperation::City()const{impl_->Readable();return impl_->city;}
const SimulationState& BridgeRemovalOperation::State()const{impl_->Readable();return impl_->state;}
const Random& BridgeRemovalOperation::Streams()const{impl_->Readable();return impl_->random;}
const DirtyRedrawRuntime& BridgeRemovalOperation::Runtime()const{impl_->Readable();return impl_->runtime;}
bool BridgeRemovalOperation::Advance(const BridgeRemovalEnvironment& environment,const BridgeRemovalResources& resources,
    BridgeRemovalStepEffects& effects,std::string& error)
{
    auto& n=*impl_;if(n.stage!=BridgeRemovalStage::Ready){error="Bridge removal is not ready";return false;}
    BridgeRemovalStepEffects output;
    const auto event=[&](BridgeRemovalEventKind kind,std::int16_t x=0,std::int16_t y=0,std::uint32_t value=0){output.events.push_back({kind,x,y,value,{}});};
    const auto fail=[&](){n.stage=BridgeRemovalStage::Failed;return false;};
    const auto dirty=[&](std::int16_t x,std::int16_t y){
        event(BridgeRemovalEventKind::TileDirty,x,y);TileDirtyEffects e;
        if(!UpdateTileDirtyRegion(n.city,x,y,n.runtime,environment.tile,resources.tiles,resources.entities,resources.metrics,e,error))return false;
        for(unsigned i=0;i<e.activeInvalidations;++i)event(BridgeRemovalEventKind::InvalidateActive);return true;
    };
    const auto terrain=[&](std::int16_t x,std::int16_t y){
        event(BridgeRemovalEventKind::Terrain,x,y);auto result=BeginTerrainReconstruction(n.city,n.state,x,y,environment.terrain,resources.terrain,error);
        if(result.status==TerrainReconstructionStatus::Failed)return false;
        if(result.status==TerrainReconstructionStatus::NeedsRemoval){n.pending=std::move(result.removal);n.stage=BridgeRemovalStage::NestedRemoval;}
        return true;
    };
    const auto lower=[&](){
        const auto index=TileIndex(n.x,n.y);if(!index){error="Bridge endpoint reaches an unsafe native ALTM read";return false;}
        if(!dirty(n.x,n.y))return false;event(BridgeRemovalEventKind::TileWrite,n.x,n.y);
        if(!ReplaceBuildingTile(n.city,n.state,n.x,n.y,0,error))return false;
        const auto altitude=n.city.altm[*index];n.city.altm[*index]=static_cast<std::uint16_t>((altitude&0xffe0u)|((altitude&31u)-1u));n.city.xbit[*index]|=4;return true;
    };
    const int cx[]={0,1,1,0},cy[]={0,0,1,1};
    while(n.stage==BridgeRemovalStage::Ready){
        switch(n.phase){
        case Phase::Backward:{
            bool bridge=false;
            if(n.size==2){const auto q=QueryBridgeSegment(n.city,n.x,n.y);if(!q){error="Bridge backward query reaches unsafe storage";return fail();}bridge=*q>=13;}
            else{const auto i=TileIndex(n.x,n.y);if(!i){error="Bridge backward walk reaches an unsafe native building read";return fail();}bridge=Highway(n.city.xbld[*i]);}
            if(bridge){n.x=Word(n.x-n.dx);n.y=Word(n.y-n.dy);}else n.phase=Phase::Leading;
            break;}
        case Phase::Leading:{
            n.phase=Phase::LeadingClear;
            if(n.size==1){const auto i=TileIndex(n.x,n.y);if(!i||(n.city.xbit[*i]&4)==0){if(!lower()||!terrain(n.x,n.y))return fail();break;}}
            n.phase=Phase::LeadingCorners;break;}
        case Phase::LeadingClear:
            if(const auto i=TileIndex(n.x,n.y))n.city.xbit[*i]&=0xfd;
            n.phase=Phase::LeadingCorners;break;
        case Phase::LeadingCorners:case Phase::TrailingCorners:{
            const bool leading=n.phase==Phase::LeadingCorners;
            if(n.size==2&&n.original!=0x49&&n.original!=0x4a&&n.corner<9){
                const unsigned action=n.corner++;
                if(action==0){if(!dirty(n.x,n.y))return fail();}
                else{const unsigned tile=(action-1)/2;const auto x=Word(n.x+cx[tile]),y=Word(n.y+cy[tile]);
                    if(action%2){if(!terrain(x,y))return fail();}else if(!dirty(x,y))return fail();}
            }else{n.corner=0;n.phase=leading?Phase::StartSpans:Phase::AnimationEnd;}break;}
        case Phase::StartSpans:
            n.x=Word(n.x+n.dx);n.y=Word(n.y+n.dy);
            if(n.input.animated){event(BridgeRemovalEventKind::Sound,0,0,504);n.sound=true;output.events.push_back({BridgeRemovalEventKind::PrepareRaster,0,0,0,n.input.mainReceiver?n.runtime.dirty:environment.redraw.viewClip});}
            n.phase=Phase::Forward;break;
        case Phase::Forward:{
            std::int16_t classification=13;bool bridge=false;
            if(n.size==2){const auto q=QueryBridgeSegment(n.city,n.x,n.y);if(!q){error="Bridge forward query reaches unsafe storage";return fail();}classification=*q;bridge=*q>=13;}
            else{const auto i=TileIndex(n.x,n.y);if(!i){error="Bridge forward walk reaches an unsafe native building read";return fail();}bridge=Highway(n.city.xbld[*i]);}
            if(!bridge){n.phase=n.size==1?Phase::Trailing:Phase::TrailingCorners;break;}
            BridgeRemovalSpanEffects span;
            if(!UpdateBridgeRemovalSpan(n.city,n.state,n.random,n.runtime,{n.x,n.y,n.size,classification,n.input.receiverZoom,n.input.animated},environment.tile,resources.tiles,&resources.entities,resources.metrics,span,error))return fail();
            event(BridgeRemovalEventKind::Span,0,0,static_cast<std::uint32_t>(output.spans.size()));output.spans.push_back(std::move(span));
            n.x=Word(n.x+n.dx);n.y=Word(n.y+n.dy);break;}
        case Phase::Trailing:{
            n.phase=Phase::TrailingCorners;const auto i=TileIndex(n.x,n.y);
            if(!i||(n.city.xbit[*i]&4)==0)if(!lower()||!terrain(n.x,n.y))return fail();break;}
        case Phase::AnimationEnd:
            n.phase=Phase::Postlude;
            if(n.input.animated){event(BridgeRemovalEventKind::Cleanup);n.runtime.rasterClip={};
                output.events.push_back({BridgeRemovalEventKind::InvalidateReceiver,0,0,0,n.input.mainReceiver?std::optional<MarkerRectangle>{}:std::optional<MarkerRectangle>{n.runtime.dirty}});
                event(BridgeRemovalEventKind::Present);if(!n.sound)event(BridgeRemovalEventKind::Sound,0,0,504);
                event(BridgeRemovalEventKind::Wait,0,0,100);n.stage=BridgeRemovalStage::Waiting;}break;
        case Phase::Postlude:{
            auto redrawEnvironment=environment.redraw;redrawEnvironment.mainReceiver=n.input.mainReceiver;RemovalRedrawEffects redraw;
            if(!UpdateRemovalRedraw(n.city,n.state,n.random,n.runtime,{n.input.x,n.input.y,n.size},environment.tile,redrawEnvironment,resources.tiles,resources.entities,resources.names,resources.sprites,resources.metrics,redraw,error))return fail();
            output.redraw=std::move(redraw);event(BridgeRemovalEventKind::Redraw);n.stage=BridgeRemovalStage::Complete;break;}
        }
    }
    effects=std::move(output);error.clear();return true;
}
bool BridgeRemovalOperation::ResumeAfterWait(std::string& error)
{if(impl_->stage!=BridgeRemovalStage::Waiting){error="Bridge has no pending wait";return false;}impl_->stage=BridgeRemovalStage::Ready;error.clear();return true;}
bool BridgeRemovalOperation::ResumeAfterNestedRemoval(const BridgeRemovalEnvironment& environment,const TerrainReconstructionTables& tables,std::string& error)
{
    auto& n=*impl_;if((n.stage!=BridgeRemovalStage::NestedRemoval&&n.stage!=BridgeRemovalStage::ChildReturnPending)||!n.pending){error="Bridge has no pending child return";return false;}
    n.stage=BridgeRemovalStage::ChildReturnPending;
    if(!ContinueTerrainReconstruction(n.city,n.state,*n.pending,environment.terrain,tables,error))return false;
    n.pending.reset();n.stage=BridgeRemovalStage::Ready;error.clear();return true;
}
bool BridgeRemovalOperation::Commit(CityModel& city,SimulationState& state,Random& random,DirtyRedrawRuntime& runtime,std::string& error)
{
    auto& n=*impl_;if(n.stage!=BridgeRemovalStage::Complete){error="Bridge removal is not complete";return false;}
    city=std::move(n.city);state=std::move(n.state);random=n.random;runtime=n.runtime;n.stage=BridgeRemovalStage::Committed;error.clear();return true;
}
}
