#include "sim/PortClusterRemoval.h"
#include "sim/BuildingEdits.h"
#include "sim/BuildingCatalog.h"
#include "sim/BridgeSegment.h"
#include <array>
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "sim/MapLayers.h"
#include <algorithm>
#include <stdexcept>
namespace sc2k::sim {
namespace {std::int16_t Word(std::int64_t v){const auto n=static_cast<std::uint16_t>(v);return static_cast<std::int16_t>(n<32768?int(n):int(n)-65536);}}
struct PortClusterRemovalOperation::Impl
{
    CityModel city;SimulationState state;Random random;DirtyRedrawRuntime runtime;
    PortClusterRemovalInput input;PortClusterRemovalEntryEffects entry;std::int16_t x=0,y=0;std::uint8_t size=0;bool airport=false;
    PortClusterRemovalStage stage=PortClusterRemovalStage::Ready;unsigned phase=0;
    void Working()const{if(stage!=PortClusterRemovalStage::Presenting&&stage!=PortClusterRemovalStage::Waiting)throw std::logic_error("Port mutable owners require a host callback boundary");}
    void Readable()const{if(stage==PortClusterRemovalStage::Failed||stage==PortClusterRemovalStage::Committed)throw std::logic_error("Port owners are sealed");}
};
PortClusterRemovalOperation::PortClusterRemovalOperation():impl_(std::make_unique<Impl>()){}
PortClusterRemovalOperation::~PortClusterRemovalOperation()=default;
std::unique_ptr<PortClusterRemovalOperation> PortClusterRemovalOperation::Begin(const CityModel& city,const SimulationState& state,const Random& random,
    const DirtyRedrawRuntime& runtime,PortClusterRemovalInput input,const PortClusterRemovalEnvironment& environment,const BuildingCatalog& catalog,const EntityDirtyTables& entities,std::string& error)
{
    const auto index=TileIndex(input.x,input.y);
    if(!index||city.xbld[*index]<0xdd||city.xbld[*index]>0xe0||(input.animated&&input.receiverZoom>2)){
        error="Port removal requires owned DD..E0 root and animated receiver zoom0..2";return {};}
    const auto size=catalog.FootprintSize(city.xbld[*index]);
    const auto origin=size&&*size==1?std::optional<FootprintOrigin>{{input.x,input.y,1}}:
        catalog.QueryRemovalOrigin(city,input.x,input.y,state.controls.rotation);
    if(!origin||origin->size<1||origin->size>4){error="Port footprint origin is unavailable";return {};}
    auto operation=std::unique_ptr<PortClusterRemovalOperation>(new PortClusterRemovalOperation);auto& n=*operation->impl_;
    n.city=city;n.state=state;n.random=random;n.runtime=runtime;n.input=input;n.x=input.x;n.y=input.y;
    n.size=static_cast<std::uint8_t>(origin->size);n.airport=city.xbld[*index]<=0xde;
    if(!UpdateEntityDirtyRegion(n.city,state.events.native004B341C,n.runtime,environment.tile.view,entities,n.entry.entity,error))return {};
    if(n.size==2){const auto bridge=QueryBridgeSegment(n.city,Word(origin->x),Word(origin->y-1));
        if(!bridge||*bridge>12){error="Port input selects an unsafe or earlier bridge route";return {};}}

    error.clear();return operation;
}
PortClusterRemovalStage PortClusterRemovalOperation::Stage()const{return impl_->stage;}
const PortClusterRemovalEntryEffects& PortClusterRemovalOperation::EntryEffects()const{return impl_->entry;}
CityModel& PortClusterRemovalOperation::City(){impl_->Working();return impl_->city;}
SimulationState& PortClusterRemovalOperation::State(){impl_->Working();return impl_->state;}
Random& PortClusterRemovalOperation::Streams(){impl_->Working();return impl_->random;}
DirtyRedrawRuntime& PortClusterRemovalOperation::Runtime(){impl_->Working();return impl_->runtime;}
const CityModel& PortClusterRemovalOperation::City()const{impl_->Readable();return impl_->city;}
const SimulationState& PortClusterRemovalOperation::State()const{impl_->Readable();return impl_->state;}
const Random& PortClusterRemovalOperation::Streams()const{impl_->Readable();return impl_->random;}
const DirtyRedrawRuntime& PortClusterRemovalOperation::Runtime()const{impl_->Readable();return impl_->runtime;}
bool PortClusterRemovalOperation::Advance(const PortClusterRemovalEnvironment& environment,const PortClusterRemovalResources& resources,PortClusterRemovalStepEffects& effects,std::string& error)
{
    auto& n=*impl_;if(n.stage!=PortClusterRemovalStage::Ready){error="Port removal is not ready";return false;}
    try {
    PortClusterRemovalStepEffects output;
    const auto event=[&](PortClusterRemovalEventKind kind,std::int16_t x=0,std::int16_t y=0,std::uint32_t value=0){output.events.push_back({kind,x,y,value,{}});};
    const auto fail=[&](){n.stage=PortClusterRemovalStage::Failed;return false;};
    const auto draw=[&](){
        const auto sprite=392+500*n.input.receiverZoom+(n.random.Crt()&3);++output.crtDraws;
        if(sprite>=resources.metrics.size()||!resources.metrics[sprite].present){error="Port explosion sprite height is unavailable";return false;}
        const int zoom=n.input.receiverZoom;const auto height=resources.metrics[sprite].height;
        const auto x=Word((n.x-n.y)*(4<<zoom)+environment.tile.view.originX);
        const auto index=*TileIndex(n.x,n.y);const auto altitude=n.city.altm[index];
        const auto elevation=!n.airport&&(n.city.xbit[index]&4)?(altitude>>5)&31:altitude&31;
        const auto y=Word((n.x+n.y)*(2<<zoom)-elevation*(3<<zoom)-height+environment.tile.view.originY);
        const bool flip=(n.random.Crt()&1)!=0;++output.crtDraws;
        event(PortClusterRemovalEventKind::Sprite,0,0,static_cast<std::uint32_t>(output.requests.size()));output.requests.push_back({static_cast<std::uint16_t>(sprite),x,y,flip});
        n.runtime.dirty.top=std::min(n.runtime.dirty.top,static_cast<std::int32_t>(y));n.runtime.dirty.bottom=std::max(n.runtime.dirty.bottom,static_cast<std::int32_t>(Word(y+height)));
        n.runtime.dirty.left=std::min(n.runtime.dirty.left,static_cast<std::int32_t>(x));const auto width=std::uint32_t{8}<<(static_cast<std::uint16_t>(environment.tile.view.zoom)&31);
        n.runtime.dirty.right=std::max(n.runtime.dirty.right,static_cast<std::int32_t>(Word(static_cast<std::int64_t>(x)+width)));
        if(environment.tile.view.automaticInvalidate!=0)event(PortClusterRemovalEventKind::InvalidateActive);return true;
    };
    if(n.phase==0){
        if(n.input.animated)output.events.push_back({PortClusterRemovalEventKind::PrepareRaster,0,0,0,n.input.mainReceiver?n.runtime.dirty:environment.redraw.viewClip});
        struct Coordinate{std::int16_t x=0,y=0;};std::array<Coordinate,512> queue{};unsigned head=0,tail=0;
        const auto push=[&](std::int16_t x,std::int16_t y){queue[tail]={x,y};tail=(tail+1)&511;if(head==tail)head=(tail+1)&511;};
        push(n.input.x,n.input.y);
        while(((tail-head)&511)!=0){
            tail=(tail-1)&511;n.x=queue[tail].x;n.y=queue[tail].y;
            const auto index=TileIndex(n.x,n.y);if(!index){error="Port queue reaches an unsafe native tile read";return fail();}
            unsigned replacement=0;if(n.airport){replacement=1+(n.random.Crt()&3);++output.crtDraws;}
            event(PortClusterRemovalEventKind::TileWrite,n.x,n.y);
            if(!ReplaceBuildingTile(n.city,n.state,n.x,n.y,static_cast<std::uint8_t>(replacement),error))return fail();
            n.city.xzon[*index]&=0x0f;n.city.xbit[*index]&=0x3d;
            if(n.input.animated&&!draw())return fail();
            const auto neighbor=[&](int x,int y){const auto i=TileIndex(x,y);if(!i){error="Port traversal reaches an unsafe native neighbor read";return false;}
                const auto id=n.city.xbld[*i];if(n.airport?(id==0xdd||id==0xde):(id==0xdf||id==0xe0))push(Word(x),Word(y));return true;};
            if(n.x>0&&!neighbor(n.x-1,n.y))return fail();
            if(n.x<127&&!neighbor(n.x+1,n.y))return fail();
            if(n.y>0&&!neighbor(n.x,n.y-1))return fail();
            // Native tests X, not Y, before its south read. Do not repair it.
            if(n.x<127&&!neighbor(n.x,n.y+1))return fail();
        }
        n.phase=1;
        if(n.input.animated){event(PortClusterRemovalEventKind::Cleanup);n.runtime.rasterClip={};
            output.events.push_back({PortClusterRemovalEventKind::InvalidateReceiver,0,0,0,n.input.mainReceiver?std::optional<MarkerRectangle>{}:std::optional<MarkerRectangle>{n.runtime.dirty}});
            event(PortClusterRemovalEventKind::Present);n.stage=PortClusterRemovalStage::Presenting;
        }else n.phase=2;
    }else if(n.phase==1){n.phase=2;event(PortClusterRemovalEventKind::Sound,0,0,504);event(PortClusterRemovalEventKind::Wait,0,0,100);n.stage=PortClusterRemovalStage::Waiting;}
    if(n.phase==2&&n.stage==PortClusterRemovalStage::Ready){
        auto redrawEnvironment=environment.redraw;redrawEnvironment.mainReceiver=n.input.mainReceiver;RemovalRedrawEffects redraw;
        if(!UpdateRemovalRedraw(n.city,n.state,n.random,n.runtime,{n.input.x,n.input.y,n.size},environment.tile,redrawEnvironment,resources.tiles,resources.entities,resources.names,resources.sprites,resources.metrics,redraw,error))return fail();
        output.redraw=std::move(redraw);event(PortClusterRemovalEventKind::Redraw);n.stage=PortClusterRemovalStage::Complete;
    }
    effects=std::move(output);error.clear();return true;
    }catch(...){n.stage=PortClusterRemovalStage::Failed;throw;}
}
bool PortClusterRemovalOperation::ResumeAfterPresent(std::string& error)
{if(impl_->stage!=PortClusterRemovalStage::Presenting){error="Port has no pending presentation return";return false;}impl_->stage=PortClusterRemovalStage::Ready;error.clear();return true;}
bool PortClusterRemovalOperation::ResumeAfterWait(std::string& error)
{if(impl_->stage!=PortClusterRemovalStage::Waiting){error="Port has no pending timer return";return false;}impl_->stage=PortClusterRemovalStage::Ready;error.clear();return true;}
bool PortClusterRemovalOperation::Commit(CityModel& city,SimulationState& state,Random& random,DirtyRedrawRuntime& runtime,std::string& error)
{auto& n=*impl_;if(n.stage!=PortClusterRemovalStage::Complete){error="Port removal is not complete";return false;}city=std::move(n.city);state=std::move(n.state);random=n.random;runtime=n.runtime;n.stage=PortClusterRemovalStage::Committed;error.clear();return true;}
}
