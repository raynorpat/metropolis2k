#include "sim/Terminal.h"
#include <cstdio>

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
}
int main(){return NativeCases();}
