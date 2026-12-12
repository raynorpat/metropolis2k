#include "sim/PlantRemoval.h"
#include "sim/BuildingCatalog.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <stdexcept>
#include <utility>
namespace sc2k::sim {
namespace {
std::int16_t Word(int value)
{
    const auto raw=static_cast<std::uint16_t>(value);
    return static_cast<std::int16_t>(raw<32768?int(raw):int(raw)-65536);
}
}
struct PlantRemovalOperation::Impl
{
    CityModel city;
    SimulationState state;
    Random random;
    DirtyRedrawRuntime runtime;
    PlantRemovalInput input;
    FootprintRemovalInput footprint{};
    PlantRemovalEntryEffects entry;
    PlantRemovalStage stage=PlantRemovalStage::Ready;
    std::int16_t baseX=0,baseY=0;
    std::uint16_t frame=0;
    std::uint32_t soundStarted=0;
    void RequireWorking() const
    {
        if(stage!=PlantRemovalStage::Ready&&stage!=PlantRemovalStage::Waiting)
            throw std::logic_error("Plant removal working owners are sealed");
    }
    void RequireReadable() const
    {
        if(stage==PlantRemovalStage::Failed||stage==PlantRemovalStage::Committed)
            throw std::logic_error("Plant removal owners are unavailable");
    }
};
PlantRemovalOperation::PlantRemovalOperation():impl_(std::make_unique<Impl>()){}
PlantRemovalOperation::~PlantRemovalOperation()=default;
std::unique_ptr<PlantRemovalOperation> PlantRemovalOperation::Begin(const CityModel& city,
    const SimulationState& state,const Random& random,const DirtyRedrawRuntime& runtime,
    PlantRemovalInput input,const PlantRemovalEnvironment& environment,
    const BuildingCatalog& catalog,const EntityDirtyTables& entities,std::string& error)
{
    if(input.x<0||input.x>=128||input.y<0||input.y>=128){error="Plant removal requires owned input coordinates";return {};}
    const auto index=static_cast<unsigned>(input.x*128+input.y);const auto building=city.xbld[index];
    if((building<0xc9||building>0xcf)&&building!=0xfe){error="Removal supports only C9..CF and FE";return {};}
    const auto origin=catalog.QueryOrigin(city,input.x,input.y,state.controls.rotation);
    if(!origin||origin->size!=4){error="Plant removal requires a resolved size4 footprint";return {};}
    auto operation=std::unique_ptr<PlantRemovalOperation>(new PlantRemovalOperation);auto& next=*operation->impl_;
    next.city=city;next.state=state;next.random=random;next.runtime=runtime;next.input=input;
    next.footprint={static_cast<std::int16_t>(origin->x),static_cast<std::int16_t>(origin->y),4,building};
    if(!UpdateEntityDirtyRegion(next.city,state.events.native004B341C,next.runtime,
        environment.tile.view,entities,next.entry.entity,error))return {};
    if(input.animated){
        if(input.receiverZoom>2){error="Plant animation requires receiver zoom0..2";return {};}
        const int zoom=input.receiverZoom;
        const auto altitude=city.altm[origin->x*128+origin->y];
        const int height=(city.xbit[index]&4)!=0?(altitude&0x3e0)>>5:altitude&31;
        next.baseX=Word((origin->x-origin->y)*(4<<zoom)+environment.tile.view.originX);
        next.baseY=Word((origin->x+origin->y)*(2<<zoom)-height*(3<<zoom)+environment.tile.view.originY);
        if(building>0xfa)next.runtime.dirty.top=0;
    }
    error.clear();return operation;
}
PlantRemovalStage PlantRemovalOperation::Stage() const{return impl_->stage;}
const PlantRemovalEntryEffects& PlantRemovalOperation::EntryEffects() const{return impl_->entry;}
CityModel& PlantRemovalOperation::City(){impl_->RequireWorking();return impl_->city;}
SimulationState& PlantRemovalOperation::State(){impl_->RequireWorking();return impl_->state;}
Random& PlantRemovalOperation::Streams(){impl_->RequireWorking();return impl_->random;}
DirtyRedrawRuntime& PlantRemovalOperation::Runtime(){impl_->RequireWorking();return impl_->runtime;}
const CityModel& PlantRemovalOperation::City()const{impl_->RequireReadable();return impl_->city;}
const SimulationState& PlantRemovalOperation::State()const{impl_->RequireReadable();return impl_->state;}
const Random& PlantRemovalOperation::Streams()const{impl_->RequireReadable();return impl_->random;}
const DirtyRedrawRuntime& PlantRemovalOperation::Runtime()const{impl_->RequireReadable();return impl_->runtime;}
bool PlantRemovalOperation::Advance(const PlantRemovalEnvironment& environment,const PlantRemovalResources& resources,
    PlantRemovalStepEffects& effects,std::string& error)
{
    auto& next=*impl_;
    if(next.stage!=PlantRemovalStage::Ready){error="Plant removal is not ready to advance";return false;}
    PlantRemovalStepEffects output;
    if(next.input.animated&&next.frame<4){
        const auto prepareClip=next.input.mainReceiver?next.runtime.dirty:environment.redraw.viewClip;
        RemovalExplosionRuntime frameRuntime{next.runtime.dirty,next.soundStarted};
        RemovalExplosionInput input{4,next.input.receiverZoom,next.frame,environment.tile.view.zoom,
            next.baseX,next.baseY,environment.tile.view.automaticInvalidate,next.input.mainReceiver};
        RemovalExplosionEffects frame;
        if(!UpdateRemovalExplosionFrame(next.random,frameRuntime,input,resources.metrics,frame,error)){
            next.stage=PlantRemovalStage::Failed;return false;
        }
        frame.events.front().rectangle=prepareClip;next.runtime.rasterClip={};
        next.runtime.dirty=frameRuntime.dirty;next.soundStarted=frameRuntime.soundStarted;
        ++next.frame;next.stage=PlantRemovalStage::Waiting;output.frame=std::move(frame);
    }else{
        // A failed tail terminates this working operation. Root publication is
        // impossible even if an earlier helper modified these candidate owners.
        FootprintRemovalEffects footprint;
        if(!RemoveFootprintTiles(next.city,next.state,next.random,next.footprint,footprint,error)){
            next.stage=PlantRemovalStage::Failed;return false;
        }
        auto redrawEnvironment=environment.redraw;redrawEnvironment.mainReceiver=next.input.mainReceiver;
        RemovalRedrawEffects redraw;
        if(!UpdateRemovalRedraw(next.city,next.state,next.random,next.runtime,
            {next.input.x,next.input.y,4},environment.tile,redrawEnvironment,resources.tiles,
            resources.entities,resources.names,resources.sprites,resources.metrics,redraw,error)){
            next.stage=PlantRemovalStage::Failed;return false;
        }
        output.footprint=footprint;output.redraw=std::move(redraw);next.stage=PlantRemovalStage::Complete;
    }
    effects=std::move(output);error.clear();return true;
}
bool PlantRemovalOperation::ResumeAfterWait(std::string& error)
{
    if(impl_->stage!=PlantRemovalStage::Waiting){error="Plant removal has no pending wait";return false;}
    impl_->stage=PlantRemovalStage::Ready;error.clear();return true;
}
bool PlantRemovalOperation::Commit(CityModel& city,SimulationState& state,Random& random,
    DirtyRedrawRuntime& runtime,std::string& error)
{
    auto& next=*impl_;
    if(next.stage!=PlantRemovalStage::Complete){error="Plant removal is not complete";return false;}
    city=std::move(next.city);state=std::move(next.state);random=next.random;runtime=next.runtime;
    next.stage=PlantRemovalStage::Committed;error.clear();return true;
}
}
