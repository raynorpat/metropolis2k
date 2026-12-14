#pragma once
#include "tools/SimulationReport.h"
#include <filesystem>
#include <memory>
namespace sc2k::tools {
// Acquire before loading/hashing city, sprites and script, and retain through
// publication. Read each buffer through this lease for both decoding and hashing;
// do not reopen the original paths after acquiring them. The caller supplies the complete set of actually used inputs.
// Windows denies write/delete sharing. POSIX retains a locked snapshot and
// rechecks the file identity and bytes before publication (advisory locking).
class ProtectedReportInputs {
public:
    static std::unique_ptr<ProtectedReportInputs> Open(const std::vector<std::filesystem::path>& paths,std::string& error);
    ~ProtectedReportInputs();
    std::optional<CanonicalBytes> Read(std::size_t index,std::string& error)const;
    ProtectedReportInputs(const ProtectedReportInputs&)=delete;
    ProtectedReportInputs& operator=(const ProtectedReportInputs&)=delete;
private:
    ProtectedReportInputs();
    struct Impl;
    std::unique_ptr<Impl> impl_;
    friend bool WriteSimulationReportFile(const std::filesystem::path&,const ProtectedReportInputs&,const SimulationReport&,std::string&);
};
bool WriteSimulationReportFile(const std::filesystem::path& output,const ProtectedReportInputs& inputs,const SimulationReport& report,std::string& error);
std::optional<SimulationReport> ReadSimulationReportFile(const std::filesystem::path& input,std::string& error);
ReportComparison CompareSimulationReportFiles(const std::filesystem::path& left,const std::filesystem::path& right,std::string& error);
} // namespace sc2k::tools
