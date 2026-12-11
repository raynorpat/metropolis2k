#include "sim/Power.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "sim/BuildingCatalog.h"
#include "sim/MapLayers.h"
#include "sim/TraversalQueue.h"

#include <algorithm>

namespace sc2k::sim {
using detail::TilePoint;
using detail::TraversalQueue;

std::optional<PowerResult> RebuildPower(CityModel& city, const SimulationState& state,
    Random& random, std::string& error)
{
    // Stage just the fields this pass changes; no other city plane is writable.
    auto flags = city.xbit;
    Random candidateRandom(random.State());
    for (auto& value : flags) value &= 0xb7;
    PowerResult result;
    std::uint32_t creditedLoad = 0;
    TraversalQueue queue;
    const auto neighbours = [&](TilePoint point, bool visited) {
        const TilePoint candidates[] = {{point.x,point.y-1},{point.x-1,point.y},
                                    {point.x,point.y+1},{point.x+1,point.y}};
        for (const auto& next : candidates) {
            const auto index = TileIndex(next.x,next.y);
            if (index && ((flags[*index] & 8) != 0) == visited) queue.Push(next);
        }
    };
    for (int x = 0; x < 128; ++x) {
        for (int y = 0; y < 128; ++y) {
            const auto rootIndex = *TileIndex(x,y);
            if ((flags[rootIndex] & 0x40) || city.xbld[rootIndex] < 0xc6 || city.xbld[rootIndex] > 0xcf)
                continue;
            const TilePoint root{x,y};
            std::uint32_t capacity = 0, demand = 0;
            queue.Reset(root);
            while (!queue.Empty()) {
                const auto point = queue.Pop();
                const auto index = *TileIndex(point.x,point.y);
                if ((flags[index] & 8) || !(flags[index] & 0x80)) continue;
                auto contribution = BuildingCatalog::PowerPlantContribution(city.xbld[index], city.altm[index],
                    state.weather.supportB, state.weather.supportC);
                if (contribution.status == PlantPowerStatus::InvalidWeather) {
                    error = "Power: solar weather produces a zero native divisor";
                    return std::nullopt;
                }
                if (contribution.status == PlantPowerStatus::DrawRequired)
                    contribution = BuildingCatalog::PowerPlantContribution(city.xbld[index], city.altm[index],
                        state.weather.supportB, state.weather.supportC, candidateRandom.Crt());
                if (contribution.status == PlantPowerStatus::Ready)
                    capacity += static_cast<std::uint32_t>(contribution.units);
                else if (city.xbld[index] >= 0x70)
                    ++demand;
                flags[index] |= 8;
                neighbours(point,false);
            }
            result.unboostedCapacity += capacity;
            auto budget = capacity;
            if (state.settings.policies & 0x10000) budget += budget / 12;
            creditedLoad += std::min(budget,demand);
            queue.Reset(root);
            while (!queue.Empty()) {
                const auto point = queue.Pop();
                const auto index = *TileIndex(point.x,point.y);
                if (!(flags[index] & 8)) continue;
                if (budget != 0) {
                    if (city.xbld[index] >= 0x70) --budget;
                    flags[index] |= 0x40;
                }
                flags[index] &= 0xf7;
                neighbours(point,true);
            }
        }
    }
    result.loadMetricPercent = result.unboostedCapacity == 0 ? 100 :
        std::min(100u,(creditedLoad * 100u) / result.unboostedCapacity);
    city.xbit = flags;
    random = candidateRandom;
    error.clear();
    return result;
}
} // namespace sc2k::sim
