#pragma once

#include "sim/OriginalTables.h"

#include <array>
#include <cstdint>
#include <optional>
#include <string>

namespace sc2k::sim {
struct CityModel;

struct CitySettings
{
    // Preserve native option words, including noncanonical nonzero values.
    // These are stored bits; domain consumers define their interpretation.
    std::uint32_t policies = 0;
    std::uint32_t automaticBudget = 0;
    std::uint32_t autoGoto = 0;
    std::uint32_t sound = 0;
    std::uint32_t music = 0;
    std::uint32_t eventSuppression = 0;
    std::uint32_t newspaperSubscription = 0;
    std::uint32_t newspaperExtra = 0;
    std::uint16_t newspaperSelection = 0;
};

struct AccountingRecord
{
    // Native integer inputs/products; physical units depend on the account.
    // Effective funding and settlement conversions are separate contracts.
    std::int32_t amount = 0;
    std::int32_t rate = 0;
    std::int32_t accrual = 0;
    std::array<std::int32_t, 12> amountHistory{};
    std::array<std::int32_t, 12> rateHistory{};
};

struct CensusPeriod
{
    std::array<std::uint32_t,3> sectorUnits{}; // Native004B3530 heap, pairs1/2,3/4,5/6.
    std::uint32_t decrease = 0, increase = 0; // Native004B3DA8/004B30CC, unsigned deltas.
};
struct CensusState
{
    std::uint32_t population = 0; // people; saved independently of scan totals
    std::uint32_t populationAccumulator = 0; // native wrapping sum of census populations
    // Native scan units: census converts the sum of slots1..6 to people by *10.
    // Slot7 and the individual sector meanings require the scan-pass contract.
    std::array<std::uint32_t, 8> scanTotals{};
    std::optional<CensusPeriod> period; // Derived only by the census total finalizer.
    // First three entries of MISC454..461, native signed demand scale.
    // The census pass clamps its new results to -2000..2000; loading only narrows.
    std::array<std::int16_t, 3> demand{};
    // Remaining five saved entries beside demand; consumer scales unresolved.
    std::array<std::uint16_t, 5> demandAdjacent{}; // MISC457..461
    std::array<std::uint16_t, 16> sectorCounts{}; // MISC1002..1017, native low16 bits
};

struct SavedCityControls
{
    // Retained native low16 bits. Domain/session validation is separate.
    std::uint16_t mode = 0, rotation = 0, difficulty = 0, milestoneIndex = 0;
    std::uint16_t rememberedSpeed = 0; // MISC1019, native004B6D76; separate from live pacing.
};
struct SavedViewport
{
    std::uint16_t x = 0;
    std::int16_t y = 0; // Native signed packed-byte shift, or sentinel128.
    std::uint16_t zoom = 0; // Saved low16 bits, not a validated zoom setting.
    std::int16_t centreX = 0, centreY = 0;
};
struct SavedEvents
{
    std::uint16_t pending = 0, last = 0;
    std::uint32_t active = 0;
    std::uint16_t native004B341C = 0; // MISC1040, meaning unresolved.
};
struct SavedFeedback
{
    std::uint32_t native004B20C4 = 0; // MISC1032
    std::uint16_t native004B39DC = 0; // MISC1033
    std::uint16_t sectorMask = 0; // MISC1034, native004B50E0
    std::int16_t industryPeakModifier = 0; // MISC1036, native004B2DE8
    std::int16_t pollutionIndustryModifier = 0; // MISC1037, native004B2028
    std::uint16_t native004B3030 = 0; // MISC1038
    // Native producer emits0/1; loading retains all low16 bits.
    std::uint16_t waterCapacityPredicate = 0; // MISC1043, native004B3FDC
};
struct SavedSupport
{
    // Exact stored bits; physical meanings and consumer ranges remain unresolved.
    std::uint32_t native004B30D0 = 0; // MISC9
    std::uint32_t native004B3928 = 0; // MISC14
    std::uint32_t native004B3C18 = 0; // MISC15
    std::uint32_t native004B20C0 = 0; // MISC913
    std::uint32_t native004B3FF8 = 0; // MISC914
    std::uint32_t native004B31F8 = 0; // MISC1001; graph pass replaces with abandoned scan share.
    std::uint16_t native004B301C = 0; // MISC1018
};

// Derived native004292BA outputs. Absent until the combined pass publishes them.
// Saved water capacity predicate remains owned by feedback; bond sum by state.
struct UtilityState
{
    std::uint32_t powerCapacity = 0, powerMetric = 0; // 004B1FB0/004B3650
    std::uint32_t waterSupply = 0, waterMetric = 0; // 004B1FAC/004B50B8
    std::uint16_t markedTransportTiles = 0; // 004B50D8: XTXT FA + eligible XBLD
    std::uint16_t activeTiles = 0; // 004B1FB4, terrain support eligibility
    std::uint32_t native004B11A0 = 0, native004B11A4 = 0, native004B1200 = 0;
    std::uint16_t native004D0540 = 0, native004B1FA8 = 0;
};

struct DemographicCohort
{
    std::uint32_t population = 0;
    // Native weighted support totals, not per-person averages. Physical units
    // and cohort labels remain under recovery; keep the two totals distinct.
    std::uint32_t supportTotalA = 0;
    std::uint32_t supportTotalB = 0;
};

struct DemographicState
{
    std::array<DemographicCohort, 20> cohorts{}; // MISC31..90, interleaved
    // Separate saved summaries.00459429 later recalculates from cohorts4..10;
    // loading must not replace them, even if saved records are inconsistent.
    std::uint32_t selectedPopulationPercent = 0; // native100*count/(population+1)
    std::uint32_t selectedSupportAverageB = 0; // MISC18, native004B4010, cohort supportTotalB/count.
    std::uint32_t selectedSupportAverageA = 0; // MISC19, native004B50B4, cohort supportTotalA/count.
};

struct IndustryRecord
{
    std::int16_t smoothedDemand = 0; // native category score, before tax/policy adjustments
    std::int16_t taxRatePercent = 0; // percentage points; UI edits 0..20, load only narrows
    std::uint32_t quantity = 0; // native sector scan units, not currency or a percentage
};

struct NeighbourRecord
{
    std::uint16_t kind = 0; // Native low16 code;0 follows the Ocean label path.
    std::uint32_t quantityA = 0;
    std::uint32_t quantityB = 0;
    std::uint32_t quantityC = 0; // Consumer units remain under recovery.
};

struct RegionalDemandState
{
    std::uint32_t quantityA = 0; // MISC20, native004B3528
    std::uint32_t quantityB = 0; // MISC21, native004B3C14
    // Stored low16 control bits. Consumer signedness/ranges are separate contracts.
    std::uint16_t controlA = 0; // MISC22, native004B3538
    std::uint16_t controlB = 0; // MISC23, native004B2DBC
    std::uint32_t previousSectorTotal = 0; // MISC29, native004B2D94; later sector0 total
    std::array<NeighbourRecord, 4> neighbours{}; // MISC438..453, interleaved
};

struct NoticeRecord
{
    // Native8-byte record: two low16 fields followed by four low8 fields.
    // Stored bits only; consumer signedness and physical meanings are unresolved.
    std::array<std::uint16_t, 2> words{};
    std::array<std::uint8_t, 4> bytes{};
};

struct MessageHistory
{
    std::array<std::array<std::uint8_t, 5>, 6> articles{}; // MISC916..945
    std::array<NoticeRecord, 9> notices{}; // MISC946..999
};

struct AvailabilityState
{
    // Signed calendar years;0 means already available. Loaded values are not clamped.
    std::array<std::int16_t, 17> years{};
    std::uint8_t specialAreaState = 0;
    // Slot5 is loaded from MISC30 and preserved by the initializer prefix;
    // full refresh/feature setters may change it. Other masks, additionalMask
    // and unlockedGroupCount are unavailable until successful table-backed initialization.
    AvailabilityMasks masks{};
    std::uint16_t additionalMask = 0; // native004D1D18; category labels deferred to M1-08
    std::int16_t unlockedGroupCount = 0; // number of zero years in slots12..15
    bool initialized = false;
};

struct StatisticsTotals
{
    // Saved32-bit accumulators of native map scores, not averages or currency.
    // Retain all loaded bits; later pass contracts define each consumer's arithmetic.
    std::uint32_t landValue = 0;
    std::uint32_t crime = 0;
    std::uint32_t traffic = 0;
    std::uint32_t pollution = 0;
};

struct WeatherState
{
    // Native MISC24..27 bytes. Physical units for support values remain under
    // recovery; names deliberately do not invent temperature/rain/wind units.
    std::uint8_t supportA = 0; // 004B39E0: event eligibility
    std::uint8_t supportB = 0; // 004B3A0C: power tile0xC8 and maintenance predicate
    std::uint8_t supportC = 0; // 004B3FD4: power tile0xCC and water capacity
    std::uint8_t condition = 0; // 004B400C: weather transition/status index
};

// Typed owner for saved MISC assignments and recovered ancillary data. Load
// retains native input bits; consumer units/ranges and complete post-load utilities,
// derived census, scratch and UI initialization remain separate contracts.
class SimulationState
{
public:
    bool Load(const CityModel& city, std::string& error);
    // Native0042969C, called after initial utilities, never implicitly by Load.
    void RecountBuildingTiles(const CityModel& city);
    bool InitializeGraphMaxima(const std::optional<GraphSeriesValues>& minima, std::string& error);

    bool InitializeAvailability(const std::optional<AvailabilityMasks>& base, std::string& error);

    CitySettings settings;
    SavedCityControls controls;
    SavedViewport viewport;
    SavedEvents events;
    SavedFeedback feedback;
    SavedSupport support;
    CensusState census;
    DemographicState demographics;
    MessageHistory messages;
    RegionalDemandState regionalDemand;
    // Independent connection-edit counter. Native00409F06 clears this before
    // loading; MISC, utility initialization and tile recount never derive it.
    // Rail and highway purchases increment it. Roads use markedTransportTiles.
    std::uint16_t native004B2FF0 = 0;
    WeatherState weather;
    std::optional<UtilityState> utilities;
    std::int16_t waterLevel = 0; // MISC912, native water-surface elevation levels; loading only narrows.
    StatisticsTotals statistics;
    AvailabilityState availability;
    // XGRP, signed native samples; absent chunk has explicit allocator zeros.
    // Retain all52 samples even when a later update shifts a shorter window.
    std::array<std::array<std::int32_t, 52>, 16> graphHistory{};
    // Native normalized XLAB records, including bytes after the terminator.
    std::array<std::array<std::uint8_t, 25>, 256> labels{};
    std::optional<GraphSeriesValues> graphMaxima; // unavailable until table-backed initialization
    // MISC124..379 until explicit recount; one count per eligible tile, not anchor.
    std::array<std::int16_t, 256> buildingTileCounts{};
    // Native order: steel/mining, textiles, petrochemical, food, construction,
    // automotive, aerospace, finance, media, electronics, tourism.
    std::array<IndustryRecord, 11> industries{};
    std::int32_t treasury = 0; // city currency, including negative balances
    std::uint32_t settlementLatch = 0; // MISC911, native phase0 tests nonzero; no Boolean normalization.
    std::uint32_t bondCount = 0;
    std::array<std::int16_t, 50> bondInterestRates{};
    std::int32_t bondInterestRateSum = 0; // sum of active rates, not debt currency
    std::array<AccountingRecord, 16> accounts{};
    std::int16_t policeStrengthModifier = 0; // MISC1039, native factor is modifier+5
};

} // namespace sc2k::sim
