#pragma once
#include <cstdint>
#include <string>
namespace sc2k::sim {
class SimulationState;
class Random;
// Native004597C0..00459B91 only. Calendar values come from the live clock;
// this kernel owns no clock and does not complete phase21/cohort evolution.
// Missing tables/census, unverified negative rows and reached zero divisors
// fail without committing state or either consumed random stream.
bool UpdateIndustryState(SimulationState& state,Random& random,
                         std::int16_t baseYear,std::int16_t elapsedYears,std::string& error);
}
