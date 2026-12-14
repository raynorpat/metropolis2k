#include "tools/SimulationRunnerFiles.h"
#include "tools/SimulationRunner.h"
#include "tools/HeadlessSpriteAssets.h"
#include "tools/GameplayEncoding.h"
#include "tools/ReportHash.h"
#include "data/CityFile.h"
#include <exception>
namespace sc2k::tools {
std::unique_ptr<PreparedSimulationRun> RunSimulationFromFiles(const RunnerOptions& options,
    const std::string& buildIdentity,std::string& error)
{
    try {
        if(options.mode!=RunnerMode::Run||options.ticks<0||options.traceLimit>1000000||
           options.city.empty()||options.assets.empty()||options.report.empty()||buildIdentity.empty()){
            error="File simulation requires valid run options, source/output paths and build identity";return nullptr;
        }
        if(!CompiledTableManifestSha256()){error="File simulation requires the compiled original table manifest";return nullptr;}
        std::vector<std::filesystem::path> paths{options.city,options.assets/"SPECIAL.DAT",options.assets/"LARGE.DAT",options.assets/"SMALLMED.DAT"};
        if(options.decisionScript)paths.push_back(*options.decisionScript);
        auto inputs=ProtectedReportInputs::Open(paths,error);if(!inputs)return nullptr;
        auto cityBytes=inputs->Read(0,error);if(!cityBytes)return nullptr;
        auto cityHash=Sha256(*cityBytes,error);if(!cityHash)return nullptr;
        auto city=std::make_unique<data::CityFileResult>(data::CityFile::LoadBytes(*cityBytes));
        if(!*city){error="City input: "+city->error.Format();return nullptr;}
        auto sprites=LoadHeadlessSpriteAssets(*inputs,{1,2,3},error);if(!sprites)return nullptr;
        SimulationRunRequest request;request.ticks=static_cast<std::uint32_t>(options.ticks);request.traceLimit=options.traceLimit;request.buildIdentity=buildIdentity;
        request.artifacts=std::move(sprites->artifactHashes);request.artifacts.emplace("city",std::move(*cityHash));
        request.metadata={{"city",options.city.u8string()},{"assets",options.assets.u8string()},{"report",options.report.u8string()},
            {"limitations","scheduled frame movement and live desktop publication are not integrated"}};
        if(options.decisionScript){
            auto bytes=inputs->Read(4,error);if(!bytes)return nullptr;
            auto hash=Sha256(*bytes,error);if(!hash)return nullptr;
            auto script=ParseDecisionScript(*bytes,error);if(!script){error="Decision input: "+error;return nullptr;}
            request.decisions=std::move(*script);request.artifacts.emplace("decision-script",std::move(*hash));
            request.metadata.emplace("decision-script",options.decisionScript->u8string());
        }
        HeadlessNumericProfile profile(options.seeds,std::move(sprites->metrics),options.growthRootCost);
        auto report=RunSimulation(city->city,profile,request,error);if(!report)return nullptr;
        auto prepared=std::make_unique<PreparedSimulationRun>();prepared->inputs=std::move(inputs);prepared->report=std::move(report);
        error.clear();return prepared;
    }catch(const std::exception& failure){error=failure.what();return nullptr;}
}
}
