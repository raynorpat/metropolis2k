#pragma once
#include "tools/DecisionScript.h"
#include "tools/HeadlessNumericProfile.h"
#include "tools/SimulationReport.h"
#include <memory>
namespace sc2k::tools {
struct SimulationRunRequest {
    std::uint32_t ticks=0,traceLimit=1024;
    std::optional<DecisionScript> decisions;
    std::string buildIdentity;
    std::map<std::string,std::string> artifacts,metadata;
};
// Reusable in-memory orchestration, with no path IO or alternate simulation.
// Caller supplies hashes of the exact source buffers decoded into these owners;
// the compiled table identity is verified here, never taken from a runtime path.
// Invalid requests/load failures return no report. Reached incomplete outcomes
// return a validated report of committed state plus a separate attempted record.
std::unique_ptr<SimulationReport> RunSimulation(const sim::CityModel&,const HeadlessNumericProfile&,
    const SimulationRunRequest&,std::string& error);
}
