#include "sim/Terminal.h"
#include "sim/Phase22Tail.h"
#include "sim/SimulationState.h"
#include <cstdio>
#include <memory>
#include <string>

#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL terminal:%d: %s\n",__LINE__,#c);return 1;}}while(0)
namespace {
using namespace sc2k::sim;
TerminalRuntime Fixture(unsigned pattern)
{
    if(pattern==0)return {};
    if(pattern==1)return {1,1,2,0,0};
    if(pattern==2)return {0xffffffff,0xffffffff,0xffffffff,0xffffffff,0xffffffff};
    std::uint32_t v[5]{};for(unsigned i=0;i<5;++i)v[i]=(pattern*0x1234567u+i*0x1020304u)^0xa5a5a5a5u;
    return {v[0],v[1],v[2],v[3],v[4]};
}
unsigned Fingerprint(const TerminalRuntime& state,const TerminalEffects& effects)
{
    unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n){while(n--){h=(h^(v&255))*16777619u;v>>=8;}};
    const auto runtime=[&](const TerminalRuntime& r){for(auto v:{r.scenarioActive,r.cityActive,r.requestedAppState,r.pendingAppChange,r.modal})add(v,4);};
    runtime(state);add(effects.count,1);for(const auto& e:effects.events){add(static_cast<unsigned>(e.kind),1);add(e.resource,2);add(e.messageResource,2);runtime(e.visible);}add(effects.stopsCity,1);return h;
}
int NativeCases()
{
    const unsigned expected[]={
        0x8E240D17u,0xF692D585u,0x1B664AC7u,0x5B0BCDEFu,0xC1BE592Fu,0x5A19F52Bu,0x05285F2Bu,0x009C450Bu,
        0xC14ACD9Fu,0x2CBAC5A4u,0xCC4FE08Bu,0x34D5C74Cu,0xE33EB725u,0x00C900C8u,0x6C29C67Au,0x9393B1FCu,
        0xDA94A77Eu,0xD99D2540u,0x08A7872Eu,0xE97234C6u,0xBA933AAEu,0xE8B51F3Au,0x4DB17B0Au,0x048CF3DAu,
        0xE5C28F9Fu,0x1E9BE1D5u,0xDCD18D6Fu,0xCF30AD67u,0x0D5F10F7u,0x3B3B34CBu,0x08008263u,0xF011243Bu,
        0xE5C28F9Fu,0x1E9BE1D5u,0xDCD18D6Fu,0xCF30AD67u,0x0D5F10F7u,0x3B3B34CBu,0x08008263u,0xF011243Bu,
        0xE5C28F9Fu,0x1E9BE1D5u,0xDCD18D6Fu,0xCF30AD67u,0x0D5F10F7u,0x3B3B34CBu,0x08008263u,0xF011243Bu,
        0xE5C28F9Fu,0x1E9BE1D5u,0xDCD18D6Fu,0xCF30AD67u,0x0D5F10F7u,0x3B3B34CBu,0x08008263u,0xF011243Bu,
        0xE5C28F9Fu,0x1E9BE1D5u,0xDCD18D6Fu,0xCF30AD67u,0x0D5F10F7u,0x3B3B34CBu,0x08008263u,0xF011243Bu };
    const std::int16_t codes[]={0,1,2,3,-1,-32768,32767,4};
    for(unsigned c=0;c<64;++c){auto state=Fixture(c%8);const auto original=state;const auto effects=ApplyTerminalCallback(state,codes[c/8]);
        const auto actual=Fingerprint(state,effects);if(actual!=expected[c]){std::fprintf(stderr,"case%u: %08X != %08X\n",c,actual,expected[c]);return 1;}
        CHECK(state.modal==0);
        for(unsigned i=0;i<effects.count;++i){const auto& v=effects.events[i].visible;CHECK(v.modal==1);CHECK(v.scenarioActive==original.scenarioActive&&v.cityActive==original.cityActive&&v.requestedAppState==original.requestedAppState&&v.pendingAppChange==original.pendingAppChange);}
    }
    return 0;
}
std::int32_t Signed(unsigned v){return v<0x80000000u?static_cast<std::int32_t>(v):-1-static_cast<std::int32_t>(0xffffffffu-v);}
std::int16_t Word(unsigned v){v&=65535;return static_cast<std::int16_t>(v<32768?int(v):int(v)-65536);}
void TailFixture(unsigned c,SimulationState& s,ScenarioProgression& scenario,TerminalRuntime& runtime)
{
    const unsigned group=c/8,p=c%8;runtime=Fixture(p);runtime.scenarioActive=1;unsigned countdown=1;
    unsigned g[]={1000,100,200,300,10000,500,60,80,1000,1000,1000,0xd1,0xd9,3,4};
    unsigned v[]={1000,100,200,300,10005,5,500,60,80,1000,1000,1000};unsigned counts[256]{};counts[0xd1]=3;counts[0xd9]=4;
    if(group==0){countdown=2;if(p==0||p==7)runtime.scenarioActive=0;if(p==2)runtime.scenarioActive=0xffffffff;
        if(p>=3&&p<=6){const unsigned n[]={0,1,2,0xffff};v[0]=999;countdown=n[p-3];}if(p==7)v[4]=static_cast<unsigned>(-100001);}
    else if(group<=13){const unsigned criterion=group-1,goal=criterion<11?criterion:criterion+2;unsigned actual;
        if(p<3)actual=g[goal]+p-1;else {const unsigned values[]={0,0xffffffff,criterion>=11?0x8000u:0x80000000u,criterion>=11?0x7fffu:0x7fffffffu,0xffffffff};actual=values[p-3];g[goal]=p==7?0xffffffff:0;}
        if(criterion<4)v[criterion]=actual;else if(criterion==4)v[4]=actual+v[5];else if(criterion<11)v[criterion+1]=actual;else counts[g[criterion==11?11:12]]=actual&65535;}
    else if(group==14){counts[0]=0x8000;if(p==0||p==2||p==6){g[11]=0;g[13]=32767;}if(p==1||p==2){g[12]=0;g[14]=32767;}
        if(p==3||p==4||p==5||p==7){g[11]=255;g[13]=p==3||p==5?0xfffffffe:p==4?0:32767;counts[255]=p==7?0x8000:0xffff;}
        if(p==5||p==6){g[12]=255;g[14]=p==5?0:0xffffffff;counts[255]=0xffff;}}
    else if(group==15){if(p<4){const unsigned treasury[]={static_cast<unsigned>(-100000),static_cast<unsigned>(-100001),0x80000000,0x7fffffff};runtime.scenarioActive=0;countdown=2;v[4]=treasury[p];}
        else if(p==4||p==5){v[4]=static_cast<unsigned>(-100001);if(p==5)g[4]=0x80000000;}
        else if(p==6){v[4]=0x80000000;v[5]=1;g[4]=0x7fffffff;}else{v[4]=0x7fffffff;v[5]=50;g[4]=0x80000000;}}
    else if(group==16){if(p==0){g[6]=0xffffffff;v[7]=0x80000000;}else if(p==1){g[7]=0xffffffff;v[8]=0x80000000;}
        else if(p==2||p==3){g[6]=0x8000;v[7]=p==2?0xffff7fff:0xffff8000;}else if(p==4||p==5){g[7]=0x8000;v[8]=p==4?0x80000000:0xffff8000;}
        else for(unsigned i=0;i<3;++i){g[8+i]=p==6?0x80000000:0x7fffffff;v[9+i]=p==6?0xffffffff:0x80000000;}}
    else if(group==17){if(p<6){const unsigned i=p/2;g[8+i]=p%2==0?0x80000000:0x7fffffff;v[9+i]=p%2==0?0xffffffff:0x80000000;}
        else if(p==6){v[4]=0x7fffffff;v[5]=0xffffffff;g[4]=0;}else{v[4]=0x80000000;v[5]=0xffffffff;g[4]=0x80000001;}}
    else {runtime.scenarioActive=p==0?0x80000000u:2u;const unsigned n[]={2,0,65535,1};countdown=n[p%4];v[0]=999;v[4]=static_cast<unsigned>(p<4?-100001:-100000);}
    scenario.countdown=static_cast<std::uint16_t>(countdown);auto& goal=scenario.goals;goal.minimumPopulation=g[0];for(unsigned i=0;i<3;++i)goal.minimumAccountAmounts[i]=Signed(g[i+1]);
    goal.minimumBalance=Signed(g[4]);goal.minimumLandValue=g[5];goal.minimumSupportB=Word(g[6]);goal.minimumSupportA=Word(g[7]);for(unsigned i=0;i<3;++i)goal.maximumStatistics[i]=Signed(g[i+8]);
    for(unsigned i=0;i<2;++i){goal.buildingIds[i]=static_cast<std::uint8_t>(g[i+11]);goal.minimumBuildingCounts[i]=Word(g[i+13]);}
    s.census.population=v[0];for(unsigned i=0;i<3;++i)s.accounts[i].amount=Signed(v[i+1]);s.treasury=Signed(v[4]);s.bondCount=v[5];s.statistics.landValue=v[6];
    s.demographics.selectedSupportAverageB=v[7];s.demographics.selectedSupportAverageA=v[8];s.statistics.pollution=v[9];s.statistics.crime=v[10];s.statistics.traffic=v[11];
    for(unsigned i=0;i<256;++i)s.buildingTileCounts[i]=Word(counts[i]);
}
unsigned TailInputFingerprint(const SimulationState& s,const ScenarioProgression& scenario,const TerminalRuntime& r)
{
    unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n){while(n--){h=(h^(v&255))*16777619u;v>>=8;}};const auto& g=scenario.goals;
    add(scenario.countdown,2);add(g.minimumPopulation,4);for(auto v:g.minimumAccountAmounts)add(v,4);add(g.minimumBalance,4);add(g.minimumLandValue,4);add(g.minimumSupportB,2);add(g.minimumSupportA,2);
    for(auto v:g.maximumStatistics)add(v,4);for(auto v:g.buildingIds)add(v,1);for(auto v:g.minimumBuildingCounts)add(v,2);
    add(s.census.population,4);for(unsigned i=0;i<3;++i)add(s.accounts[i].amount,4);for(auto v:{static_cast<unsigned>(s.treasury),s.bondCount,s.statistics.landValue,s.demographics.selectedSupportAverageB,s.demographics.selectedSupportAverageA,s.statistics.pollution,s.statistics.crime,s.statistics.traffic})add(v,4);
    for(auto v:s.buildingTileCounts)add(v,2);for(auto v:{r.scenarioActive,r.cityActive,r.requestedAppState,r.pendingAppChange,r.modal})add(v,4);return h;
}
unsigned TailFingerprint(const TerminalRuntime& r,const ScenarioProgression& scenario,const Phase22TailEffects& effects)
{
    unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n){while(n--){h=(h^(v&255))*16777619u;v>>=8;}};
    const auto runtime=[&](const TerminalRuntime& s){for(auto v:{s.scenarioActive,s.cityActive,s.requestedAppState,s.pendingAppChange,s.modal})add(v,4);};
    runtime(r);add(scenario.countdown,2);add(effects.count,1);for(const auto& call:effects.invocations){add(call.code,2);add(call.effects.count,1);
        for(const auto& e:call.effects.events){add(static_cast<unsigned>(e.kind),1);add(e.resource,2);add(e.messageResource,2);runtime(e.visible);}add(call.effects.stopsCity,1);}return h;
}
int TailCases()
{
    const unsigned inputExpected[]={
        0xDE9E6D1Du,0x07C52A6Fu,0xDFFDD1A9u,0x53ADA041u,0x1093C3ECu,0x8DDD2CFBu,0x4C3284FFu,0xA09BC7E2u,
        0xF46DA87Cu,0x223418FCu,0xC5AF5256u,0x729CBB0Bu,0xF616AA87u,0x7244E737u,0xBE55681Bu,0x84F5963Fu,
        0xFDEAA668u,0x223418FCu,0xFF580246u,0xCF2C6C87u,0x2B456E8Bu,0x72A3132Bu,0xB10D8687u,0xF1B15BABu,
        0x1217BAA0u,0x223418FCu,0x215CF1D6u,0x2336F077u,0x00D0A96Bu,0x4C8D7E7Bu,0xD65984A7u,0x89B1B383u,
        0x568A3C88u,0x223418FCu,0xF044B4A6u,0x272C5913u,0xD2CF4CAFu,0xD702C98Fu,0x6716D103u,0xB5AABFDFu,
        0x540F56B2u,0x223418FCu,0x8732B464u,0x6739E0CBu,0xAA80C40Eu,0xF2452CF7u,0xCFB9870Au,0xDA58853Eu,
        0x3CE2EB3Cu,0x223418FCu,0x92B828C2u,0x67F6FD03u,0x1BA650AFu,0x18C4EC5Fu,0x75954E03u,0x1CF03E2Fu,
        0xF5EFB61Cu,0x223418FCu,0xFFB725FEu,0x926D7987u,0x22C91F8Bu,0x57F3152Bu,0x50CBA487u,0x24A7EB8Du,
        0xFA9AF024u,0x223418FCu,0x7CBBFBCEu,0xCA134007u,0x7CD4C74Bu,0x3402E4ABu,0x06629847u,0x4035F835u,
        0x2A323E24u,0x223418FCu,0x392710BEu,0xE9BD9CDBu,0x8E1C1E3Fu,0x7C857FA7u,0xE54672B3u,0x28FAAB0Fu,
        0x981998B0u,0x223418FCu,0x40CCC66Eu,0x6FAA451Bu,0x115936FFu,0xD1D0D9E7u,0xE9C91173u,0xE7D3242Fu,
        0x14D241E4u,0x223418FCu,0xFE85773Eu,0x1555409Bu,0x35864DFFu,0x72734967u,0xC5ADE273u,0x086F97CFu,
        0x5FD2F126u,0x223418FCu,0xC672E320u,0x354894DBu,0xE14E1249u,0xF048A4A7u,0xD8F091FDu,0x86898707u,
        0xE66DED70u,0x223418FCu,0xB4481DD6u,0xAC491D97u,0xC23E62E5u,0xBA5B5A5Bu,0x48DE5111u,0x11D6834Fu,
        0x40A3F973u,0xBF5E5211u,0xDE19A3EEu,0x7494E9DBu,0xE52C198Cu,0x7D7EFF21u,0x377FC8CDu,0x1C3C2088u,
        0xD9416001u,0xFF7AD9CDu,0x69D57B35u,0x68AAB219u,0x89707A14u,0x4637B1FDu,0x1ECE92EEu,0x066DAB81u,
        0xE6828A0Du,0xE8715DE6u,0x20AB66B3u,0x9B292CDDu,0xEBB6C807u,0xEFFC0DB9u,0x7DA4F45Bu,0x7C4AA2BBu,
        0xB9169367u,0xC67DEB24u,0x2693E717u,0x5CCCC6CFu,0xF8BECE7Fu,0xE7A5F553u,0xCB4D01CFu,0xEADE79C2u,
        0x2799EE75u,0xA81534E6u,0xBC686A9Bu,0xB1E43B44u,0xC6117068u,0xD0DA7CA6u,0x2AFBCF80u,0xCDAD55D7u
    };
    const unsigned expected[]={
        0x6E1E0D75u,0x4D5EDB54u,0x41468A23u,0x534A5286u,0x508477A9u,0x4CA60AF3u,0xE68144E5u,0x14666A50u,
        0x1A838AFFu,0x016263C1u,0xDAF4E735u,0xD9526D55u,0x7FE384C9u,0x4EAB75DDu,0xD7A5C5C9u,0xF54EC0C5u,
        0x1A838AFFu,0x016263C1u,0xDAF4E735u,0xD9526D55u,0x508477A9u,0x941A7768u,0xD7A5C5C9u,0xF54EC0C5u,
        0x1A838AFFu,0x016263C1u,0xDAF4E735u,0xD9526D55u,0x508477A9u,0x941A7768u,0xD7A5C5C9u,0xF54EC0C5u,
        0x1A838AFFu,0x016263C1u,0xDAF4E735u,0xD9526D55u,0x508477A9u,0x941A7768u,0xD7A5C5C9u,0xF54EC0C5u,
        0x1A838AFFu,0x016263C1u,0xDAF4E735u,0xD9526D55u,0x508477A9u,0xCFA96C52u,0x5EAC9FC5u,0xF54EC0C5u,
        0x1A838AFFu,0x016263C1u,0xDAF4E735u,0xD9526D55u,0x7FE384C9u,0x4EAB75DDu,0xD7A5C5C9u,0xF54EC0C5u,
        0x1A838AFFu,0x016263C1u,0xDAF4E735u,0xD9526D55u,0x7FE384C9u,0x4EAB75DDu,0xD7A5C5C9u,0xF54EC0C5u,
        0x1A838AFFu,0x016263C1u,0xDAF4E735u,0xD9526D55u,0x7FE384C9u,0x4EAB75DDu,0xD7A5C5C9u,0xF54EC0C5u,
        0x153AD82Du,0x016263C1u,0x7CBB318Bu,0xD9526D55u,0x7FE384C9u,0x4EAB75DDu,0xD7A5C5C9u,0xF54EC0C5u,
        0x153AD82Du,0x016263C1u,0x7CBB318Bu,0xD9526D55u,0x7FE384C9u,0x4EAB75DDu,0xD7A5C5C9u,0xF54EC0C5u,
        0x153AD82Du,0x016263C1u,0x7CBB318Bu,0xD9526D55u,0x7FE384C9u,0x4EAB75DDu,0xD7A5C5C9u,0xF54EC0C5u,
        0x1A838AFFu,0x016263C1u,0xDAF4E735u,0xD9526D55u,0x508477A9u,0x941A7768u,0xD7A5C5C9u,0xF54EC0C5u,
        0x1A838AFFu,0x016263C1u,0xDAF4E735u,0xD9526D55u,0x508477A9u,0x941A7768u,0xD7A5C5C9u,0xF54EC0C5u,
        0x153AD82Du,0x016263C1u,0xDAF4E735u,0xD9526D55u,0x508477A9u,0x941A7768u,0xD7A5C5C9u,0x60D33E44u,
        0x6E1E0D75u,0xC2FD195Eu,0x5B6DA693u,0x532E048Du,0xFDF0BEB3u,0x55937A99u,0x5EAC9FC5u,0xF54EC0C5u,
        0x1A838AFFu,0xB77F3796u,0x7CBB318Bu,0xD9526D55u,0x508477A9u,0x4EAB75DDu,0xD7A5C5C9u,0x60D33E44u,
        0x153AD82Du,0xB77F3796u,0xDAF4E735u,0x64230DA8u,0x7FE384C9u,0x941A7768u,0xA131A2FEu,0xC80E80F9u,
        0x517417AAu,0x5BF6754Cu,0x3F645246u,0x262068EBu,0xFC5C09CAu,0xC042FC0Bu,0x8D53A258u,0xDAC890B9u
    };
    for(unsigned c=0;c<152;++c){auto s=std::make_unique<SimulationState>();ScenarioProgression scenario;TerminalRuntime runtime;TailFixture(c,*s,scenario,runtime);const auto beforeScenario=scenario;const auto beforeRuntime=runtime;
        CHECK(TailInputFingerprint(*s,scenario,runtime)==inputExpected[c]);const auto effects=UpdatePhase22Tail(*s,scenario,runtime);
        const auto actual=TailFingerprint(runtime,scenario,effects);if(actual!=expected[c]){std::fprintf(stderr,"tail%u: %08X != %08X\n",c,actual,expected[c]);return 1;}
        auto retained=scenario;retained.countdown=beforeScenario.countdown;CHECK(TailInputFingerprint(*s,retained,beforeRuntime)==inputExpected[c]);
        if(c==3)CHECK(scenario.countdown==65535&&effects.count==0&&runtime.scenarioActive==1);
        if(c==144)CHECK(scenario.countdown==1&&effects.count==1&&effects.invocations[0].code==2);
        if(c==120)CHECK(effects.count==0);if(c==121)CHECK(effects.count==1&&effects.invocations[0].code==2);
        if(c==124)CHECK(effects.count==2&&effects.invocations[0].code==0&&effects.invocations[1].code==2);
        if(c==125||c==126){CHECK(effects.count==2&&effects.invocations[0].code==1&&effects.invocations[1].code==2);CHECK(!effects.invocations[0].effects.stopsCity&&effects.invocations[1].effects.stopsCity);}
    }
    return 0;
}
}
int main(int argc,char** argv){if(argc==2&&std::string(argv[1])=="tail")return TailCases();return NativeCases();}
