#include "sim/TunnelRemoval.h"
#include "sim/BuildingEdits.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "sim/MapLayers.h"
#include <algorithm>
#include <stdexcept>
namespace sc2k::sim {
namespace {std::int16_t Word(std::int64_t v){const auto n=static_cast<std::uint16_t>(v);return static_cast<std::int16_t>(n<32768?int(n):int(n)-65536);}}
struct TunnelRemovalOperation::Impl
{
    CityModel city;SimulationState state;Random random;DirtyRedrawRuntime runtime;
    TunnelRemovalInput input;TunnelRemovalEntryEffects entry;std::int16_t x=0,y=0,dx=0,dy=0;
    TunnelRemovalStage stage=TunnelRemovalStage::Ready;unsigned phase=0;
    void Working()const{if(stage!=TunnelRemovalStage::Presenting&&stage!=TunnelRemovalStage::Waiting)throw std::logic_error("Tunnel mutable owners require a host callback boundary");}
    void Readable()const{if(stage==TunnelRemovalStage::Failed||stage==TunnelRemovalStage::Committed)throw std::logic_error("Tunnel owners are sealed");}
};
TunnelRemovalOperation::TunnelRemovalOperation():impl_(std::make_unique<Impl>()){}
TunnelRemovalOperation::~TunnelRemovalOperation()=default;
std::unique_ptr<TunnelRemovalOperation> TunnelRemovalOperation::Begin(const CityModel& city,const SimulationState& state,const Random& random,
    const DirtyRedrawRuntime& runtime,TunnelRemovalInput input,const TunnelRemovalEnvironment& environment,const EntityDirtyTables& entities,std::string& error)
{
    const auto index=TileIndex(input.x,input.y);
    if(!index||city.xbld[*index]<0x3f||city.xbld[*index]>0x42||input.receiverZoom>2){error="Tunnel removal requires owned3F..42 root and receiver zoom0..2 even when unanimated";return {};}
    auto operation=std::unique_ptr<TunnelRemovalOperation>(new TunnelRemovalOperation);auto& n=*operation->impl_;
    n.city=city;n.state=state;n.random=random;n.runtime=runtime;n.input=input;n.x=input.x;n.y=input.y;
    const int dx[]={-1,0,1,0},dy[]={0,-1,0,1};const auto direction=city.xbld[*index]-0x3f;n.dx=static_cast<std::int16_t>(dx[direction]);n.dy=static_cast<std::int16_t>(dy[direction]);
    if(!UpdateEntityDirtyRegion(n.city,state.events.native004B341C,n.runtime,environment.tile.view,entities,n.entry.entity,error))return {};
    error.clear();return operation;
}
TunnelRemovalStage TunnelRemovalOperation::Stage()const{return impl_->stage;}
const TunnelRemovalEntryEffects& TunnelRemovalOperation::EntryEffects()const{return impl_->entry;}
CityModel& TunnelRemovalOperation::City(){impl_->Working();return impl_->city;}
SimulationState& TunnelRemovalOperation::State(){impl_->Working();return impl_->state;}
Random& TunnelRemovalOperation::Streams(){impl_->Working();return impl_->random;}
DirtyRedrawRuntime& TunnelRemovalOperation::Runtime(){impl_->Working();return impl_->runtime;}
const CityModel& TunnelRemovalOperation::City()const{impl_->Readable();return impl_->city;}
const SimulationState& TunnelRemovalOperation::State()const{impl_->Readable();return impl_->state;}
const Random& TunnelRemovalOperation::Streams()const{impl_->Readable();return impl_->random;}
const DirtyRedrawRuntime& TunnelRemovalOperation::Runtime()const{impl_->Readable();return impl_->runtime;}
bool TunnelRemovalOperation::Advance(const TunnelRemovalEnvironment& environment,const TunnelRemovalResources& resources,TunnelRemovalStepEffects& effects,std::string& error)
{
    auto& n=*impl_;if(n.stage!=TunnelRemovalStage::Ready){error="Tunnel removal is not ready";return false;}
    TunnelRemovalStepEffects output;
    const auto event=[&](TunnelRemovalEventKind kind,std::int16_t x=0,std::int16_t y=0,std::uint32_t value=0){output.events.push_back({kind,x,y,value,{}});};
    const auto fail=[&](){n.stage=TunnelRemovalStage::Failed;return false;};
    const auto portal=[&](){
        event(TunnelRemovalEventKind::TileDirty,n.x,n.y);TileDirtyEffects d;
        if(!UpdateTileDirtyRegion(n.city,n.x,n.y,n.runtime,environment.tile,resources.tiles,resources.entities,resources.metrics,d,error))return false;
        for(unsigned i=0;i<d.activeInvalidations;++i)event(TunnelRemovalEventKind::InvalidateActive);
        event(TunnelRemovalEventKind::TileWrite,n.x,n.y);if(!ReplaceBuildingTile(n.city,n.state,n.x,n.y,0,error))return false;
        n.city.xzon[*TileIndex(n.x,n.y)]&=0x0f;return true;
    };
    const auto draw=[&](){
        const auto sprite=392+500*n.input.receiverZoom+(n.random.Crt()&3);++output.crtDraws;
        if(sprite>=resources.metrics.size()||!resources.metrics[sprite].present){error="Tunnel explosion sprite height is unavailable";return false;}
        const int zoom=n.input.receiverZoom;const auto height=resources.metrics[sprite].height;
        const auto x=Word((n.x-n.y)*(4<<zoom)+environment.tile.view.originX);
        const auto y=Word((n.x+n.y)*(2<<zoom)-(n.city.altm[*TileIndex(n.x,n.y)]&31)*(3<<zoom)-height+environment.tile.view.originY);
        const bool flip=(n.random.Crt()&1)!=0;++output.crtDraws;
        event(TunnelRemovalEventKind::Sprite,0,0,static_cast<std::uint32_t>(output.requests.size()));output.requests.push_back({static_cast<std::uint16_t>(sprite),x,y,flip});
        n.runtime.dirty.top=std::min(n.runtime.dirty.top,static_cast<std::int32_t>(y));n.runtime.dirty.bottom=std::max(n.runtime.dirty.bottom,static_cast<std::int32_t>(Word(y+height)));
        n.runtime.dirty.left=std::min(n.runtime.dirty.left,static_cast<std::int32_t>(x));const auto width=std::uint32_t{8}<<(static_cast<std::uint16_t>(environment.tile.view.zoom)&31);
        n.runtime.dirty.right=std::max(n.runtime.dirty.right,static_cast<std::int32_t>(Word(static_cast<std::int64_t>(x)+width)));
        if(environment.tile.view.automaticInvalidate!=0)event(TunnelRemovalEventKind::InvalidateActive);return true;
    };
    if(n.phase==0){
        if(!portal())return fail();n.city.altm[*TileIndex(n.x,n.y)]&=0x03ff;
        output.events.push_back({TunnelRemovalEventKind::PrepareRaster,0,0,0,n.input.mainReceiver?n.runtime.dirty:environment.redraw.viewClip});
        if(!draw())return fail();
        for(;;){n.x=Word(n.x+n.dx);n.y=Word(n.y+n.dy);const auto index=TileIndex(n.x,n.y);
            if(!index){error="Tunnel scan reaches an unsafe native building read";return fail();}
            n.city.altm[*index]&=0x03ff;if(n.city.xbld[*index]>=0x3f&&n.city.xbld[*index]<=0x42)break;
        }
        if(!portal()||!draw())return fail();
        event(TunnelRemovalEventKind::Cleanup);n.runtime.rasterClip={};
        output.events.push_back({TunnelRemovalEventKind::InvalidateReceiver,0,0,0,n.input.mainReceiver?std::optional<MarkerRectangle>{}:std::optional<MarkerRectangle>{n.runtime.dirty}});
        event(TunnelRemovalEventKind::Present);n.phase=1;n.stage=TunnelRemovalStage::Presenting;
    }else{
        if(n.phase==1){n.phase=2;if(n.input.animated){event(TunnelRemovalEventKind::Sound,0,0,504);event(TunnelRemovalEventKind::Wait,0,0,100);n.stage=TunnelRemovalStage::Waiting;}}
        if(n.stage==TunnelRemovalStage::Ready){
            auto redrawEnvironment=environment.redraw;redrawEnvironment.mainReceiver=n.input.mainReceiver;RemovalRedrawEffects redraw;
            if(!UpdateRemovalRedraw(n.city,n.state,n.random,n.runtime,{n.x,n.y,1},environment.tile,redrawEnvironment,resources.tiles,resources.entities,resources.names,resources.sprites,resources.metrics,redraw,error))return fail();
            output.redraw=std::move(redraw);event(TunnelRemovalEventKind::Redraw);n.stage=TunnelRemovalStage::Complete;
        }
    }
    effects=std::move(output);error.clear();return true;
}
bool TunnelRemovalOperation::ResumeAfterPresent(std::string& error)
{if(impl_->stage!=TunnelRemovalStage::Presenting){error="Tunnel has no pending presentation return";return false;}impl_->stage=TunnelRemovalStage::Ready;error.clear();return true;}
bool TunnelRemovalOperation::ResumeAfterWait(std::string& error)
{if(impl_->stage!=TunnelRemovalStage::Waiting){error="Tunnel has no pending timer return";return false;}impl_->stage=TunnelRemovalStage::Ready;error.clear();return true;}
bool TunnelRemovalOperation::Commit(CityModel& city,SimulationState& state,Random& random,DirtyRedrawRuntime& runtime,std::string& error)
{auto& n=*impl_;if(n.stage!=TunnelRemovalStage::Complete){error="Tunnel removal is not complete";return false;}city=std::move(n.city);state=std::move(n.state);random=n.random;runtime=n.runtime;n.stage=TunnelRemovalStage::Committed;error.clear();return true;}
}
