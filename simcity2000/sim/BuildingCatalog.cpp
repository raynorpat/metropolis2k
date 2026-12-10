#include "sim/BuildingCatalog.h"

namespace sc2k::sim {

BuildingCatalog::BuildingCatalog() : sizes_(OriginalBuildingSizes()) {}

std::optional<int> BuildingCatalog::FootprintSize(int tileId) const
{
    if (tileId < 0 || tileId > 0xff) return std::nullopt;
    if ((tileId >= 0x49 && tileId <= 0x50) || (tileId >= 0x61 && tileId <= 0x6b))
        return 2;
    if (tileId < 0x70) return 1;
    if (!sizes_) return std::nullopt;
    return (*sizes_)[static_cast<std::size_t>(tileId - 0x70)];
}

} // namespace sc2k::sim
