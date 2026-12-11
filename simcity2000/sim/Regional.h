#pragma once
#include "sim/Notices.h"
#include <string>
namespace sc2k::sim {
class SimulationState;
class Random;
using RegionalNoticeInputs=NoticeInsertionInputs;
// Native00459429..004597C0: regional/neighbour updates and reached notices only.
// Requires explicit notice-resource/environment inputs; callers can supply
// OriginalNoticePriorities(). No industry/cohort update or full phase21 implied.
// State and all random streams publish together on success. Missing priorities
// fail only if an unsuppressed notice needs them; zero control A fails only at
// a reached native IDIV. Unverified factor indices/non-nearest rounding fail.
bool UpdateRegionalState(SimulationState& state,Random& random,const RegionalNoticeInputs& inputs,std::string& error);
}
