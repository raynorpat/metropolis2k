#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <functional>
#include "sim/OriginalTables.h"
namespace sc2k::sim {
struct CityModel;
// Complete native0042B083, called before traffic search by00429D26. Tests
// XBIT40 at the center and gated orthogonal neighbours, without RNG/mutation.
// Retains asymmetric negative-neighbour gates (x/y>=2) and signed coordinates;
// this is not a generic adjacency predicate or a completed growth pass.
bool HasGrowthPowerAccess(const CityModel& city,std::int16_t x,std::int16_t y);
// Complete00448D3D with the24 code-initialized00448BAA offsets. No center
// check, traffic search, RNG or mutation. Offset addition narrows to signed16.
bool HasNearbyGrowthTransport(const CityModel& city,std::int16_t x,std::int16_t y);
// Complete0042C26A: compare low5 altitude and low4 zone with the full requested
// words, apply signed building ceiling and exact road/rail exclusions. No RNG.
bool IsGrowthExpansionCandidate(const CityModel& city,std::int16_t x,std::int16_t y,
    std::int16_t height,std::uint16_t zone,std::int16_t ceiling);
class SimulationState;
class Random;
struct GrowthTransportInput
{
    GrowthTransportInput(std::int16_t px,std::int16_t py,std::int16_t z,std::int16_t amount,
                         std::int16_t budget,std::uint8_t rootCost)
        :x(px),y(py),zone(z),load(amount),limit(budget),rootBacktrackCost(rootCost){}
    std::int16_t x,y,zone,load,limit;
    std::uint8_t rootBacktrackCost; // Native uninitialized[EBP-624]; caller must supply.
};
// Complete00448E20 gameplay outputs: connection, CRT, XTRF and utility usage.
// Native queue is ephemeral scratch. Mode arrays support depth512; pushing513
// rejects transactionally before native stack corruption. Zone index0..13,
// XTXT/XUND/XTRF, utilities and supplied tables are required. No implicit root byte.
// Failure preserves model, random and connected; false connected is a valid result.
bool FindGrowthTransport(CityModel& city,SimulationState& state,Random& random,
    const GrowthTransportInput& input,const std::optional<GrowthTransportTables>& tables,
    bool& connected,std::string& error);
struct GrowthRciContext
{
    GrowthRciContext(std::uint16_t mask,bool gate,std::optional<std::uint8_t> rootCost)
        :cachedCornerMask(mask),cachedF7Gate(gate),transportRootBacktrackCost(rootCost){}
    std::uint16_t cachedCornerMask;
    bool cachedF7Gate;
    std::optional<std::uint8_t> transportRootBacktrackCost; // Required only on actual powered transport entry.
    std::function<std::optional<std::uint8_t>()> transportRootCostSource; // Per-search binding; no dispatch or owner mutation.
};
struct GrowthRciResources
{
    std::optional<ZoneBuildingTables> zones;
    std::optional<GrowthTransportTables> transport;
    std::optional<GrowthBuildingTables> buildings;
    std::optional<CornerMarkers> corners;
};
// Selected00429D26 RCI tile through next-tile boundary: admission, actual
// transport, scan accounting and building transitions. Context captures pass-
// entry values; do not recompute its F7 gate between tiles. Non-RCI/admission
// no-ops need no unused resources. Unsafe coordinates/lookup domains and child
// failures reject atomically. No full pass or non-RCI maintenance is implied.
bool UpdateRciGrowthTile(CityModel& city,SimulationState& state,Random& random,
    std::int16_t x,std::int16_t y,const GrowthRciContext& context,
    const GrowthRciResources& resources,std::string& error);
// Complete zone0 road/rail/small-bridge paths of00429D26 through next tile.
// Owns the one Feedback(128) admission draw: a future full scan must not draw
// again before calling it. Nonzero zones and IDs<1D skip before random access.
// Other zone0 IDs (including highways) reject atomically; they need their actual
// remaining removal/special callbacks, not this restricted path's mutation.
// No assets, redraw, timing or full-scan scheduling is supplied by this helper.
bool UpdateGrowthRoadRailBridgeWear(CityModel& city,SimulationState& state,Random& random,
    std::int16_t x,std::int16_t y,std::string& error);
}
