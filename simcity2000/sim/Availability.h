#pragma once
#include "sim/Notices.h"
#include <cstdint>
#include <optional>
#include <string>
#include <array>
namespace sc2k::sim {
class SimulationState;
class Random;
enum class AvailabilitySetterEffectKind : std::uint8_t { Selection21,Mark5,Menu };
struct AvailabilitySetterEvent
{
    AvailabilitySetterEffectKind kind=AvailabilitySetterEffectKind::Selection21;
    std::uint32_t mask5=0; // Mask visible at the original outgoing request.
};
struct AvailabilitySetterEffects
{
    std::array<AvailabilitySetterEvent,4> events{};
    unsigned count=0;
};
// Complete numeric004353DD. Every signed16 feature/raw32 enabled value has
// defined x86 bit semantics: feature&31, and enabled!=0. Only raw feature4 is
// gated by signed milestone>=6/nonzero group count. Ordered effects retain the
// mask observed at each call, including the pre-write menu on disabling.
// Selection21 requests the original frontend tool-selection/reset operation;
// it is not an instruction to change simulation metadata or silently skip it.
AvailabilitySetterEffects SetAvailabilityFeature(SimulationState& state,
    std::int16_t feature,std::int32_t enabled);
struct AvailabilityRefreshEffects
{
    unsigned menuRefreshCount=0;
    bool markToolbarItem5=false;
};
struct UnlockEffects
{
    std::optional<unsigned> index;
    AvailabilityRefreshEffects presentation;
};
// Numeric0045A5E2 plus004353DD(4,1), including mask5's conditional bit4.
// Presentation consumer marks toolbar item5 first when requested, then performs
// menuRefreshCount refreshes. GUI control objects are not engine state owners.
// Failure leaves both engine state and effects unchanged.
bool RefreshAvailability(SimulationState& state,const std::optional<AvailabilityMasks>& base,
                         AvailabilityRefreshEffects& effects,std::string& error);
// Native0045911D..00459181. Consumes one CRT draw; clears at most the first due
// signed16 year. Base/elapsed values come from the single live clock. Commits
// state, CRT and presentation effects together, including no-unlock outcomes.
bool UpdateScheduledUnlocks(SimulationState& state,Random& random,std::int16_t baseYear,
    std::int16_t elapsedYears,const NoticeInsertionInputs& notices,UnlockEffects& effects,std::string& error);
}
