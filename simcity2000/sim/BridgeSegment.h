#pragma once
#include <cstdint>
#include <optional>

namespace sc2k::sim {
struct CityModel;
// Native004546C0 signed AX, used by bridge-chain removal. Outside root =>0;
// unsupported root =>-1. Reached unsafe neighbor reads =>unavailable, rather
// than inventing values for the native unchecked column/row access.
// Read-only; no resources, random or simulation scheduling required.
std::optional<std::int16_t> QueryBridgeSegment(const CityModel& city,
    std::int16_t x,std::int16_t y);
}
