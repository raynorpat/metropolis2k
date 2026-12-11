#include "sim/OriginalTables.h"

#ifdef SC2K_HAS_ORIGINAL_TABLES
#include "SimulationTables.generated.h"
#endif

namespace sc2k::sim {
std::optional<MilestoneThresholds> OriginalMilestoneThresholds()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    return generated::kMilestoneThresholds;
#else
    return std::nullopt;
#endif
}
std::optional<NoticeDecayRates> OriginalNoticeDecayRates()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    return generated::kNoticeDecayRates;
#else
    return std::nullopt;
#endif
}
std::optional<WeatherTables> OriginalWeatherTables()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    return WeatherTables{generated::kWeatherTransitions,generated::kWeatherSupportA,generated::kWeatherSupportB,generated::kWeatherSupportC};
#else
    return std::nullopt;
#endif
}
std::optional<IndustryTables> OriginalIndustryTables()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    return IndustryTables{generated::kIndustryTargets,generated::kIndustryCoefficients};
#else
    return std::nullopt;
#endif
}
std::optional<RegionalTables> OriginalRegionalTables()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    return RegionalTables{generated::kRegionalFactors,generated::kRegionalCoefficients};
#else
    return std::nullopt;
#endif
}
std::optional<NoticePriorities> OriginalNoticePriorities()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    return generated::kNoticePriorities;
#else
    return std::nullopt;
#endif
}
std::optional<DemandTables> OriginalDemandTables()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    return DemandTables{generated::kDemandTaxResponse,generated::kDemandIndustryFactors,generated::kDemandCoefficients};
#else
    return std::nullopt;
#endif
}
std::optional<StatisticsTables> OriginalStatisticsTables()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    return StatisticsTables{generated::kBuildingPollution,generated::kBuildingDensity,generated::kLandValueStates};
#else
    return std::nullopt;
#endif
}
std::optional<GraphSeriesValues> OriginalGraphMinima()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    return generated::kGraphMinima;
#else
    return std::nullopt;
#endif
}
std::optional<AvailabilityMasks> OriginalAvailabilityMasks()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    return generated::kAvailabilityMasks;
#else
    return std::nullopt;
#endif
}
std::optional<BuildingSizes> OriginalBuildingSizes()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    return generated::kBuildingSizes;
#else
    return std::nullopt;
#endif
}
std::optional<CornerMarkers> OriginalCornerMarkers()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    return generated::kCornerMarkers;
#else
    return std::nullopt;
#endif
}
std::optional<ZoneBuildingTables> OriginalZoneBuildingTables()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    return ZoneBuildingTables{generated::kZoneBuildingClasses, generated::kZoneBuildingStates, generated::kCensusScanWeights};
#else
    return std::nullopt;
#endif
}
} // namespace sc2k::sim
