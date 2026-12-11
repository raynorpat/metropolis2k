#include "sim/RemovalExplosion.h"
#include "sim/Random.h"
#include <algorithm>
#include <utility>
namespace sc2k::sim {
namespace {
std::int16_t Word(std::int64_t value)
{
    const auto raw=static_cast<std::uint16_t>(value);
    return static_cast<std::int16_t>(raw<32768?int(raw):int(raw)-65536);
}
}
bool UpdateRemovalExplosionFrame(Random& random,RemovalExplosionRuntime& runtime,
    const RemovalExplosionInput& input,const std::vector<MarkerSpriteMetrics>& metrics,
    RemovalExplosionEffects& effects,std::string& error)
{
    if(input.size<1||input.size>4||input.frame>=input.size||input.receiverZoom>2){
        error="Explosion frame requires size1..4, a reached frame and receiver zoom0..2";return false;
    }
    Random next(random.State());auto candidate=runtime;RemovalExplosionEffects output;
    const auto event=[&](RemovalExplosionEventKind kind,std::uint32_t value=0){output.events.push_back({kind,value,{}});};
    event(RemovalExplosionEventKind::PrepareRaster);
    const int stepY=2<<input.receiverZoom,stepX=4<<input.receiverZoom;
    const int frameOffset=stepY*input.frame;
    const auto width=std::uint32_t{8}<<(static_cast<std::uint16_t>(input.activeZoom)&31);
    for(unsigned row=0;row<input.size;++row){
        for(unsigned column=0;column<input.size;++column){
            const auto sprite=392+500*input.receiverZoom+(next.Crt()&3);++output.crtDraws;
            if(sprite>=metrics.size()||!metrics[sprite].present){error="Explosion sprite height is unavailable";return false;}
            const auto height=metrics[sprite].height;
            const auto x=Word(input.baseX+(row+column)*stepX);
            const auto y=Word(static_cast<std::int64_t>(input.baseY)-height-frameOffset+
                static_cast<std::int64_t>(row)*stepY-static_cast<std::int64_t>(column)*stepY);
            const bool flip=(next.Crt()&1)!=0;++output.crtDraws;
            event(RemovalExplosionEventKind::Sprite,static_cast<std::uint32_t>(output.requests.size()));
            output.requests.push_back({static_cast<std::uint16_t>(sprite),x,y,flip});
            //0044C28C uses independent signed comparisons, not UnionRect or
            // sprite width. Bottom/right truncate to signed words first.
            candidate.dirty.top=std::min(candidate.dirty.top,static_cast<std::int32_t>(y));
            candidate.dirty.bottom=std::max(candidate.dirty.bottom,static_cast<std::int32_t>(Word(height+y)));
            candidate.dirty.left=std::min(candidate.dirty.left,static_cast<std::int32_t>(x));
            candidate.dirty.right=std::max(candidate.dirty.right,static_cast<std::int32_t>(Word(static_cast<std::int64_t>(width)+x)));
            if(input.activeAutomaticInvalidate!=0)event(RemovalExplosionEventKind::InvalidateActive);
        }
    }
    event(RemovalExplosionEventKind::Cleanup);
    output.events.push_back({RemovalExplosionEventKind::InvalidateReceiver,0,input.mainReceiver?
        std::optional<MarkerRectangle>{}:std::optional<MarkerRectangle>{candidate.dirty}});
    event(RemovalExplosionEventKind::Present);
    if(candidate.soundStarted==0){event(RemovalExplosionEventKind::Sound,504);candidate.soundStarted=1;}
    event(RemovalExplosionEventKind::Wait,100);
    random=next;runtime=candidate;effects=std::move(output);error.clear();return true;
}
}
