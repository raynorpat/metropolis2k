#pragma once
#include <string>
namespace sc2k::sim {
class SimulationState;
class Random;
// Native00459B91..0045A250. Uses the supplied census population, not a sum
// reconstructed from cohort records. Commits state/CRT together; rejects
// reached native integer-zero divisors and exhausted removal loops.
bool UpdateCohortPopulation(SimulationState& state,Random& random,std::string& error);
}
