#include "sim/OrdinaryRemoval.h"
#include "sim/BuildingCatalog.h"
#include "sim/BridgeSegment.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "sim/MapLayers.h"
#include <algorithm>
#include <stdexcept>
namespace sc2k::sim {
namespace {enum class Phase { Frames,AfterPresent,Prefix,Footprint };
std::int16_t Word(std::int64_t v){const auto n=static_cast<std::uint16_t>(v);return static_cast<std::int16_t>(n<32768?int(n):int(n)-65536);}}
struct OrdinaryRemovalOperation::Impl
{
    CityModel city;SimulationState state;Random random;DirtyRedrawRuntime runtime;
    OrdinaryRemovalInput input;OrdinaryRemovalEntryEffects entry;std::int16_t x=0,y=0,baseX=0,baseY=0;std::uint8_t size=0,original=0;unsigned frame=0;std::uint32_t soundStarted=0;bool pendingSound=false;
    OrdinaryRemovalStage stage=OrdinaryRemovalStage::Ready;Phase phase=Phase::Frames;
    void Working()const{if(stage!=OrdinaryRemovalStage::Presenting&&stage!=OrdinaryRemovalStage::Waiting&&stage!=OrdinaryRemovalStage::Frontend)throw std::logic_error("Ordinary mutable owners require a host callback boundary");}
    void Readable()const{if(stage==OrdinaryRemovalStage::Failed||stage==OrdinaryRemovalStage::Committed)throw std::logic_error("Ordinary owners are sealed");}
};
OrdinaryRemovalOperation::OrdinaryRemovalOperation():impl_(std::make_unique<Impl>()){}
OrdinaryRemovalOperation::~OrdinaryRemovalOperation()=default;
std::unique_ptr<OrdinaryRemovalOperation> OrdinaryRemovalOperation::Begin(const CityModel& city,const SimulationState& state,const Random& random,
    const DirtyRedrawRuntime& runtime,OrdinaryRemovalInput input,const OrdinaryRemovalEnvironment& environment,const BuildingCatalog& catalog,const EntityDirtyTables& entities,std::string& error)
{
    const auto index=TileIndex(input.x,input.y);
    if(!index){error="Ordinary removal requires owned input coordinates";return {};}
    const auto original=city.xbld[*index];const auto origin=catalog.QueryRemovalOrigin(city,input.x,input.y,state.controls.rotation);
    if(original<6||(original>=0x3f&&original<=0x42)||(original>=0xdd&&original<=0xe0)||!origin||origin->size<0||origin->size>4||
        (origin->size==1&&((original>=0x51&&original<=0x5c)||original==0x6a||original==0x6b))){error="Input selects a non-ordinary removal route or unsupported footprint";return {};}
    auto operation=std::unique_ptr<OrdinaryRemovalOperation>(new OrdinaryRemovalOperation);auto& n=*operation->impl_;
    n.city=city;n.state=state;n.random=random;n.runtime=runtime;n.input=input;n.x=Word(origin->x);n.y=Word(origin->y);
    n.size=static_cast<std::uint8_t>(origin->size);n.original=original;
    if(!UpdateEntityDirtyRegion(n.city,state.events.native004B341C,n.runtime,environment.tile.view,entities,n.entry.entity,error))return {};
    if(n.size==2){const auto bridge=QueryBridgeSegment(n.city,n.x,Word(n.y-1));
        if(!bridge||*bridge>12){error="Ordinary input selects an unsafe or earlier bridge route";return {};}}
    if(input.animated){
        if(n.size>0&&input.receiverZoom>2){error="Ordinary frames require receiver zoom0..2";return {};}
        const auto sample=TileIndex(n.x,n.y);if(!sample){error="Ordinary projection reaches unsafe native ALTM";return {};}
        const auto altitude=n.city.altm[*sample];const auto height=(n.city.xbit[*index]&4)?(altitude>>5)&31:altitude&31;
        const unsigned shift=input.receiverZoom&31;const auto sx=Word(std::uint32_t{4}<<shift),sy=Word(std::uint32_t{2}<<shift),sz=Word(std::uint32_t{3}<<shift);
        n.baseX=Word((int(n.x)-n.y)*sx+environment.tile.view.originX);n.baseY=Word((int(n.x)+n.y)*sy-height*sz+environment.tile.view.originY);
        if(original>0xfa)n.runtime.dirty.top=0;
    }

    error.clear();return operation;
}
OrdinaryRemovalStage OrdinaryRemovalOperation::Stage()const{return impl_->stage;}
const OrdinaryRemovalEntryEffects& OrdinaryRemovalOperation::EntryEffects()const{return impl_->entry;}
CityModel& OrdinaryRemovalOperation::City(){impl_->Working();return impl_->city;}
SimulationState& OrdinaryRemovalOperation::State(){impl_->Working();return impl_->state;}
Random& OrdinaryRemovalOperation::Streams(){impl_->Working();return impl_->random;}
DirtyRedrawRuntime& OrdinaryRemovalOperation::Runtime(){impl_->Working();return impl_->runtime;}
const CityModel& OrdinaryRemovalOperation::City()const{impl_->Readable();return impl_->city;}
const SimulationState& OrdinaryRemovalOperation::State()const{impl_->Readable();return impl_->state;}
const Random& OrdinaryRemovalOperation::Streams()const{impl_->Readable();return impl_->random;}
const DirtyRedrawRuntime& OrdinaryRemovalOperation::Runtime()const{impl_->Readable();return impl_->runtime;}
bool OrdinaryRemovalOperation::Advance(const OrdinaryRemovalEnvironment& environment,const OrdinaryRemovalResources& resources,OrdinaryRemovalStepEffects& effects,std::string& error)
{
    auto& n=*impl_;if(n.stage!=OrdinaryRemovalStage::Ready){error="Ordinary removal is not ready";return false;}
    try {
        OrdinaryRemovalStepEffects output;const auto fail=[&](){n.stage=OrdinaryRemovalStage::Failed;return false;};
        if(n.phase==Phase::Frames){
            if(n.input.animated&&n.frame<n.size){
                const auto prepare=n.input.mainReceiver?n.runtime.dirty:environment.redraw.viewClip;
                RemovalExplosionRuntime runtime{n.runtime.dirty,n.soundStarted};RemovalExplosionEffects frame;
                if(!UpdateRemovalExplosionFrame(n.random,runtime,{n.size,n.input.receiverZoom,static_cast<std::uint16_t>(n.frame),environment.tile.view.zoom,n.baseX,n.baseY,environment.tile.view.automaticInvalidate,n.input.mainReceiver},resources.metrics,frame,error))return fail();
                frame.events.front().rectangle=prepare;n.pendingSound=false;
                for(const auto& event:frame.events)if(event.kind==RemovalExplosionEventKind::Sound)n.pendingSound=true;
                const auto present=std::find_if(frame.events.begin(),frame.events.end(),[](const auto& event){return event.kind==RemovalExplosionEventKind::Present;});
                frame.events.erase(present+1,frame.events.end());n.runtime.dirty=runtime.dirty;n.runtime.rasterClip={};n.soundStarted=runtime.soundStarted;
                ++n.frame;n.phase=Phase::AfterPresent;n.stage=OrdinaryRemovalStage::Presenting;output.frame=std::move(frame);
            }else n.phase=Phase::Prefix;
        }else if(n.phase==Phase::AfterPresent){
            if(n.pendingSound)output.events.push_back({OrdinaryRemovalEventKind::Sound,0,0,504});
            output.events.push_back({OrdinaryRemovalEventKind::Wait,0,0,100});n.phase=Phase::Frames;n.stage=OrdinaryRemovalStage::Waiting;
        }
        if(n.stage==OrdinaryRemovalStage::Ready&&n.phase==Phase::Prefix){
            OrdinaryRemovalPrefixEffects prefix;if(!ApplyOrdinaryRemovalPrefix(n.city,n.state,{n.x,n.y,n.original},prefix,error))return fail();
            const bool frontend=prefix.availability.has_value();output.prefix=std::move(prefix);n.phase=Phase::Footprint;
            if(frontend)n.stage=OrdinaryRemovalStage::Frontend;
        }
        if(n.stage==OrdinaryRemovalStage::Ready&&n.phase==Phase::Footprint){
            FootprintRemovalEffects footprint;if(!RemoveFootprintTiles(n.city,n.state,n.random,{n.x,n.y,n.size,n.original},footprint,error))return fail();
            output.footprint=footprint;
            const auto terrain=[&](std::int16_t x,std::int16_t y){
                if(const auto i=TileIndex(x,y);i&&n.city.xbld[*i]>4){error="Ordinary footprint terrain invariant was violated";return false;}
                output.events.push_back({OrdinaryRemovalEventKind::Terrain,x,y,0});
                auto result=BeginTerrainReconstruction(n.city,n.state,x,y,TerrainReconstructionEnvironment{n.state.controls.mode,n.state.waterLevel,0},resources.terrain,error);
                if(result.status==TerrainReconstructionStatus::NeedsRemoval){error="Ordinary terrain unexpectedly requests recursive removal";return false;}
                return result.status==TerrainReconstructionStatus::Complete;
            };
            if((n.original>=0x49&&n.original<=0x50)||(n.original>=0x61&&n.original<=0x6b)){
                const int dx[]={0,1,1,0},dy[]={0,0,-1,-1};for(unsigned i=0;i<4;++i)if(!terrain(Word(n.x+dx[i]),Word(n.y+dy[i])))return fail();
            }
            if(n.size==1&&n.original<0x70){const auto i=TileIndex(n.x,n.y);if(!i){error="Ordinary singleton reaches unsafe native XTER";return fail();}
                if(n.city.xter[*i]!=0&&!terrain(n.x,n.y))return fail();}
            auto redrawEnvironment=environment.redraw;redrawEnvironment.mainReceiver=n.input.mainReceiver;auto tileEnvironment=environment.tile;tileEnvironment.rotation=n.state.controls.rotation;RemovalRedrawEffects redraw;
            if(!UpdateRemovalRedraw(n.city,n.state,n.random,n.runtime,{n.input.x,n.input.y,n.size},tileEnvironment,redrawEnvironment,resources.tiles,resources.entities,resources.names,resources.sprites,resources.metrics,redraw,error))return fail();
            output.redraw=std::move(redraw);output.events.push_back({OrdinaryRemovalEventKind::Redraw,0,0,0});n.stage=OrdinaryRemovalStage::Complete;
        }
        effects=std::move(output);error.clear();return true;
    }catch(...){n.stage=OrdinaryRemovalStage::Failed;throw;}
}
bool OrdinaryRemovalOperation::ResumeAfterPresent(std::string& error)
{if(impl_->stage!=OrdinaryRemovalStage::Presenting){error="Ordinary has no pending presentation return";return false;}impl_->stage=OrdinaryRemovalStage::Ready;error.clear();return true;}
bool OrdinaryRemovalOperation::ResumeAfterWait(std::string& error)
{if(impl_->stage!=OrdinaryRemovalStage::Waiting){error="Ordinary has no pending timer return";return false;}impl_->stage=OrdinaryRemovalStage::Ready;error.clear();return true;}
bool OrdinaryRemovalOperation::ResumeAfterFrontend(std::string& error)
{if(impl_->stage!=OrdinaryRemovalStage::Frontend){error="Ordinary removal has no pending frontend return";return false;}impl_->stage=OrdinaryRemovalStage::Ready;error.clear();return true;}
bool OrdinaryRemovalOperation::Commit(CityModel& city,SimulationState& state,Random& random,DirtyRedrawRuntime& runtime,std::string& error)
{auto& n=*impl_;if(n.stage!=OrdinaryRemovalStage::Complete){error="Ordinary removal is not complete";return false;}city=std::move(n.city);state=std::move(n.state);random=n.random;runtime=n.runtime;n.stage=OrdinaryRemovalStage::Committed;error.clear();return true;}
}
