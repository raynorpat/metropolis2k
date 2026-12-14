#include "sim/BuildingMutation.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "growth_buildings_expected.h"
#include <cstdio>
#include <memory>
using namespace sc2k::sim;
static_assert(sizeof(growthBuildingsExpected)/sizeof(growthBuildingsExpected[0])==1112,"Regenerate the complete building mutation fixture");
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL building mutation:%d profile%u: %s\n",__LINE__,profile,#c);return 1;}}while(0)
struct Fixture
{
    std::unique_ptr<CityModel> city=std::make_unique<CityModel>();
    std::unique_ptr<SimulationState> state=std::make_unique<SimulationState>();
    int kind=0,x=17,y=29,cls=1,sector=0;unsigned split=0,seed=0;
    explicit Fixture(unsigned profile)
    {
        const unsigned seeds[]={0,3,4,7};const int edges[]={-1,0,1,2,124,125,126,127};
        seed=seeds[profile%4];state->controls.rotation=static_cast<std::uint16_t>((profile/4)%4);
        if(profile<320){cls=int(profile/4%4)+1;sector=int(profile/16%5);state->controls.rotation=static_cast<std::uint16_t>(profile/80);}
        else if(profile<576){const auto j=profile-320;x=edges[j%8];y=edges[j/8%8];cls=int(j/64)+1;sector=2;}
        else if(profile<832){const auto j=profile-576;kind=1;cls=int(j/4%4)+1;const unsigned splits[]={0,1,0x80000000u,0xffffffffu};split=splits[j/16%4];state->controls.rotation=static_cast<std::uint16_t>(j/64);}
        else if(profile<960){const auto j=profile-832;kind=2;x=edges[j%8];y=edges[j/8%8];}
        else if(profile<976){kind=2;state->controls.rotation=static_cast<std::uint16_t>((profile-960)/4);}
        else if(profile>=1008&&profile<1072){const auto j=profile-1008;kind=1;x=edges[j%8];y=edges[j/8];cls=4;split=1;}
        else if(profile>=1072&&profile<1080){kind=1;const int classes[]={-32768,-1,0,5,32767,0,5,-1};cls=classes[profile-1072];}
        else if(profile>=1080&&profile<1096){const auto j=profile-1080;kind=1;cls=j/8==0?2:4;split=1;seed=j%2==0?2:6;state->controls.rotation=static_cast<std::uint16_t>(j/2%4);}
        else if(profile>=1096){const int xs[]={1,126,65,127},ys[]={126,1,95,127};const auto j=(profile-1096)/4;x=xs[j];y=ys[j];}
        city->xval.emplace();unsigned value=profile*31&255;
        if(profile>=976&&profile<1008){const unsigned values[]={0,63,64,127,128,191,192,255};value=values[(profile-976)/4];}
        if(profile>=1096)value=(profile-1096)/4%2==0?64:128;
        for(unsigned i=0;i<4096;++i)(*city->xval)[i]=static_cast<std::uint8_t>((i*73+profile*17)&63);
        if(x>=0&&x<128&&y>=0&&y<128)(*city->xval)[(x/2)*64+y/2]=static_cast<std::uint8_t>(value);
        const auto zoneMode=profile/4%4;
        for(unsigned i=0;i<16384;++i){city->xbld[i]=static_cast<std::uint8_t>(i*37+profile*13);city->xbit[i]=static_cast<std::uint8_t>(i*19+profile*41);
            city->xzon[i]=static_cast<std::uint8_t>(zoneMode==0?0xf7:zoneMode==1?0xa1:zoneMode==2?0x83:i*11+profile);}
        for(unsigned i=0;i<256;++i){const auto raw=i==0?0x8000u:i==5?0x7fffu:i==6?0xffffu:(0x7ff0u+i*257u)&65535u;state->buildingTileCounts[i]=static_cast<std::int16_t>(raw<32768u?int(raw):int(raw)-65536);}
        for(unsigned i=0;i<16;++i)state->census.sectorCounts[i]=static_cast<std::uint16_t>(0xffffu+i);
    }
};
unsigned Snapshot(const Fixture& f,const Random& random)
{
    unsigned hash=2166136261u;const auto add=[&](unsigned v,unsigned n){for(unsigned i=0;i<n;++i)hash=(hash^((v>>(8*i))&255))*16777619u;};
    for(const auto* field:{&f.city->xbld,&f.city->xbit,&f.city->xzon})for(auto v:*field)add(v,1);
    for(auto v:f.state->buildingTileCounts)add(static_cast<std::uint16_t>(v),2);
    for(auto v:f.state->census.sectorCounts)add(v,2);add(random.State().crt,4);return hash;
}
int main()
{
    // Validation, actual-use resource gates and edge no-ops also run asset-free.
    for(unsigned profile=1112;profile<1126;++profile){
        const auto test=profile-1112;Fixture f(1);Random random({7,f.seed,9}),expected(random.State());std::string error;
        GrowthBuildingInput input{17,29,2,2};std::optional<GrowthBuildingTables> rules=GrowthBuildingTables{};
        rules->bases.fill(5);rules->variants.fill(1);std::optional<CornerMarkers> corners=CornerMarkers{};
        bool shouldSucceed=false;unsigned draws=0;
        if(test==0)rules.reset();
        else if(test==1)input.buildingClass=0;
        else if(test==2)input.sector=5;
        else if(test==3){input.buildingClass=1;input.sector=0;f.city->xval.reset();}
        else if(test==4){input.buildingClass=1;input.sector=0;input.x=128;}
        else if(test==5)corners.reset();
        else if(test==6)f.state->controls.rotation=4;
        else if(test==7){rules->variants.fill(0);input.x=1;input.y=1;}
        else if(test==8){input.x=1;input.y=1;rules->bases.fill(300);corners.reset();shouldSucceed=true;draws=1;}
        else if(test==9){input.buildingClass=1;input.x=-1;rules->bases.fill(300);shouldSucceed=true;draws=1;}
        else if(test==10){rules->bases.fill(300);f.city->xzon[17*128+28]=7;f.city->xzon[17*128+29]=1;}
        else if(test==11)corners.reset(); // Abandon: eight earlier single-cell calls may succeed privately.
        else if(test==12){input.x=0;corners.reset();shouldSucceed=true;}
        else if(test==13){rules.reset();corners.reset();shouldSucceed=true;}
        for(unsigned i=0;i<draws;++i)expected.Crt();const auto saved=Snapshot(f,expected);const auto value=f.city->xval;
        bool ok;
        if(test==11)ok=AbandonGrowthBuilding(*f.city,*f.state,random,17,29,4,1,rules,corners,error);
        else if(test==12)ok=ConvertGrowthF7Block(*f.city,*f.state,input.x,input.y,corners,error);
        else if(test==13)ok=AbandonGrowthBuilding(*f.city,*f.state,random,17,29,5,1,rules,corners,error);
        else ok=RenewGrowthBuilding(*f.city,*f.state,random,input,rules,corners,error);
        CHECK(ok==shouldSucceed);CHECK(ok?error.empty():!error.empty());CHECK(Snapshot(f,random)==saved);
        CHECK(f.city->xval==value);
        CHECK(random.State().game==7&&random.State().feedback==9);
    }
    {
        unsigned profile=1126;Fixture f(1);Random random({7,f.seed,9});std::string error;
        GrowthBuildingTables rules;rules.bases.fill(5);rules.variants.fill(0);
        CHECK(RenewGrowthBuilding(*f.city,*f.state,random,{17,29,1,0},rules,std::nullopt,error)); // Residential class1 never divides.
        CHECK(error.empty());Random expected({7,f.seed,9});expected.Crt();CHECK(random.State().crt==expected.State().crt);
    }
    {unsigned profile=1127;CHECK(bool(OriginalGrowthBuildingTables())==bool(SC2K_EXPECT_BUILDING_TABLES));CHECK(bool(OriginalCornerMarkers())==bool(SC2K_EXPECT_BUILDING_TABLES));}
    if(!SC2K_EXPECT_BUILDING_TABLES)return 0;
    for(unsigned profile=0;profile<1112;++profile){
        Fixture f(profile);Random random({7,f.seed,9});std::string error;bool ok;const auto value=f.city->xval;
        const auto rules=OriginalGrowthBuildingTables();const auto corners=OriginalCornerMarkers();
        if(f.kind==0)ok=RenewGrowthBuilding(*f.city,*f.state,random,{static_cast<std::int16_t>(f.x),static_cast<std::int16_t>(f.y),static_cast<std::int16_t>(f.cls),static_cast<std::int16_t>(f.sector)},rules,corners,error);
        else if(f.kind==1){const auto split=f.split<=0x7fffffffu?int(f.split):-1-int(0xffffffffu-f.split);ok=AbandonGrowthBuilding(*f.city,*f.state,random,static_cast<std::int16_t>(f.x),static_cast<std::int16_t>(f.y),static_cast<std::int16_t>(f.cls),split,rules,corners,error);}
        else ok=ConvertGrowthF7Block(*f.city,*f.state,static_cast<std::int16_t>(f.x),static_cast<std::int16_t>(f.y),corners,error);
        CHECK(ok&&error.empty());CHECK(Snapshot(f,random)==growthBuildingsExpected[profile].hash);
        CHECK(f.city->xval==value);
        Random expected({7,f.seed,9});for(unsigned i=0;i<growthBuildingsExpected[profile].draws;++i)expected.Crt();CHECK(random.State().crt==expected.State().crt);
        CHECK(random.State().game==7&&random.State().feedback==9);
    }
    return 0;
}
