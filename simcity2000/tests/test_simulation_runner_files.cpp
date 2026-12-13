#include "tools/SimulationRunnerFiles.h"
#include "tools/GameplayEncoding.h"
#include "tools/ReportHash.h"
#include <chrono>
#include <algorithm>
#include <sstream>
#include <cstdio>
#include <fstream>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL runner files:%d: %s (%s)\n",__LINE__,#c,error.c_str());return 1;}}while(0)
using namespace sc2k::tools;
namespace fs=std::filesystem;
struct Directory {
    fs::path path;
    bool Create(){const auto stamp=std::chrono::steady_clock::now().time_since_epoch().count();for(unsigned i=0;i<1024;++i){auto candidate=fs::path(RUNNER_FILES_TEST_DIR)/("runner-files-"+std::to_string(stamp)+"-"+std::to_string(i));std::error_code ec;if(fs::create_directory(candidate,ec)){path=candidate;return true;}if(ec)return false;}return false;}
    ~Directory(){if(path.empty())return;std::error_code ec;for(fs::directory_iterator it(path,ec),end;!ec&&it!=end;it.increment(ec)){std::error_code ignored;fs::remove(it->path(),ignored);}fs::remove(path,ec);}
};
bool Put(const fs::path& path,const CanonicalBytes& bytes){std::ofstream out(path,std::ios::binary|std::ios::trunc);out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());out.close();return bool(out);}
void Number(CanonicalBytes& bytes,unsigned value,unsigned width){for(unsigned i=0;i<width;++i)bytes.push_back(static_cast<std::uint8_t>(value>>((width-i-1)*8)));}
void Chunk(CanonicalBytes& out,const char* id,const CanonicalBytes& payload){out.insert(out.end(),id,id+4);Number(out,static_cast<unsigned>(payload.size()),4);out.insert(out.end(),payload.begin(),payload.end());}
CanonicalBytes Rle(const CanonicalBytes& bytes){CanonicalBytes out;for(std::size_t at=0;at<bytes.size();){const auto count=(std::min)(std::size_t{127},bytes.size()-at);out.push_back(static_cast<std::uint8_t>(count));out.insert(out.end(),bytes.begin()+at,bytes.begin()+at+count);at+=count;}return out;}
CanonicalBytes City(bool simulationLayers=true){
    CanonicalBytes misc(4800);const auto word=[&](unsigned index,unsigned value){for(int b=3;b>=0;--b){misc[index*4+b]=static_cast<std::uint8_t>(value);value>>=8;}};
    word(0,0x122);word(3,1950);word(5,1000000);word(7,1);word(1019,4);word(1020,1);word(25,6);word(26,15);
    CanonicalBytes chunks;Chunk(chunks,"MISC",Rle(misc));Chunk(chunks,"ALTM",CanonicalBytes(32768));
    for(const auto* id:{"XTER","XBLD","XZON","XBIT"})Chunk(chunks,id,Rle(CanonicalBytes(16384)));
    if(simulationLayers)for(const auto& layer:std::vector<std::pair<const char*,std::size_t>>{{"XTRF",4096},{"XPLT",4096},{"XVAL",4096},{"XCRM",4096},{"XPLC",1024},{"XFIR",1024},{"XPOP",1024},{"XROG",1024},{"XMIC",1200},{"XTHG",480},{"XTXT",16384},{"XUND",16384}})Chunk(chunks,layer.first,Rle(CanonicalBytes(layer.second)));
    CanonicalBytes out{'F','O','R','M'};Number(out,static_cast<unsigned>(chunks.size()+4),4);out.insert(out.end(),{'S','C','D','H'});out.insert(out.end(),chunks.begin(),chunks.end());return out;
}
CanonicalBytes Bank(unsigned width){
    CanonicalBytes out;Number(out,1,2);Number(out,7,2);Number(out,12,4);Number(out,1,2);Number(out,width,2);
    out.insert(out.end(),{0,1,static_cast<std::uint8_t>(width),4});for(unsigned i=0;i<width;++i)out.push_back(static_cast<std::uint8_t>(17+i));if(width%2)out.push_back(0);out.insert(out.end(),{0,2});return out;
}
int main(){try{
    std::string error;Directory dir;CHECK(dir.Create());RunnerOptions options;options.city=dir.path/fs::u8path(u8"\u57ce \u5e02.SC2");options.assets=dir.path;options.report=dir.path/L"output report.json";options.seeds={7,11,9};options.growthRootCost=0;options.ticks=0;
    auto wrongMode=options;wrongMode.mode=RunnerMode::Help;CHECK(!RunSimulationFromFiles(wrongMode,"test-build",error)&&!error.empty());
#ifdef SC2K_DEMO_DIR
    CHECK(CompiledTableManifestSha256());
#else
    CHECK(!CompiledTableManifestSha256());
    CHECK(!RunSimulationFromFiles(options,"test-build",error)&&error=="File simulation requires the compiled original table manifest");
    std::puts("SKIP file-backed runner trajectories: compiled original tables unavailable");return 0;
#endif
    const auto city=City(),special=Bank(1),large=Bank(2),small=Bank(3);
    CHECK(Put(options.city,city)&&Put(dir.path/"SPECIAL.DAT",special)&&Put(dir.path/"LARGE.DAT",large)&&Put(dir.path/"SMALLMED.DAT",small));
    const std::string script="sc2k-decisions-v1\r\n";const CanonicalBytes scriptBytes(script.begin(),script.end());options.decisionScript=dir.path/fs::u8path(u8"decisions \u00e9.txt");CHECK(Put(*options.decisionScript,scriptBytes));
    auto run=RunSimulationFromFiles(options,"file-fixture-v1",error);CHECK(run&&run->inputs&&run->report&&run->report->outcome==ReportOutcome::RequestedComplete&&run->report->completed==0);
    CHECK(run->report->artifacts.at("city")==*Sha256(city,error)&&run->report->artifacts.at("decision-script")==*Sha256(scriptBytes,error));
    CHECK(run->report->artifacts.at("sprites-special")==*Sha256(special,error)&&run->report->artifacts.at("sprites-large")==*Sha256(large,error)&&run->report->artifacts.at("sprites-smallmed")==*Sha256(small,error));
    CHECK(run->report->configuration.at("inputs.phase23.metrics.count")=="1500"&&run->report->configuration.at("decisions.present")=="1");
    CHECK(run->report->metadata.at("city")==options.city.u8string()&&run->report->metadata.at("decision-script")==options.decisionScript->u8string());
    std::istringstream metrics(run->report->configuration.at("inputs.phase23.metrics"));std::string slot;
    for(unsigned i=0;i<=7;++i)CHECK(bool(std::getline(metrics,slot,',')));
    CHECK(slot=="1:1:3"); // Actual SMALLMED slot7 wins; default/empty metrics cannot pass.
    CHECK(!fs::exists(options.report));CHECK(run->inputs->Read(0,error)==city&&run->inputs->Read(4,error)==scriptBytes);
    CHECK(!WriteSimulationReportFile(*options.decisionScript,*run->inputs,*run->report,error));CHECK(run->inputs->Read(4,error)==scriptBytes);
    CHECK(WriteSimulationReportFile(options.report,*run->inputs,*run->report,error));const auto published=ReadSimulationReportFile(options.report,error);CHECK(published&&published->gameplay==run->report->gameplay);
    const auto before=Sha256File(options.report,error);CHECK(before);run.reset();
    options.ticks=1;run=RunSimulationFromFiles(options,"file-fixture-v1",error);
    CHECK(run&&run->report->outcome==ReportOutcome::RequestedComplete&&run->report->requested==1&&run->report->completed==1);
    const auto stepped=DecodeGameplayState(run->report->gameplay,error);CHECK(stepped&&stepped->calendar.steps==1);
    run.reset();options.ticks=0;
    const auto validCity=options.city;options.city=dir.path/"missing-layers.SC2";CHECK(Put(options.city,City(false)));
    CHECK(!RunSimulationFromFiles(options,"file-fixture-v1",error)&&error.find("XTRF")!=std::string::npos);CHECK(Sha256File(options.report,error)==before);options.city=validCity;
    options.decisionScript=dir.path/"broken.txt";CHECK(Put(*options.decisionScript,{'b','a','d'}));CHECK(!RunSimulationFromFiles(options,"file-fixture-v1",error)&&!error.empty());CHECK(Sha256File(options.report,error)==before);
    options.decisionScript.reset();CHECK(fs::remove(dir.path/"LARGE.DAT"));CHECK(!RunSimulationFromFiles(options,"file-fixture-v1",error)&&!error.empty());CHECK(Sha256File(options.report,error)==before);
#ifdef SC2K_DEMO_DIR
    options.city=fs::path(SC2K_DEMO_DIR)/"DEMOCITY.SC2";options.assets=SC2K_DEMO_DIR;
    run=RunSimulationFromFiles(options,"native-input-fixture-v1",error);CHECK(run&&run->report->completed==0);
    CHECK(run->report->artifacts.at("sprites-special")=="c1d4e4d8a2d18ab96a46c9d1ee24c0ca02e1ec7a2f03588e6db61ba3bd101a25");
    CHECK(run->report->artifacts.at("sprites-large")=="82855409f35f0ead2118b6de5961a5576086601eededb391a2d504b8b050404a");
    CHECK(run->report->artifacts.at("sprites-smallmed")=="d9a24ba5168b2eb10100acc63848122bf6cb508d1611c04d67b86067b54bf686");
#endif
    return 0;
}catch(const std::exception& e){std::fprintf(stderr,"runner file test exception: %s\n",e.what());return 1;}}
