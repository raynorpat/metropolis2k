#include "tools/RunnerOptions.h"
#include <cstdio>
#include <string>
#include <vector>
#define CHECK(c) do { if (!(c)) { std::fprintf(stderr,"FAIL options:%d: %s\n",__LINE__,#c); return 1; } } while(0)
using namespace sc2k::tools;
#ifdef WIN32
#define ARG(s) L##s
#else
#define ARG(s) s
#endif
using Args = std::vector<RunnerArgument>;
Args Run() { return {ARG("--city"),ARG("city folder/city.sc2"),ARG("--ticks"),ARG("25"),ARG("--seed-game"),ARG("0"),ARG("--seed-crt"),ARG("4294967295"),ARG("--seed-feedback"),ARG("65535"),ARG("--report"),ARG("report.json")}; }
int main()
{
    auto args=Run(); auto result=ParseRunnerOptions(args);
    CHECK(result.options && result.error.empty());
    CHECK(result.options->mode==RunnerMode::Run);
    CHECK(result.options->city==ARG("city folder/city.sc2"));
    CHECK(result.options->assets==ARG("city folder"));
    CHECK(result.options->ticks==25 && result.options->seeds.game==0);
    CHECK(result.options->seeds.crt==4294967295u && result.options->seeds.feedback==65535);
    CHECK(result.options->traceLimit==1024 && !result.options->growthRootCost);
    args[1]=ARG("changed"); CHECK(result.options->city==ARG("city folder/city.sc2"));
    for (std::size_t i=0;i<Run().size();i+=2) {
        args=Run(); args.erase(args.begin()+i,args.begin()+i+2);
        CHECK(!ParseRunnerOptions(args).options);
    }
    for (auto i:{3,5,7,9}) for (auto bad:{ARG(""),ARG("-1"),ARG("+1"),ARG(" 1"),ARG("1 "),ARG("0x10"),ARG("1x"),ARG("42949672960")}) {
        args=Run();args[i]=bad;CHECK(!ParseRunnerOptions(args).options);
    }
    for (auto pair: {std::pair<int,const RunnerArgument::value_type*>{3,ARG("2147483648")},{9,ARG("65536")}}) {
        args=Run();args[pair.first]=pair.second;CHECK(!ParseRunnerOptions(args).options);
    }
    args=Run();args[3]=ARG("0");args[7]=ARG("0");args[9]=ARG("0");
    args.insert(args.end(),{ARG("--growth-root-cost"),ARG("0"),ARG("--trace-limit"),ARG("1000000"),ARG("--assets"),ARG("assets"),ARG("--decision-script"),ARG("choices.txt")});
    result=ParseRunnerOptions(args);CHECK(result.options && result.options->ticks==0);
    CHECK(result.options->growthRootCost==0 && result.options->traceLimit==1000000);
    CHECK(result.options->assets==ARG("assets") && result.options->decisionScript==ARG("choices.txt"));
    for (auto bad:{ARG("256"),ARG("-1"),ARG(""),ARG("1 ")}) {args=Run();args.insert(args.end(),{ARG("--growth-root-cost"),bad});CHECK(!ParseRunnerOptions(args).options);}
    args=Run();args.insert(args.end(),{ARG("--growth-root-cost"),ARG("255"),ARG("--trace-limit"),ARG("0")});
    result=ParseRunnerOptions(args);CHECK(result.options && result.options->growthRootCost==255 && result.options->traceLimit==0);
    args=Run();args.insert(args.end(),{ARG("--trace-limit"),ARG("1000001")});CHECK(!ParseRunnerOptions(args).options);
    for (std::size_t i=0;i<Run().size();i+=2) {args=Run();args.push_back(args[i]);args.push_back(args[i+1]);CHECK(!ParseRunnerOptions(args).options);}
    for (auto extra:{ARG("--unknown"),ARG("--help"),ARG("--compare")}) {args=Run();args.push_back(extra);CHECK(!ParseRunnerOptions(args).options);}
    args=Run();args.push_back(ARG("--assets"));CHECK(!ParseRunnerOptions(args).options);
    for(auto i:{1,11}) {args=Run();args[i]=ARG("");CHECK(!ParseRunnerOptions(args).options);args[i]=RunnerArgument(ARG("a\0b"),3);CHECK(!ParseRunnerOptions(args).options);}
    args=Run();args[1]=ARG("\u57ce\u5e02 folder/city.sc2");result=ParseRunnerOptions(args);CHECK(result.options && result.options->city==args[1]);
    args=Run();args[1]=ARG("DEMOCITY.SC2");result=ParseRunnerOptions(args);
    CHECK(result.options && result.options->assets==ARG("."));
    for(auto index:{1,11}) {args=Run();args[index]=ARG("--help");CHECK(!ParseRunnerOptions(args).options);}
    for(auto flag:{ARG("--assets"),ARG("--decision-script")}) {args=Run();args.insert(args.end(),{flag,ARG("--help")});CHECK(!ParseRunnerOptions(args).options);}
    CHECK(!ParseRunnerOptions({ARG("--compare"),ARG("--help"),ARG("right.json")}).options);
    CHECK(!ParseRunnerOptions({ARG("--compare"),ARG("left.json"),ARG("--ticks")}).options);
    args=Run();args[11]=ARG("./--help");CHECK(ParseRunnerOptions(args).options);
    CHECK(!ParseRunnerOptions({}).options);
    result=ParseRunnerOptions({ARG("--help")});CHECK(result.options && result.options->mode==RunnerMode::Help);
    result=ParseRunnerOptions({ARG("--compare"),ARG("left.json"),ARG("right.json")});
    CHECK(result.options && result.options->mode==RunnerMode::Compare && result.options->compareLeft==ARG("left.json") && result.options->compareRight==ARG("right.json"));
    for(auto bad: {Args{ARG("--help"),ARG("x")},Args{ARG("--compare"),ARG("a")},Args{ARG("--compare"),ARG("a"),ARG("b"),ARG("c")},Args{ARG("--compare"),ARG(""),ARG("b")}}) CHECK(!ParseRunnerOptions(bad).options);
    return 0;
}
