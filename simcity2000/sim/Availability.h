#pragma once
#include "sim/Notices.h"
#include <cstdint>
#include <optional>
#include <string>
namespace sc2k::sim {
class SimulationState;
class Random;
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
