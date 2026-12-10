#include "sim/OriginalTables.h"

#ifdef SC2K_HAS_ORIGINAL_TABLES
#include "SimulationTables.generated.h"
#endif

namespace sc2k::sim {
std::optional<GraphSeriesValues> OriginalGraphMinima()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    return generated::kGraphMinima;
#else
    return std::nullopt;
#endif
}
} // namespace sc2k::sim
