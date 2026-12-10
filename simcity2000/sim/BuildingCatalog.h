#pragma once

#include "sim/OriginalTables.h"

#include <optional>

namespace sc2k::sim {

class BuildingCatalog
{
public:
    BuildingCatalog();

    // Native0044C340 size branch, restricted to byte IDs. A size does not imply
    // an occupied building, valid footprint, capacity or facility classification.
    // Table-backed IDs return unavailable when original data was not supplied.
    std::optional<int> FootprintSize(int tileId) const;

private:
    std::optional<BuildingSizes> sizes_;
};

} // namespace sc2k::sim
