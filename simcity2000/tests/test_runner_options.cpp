#include "tools/RunnerOptions.h"
#include <cstdio>
#include <string>
#include <vector>
#define CHECK(c) do { if (!(c)) { std::fprintf(stderr,"FAIL options:%d: %s\n",__LINE__,#c); return 1; } } while(0)
using namespace sc2k::tools;
using Args = std::vector<std::wstring>;
Args Run() { return {L"--city",L"city folder/city.sc2",L"--ticks",L"25",L"--seed-game",L"0",L"--seed-crt",L"4294967295",L"--seed-feedback",L"65535",L"--report",L"report.json"}; }
int main()
{
    auto args=Run(); auto result=ParseRunnerOptions(args);
    CHECK(result.options && result.error.empty());
    CHECK(result.options->mode==RunnerMode::Run);
    CHECK(result.options->city==L"city folder/city.sc2");
    CHECK(result.options->assets==L"city folder");
    CHECK(result.options->ticks==25 && result.options->seeds.game==0);
    CHECK(result.options->seeds.crt==4294967295u && result.options->seeds.feedback==65535);
    CHECK(result.options->traceLimit==1024 && !result.options->growthRootCost);
    args[1]=L"changed"; CHECK(result.options->city==L"city folder/city.sc2");
    for (std::size_t i=0;i<Run().size();i+=2) {
        args=Run(); args.erase(args.begin()+i,args.begin()+i+2);
        CHECK(!ParseRunnerOptions(args).options);
    }
    for (auto i:{3,5,7,9}) for (auto bad:{L"",L"-1",L"+1",L" 1",L"1 ",L"0x10",L"1x",L"42949672960"}) {
        args=Run();args[i]=bad;CHECK(!ParseRunnerOptions(args).options);
    }
    for (auto pair: {std::pair<int,const wchar_t*>{3,L"2147483648"},{9,L"65536"}}) {
        args=Run();args[pair.first]=pair.second;CHECK(!ParseRunnerOptions(args).options);
    }
    args=Run();args[3]=L"0";args[7]=L"0";args[9]=L"0";
    args.insert(args.end(),{L"--growth-root-cost",L"0",L"--trace-limit",L"1000000",L"--assets",L"assets",L"--decision-script",L"choices.txt"});
    result=ParseRunnerOptions(args);CHECK(result.options && result.options->ticks==0);
    CHECK(result.options->growthRootCost==0 && result.options->traceLimit==1000000);
    CHECK(result.options->assets==L"assets" && result.options->decisionScript==L"choices.txt");
    for (auto bad:{L"256",L"-1",L"",L"1 "}) {args=Run();args.insert(args.end(),{L"--growth-root-cost",bad});CHECK(!ParseRunnerOptions(args).options);}
    args=Run();args.insert(args.end(),{L"--growth-root-cost",L"255",L"--trace-limit",L"0"});
    result=ParseRunnerOptions(args);CHECK(result.options && result.options->growthRootCost==255 && result.options->traceLimit==0);
    args=Run();args.insert(args.end(),{L"--trace-limit",L"1000001"});CHECK(!ParseRunnerOptions(args).options);
    for (std::size_t i=0;i<Run().size();i+=2) {args=Run();args.push_back(args[i]);args.push_back(args[i+1]);CHECK(!ParseRunnerOptions(args).options);}
    for (auto extra:{L"--unknown",L"--help",L"--compare"}) {args=Run();args.push_back(extra);CHECK(!ParseRunnerOptions(args).options);}
    args=Run();args.push_back(L"--assets");CHECK(!ParseRunnerOptions(args).options);
    for(auto i:{1,11}) {args=Run();args[i]=L"";CHECK(!ParseRunnerOptions(args).options);args[i]=std::wstring(L"a\0b",3);CHECK(!ParseRunnerOptions(args).options);}
    args=Run();args[1]=L"\u57ce\u5e02 folder/city.sc2";result=ParseRunnerOptions(args);CHECK(result.options && result.options->city==args[1]);
    args=Run();args[1]=L"DEMOCITY.SC2";result=ParseRunnerOptions(args);
    CHECK(result.options && result.options->assets==L".");
    for(auto index:{1,11}) {args=Run();args[index]=L"--help";CHECK(!ParseRunnerOptions(args).options);}
    for(auto flag:{L"--assets",L"--decision-script"}) {args=Run();args.insert(args.end(),{flag,L"--help"});CHECK(!ParseRunnerOptions(args).options);}
    CHECK(!ParseRunnerOptions({L"--compare",L"--help",L"right.json"}).options);
    CHECK(!ParseRunnerOptions({L"--compare",L"left.json",L"--ticks"}).options);
    args=Run();args[11]=L"./--help";CHECK(ParseRunnerOptions(args).options);
    CHECK(!ParseRunnerOptions({}).options);
    result=ParseRunnerOptions({L"--help"});CHECK(result.options && result.options->mode==RunnerMode::Help);
    result=ParseRunnerOptions({L"--compare",L"left.json",L"right.json"});
    CHECK(result.options && result.options->mode==RunnerMode::Compare && result.options->compareLeft==L"left.json" && result.options->compareRight==L"right.json");
    for(auto bad: {Args{L"--help",L"x"},Args{L"--compare",L"a"},Args{L"--compare",L"a",L"b",L"c"},Args{L"--compare",L"",L"b"}}) CHECK(!ParseRunnerOptions(bad).options);
    return 0;
}
