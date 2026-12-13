#include "tools/RunnerBuildIdentity.h"
#include "tools/SimulationRunnerFiles.h"
#include <cstdio>
#include <exception>

namespace {
int OutcomeExit(sc2k::tools::ReportOutcome outcome) {
    using sc2k::tools::ReportOutcome;
    switch(outcome) {
    case ReportOutcome::RequestedComplete: return 0;
    case ReportOutcome::MissingInput: case ReportOutcome::NeedsDecision: return 3;
    case ReportOutcome::Terminal: return 4;
    case ReportOutcome::Failed: return 5;
    case ReportOutcome::ClockLimit: return 9;
    }
    return 5;
}
}
#ifdef WIN32
int wmain(int argc,wchar_t** argv) {
#else
int main(int argc,char** argv) {
#endif
    using namespace sc2k::tools;
    try {
        const auto parsed=ParseRunnerOptions(std::vector<RunnerArgument>(argv+1,argv+argc));
        if(!parsed.options){std::fprintf(stderr,"%s\n",parsed.error.c_str());return 1;}
        const auto& options=*parsed.options;
        if(options.mode==RunnerMode::Help){
            std::puts("simcity2000_simulate --city FILE --ticks N --seed-game U32 --seed-crt U32\n"
                "  --seed-feedback U16 --report FILE [--assets DIR] [--decision-script FILE]\n"
                "  [--growth-root-cost U8] [--trace-limit N]\n"
                "simcity2000_simulate --compare LEFT RIGHT\n"
                "simcity2000_simulate --help\n"
                "Exit: 0 complete/equal; 1 usage; 2 report preparation; 3 missing input/decision;\n"
                "4 terminal; 5 simulation failure; 6 publication failure; 7 different;\n"
                "8 invalid comparison; 9 clock limit.");return 0;
        }
        std::string error;
        if(options.mode==RunnerMode::Compare){
            const auto result=CompareSimulationReportFiles(options.compareLeft,options.compareRight,error);
            if(result==ReportComparison::Equal){std::puts("Reports equal");return 0;}
            if(result==ReportComparison::Different){std::puts("Reports differ");return 7;}
            std::fprintf(stderr,"%s\n",error.c_str());return 8;
        }
        auto run=RunSimulationFromFiles(options,RunnerBuildIdentity(),error);
        if(!run){std::fprintf(stderr,"%s\n",error.c_str());return 2;}
        if(!WriteSimulationReportFile(options.report,*run->inputs,*run->report,error)){
            std::fprintf(stderr,"%s\n",error.c_str());return 6;
        }
        std::printf("Committed %u of %u requested ticks\n",run->report->completed,run->report->requested);
        if(!run->report->stopReason.empty())std::fprintf(stderr,"%s\n",run->report->stopReason.c_str());
        return OutcomeExit(run->report->outcome);
    }catch(const std::exception& e){std::fprintf(stderr,"Report preparation failed: %s\n",e.what());return 2;}
}
