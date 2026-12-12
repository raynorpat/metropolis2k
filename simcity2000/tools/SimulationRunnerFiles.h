#pragma once
#include "tools/ReportFiles.h"
#include "tools/RunnerOptions.h"
namespace sc2k::tools {
struct PreparedSimulationRun {
    std::unique_ptr<ProtectedReportInputs> inputs; // Retain through report publication.
    std::unique_ptr<SimulationReport> report;
};
// Read/hash/decode each source through its original protected handle. Runs the
// shared in-memory engine, but never writes output or saves a city. Caller uses
// WriteSimulationReportFile while this returned input lease is still alive.
std::unique_ptr<PreparedSimulationRun> RunSimulationFromFiles(const RunnerOptions&,
    const std::string& buildIdentity,std::string& error);
}
