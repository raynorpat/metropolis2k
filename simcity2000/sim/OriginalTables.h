#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include "sim/EntitySprite.h"
#include "sim/MapLabel.h"
#include "sim/DirtyRegion.h"
#include "sim/TerrainReconstruction.h"

namespace sc2k::sim {
struct WeatherTables
{
    std::array<std::uint8_t,384> transitions; // Native004C38F0:48 rows, eight draw buckets
    std::array<std::uint8_t,12> supportA, supportB, supportC; // 004C3A70/80/90
};
struct CityAdviceTables
{
    std::array<std::uint32_t,15> resources; // 004D1748, advice codes0..14.
    std::array<std::uint32_t,3> severeWeatherResources; // 004D1788, conditions9..11.
};
struct IndustryTables
{
    std::array<std::uint32_t,55> targets; // Native004D12E8: five calendar rows of eleven scores
    std::array<double,4> coefficients; // Native004C2908..004C2920
};
struct RegionalTables
{
    std::array<std::int16_t,4> controlFactors; // Native004D13E8, indices0..3
    std::array<double,4> coefficients; // Native004C28E8..004C2900
};
using NoticePriorities = std::array<std::int16_t,80>; // DATA_USA resource1004
using EventDivisors = std::array<std::int16_t,4>; // 004D1798, signed difficulty0..3; new cities use1..3.
using PlantRenewalCosts = std::array<std::int32_t,7>; // C9..CF, indexed through004CFE46 into004C3C08.
using SettlementFactors = std::array<std::int16_t,16>; //004D1D40; accrual/(factor*12), zero skips cash.
using MilestoneThresholds = std::array<std::uint32_t,11>; // 004CE8D4, ten thresholds and zero sentinel.
using NoticeDecayRates = std::array<std::uint16_t,80>; // DATA_USA resource1005
struct DemandTables
{
    // Verified lookup intervals, not permission to clamp malformed saved input.
    std::array<std::int16_t,23> taxResponse; // Native004D11B8, indices0..22
    std::array<double,4> industryFactors; // Native004D13C8, indices0..3
    std::array<double,5> coefficients; // Native004C28C0..004C28E0, binary64
};
struct GrowthTransportTables
{
    std::array<std::int16_t,4> dx,dy; //004D03F0/F8, direction order.
    std::array<std::uint16_t,14> zoneMasks; //004D0400, indexed by raw zone.
    std::array<std::uint8_t,4> continuationMasks; //004D041C.
};
struct GrowthBuildingTables
{
    // Index = sector*4+class. Bases[20] aliases variants[0] in the source block.
    std::array<std::int16_t,21> bases,variants; //004CF3E6 and004CF40E.
};
struct SpecialZoneTables
{
    std::array<std::int16_t,4> pierDx,pierDy; //004CF448/450.
    std::array<std::uint8_t,58> metadataKinds; //004CFBF0; building IDsC6..FF only.
};
struct EntityTransportTables
{
    std::array<std::int16_t,4> ferryDx,ferryDy,trainDx,trainDy,trainStepDx,trainStepDy; //004D0108..137.
    std::array<std::uint8_t,4> routeOrderA,routeOrderB; //004D01A0/A4.
    std::array<std::int16_t,4> routeDx,routeDy; //004D01A8/B0.
};
struct StatisticsTables
{
    std::array<std::uint8_t,144> buildingPollution; // IDs70..FF
    std::array<std::uint8_t,86> buildingDensity; // IDs70..C5, interior tiles only
    // Native land-value lookup accepts70..FF, wider than ZoneBuildingTables.
    std::array<std::uint8_t,144> landValueStates;
};
struct ZoneBuildingTables
{
    std::array<std::int16_t, 86> growthClasses;
    std::array<std::uint8_t, 86> states;
    std::array<std::int16_t, 5> scanWeights;
};
using CornerMarkers = std::array<std::uint16_t, 16>; // Four rotations, four corners each
using BuildingSizes = std::array<std::int16_t, 144>; // IDs0x70..0xFF
using AvailabilityMasks = std::array<std::uint32_t, 18>;
using GraphSeriesValues = std::array<std::int32_t, 16>;

// Data from a successfully verified build input. Missing supplied assets are
// explicit; a stale generated file must never enable this provider.
std::optional<GraphSeriesValues> OriginalGraphMinima();
std::optional<AvailabilityMasks> OriginalAvailabilityMasks();
std::optional<BuildingSizes> OriginalBuildingSizes();
std::optional<CornerMarkers> OriginalCornerMarkers();
std::optional<ZoneBuildingTables> OriginalZoneBuildingTables();
std::optional<StatisticsTables> OriginalStatisticsTables();
std::optional<DemandTables> OriginalDemandTables();
std::optional<RegionalTables> OriginalRegionalTables();
std::optional<IndustryTables> OriginalIndustryTables();
std::optional<WeatherTables> OriginalWeatherTables();
std::optional<CityAdviceTables> OriginalCityAdviceTables();
std::optional<EventDivisors> OriginalEventDivisors();
std::optional<PlantRenewalCosts> OriginalPlantRenewalCosts();
std::optional<SettlementFactors> OriginalSettlementFactors();
std::optional<GrowthTransportTables> OriginalGrowthTransportTables();
std::optional<GrowthBuildingTables> OriginalGrowthBuildingTables();
std::optional<SpecialZoneTables> OriginalSpecialZoneTables();
std::optional<EntityTransportTables> OriginalEntityTransportTables();
std::optional<NoticePriorities> OriginalNoticePriorities();
std::optional<NoticeDecayRates> OriginalNoticeDecayRates();
std::optional<MilestoneThresholds> OriginalMilestoneThresholds();
std::optional<EntitySpriteTables> OriginalEntitySpriteTables();
std::optional<EntityDirtyTables> OriginalEntityDirtyTables();
std::optional<TileDirtyTables> OriginalTileDirtyTables();
std::optional<TerrainReconstructionTables> OriginalTerrainReconstructionTables();
// English original LoadStringA results under code page1252, keyed by the
// requested UINT for signed-short neighbor kinds. Missing keys mean empty loads.
std::optional<NeighbourNameResources> OriginalNeighbourNameResources();
} // namespace sc2k::sim
