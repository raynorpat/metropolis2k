#pragma once
#include "sim/Notices.h"
#include <string>
namespace sc2k::sim {
class SimulationState;
class Random;
struct AdvisoryInputs
{
    AdvisoryInputs(NoticeInsertionInputs insertion,std::optional<NoticeDecayRates> decayRates):
        insertion(insertion),decayRates(decayRates){}
    const NoticeInsertionInputs insertion;
    const std::optional<NoticeDecayRates> decayRates;
};
// Native00458EBA..0045911D: aging and ordered probabilistic notices. Uses saved
// graph heads and summaries before this phase's graph-history update. Unlocks,
// weather and earlier terrain changes remain outside this block. Message state
// and CRT commit together, with environment/resource inputs explicitly supplied.
bool UpdateAdvisories(SimulationState& state,Random& random,const AdvisoryInputs& inputs,std::string& error);
}
