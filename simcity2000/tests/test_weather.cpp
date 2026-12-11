#include "sim/Weather.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <array>
#include <cstdio>
#include <string>

#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL weather:%d: %s\n",__LINE__,#c);return 1;}}while(0)
namespace {
using namespace sc2k::sim;
unsigned Append(unsigned h,const WeatherState& w,const Random& r)
{
    for(auto b:{w.supportA,w.supportB,w.supportC,w.condition})h=(h^b)*16777619u;
    auto value=r.State().crt;for(unsigned j=0;j<4;++j){h=(h^(value&255))*16777619u;value>>=8;}return h;
}
int NativeCases()
{
#ifdef SC2K_DEMO_DIR
    // Fingerprints of original outputs grouped by season/support profile.
    const unsigned expected[]={0x3406DF46u,0xE2136217u,0x2358953Fu,0xCC6B220Fu,0xD2850A31u,0xBE684806u,0x567074EAu,0x6FB98DF9u,0xEA9F5410u,0x80985D06u,0x53EEAED7u,0x8F2FA7DFu};
    std::array<unsigned,12> hashes;hashes.fill(2166136261u);
    const unsigned seeds[]={3,1,6,4,9,2,0,10};
    const WeatherState profiles[]={{0,0,0,0},{255,255,255,0},{17,129,254,0}};
    for(int season=0;season<4;++season)for(unsigned condition=0;condition<12;++condition)
        for(unsigned pattern=0;pattern<3;++pattern)for(unsigned bucket=0;bucket<8;++bucket){
            auto weather=profiles[pattern];weather.condition=static_cast<std::uint8_t>(condition);Random r({0x12345678,seeds[bucket],0x4567});std::string error;
            CHECK(UpdateWeather(weather,r,static_cast<std::int16_t>(season),error));CHECK(error.empty());
            auto& hash=hashes[season*3+pattern];hash=Append(hash,weather,r);CHECK(r.State().game==0x12345678);CHECK(r.State().feedback==0x4567);
        }
    for(unsigned j=0;j<12;++j)CHECK(hashes[j]==expected[j]);
    const int seasons[]={0,-1,-20,0};const unsigned conditions[]={12,12,255,47};
    const unsigned aliases[]={0x3E95340Eu,0x3E95340Eu,0x2789CCFCu,0x951F3B75u};
    for(unsigned j=0;j<4;++j){WeatherState weather{17,129,254,static_cast<std::uint8_t>(conditions[j])};Random r({1,3,2});std::string error;
        CHECK(UpdateWeather(weather,r,static_cast<std::int16_t>(seasons[j]),error));CHECK(Append(2166136261u,weather,r)==aliases[j]);}
#else
    WeatherState weather{17,129,254,0};Random r({1,3,2});const auto before=Append(2166136261u,weather,r);std::string error;
    CHECK(!UpdateWeather(weather,r,0,error));CHECK(!error.empty());CHECK(Append(2166136261u,weather,r)==before);
#endif
    return 0;
}
int RejectedRows()
{
    for(const auto input:{std::array<int,2>{-1,0},{4,0},{0,48},{32767,255},{-32768,255}}){
        WeatherState weather{17,129,254,static_cast<std::uint8_t>(input[1])};Random r({1,3,2});const auto before=Append(2166136261u,weather,r);std::string error;
        CHECK(!UpdateWeather(weather,r,static_cast<std::int16_t>(input[0]),error));CHECK(!error.empty());CHECK(Append(2166136261u,weather,r)==before);CHECK(r.State().game==1);CHECK(r.State().feedback==2);
    }return 0;
}
}
int main(){return NativeCases()||RejectedRows();}
