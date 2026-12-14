#include "tools/DecisionScript.h"
#include <cstdio>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL decision script:%d: %s (%s)\n",__LINE__,#c,error.c_str());return 1;}}while(0)
using namespace sc2k::tools;
std::vector<std::uint8_t> Bytes(const std::string& text){return {text.begin(),text.end()};}
int main(){
    std::string error="old";auto script=ParseDecisionScript(Bytes("sc2k-decisions-v1"),error);CHECK(script&&script->records.empty()&&error.empty());
    auto bytes=Bytes("sc2k-decisions-v1\r\n0\t0\r\n22\t4294967295\n2147483647\t1");script=ParseDecisionScript(bytes,error);
    CHECK(script&&script->records.size()==3&&script->records[0].step==0&&script->records[0].answer==0&&script->records[1].step==22&&script->records[1].answer==0xffffffffu&&script->records[2].step==2147483647);
    bytes.assign(100,0);CHECK(script->records[1].answer==0xffffffffu);
    const std::vector<std::string> invalid{
        "",
        "sc2k-decisions-v2",
        "sc2k-decisions-v1\r",
        "sc2k-decisions-v1\n\n",
        "sc2k-decisions-v1\n#comment",
        "sc2k-decisions-v1\n22 1",
        "sc2k-decisions-v1\n22\t1\textra",
        "sc2k-decisions-v1\n\t1",
        "sc2k-decisions-v1\n22\t",
        "sc2k-decisions-v1\n-1\t0",
        "sc2k-decisions-v1\n+1\t0",
        "sc2k-decisions-v1\n1\t-1",
        "sc2k-decisions-v1\n1\t+1",
        "sc2k-decisions-v1\n 1\t0",
        "sc2k-decisions-v1\n1\t0 ",
        "sc2k-decisions-v1\n2147483648\t0",
        "sc2k-decisions-v1\n22\t4294967296",
        "sc2k-decisions-v1\n22\t1\n22\t0",
        "sc2k-decisions-v1\n022\t1\n22\t0",
        "sc2k-decisions-v1\n23\t0\n22\t1",
        "sc2k-decisions-v1\n1\t99999999999999999999999999999",
        std::string("sc2k-decisions-v1\n1\t0\0",23),
        std::string("\xef\xbb\xbf")+"sc2k-decisions-v1",
        std::string("sc2k-decisions-v1\n1\t")+char(0xff),
    };
    std::size_t index=0;
    for(const auto& text:invalid){
        const auto parsed=ParseDecisionScript(Bytes(text),error);
        if(parsed||error.empty())std::fprintf(stderr,"malformed decision case %zu accepted or missing diagnostic\n",index);
        CHECK(!parsed&&!error.empty());
        ++index;
    }
    CHECK(ParseDecisionScript(Bytes("sc2k-decisions-v1\n00022\t0000\n"),error)&&error.empty());
    return 0;
}
