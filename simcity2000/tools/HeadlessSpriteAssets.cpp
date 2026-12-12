#include "tools/HeadlessSpriteAssets.h"
#include "tools/ReportFiles.h"
#include "tools/ReportHash.h"
#include "data/SpriteBank.h"
#include "sim/SpriteMetrics.h"
#include <exception>
namespace sc2k::tools {
std::optional<HeadlessSpriteAssets> LoadHeadlessSpriteAssets(const ProtectedReportInputs& inputs,
    const std::array<std::size_t,3>& bankIndices,std::string& error)
{
    try {
        static constexpr const char* roles[]={"sprites-special","sprites-large","sprites-smallmed"};
        std::array<data::SpriteBankResult,3> banks;
        HeadlessSpriteAssets result;
        for(std::size_t i=0;i<banks.size();++i){
            auto bytes=inputs.Read(bankIndices[i],error);
            if(!bytes){error=std::string(roles[i])+": "+error;return std::nullopt;}
            auto hash=Sha256(*bytes,error);
            if(!hash){error=std::string(roles[i])+": "+error;return std::nullopt;}
            banks[i]=data::SpriteBank::LoadBytes(*bytes);
            if(!banks[i]){error=std::string(roles[i])+": "+banks[i].error.Format();return std::nullopt;}
            result.artifactHashes.emplace(roles[i],std::move(*hash));
        }
        if(!sim::BuildSpriteMetrics(banks[0],banks[1],banks[2],result.metrics,error))return std::nullopt;
        error.clear();return result;
    }catch(const std::exception& failure){error=failure.what();return std::nullopt;}
}
} // namespace sc2k::tools
