#pragma once
#include <string>
namespace sc2k::sim {
class SimulationState;
// Original0045896E..00458D84: census totals, account bases and saved RCI demand.
// Starts after the opening callback; excludes its RNG, random terrain/advisory
// tail, demographics and history. Consumes current scan counters and utilities.
// Native observed CW027F/FDIVflag0 arithmetic, IEEE binary64 round-to-nearest.
// Missing tables/utilities, unverified indices or another rounding mode fail
// transactionally; no native upper-index clamp or successful phase21 is implied.
bool FinalizeCensusAndDemand(SimulationState& state,std::string& error);
}
