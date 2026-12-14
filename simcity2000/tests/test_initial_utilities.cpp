#include "sim/UtilityInitialization.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/MapLayers.h"
#include "sim/Random.h"

#include <cstdio>
#include <memory>

#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr,"FAIL initial utilities:%d: %s\n",__LINE__,#condition);return 1;} } while(0)

namespace {
using namespace sc2k::sim;

StatisticsScratch::Storage Fixture(CityModel& city,SimulationState& state,int variant)
{
    city.xbit.fill(0x9b);city.xtxt.emplace();
    StatisticsScratch::Storage seed;
    for(std::size_t i=0;i<seed.size();++i) {
        const auto bits=static_cast<unsigned>((i*73+variant*32760)&65535);
        seed[i]=static_cast<std::int16_t>(bits<32768 ? static_cast<int>(bits) : static_cast<int>(bits)-65536);
    }
    const std::int16_t counts[]={0,4,-4,32767};
    state.buildingTileCounts[0xf4]=counts[variant];
    state.weather.supportB=6;state.weather.supportC=15;state.waterLevel=4;
    state.controls.rotation=static_cast<std::uint16_t>(variant);
    state.settings.policies=variant==3 ? 0x10000 : 0;
    if(variant==0) return seed;
    for(int y=50;y<80;++y) {city.xbld[64*128+y]=0x70;city.xbit[64*128+y]=0xba;}
    city.xbld[64*128+64]=0xdc;city.xbld[64*128+65]=0xeb;city.xbld[64*128+66]=0xf4;
    city.xbit[64*128+65]=0xfa;
    if(variant!=2) city.xbld[64*128+50]=0xc6;
    if(variant==3) {city.xbld[64*128+50]=0xc8;city.xbld[64*128+51]=0xcc;city.altm[64*128+50]=31;}
    for(int id=0;id<256;++id) {
        const int i=(id<128 ? 10 : 11)*128+id%128;
        city.xbld[i]=static_cast<std::uint8_t>(id);(*city.xtxt)[i]=id%3 ? 0xfa : 0xf9;
        city.xter[i]=static_cast<std::uint8_t>(id%17);city.xzon[i]=static_cast<std::uint8_t>(id%16);
    }
    for(int y=63;y<=65;++y) city.xbit[63*128+y]=0x9c;
    if(variant<3) {
        state.bondCount=4;state.bondInterestRates[0]=-32768;state.bondInterestRates[1]=32767;
        state.bondInterestRates[2]=-3;state.bondInterestRates[3]=9;
    } else {
        state.bondCount=50;
        for(int i=0;i<50;++i) state.bondInterestRates[i]=static_cast<std::int16_t>(i*1000-24500);
    }
    return seed;
}

std::uint32_t Hash(const CityModel& city,const SimulationState& state,const StatisticsScratch& scratch,const Random& random)
{
    std::uint32_t hash=2166136261u;
    const auto byte=[&](unsigned value) {hash=(hash^(value&255u))*16777619u;};
    const auto word=[&](std::uint32_t value,int width) {for(int i=0;i<width;++i) {byte(value);value>>=8;}};
    const auto& u=*state.utilities;
    word(u.markedTransportTiles,2);word(u.native004B11A0,4);word(u.native004B11A4,4);word(u.native004B1200,4);
    word(u.powerCapacity,4);word(u.powerMetric,4);word(u.waterSupply,4);word(u.waterMetric,4);
    word(state.feedback.waterCapacityPredicate,2);word(u.activeTiles,2);word(u.native004D0540,2);
    word(static_cast<std::uint32_t>(state.bondInterestRateSum),4);word(u.native004B1FA8,2);
    word(random.State().crt,4);
    for(int x=0;x<128;++x) for(int y=0;y<128;++y)
        word(static_cast<std::uint16_t>(*scratch.Read(ScratchView::Full128,x,y)),2);
    for(auto flags:city.xbit) byte(flags);
    return hash;
}
}

int main()
{
    const std::uint32_t hashes[]={0xd89eaa6du,0xc70ea86fu,0x4eefa206u,0xfba52ef9u};
    for(int variant=0;variant<4;++variant) {
        auto city=std::make_unique<CityModel>();SimulationState state;
        const auto seed=Fixture(*city,state,variant);
        StatisticsScratch scratch(seed);Random random({7,1,9});std::string error;
        CHECK(!state.utilities);state.utilities.emplace();
        state.bondInterestRateSum=123;
        state.utilities->native004B11A0=state.utilities->native004B11A4=state.utilities->native004B1200=0xdeadbeef;
        state.utilities->native004D0540=state.utilities->native004B1FA8=0xbeef;
        const auto before=std::make_unique<CityModel>(*city);
        CHECK(InitializeUtilityState(*city,state,scratch,random,error));CHECK(error.empty());
        const auto hash=Hash(*city,state,scratch,random);
        if(hash!=hashes[variant]) {std::fprintf(stderr,"variant%d hash %08X\n",variant,hash);return 1;}
        CHECK(city->xbld==before->xbld && city->xzon==before->xzon && city->xtxt==before->xtxt);
        CHECK(city->xter==before->xter && city->altm==before->altm && city->misc==before->misc);
        CHECK(random.State().game==7 && random.State().feedback==9);
        CHECK(state.buildingTileCounts[0xf4]==(variant==0 ? 0 : variant==1 ? 4 : variant==2 ? -4 : 32767));
    }
    // A solar failure follows wind draws and tentative flag work; publish nothing.
    auto city=std::make_unique<CityModel>();SimulationState state;
    StatisticsScratch scratch(Fixture(*city,state,3));Random random({7,1,9});std::string error;
    state.weather.supportC=100;state.bondInterestRateSum=123;state.utilities.emplace();
    const auto before=Hash(*city,state,scratch,random);
    CHECK(!InitializeUtilityState(*city,state,scratch,random,error));CHECK(!error.empty());
    CHECK(Hash(*city,state,scratch,random)==before && state.weather.supportC==100);
    state.weather.supportC=15;state.bondCount=51;
    CHECK(!InitializeUtilityState(*city,state,scratch,random,error));CHECK(!error.empty());
    CHECK(Hash(*city,state,scratch,random)==before);
    std::printf("combined initial utility native references passed\n");return 0;
}
