#include "sim/TerrainSupport.h"
#include "sim/CityModel.h"
#include "sim/MapLayers.h"

namespace sc2k::sim {
namespace {
std::int16_t Narrow(int value)
{
    const auto bits = static_cast<std::uint16_t>(value);
    return static_cast<std::int16_t>(bits < 32768 ? static_cast<int>(bits) : static_cast<int>(bits) - 65536);
}
}
std::uint16_t AccumulateTerrainSupport(CityModel& city, StatisticsScratch& scratch)
{
    std::uint16_t active = 0;
    for (int x = 0; x < 128; ++x) {
        for (int y = 0; y < 128; ++y) {
            const auto tile = *TileIndex(x, y);
            const auto building = city.xbld[tile];
            const auto flags = city.xbit[tile];
            int primary = *scratch.Read(ScratchView::Primary32, x / 4, y / 4);
            int secondary = *scratch.Read(ScratchView::Secondary32, x / 4, y / 4);
            if (building == 0) {
                if (flags & 4) { primary += 12; secondary += 12; }
                else primary += 4;
            }
            else if (building == 0xd5) primary += 40;
            else if (building >= 6 && building <= 13) primary += 20;
            else if (building < 6) primary -= 20;
            if (building >= 0x1d || (city.xzon[tile] & 15) != 0) {
                // The native flag destination is a tile-plane address at /2,
                // NOT a packed64x64 statistics-plane offset.
                city.xbit[*TileIndex(x / 2, y / 2)] |= 8;
                ++active;
            }
            if (flags & 0x10) { primary += 4; secondary += 4; }
            if (city.xter[tile] > 0 && city.xter[tile] < 16) primary += 12;
            scratch.Write(ScratchView::Primary32, x / 4, y / 4, Narrow(primary));
            scratch.Write(ScratchView::Secondary32, x / 4, y / 4, Narrow(secondary));
        }
    }
    return active;
}
} // namespace sc2k::sim
