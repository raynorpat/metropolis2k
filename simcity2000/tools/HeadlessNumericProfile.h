#pragma once
#include "sim/SimulationSession.h"
#include <map>
namespace sc2k::tools {
// A reproducible environment experiment, not recovered desktop startup state.
// All returned owners are immutable; configuration describes those same values.
class HeadlessNumericProfile {
public:
    HeadlessNumericProfile(sim::RandomState,std::vector<sim::MarkerSpriteMetrics>,std::optional<std::uint8_t> rootCost);
    const sim::SimulationInputs& Inputs()const{return inputs_;}
    const sim::SimulationEnvironment& Environment()const{return environment_;}
    const std::map<std::string,std::string>& Configuration()const{return configuration_;}
    static constexpr const char* Policy="canonical-headless-v1";
private:
    const sim::SimulationInputs inputs_;
    const sim::SimulationEnvironment environment_;
    const std::map<std::string,std::string> configuration_;
};
}
