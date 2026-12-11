#pragma once
#include "sim/Notices.h"
#include <array>
#include <vector>
namespace sc2k::sim {
struct CityModel;
class SimulationState;
class Random;
struct AnnualMicroRuntime
{
    std::uint16_t native004D1794; // Separate query-produced input, not derived here.
    std::string locale; // Mutable native locale string; FF lowercases its ASCII prefix.
};
struct AnnualMicroNotice{std::uint16_t id;std::uint8_t parameter;};
struct AnnualMicroEffects
{
    std::array<std::uint32_t,3> draws{}; // Game,CRT,feedback (including the six-bit helper).
    std::vector<AnnualMicroNotice> notices; // Original invocation order, including suppressed calls.
};
// Numeric00440A94 paths. Raw XMIC words are decoded/encoded in file byte order.
// Explicitly rejects reached removal, extra-newspaper callbacks, non-ASCII
// locale conversion and native arithmetic faults until those contracts exist.
// Such failures publish no XMIC/scalar/notice/random/runtime/effect changes.
// Does not settle cash or enable phase0 on its own.
bool UpdateAnnualMicro(CityModel& city,SimulationState& state,Random& random,
    AnnualMicroRuntime& runtime,const std::optional<PlantRenewalCosts>& costs,
    const NoticeInsertionInputs& notices,AnnualMicroEffects& effects,std::string& error);
}
