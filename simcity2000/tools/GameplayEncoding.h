#pragma once
#include "tools/CanonicalEncoding.h"
#include "sim/SimulationSession.h"
namespace sc2k::tools {
// Committed-state projection, not a resumable pending-operation save format.
// Immutable sprite metrics and host inputs belong to configuration provenance.
struct GameplayStateView {
    const sim::CityModel& city;
    const sim::SimulationState& state;
    const sim::StatisticsScratch& scratch;
    const sim::NeighbourNameRecords& names;
    sim::CalendarSnapshot calendar;
    sim::RandomState random;
    std::optional<sim::Phase0Inputs> phase0;
    std::optional<sim::GrowthInputs> growth;
    std::optional<sim::Phase22Runtime> phase22;
    std::optional<sim::Phase23Runtime> phase23;
    std::optional<sim::EventSelectionRuntime> phase24;
};
struct DecodedGameplayState {
    sim::CityModel city;
    sim::SimulationState state;
    sim::StatisticsScratch scratch{sim::StatisticsScratch::Storage{}};
    sim::NeighbourNameRecords names{};
    sim::CalendarSnapshot calendar;
    sim::RandomState random;
    std::optional<sim::Phase0Inputs> phase0;
    std::optional<sim::GrowthInputs> growth;
    std::optional<sim::Phase22Runtime> phase22;
    std::optional<sim::Phase23Runtime> phase23;
    std::optional<sim::EventSelectionRuntime> phase24;
    GameplayStateView View() const;
};
std::unique_ptr<DecodedGameplayState> DecodeGameplayState(const CanonicalBytes& bytes,std::string& error);
CanonicalBytes EncodeGameplayState(const GameplayStateView& view);
std::optional<CanonicalBytes> EncodeSessionGameplay(const sim::SimulationSession& session, std::string& error);
// SHA-256 of the exact configure-time manifest compiled with OriginalTables.
// No runtime path or original asset is consulted. Absent in asset-free builds.
std::optional<std::string> CompiledTableManifestSha256();
} // namespace sc2k::tools
