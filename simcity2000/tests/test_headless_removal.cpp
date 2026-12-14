#include "tools/HeadlessRemovalConsumer.h"
#include <cstdio>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL headless removal:%d: %s (%s)\n",__LINE__,#c,error.c_str());return 1;}}while(0)
using namespace sc2k::sim;
using namespace sc2k::tools;
int main(){
    std::string error;HeadlessRemovalConsumer consumer(100);const RemovalBindingKey root{7,1,1},child{7,1,2};
    RemovalEntryEffects entry;entry.entity.invalidateActive=true;
    CHECK(consumer.Begin(root,entry,error));CHECK(!consumer.Begin(root,entry,error));
    CHECK(consumer.Begin(child,entry,error));CHECK(!consumer.Finish(root,{},error));
    OrdinaryRemovalStepEffects ordinary;ordinary.frame.emplace();
    ordinary.frame->requests.push_back({42,3,4,false});
    ordinary.frame->events={{RemovalExplosionEventKind::PrepareRaster},{RemovalExplosionEventKind::Sprite,0},{RemovalExplosionEventKind::Cleanup},{RemovalExplosionEventKind::Present}};
    CHECK(consumer.Consume(child,ordinary,error));
    ordinary.frame.reset();ordinary.prefix.emplace();ordinary.prefix->availability.emplace();auto& a=*ordinary.prefix->availability;
    a.count=2;a.events[0]={AvailabilitySetterEffectKind::Mark5,1};a.events[1]={AvailabilitySetterEffectKind::Menu,5};
    ordinary.events={{OrdinaryRemovalEventKind::Sound,0,0,504},{OrdinaryRemovalEventKind::Wait,0,0,100}};
    CHECK(consumer.Consume(child,ordinary,error));CHECK(consumer.Finish(child,{},error));
    CHECK(consumer.OutstandingBindings()==1);consumer.ReleaseOperation(8);CHECK(consumer.OutstandingBindings()==1);
    CHECK(consumer.Finish(root,{},error));CHECK(consumer.OutstandingBindings()==0);
    CHECK((consumer.Trace()==std::vector<std::string>{"buffer.acquire","invalidate.active","buffer.acquire","invalidate.active","raster.prepare","sprite:42","raster.cleanup","present","frontend.mark5:1","frontend.menu:5","sound:504","wait:100","buffer.retire","buffer.retire"}));
    // Indexed payloads and unknown routes must fail, never acknowledge silently.
    CHECK(consumer.Begin(root,entry,error));TunnelRemovalStepEffects tunnel;tunnel.events={{TunnelRemovalEventKind::Sprite,0,0,0}};
    CHECK(!consumer.Consume(root,tunnel,error));tunnel.requests.push_back({9,0,0,false});CHECK(consumer.Consume(root,tunnel,error));
    PortClusterRemovalStepEffects port;port.requests.push_back({10,0,0,false});port.events={{PortClusterRemovalEventKind::Sprite,0,0,0}};CHECK(consumer.Consume(root,port,error));
    BridgeRemovalStepEffects bridge;bridge.events={{BridgeRemovalEventKind::Span,0,0,0}};CHECK(!consumer.Consume(root,bridge,error));
    bridge.spans.emplace_back();bridge.spans[0].requests.push_back({11,0,0,false});bridge.spans[0].events={{BridgeRemovalSpanEventKind::Sprite,0,0,0}};
    CHECK(consumer.Consume(root,bridge,error));bridge.events={{static_cast<BridgeRemovalEventKind>(255)}};CHECK(!consumer.Consume(root,bridge,error));
    CHECK(!consumer.Consume(root,std::monostate{},error));consumer.ReleaseOperation(7);CHECK(consumer.OutstandingBindings()==0);
    HeadlessRemovalConsumer routes(100);CHECK(routes.Begin(root,{},error));
    tunnel.events={{TunnelRemovalEventKind::PrepareRaster},{TunnelRemovalEventKind::Sprite,0,0,0},{TunnelRemovalEventKind::Cleanup},{TunnelRemovalEventKind::Present},{TunnelRemovalEventKind::Sound,0,0,504},{TunnelRemovalEventKind::Wait,0,0,100}};
    CHECK(routes.Consume(root,tunnel,error));
    port.events={{PortClusterRemovalEventKind::Sprite,0,0,0},{PortClusterRemovalEventKind::Present},{PortClusterRemovalEventKind::Wait,0,0,100}};CHECK(routes.Consume(root,port,error));
    bridge.events={{BridgeRemovalEventKind::Span,0,0,0},{BridgeRemovalEventKind::Present},{BridgeRemovalEventKind::Wait,0,0,100}};CHECK(routes.Consume(root,bridge,error));
    CHECK((routes.Trace()==std::vector<std::string>{"buffer.acquire","raster.prepare","sprite:9","raster.cleanup","present","sound:504","wait:100","sprite:10","present","wait:100","sprite:11","present","wait:100"}));
    HeadlessRemovalConsumer redrawConsumer(20);CHECK(redrawConsumer.Begin(root,{},error));
    OrdinaryRemovalStepEffects redraw;redraw.redraw.emplace();redraw.events={{OrdinaryRemovalEventKind::Redraw}};
    auto& draw=redraw.redraw->redraw;draw.events={{DirtyRedrawEventKind::Draw}};
    draw.overlay.requests={{EntitySpriteKind::Shadow,88},{EntitySpriteKind::Sprite,89}};draw.overlay.labels.emplace_back();
    draw.overlay.order={{OverlayRequestKind::Sprite,0},{OverlayRequestKind::Label,0},{OverlayRequestKind::Sprite,1}};
    CHECK(redrawConsumer.Consume(root,redraw,error));
    CHECK((redrawConsumer.Trace()==std::vector<std::string>{"buffer.acquire","redraw.draw","shadow:88","label","sprite:89"}));
    draw.overlay.order={{OverlayRequestKind::Label,1}};CHECK(!redrawConsumer.Consume(root,redraw,error));
    HeadlessRemovalConsumer cancelled(0);CHECK(cancelled.Begin(root,entry,error));CHECK(cancelled.Begin(child,entry,error));
    cancelled.ReleaseOperation(8);CHECK(cancelled.OutstandingBindings()==2&&cancelled.RetiredBindings()==0);
    cancelled.ReleaseOperation(7);CHECK(cancelled.OutstandingBindings()==0&&cancelled.RetiredBindings()==2&&cancelled.LastRetiredBinding()==root);
    cancelled.ReleaseOperation(7);CHECK(cancelled.RetiredBindings()==2);
    HeadlessRemovalConsumer tileConsumer(10);GrowthScanTileEffects tile;CHECK(!tileConsumer.Tile(tile,error));
    tile.military.emplace();tile.military->activeInvalidations=2;tile.port.emplace();tile.port->activeInvalidations=1;tile.port->shipSound=true;
    CHECK(tileConsumer.Tile(tile,error));CHECK((tileConsumer.Trace()==std::vector<std::string>{"invalidate.active","invalidate.active","invalidate.active","sound:517"}));
    HeadlessRemovalConsumer bounded(0);CHECK(bounded.Begin(root,entry,error));CHECK(bounded.Finish(root,{},error));CHECK(bounded.Trace().empty()&&bounded.TraceTotal()==3);
    return 0;
}
