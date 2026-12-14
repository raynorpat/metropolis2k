#include "tools/HeadlessRemovalConsumer.h"
#include <algorithm>
namespace sc2k::tools {
using namespace sim;
void HeadlessRemovalConsumer::Sound(int id)
{
    Emit("sound:"+std::to_string(id));
    if (sound_) sound_(id);
}
void HeadlessRemovalConsumer::Emit(std::string event){++traceTotal_;if(trace_.size()<traceLimit_)trace_.push_back(std::move(event));}
bool HeadlessRemovalConsumer::Tile(const GrowthScanTileEffects& tile,std::string& error){
    if(!tile.military&&!tile.port){error="Headless growth tile effects missing";return false;}
    if(tile.military)for(std::uint32_t i=0;i<tile.military->activeInvalidations;++i)Emit("invalidate.active");
    if(tile.port){
        for(std::uint32_t i=0;i<tile.port->activeInvalidations;++i)Emit("invalidate.active");
        if(tile.port->shipSound)Sound(517);
    }
    error.clear();return true;
}
bool HeadlessRemovalConsumer::Active(RemovalBindingKey key,std::string& error)const{
    if(bindings_.empty()||bindings_.back()!=key){error="Headless removal has no matching active binding";return false;}return true;
}
bool HeadlessRemovalConsumer::Begin(RemovalBindingKey key,const RemovalEntryEffects& entry,std::string& error){
    if(!key[0]||!key[2]||!entry.acquireBitmapBuffer||std::find(bindings_.begin(),bindings_.end(),key)!=bindings_.end()||
       (!bindings_.empty()&&(bindings_.back()[0]!=key[0]||bindings_.back()[1]!=key[1]))){error="Headless removal entry has invalid or duplicate ownership";return false;}
    bindings_.push_back(key);Emit("buffer.acquire");if(entry.entity.invalidateActive)Emit("invalidate.active");error.clear();return true;
}
bool HeadlessRemovalConsumer::Consume(RemovalBindingKey key,const RemovalStepEffects& effects,std::string& error){
    if(!Active(key,error)||!Effects(effects,false,error))return false;error.clear();return true;
}
bool HeadlessRemovalConsumer::Finish(RemovalBindingKey key,const RemovalStepEffects& effects,std::string& error){
    if(!Active(key,error)||!Effects(effects,true,error))return false;Emit("buffer.retire");Retire();error.clear();return true;
}
void HeadlessRemovalConsumer::Retire()noexcept{lastRetired_=bindings_.back();++retired_;bindings_.pop_back();}
void HeadlessRemovalConsumer::ReleaseOperation(std::uint64_t operation)noexcept{
    // Stack admission guarantees a single operation. Retire children before
    // their parent, including exception/cancellation paths, without allocating.
    while(!bindings_.empty()&&bindings_.back()[0]==operation)Retire();
}
bool HeadlessRemovalConsumer::Redraw(const RemovalRedrawEffects& effects,std::string& error){
    for(std::uint32_t i=0;i<effects.activeInvalidations;++i)Emit("invalidate.active");
    for(const auto& event:effects.redraw.events)switch(event.kind){
    case DirtyRedrawEventKind::InitializationRequested:Emit("redraw.initialize");break;
    case DirtyRedrawEventKind::AcquireBuffer:Emit("redraw.acquire");break;
    case DirtyRedrawEventKind::PrepareRaster:Emit("redraw.prepare");break;
    case DirtyRedrawEventKind::AcquireDC:Emit("redraw.dc.acquire");break;
    case DirtyRedrawEventKind::Fill:Emit("redraw.fill");break;
    case DirtyRedrawEventKind::ReleaseDC:Emit("redraw.dc.release");break;
    case DirtyRedrawEventKind::Draw:
        Emit("redraw.draw");
        for(const auto& ref:effects.redraw.overlay.order)switch(ref.kind){
        case OverlayRequestKind::Sprite:
            if(ref.index>=effects.redraw.overlay.requests.size()){error="Headless redraw sprite index out of range";return false;}
            {const auto& request=effects.redraw.overlay.requests[ref.index];switch(request.kind){
            case EntitySpriteKind::Sprite:Emit("sprite:"+std::to_string(request.sprite));break;
            case EntitySpriteKind::Shadow:Emit("shadow:"+std::to_string(request.sprite));break;
            default:error="Unknown headless redraw sprite kind";return false;
            }}break;
        case OverlayRequestKind::Label:
            if(ref.index>=effects.redraw.overlay.labels.size()){error="Headless redraw label index out of range";return false;}
            Emit("label");break;
        default:error="Unknown headless redraw overlay kind";return false;
        }break;
    case DirtyRedrawEventKind::Cleanup:Emit("redraw.cleanup");break;
    case DirtyRedrawEventKind::ReleaseBuffer:Emit("redraw.release");break;
    case DirtyRedrawEventKind::Invalidate:Emit("redraw.invalidate");break;
    default:error="Unknown headless dirty-redraw event";return false;
    }return true;
}
bool HeadlessRemovalConsumer::Effects(const RemovalStepEffects& effects,bool allowEmpty,std::string& error){
    if(std::holds_alternative<std::monostate>(effects)){if(allowEmpty)return true;error="Headless removal payload is empty";return false;}
    if(const auto* ordinary=std::get_if<OrdinaryRemovalStepEffects>(&effects)){
        if(ordinary->frame)for(const auto& event:ordinary->frame->events)switch(event.kind){
        case RemovalExplosionEventKind::PrepareRaster:Emit("raster.prepare");break;
        case RemovalExplosionEventKind::Sprite:
            if(event.value>=ordinary->frame->requests.size()){error="Headless explosion sprite index out of range";return false;}
            Emit("sprite:"+std::to_string(ordinary->frame->requests[event.value].sprite));break;
        case RemovalExplosionEventKind::InvalidateActive:Emit("invalidate.active");break;
        case RemovalExplosionEventKind::Cleanup:Emit("raster.cleanup");break;
        case RemovalExplosionEventKind::InvalidateReceiver:Emit("invalidate.receiver");break;
        case RemovalExplosionEventKind::Present:Emit("present");break;
        case RemovalExplosionEventKind::Sound:Sound(event.value);break;
        case RemovalExplosionEventKind::Wait:Emit("wait:"+std::to_string(event.value));break;
        default:error="Unknown headless explosion event";return false;
        }
        if(ordinary->prefix&&ordinary->prefix->availability){
            const auto& a=*ordinary->prefix->availability;if(a.count>a.events.size()){error="Headless availability event count out of range";return false;}
            for(unsigned i=0;i<a.count;++i){const auto& event=a.events[i];switch(event.kind){
            case AvailabilitySetterEffectKind::Selection21:Emit("frontend.selection21");break;
            case AvailabilitySetterEffectKind::Mark5:Emit("frontend.mark5:"+std::to_string(event.mask5));break;
            case AvailabilitySetterEffectKind::Menu:Emit("frontend.menu:"+std::to_string(event.mask5));break;
            default:error="Unknown headless availability event";return false;
            }}
        }
        // Prefix/footprint fields describe numeric work already performed by
        // the core. Acknowledging them must never repeat state writes or draws.
        for(const auto& event:ordinary->events)switch(event.kind){
        case OrdinaryRemovalEventKind::Sound:Sound(event.value);break;
        case OrdinaryRemovalEventKind::Wait:Emit("wait:"+std::to_string(event.value));break;
        case OrdinaryRemovalEventKind::Terrain:Emit("terrain");break;
        case OrdinaryRemovalEventKind::Redraw:if(!ordinary->redraw){error="Headless ordinary redraw missing";return false;}if(!Redraw(*ordinary->redraw,error))return false;break;
        default:error="Unknown headless ordinary event";return false;
        }return true;
    }
    // Tunnel and port share the same graphics protocol, with distinct typed
    // events and their own already-computed numeric mutations.
    const auto animated=[&](const auto& payload){
        for(const auto& event:payload.events){using Kind=decltype(event.kind);switch(event.kind){
        case Kind::TileDirty:Emit("tile.dirty");break;
        case Kind::TileWrite:Emit("tile.write");break;
        case Kind::PrepareRaster:Emit("raster.prepare");break;
        case Kind::Sprite:
            if(event.value>=payload.requests.size()){error="Headless removal sprite index out of range";return false;}
            Emit("sprite:"+std::to_string(payload.requests[event.value].sprite));break;
        case Kind::InvalidateActive:Emit("invalidate.active");break;
        case Kind::Cleanup:Emit("raster.cleanup");break;
        case Kind::InvalidateReceiver:Emit("invalidate.receiver");break;
        case Kind::Present:Emit("present");break;
        case Kind::Sound:Sound(event.value);break;
        case Kind::Wait:Emit("wait:"+std::to_string(event.value));break;
        case Kind::Redraw:if(!payload.redraw){error="Headless removal redraw missing";return false;}if(!Redraw(*payload.redraw,error))return false;break;
        default:error="Unknown headless tunnel/port event";return false;
        }}return true;
    };
    if(const auto* tunnel=std::get_if<TunnelRemovalStepEffects>(&effects))return animated(*tunnel);
    if(const auto* port=std::get_if<PortClusterRemovalStepEffects>(&effects))return animated(*port);
    if(const auto* bridge=std::get_if<BridgeRemovalStepEffects>(&effects)){
        for(const auto& event:bridge->events)switch(event.kind){
        case BridgeRemovalEventKind::TileDirty:Emit("tile.dirty");break;
        case BridgeRemovalEventKind::Terrain:Emit("terrain");break;
        case BridgeRemovalEventKind::TileWrite:Emit("tile.write");break;
        case BridgeRemovalEventKind::Span:
            if(event.value>=bridge->spans.size()){error="Headless bridge span index out of range";return false;}
            {const auto& span=bridge->spans[event.value];for(const auto& item:span.events)switch(item.kind){
            case BridgeRemovalSpanEventKind::TileDirty:Emit("tile.dirty");break;
            case BridgeRemovalSpanEventKind::TileWrite:Emit("tile.write");break;
            case BridgeRemovalSpanEventKind::InvalidateActive:Emit("invalidate.active");break;
            case BridgeRemovalSpanEventKind::Sprite:
                if(item.value>=span.requests.size()){error="Headless bridge sprite index out of range";return false;}
                Emit("sprite:"+std::to_string(span.requests[item.value].sprite));break;
            default:error="Unknown headless bridge span event";return false;
            }}break;
        case BridgeRemovalEventKind::InvalidateActive:Emit("invalidate.active");break;
        case BridgeRemovalEventKind::Sound:Sound(event.value);break;
        case BridgeRemovalEventKind::PrepareRaster:Emit("raster.prepare");break;
        case BridgeRemovalEventKind::Cleanup:Emit("raster.cleanup");break;
        case BridgeRemovalEventKind::InvalidateReceiver:Emit("invalidate.receiver");break;
        case BridgeRemovalEventKind::Present:Emit("present");break;
        case BridgeRemovalEventKind::Wait:Emit("wait:"+std::to_string(event.value));break;
        case BridgeRemovalEventKind::Redraw:if(!bridge->redraw){error="Headless bridge redraw missing";return false;}if(!Redraw(*bridge->redraw,error))return false;break;
        default:error="Unknown headless bridge event";return false;
        }return true;
    }
    error="Headless removal route is not implemented";return false;
}
}
