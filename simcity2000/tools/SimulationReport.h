#pragma once
#include "tools/CanonicalEncoding.h"
#include "sim/SimulationSession.h"
#include <map>
namespace sc2k::tools {
enum class ReportOutcome : std::uint8_t { RequestedComplete, MissingInput, NeedsDecision, Failed, Terminal, ClockLimit };
enum class ReportComparison { Equal, Different, Invalid };
struct ReportAttempt {
    std::uint32_t step=0,phase=0;
    bool completed=false;
    bool hostBoundary=false; // Host failure at the committed boundary, not a Session tick.
    std::string call,detail,pendingKind;
    std::optional<std::uint64_t> decisionId,operationId,callbackId;
    std::optional<std::int16_t> stopCode;
};
struct SimulationReport {
    std::string engineContract,buildIdentity,policy;
    std::map<std::string,std::string> artifacts; // Unique role -> lowercase SHA-256.
    std::map<std::string,std::string> configuration; // Complete named numerical host inputs.
    std::map<std::string,std::string> metadata; // Paths and pacing; excluded from equality.
    sim::CalendarSnapshot start;
    sim::RandomState initialRandom;
    std::uint32_t requested=0,completed=0;
    ReportOutcome outcome=ReportOutcome::RequestedComplete;
    std::string stopReason;
    std::optional<ReportAttempt> attempt;
    CanonicalBytes gameplay;
    std::uint32_t traceLimit=1024;
    std::uint64_t traceTotal=0;
    std::vector<std::string> trace;
};
// Produces this schema's canonical JSON. Parsing deliberately accepts that exact
// representation only, and verifies every readable field against the record.
std::optional<std::string> SerializeSimulationReport(const SimulationReport& report,std::string& error);
std::optional<SimulationReport> ParseSimulationReport(const std::string& json,std::string& error);
ReportComparison CompareSimulationReports(const std::string& left,const std::string& right,std::string& error);
} // namespace sc2k::tools
