#include "sim/Water.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/BuildingCatalog.h"
#include "sim/MapLayers.h"
#include "sim/TraversalQueue.h"

#include <algorithm>
#include <memory>

namespace sc2k::sim {
WaterResult RebuildWater(CityModel& city, const SimulationState& state)
{
    // Catalog water queries must see tank flags changed by earlier traversals.
    // Heap staging also avoids placing the full city snapshot on the x86 stack.
    auto working = std::make_unique<CityModel>(city);
    auto& flags = working->xbit;
    for (std::size_t i=0;i<flags.size();++i)
        flags[i] &= city.xbld[i]==0xeb ? 0xf7 : 0xe7;
    WaterResult result;
    std::uint32_t creditedDemand = 0;
    detail::TraversalQueue queue;
    const auto neighbours = [&](detail::TilePoint point,bool visited) {
        const detail::TilePoint candidates[] = {{point.x,point.y-1},{point.x-1,point.y},
                                               {point.x,point.y+1},{point.x+1,point.y}};
        for (const auto next:candidates) {
            const auto index=TileIndex(next.x,next.y);
            if (index && ((flags[*index]&8)!=0)==visited) queue.Push(next);
        }
    };
    const auto traverse = [&](detail::TilePoint root) {
        const auto rootIndex=*TileIndex(root.x,root.y);
        const auto id=city.xbld[rootIndex];
        if ((id!=0xdc && id!=0xfa) || !(flags[rootIndex]&0x40) || (flags[rootIndex]&0x10)) return;
        std::uint32_t supply=0,demand=0,storage=0;
        queue.Reset(root);
        while (!queue.Empty()) {
            const auto point=queue.Pop();
            const auto index=*TileIndex(point.x,point.y);
            if ((flags[index]&8) || !(flags[index]&0x20)) continue;
            const auto contribution=*BuildingCatalog::WaterContribution(*working,point.x,point.y,
                state.weather.supportC,state.waterLevel);
            supply+=contribution.supply;demand+=contribution.demand;storage+=contribution.storageCapacity;
            flags[index]&=static_cast<std::uint8_t>(~contribution.clearXbitBits);
            flags[index]|=8;
            neighbours(point,false);
        }
        auto budget=std::min(supply,demand);
        auto refill=(std::min(supply-budget,storage)+50u)/100u;
        result.rawSupply+=supply;creditedDemand+=budget;
        queue.Reset(root);
        while (!queue.Empty()) {
            const auto point=queue.Pop();
            const auto index=*TileIndex(point.x,point.y);
            if (!(flags[index]&8)) continue;
            const auto tile=city.xbld[index];
            if (tile==0xdc || tile==0xfa || tile==0xf4) {
                if (flags[index]&0x40) flags[index]|=0x10;
            } else if (tile==0xeb) {
                if ((flags[index]&0x40) && refill!=0) {flags[index]|=0x10;--refill;}
            } else if (budget!=0) {
                flags[index]|=0x10;
                if (tile>=0x70) --budget;
            }
            flags[index]&=0xf7;
            neighbours(point,true);
        }
    };
    // Rotation changes source priority, including which component receives reserve first.
    for (int outer=0;outer<128;++outer) for (int inner=0;inner<128;++inner) {
        switch (state.controls.rotation) {
        case 0:traverse({inner,outer});break;
        case 1:traverse({outer,127-inner});break;
        case 2:traverse({127-inner,127-outer});break;
        case 3:traverse({127-outer,inner});break;
        default:break;
        }
    }
    const auto threshold=static_cast<std::uint32_t>((state.buildingTileCounts[0xf4]/4)*2000);
    result.capacityPredicate=creditedDemand<=threshold ? 1 : 0;
    result.nativeMetric=result.rawSupply==0 ? 100 : (creditedDemand*100u)/result.rawSupply;
    city.xbit=flags;
    return result;
}
} // namespace sc2k::sim
