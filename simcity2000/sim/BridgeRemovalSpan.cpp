#include "sim/BridgeRemovalSpan.h"
#include "sim/BuildingEdits.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/MapLayers.h"
#include "sim/Random.h"
#include <algorithm>
#include <memory>

namespace sc2k::sim {
namespace {
std::int16_t Word(std::int64_t value)
{
    const auto raw=static_cast<std::uint16_t>(value);
    return static_cast<std::int16_t>(raw<32768?int(raw):int(raw)-65536);
}
}
bool UpdateBridgeRemovalSpan(CityModel& city,SimulationState& state,Random& random,
    DirtyRedrawRuntime& runtime,BridgeRemovalSpanInput input,
    const TileDirtyEnvironment& environment,const TileDirtyTables& tiles,
    const EntityDirtyTables* entities,const std::vector<MarkerSpriteMetrics>& metrics,
    BridgeRemovalSpanEffects& effects,std::string& error)
{
    if((input.size!=1&&input.size!=2)||(input.size==2&&(input.classification<13||input.classification>16))){
        error="Bridge span requires size1/2 and cached size2 classification13..16";return false;
    }
    auto next=std::make_unique<CityModel>(city);auto metadata=std::make_unique<SimulationState>(state);
    Random streams(random.State());auto dirty=runtime;BridgeRemovalSpanEffects output;
    const auto event=[&](BridgeRemovalSpanEventKind kind,std::int16_t x=0,std::int16_t y=0,std::uint32_t value=0){output.events.push_back({kind,x,y,value});};
    const int dx[]={0,0,1,1},dy[]={0,1,1,0};
    const unsigned dirtyCount=input.size==2&&input.classification<15?4:1;
    for(unsigned i=0;i<dirtyCount;++i){
        const auto x=Word(input.x+dx[i]),y=Word(input.y+dy[i]);
        event(BridgeRemovalSpanEventKind::TileDirty,x,y);TileDirtyEffects effect;
        if(!UpdateTileDirtyRegion(*next,x,y,dirty,environment,tiles,entities,metrics,effect,error))return false;
        for(unsigned n=0;n<effect.activeInvalidations;++n)event(BridgeRemovalSpanEventKind::InvalidateActive);
    }
    std::uint16_t sprite=0;std::int16_t baseX=0,baseY=0;int stepX=0,stepY=0;
    const auto draw=[&](std::int16_t x,std::int16_t y){
        const bool flip=(streams.Crt()&1)!=0;++output.crtDraws;
        event(BridgeRemovalSpanEventKind::Sprite,0,0,static_cast<std::uint32_t>(output.requests.size()));
        output.requests.push_back({sprite,x,y,flip});
        const auto width=std::uint32_t{8}<<(static_cast<std::uint16_t>(environment.view.zoom)&31);
        dirty.dirty.top=std::min(dirty.dirty.top,static_cast<std::int32_t>(y));
        dirty.dirty.bottom=std::max(dirty.dirty.bottom,static_cast<std::int32_t>(Word(y+metrics[sprite].height)));
        dirty.dirty.left=std::min(dirty.dirty.left,static_cast<std::int32_t>(x));
        dirty.dirty.right=std::max(dirty.dirty.right,static_cast<std::int32_t>(Word(static_cast<std::int64_t>(x)+width)));
        if(environment.view.automaticInvalidate!=0)event(BridgeRemovalSpanEventKind::InvalidateActive);
    };
    if(input.animated){
        const auto root=TileIndex(input.x,input.y);
        if(!root||input.receiverZoom>2){error="Animated bridge span requires owned root and receiver zoom0..2";return false;}
        sprite=static_cast<std::uint16_t>(392+500*input.receiverZoom+(streams.Crt()&3));++output.crtDraws;
        if(sprite>=metrics.size()||!metrics[sprite].present){error="Bridge span sprite height is unavailable";return false;}
        stepX=4<<input.receiverZoom;stepY=2<<input.receiverZoom;
        baseX=Word((input.x-input.y)*stepX+environment.view.originX);
        baseY=Word((input.x+input.y)*stepY-((next->altm[*root]&0x3e0)>>5)*(3<<input.receiverZoom)-metrics[sprite].height+environment.view.originY);
        draw(baseX,baseY);
    }
    const auto remove=[&](unsigned i){
        const auto x=Word(input.x+dx[i]),y=Word(input.y+dy[i]);event(BridgeRemovalSpanEventKind::TileWrite,x,y);
        if(!ReplaceBuildingTile(*next,*metadata,x,y,0,error))return false;
        if(const auto index=TileIndex(x,y)){next->xzon[*index]&=0x0f;next->xbit[*index]&=0xfd;}
        return true;
    };
    if(!remove(0))return false;
    if(input.size==2){
        if(input.animated){draw(Word(baseX+stepX),Word(baseY-stepY));draw(Word(baseX+2*stepX),baseY);draw(Word(baseX+stepX),Word(baseY+stepY));}
        for(unsigned i=1;i<4;++i)if(!remove(i))return false;
    }
    city.xbld=std::move(next->xbld);city.xbit=std::move(next->xbit);city.xzon=std::move(next->xzon);
    state.buildingTileCounts=metadata->buildingTileCounts;state.census.sectorCounts=metadata->census.sectorCounts;
    random=streams;runtime=dirty;effects=std::move(output);error.clear();return true;
}
}
