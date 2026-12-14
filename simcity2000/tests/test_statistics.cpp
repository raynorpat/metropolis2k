#include "sim/Statistics.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/MapLayers.h"
#include "sim/OriginalTables.h"
#include "data/CityFile.h"
#include <cstdio>
#include <memory>
#include <climits>
#include <filesystem>
#include <stdexcept>

#define CHECK(c) do {if(!(c)){std::fprintf(stderr,"FAIL statistics:%d: %s\n",__LINE__,#c);return 1;}}while(0)
namespace {
using namespace sc2k::sim;
StatisticsScratch::Storage Fixture(CityModel& city,SimulationState& state,int variant)
{
#ifdef SC2K_DEMO_DIR
    if(variant==36) {
        auto loaded=std::make_unique<sc2k::data::CityFileResult>(
            sc2k::data::CityFile::Load(std::filesystem::path(SC2K_DEMO_DIR)/"DEMOCITY.SC2"));
        std::string error;
        if(!*loaded || !state.Load(loaded->city,error)) throw std::runtime_error("Statistics demo fixture load failed");
        city=std::move(loaded->city);state.utilities.emplace();return {};
    }
#endif
    if(variant>=8) {
        const int base=(variant==24 || variant==25) ? 0 :
            (variant==16 || variant==26 || variant==27 || variant==28 || variant==33) ? 5 : 1;
        auto seed=Fixture(city,state,base);
        if(variant>=8 && variant<=11) {const unsigned policies[]={0x80000,0x800,0x10,4};state.settings.policies=policies[variant-8];}
        else if(variant==12) state.feedback.pollutionIndustryModifier=1;
        else if(variant==13) state.feedback.waterCapacityPredicate=0;
        else if(variant==14) state.accounts[5].rate=0;
        else if(variant==15) state.accounts[6].rate=0;
        else if(variant==16) {for(std::size_t i=0;i<16384;++i) if(city.xbld[i]==0xd2) city.xbit[i]&=0xbf;}
        else if(variant==17) {for(std::size_t i=0;i<16384;++i) if(city.xbld[i]==0xd3) city.xzon[i]&=0x7f;}
        else if(variant==18) city.xtrf->fill(0);
        else if(variant==19) city.xplt->fill(0);
        else if(variant==20) city.xcrm->fill(0);
        else if(variant==21) city.xpop->fill(0);
        else if(variant==22) {city.xplc->fill(0);city.xfir->fill(0);}
        else if(variant==23) city.xrog->fill(0);
        else if(variant==24) (*city.xtrf)[5*64+7]=255;
        else if(variant==25) (*city.xplt)[5*64+7]=255;
        else if(variant==26) city.xbit[19*128+25]|=4;
        else if(variant==27) city.xbit[18*128+24]|=0x10;
        else if(variant==28) city.xter[19*128+25]=1;
        else if(variant>=29 && variant<=32) {
            const int zones[]={5,6,3,1};for(auto& v:city.xzon) v=static_cast<std::uint8_t>((v&0xf0)|zones[variant-29]);
        } else if(variant==33) {city.xzon[18*128+24]=0;city.xzon[19*128+25]=3;}
        else if(variant==34) {for(auto& v:city.xbld) ++v;}
        else if(variant==35) seed.fill(0);
        return seed;
    }
    city.xtrf.emplace();city.xplt.emplace();city.xval.emplace();city.xcrm.emplace();
    city.xplc.emplace();city.xfir.emplace();city.xpop.emplace();city.xrog.emplace();state.utilities.emplace();
    const auto fill=[&](auto& values,int plane,int width) {
        if(variant==1 || variant==2 || variant==3 || variant==4 || variant==7)
            for(int x=0;x<width;++x) for(int y=0;y<width;++y)
                values[x*width+y]=static_cast<std::uint8_t>(x*13+y*7+plane*29);
    };
    fill(city.xbld,0,128);fill(city.xzon,1,128);fill(city.xbit,2,128);fill(city.xter,3,128);
    fill(*city.xtrf,4,64);fill(*city.xplt,5,64);fill(*city.xval,6,64);fill(*city.xcrm,7,64);
    fill(*city.xplc,8,32);fill(*city.xfir,9,32);fill(*city.xpop,10,32);fill(*city.xrog,11,32);
    if(variant==5 || variant==6) {
        city.xplc->fill(255);city.xfir->fill(255);city.xpop->fill(255);city.xrog->fill(255);
        const int stations[][5]={{1,1,0xd2,0x40,0x80},{2,2,0xd2,0,0x80},
            {126,126,0xd3,0x40,0x80},{0,64,0xd2,0x40,0x80},{127,64,0xd3,0x40,0x80}};
        for(const auto& s:stations) {const int i=s[0]*128+s[1];city.xbld[i]=static_cast<std::uint8_t>(s[2]);city.xbit[i]=static_cast<std::uint8_t>(s[3]);city.xzon[i]=static_cast<std::uint8_t>(s[4]);}
        for(int zone=1;zone<8;++zone) {const int i=(10+zone*8)*128+18+zone*6;city.xbld[i]=static_cast<std::uint8_t>(0x70+zone*3);city.xzon[i]=static_cast<std::uint8_t>(zone);}
        city.xbld[64*128+64]=5;
    }
    StatisticsScratch::Storage seed;
    for(unsigned i=0;i<16384;++i) {const auto v=(i*73+variant*32760)&65535;seed[i]=static_cast<std::int16_t>(v<32768 ? int(v) : int(v)-65536);}
    state.settings.policies=(variant==2 || variant==7) ? 0x80814 : 0;
    state.feedback.pollutionIndustryModifier=variant==4 ? -32762 : variant==3 ? 32767 : 0;
    state.feedback.waterCapacityPredicate=variant==3 ? 0xffff : 1;
    state.accounts[5].rate=variant==6 ? 0 : variant==3 ? INT_MAX : variant==7 ? -1 : 33;
    state.accounts[6].rate=variant==6 ? 0 : variant==3 ? INT_MIN : variant==7 ? -100 : 66;
    state.policeStrengthModifier=variant==3 ? -32768 : -1;
    return seed;
}
std::uint32_t Hash(const CityModel& city,const SimulationState& state,const StatisticsScratch& scratch)
{
    std::uint32_t h=2166136261u;
    const auto byte=[&](unsigned v){h=(h^(v&255u))*16777619u;};
    const auto word=[&](std::uint32_t v,int n){for(int i=0;i<n;++i){byte(v);v>>=8;}};
    word(state.statistics.pollution,4);word(state.statistics.landValue,4);word(state.statistics.crime,4);
    word(static_cast<std::uint16_t>(state.viewport.centreX),2);word(static_cast<std::uint16_t>(state.viewport.centreY),2);
    word(state.utilities->activeTiles,2);
    for(int x=0;x<128;++x) for(int y=0;y<128;++y) word(static_cast<std::uint16_t>(*scratch.Read(ScratchView::Full128,x,y)),2);
    for(auto v:city.xbit) byte(v);
    for(const auto* plane:{&*city.xplt,&*city.xval,&*city.xcrm}) for(auto v:*plane) byte(v);
    for(const auto* plane:{&*city.xplc,&*city.xfir,&*city.xpop,&*city.xrog}) for(auto v:*plane) byte(v);
    return h;
}
}
int main()
{
    const std::uint32_t expected[]={
        0x656d3b8du,
        0x3eadd873u,
        0x30e57601u,
        0x751f0a94u,
        0x42ab429bu,
        0x2122ed78u,
        0x02e60d65u,
        0x2e970ff2u,
        0xc627ad7bu,
        0x36ee3bbfu,
        0xc32495ffu,
        0x5fc04847u,
        0x7186a551u,
        0x7186a551u,
        0x01df60d5u,
        0x3b76dab2u,
        0x7ed3e904u,
        0x3b76dab2u,
        0x98c6caceu,
        0x3accb248u,
        0x1676ad66u,
        0xf77c194du,
        0x3eadd873u,
        0x93ab15fdu,
        0x7a3d0f77u,
        0x4490a81du,
        0x0059f0fau,
        0xf26f84a6u,
        0x16c3ff28u,
        0xe75a0a1eu,
        0x18908071u,
        0xed274852u,
        0x856a7b45u,
        0x5ced0d8du,
        0x20c4cccdu,
        0x7a876fd6u
#ifdef SC2K_DEMO_DIR
        ,0x7bf32fb8u
#endif
    };
    for(int variant=0;variant<static_cast<int>(sizeof(expected)/sizeof(expected[0]));++variant) {
        auto city=std::make_unique<CityModel>();SimulationState state;state.treasury=-999;
        StatisticsScratch scratch(Fixture(*city,state,variant));std::string error;
        const auto treasury=state.treasury;
        const auto source=std::make_unique<CityModel>(*city);const auto before=Hash(*city,state,scratch);
        if(!OriginalStatisticsTables()) {CHECK(!RefreshStatistics(*city,state,scratch,error));CHECK(!error.empty() && Hash(*city,state,scratch)==before);return 0;}
        CHECK(RefreshStatistics(*city,state,scratch,error));CHECK(error.empty());
        const auto actual=Hash(*city,state,scratch);
        if(actual!=expected[variant]) {std::fprintf(stderr,"statistics variant%d hash %08X expected %08X\n",variant,actual,expected[variant]);return 1;}
        CHECK(city->xbld==source->xbld && city->xzon==source->xzon && city->xter==source->xter && city->xtrf==source->xtrf);
        CHECK(state.treasury==treasury);
        if(variant==1 || variant==5) {
            CHECK(RefreshStatistics(*city,state,scratch,error));
            CHECK(Hash(*city,state,scratch)==(variant==1 ? 0x3e61c6dau : 0xd1377cd6u));
        }
        const auto preserved=Hash(*city,state,scratch);city->xtrf.reset();
        CHECK(!RefreshStatistics(*city,state,scratch,error) && !error.empty());
        CHECK(Hash(*city,state,scratch)==preserved);
    }
    std::printf("complete statistics native references passed\n");return 0;
}
