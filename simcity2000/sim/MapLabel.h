#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <string>
namespace sc2k::sim {
using MapLabelRecords=std::array<std::array<std::uint8_t,25>,256>;
using NeighbourNameRecords=std::array<std::array<std::uint8_t,32>,4>;
struct MapLabelEnvironment
{
    std::uint32_t enabled=0;
    std::uint16_t rotation=0; // Raw original word; selection masks to two bits.
    std::optional<NeighbourNameRecords> names;
};
struct MapLabelText
{
    std::uint8_t length=0;
    std::array<std::uint8_t,25> bytes{}; // Includes NUL; unused request padding is0.
};
struct MapLabelEffects { std::optional<MapLabelText> draw; };
// Label-text preparation in0044012B through0044033C, before text measurement.
// Uses normalized runtime labels (SimulationState::labels), not raw XLAB.
// Labels1..50 and250 emit text when enabled; other marker branches belong to
// separate numeric helpers. Neighbor250 mutates only its reached record bytes.
// Neighbor names are required only for a reached enabled250, which must be on
// the original two-tile border (interior250 reads uninitialized native scratch).
// No font/pixel geometry or random draws. Failure preserves labels and effects.
bool PrepareMapLabel(MapLabelRecords& labels,int x,int y,std::uint8_t marker,
    const MapLabelEnvironment& environment,MapLabelEffects& effects,std::string& error);
}
