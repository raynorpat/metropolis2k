#include "sim/MilitaryGrowth.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "sim/DirtyRedraw.h"
#include "special_zone_fixture.h"
#include "military_growth_expected.h"
#include <cstdio>
#include <memory>
using namespace sc2k::sim;
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL military growth:%d profile%u: %s\n",__LINE__,profile,#c);return 1;}}while(0)
#include "military_growth_fixture.h"
int main()
{
    for(unsigned profile=0;profile<8;++profile){auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();
        const auto index=17*128+29;city->xzon[index]=profile==0?0:7;city->xbit[index]=0xff;state->availability.specialAreaState=profile==1?0:profile==3?3:profile==4||profile==5?5:profile==6?4:2;
        if(profile==4)city->xbld[index]=0xf9;
        Random random({7,profile==2?0u:3u,9}),expected(random.State());if(profile==2||profile==3||profile==7)expected.Crt();
        SpecialZoneResources resources;TileDirtyEnvironment environment;DirtyRedrawRuntime runtime;TileDirtyEffects effects{123};std::string error;
        const bool ok=UpdateMilitaryGrowthTile(*city,*state,random,runtime,17,29,environment,resources,effects,error);CHECK(ok==(profile!=5&&profile!=6));CHECK(ok?error.empty():!error.empty());
        CHECK(random.State().crt==expected.State().crt&&random.State().game==7&&random.State().feedback==9);
        if(profile==7)CHECK(city->xbit[index]==15);else CHECK(city->xbit[index]==0xff);
        CHECK(effects.activeInvalidations==(ok?0u:123u));CHECK(city->xbld[index]==(profile==4?0xf9:0));
    }
    {const unsigned profile=824;CHECK(bool(OriginalSpecialZoneTables())==bool(SC2K_EXPECT_SPECIAL_TABLES));CHECK(bool(OriginalCornerMarkers())==bool(SC2K_EXPECT_SPECIAL_TABLES));}
    SpecialZoneTables injected{};injected.pierDx={0,1,0,-1};injected.pierDy={1,0,-1,0};CornerMarkers corners{};for(unsigned r=0;r<4;++r)for(unsigned j=0;j<4;++j)corners[r*4+j]=static_cast<std::uint16_t>(0x10u<<((r+j)%4));
    static_assert(sizeof(militaryGrowthExpected)/sizeof(militaryGrowthExpected[0])==824);
    for(unsigned profile=0;profile<824;++profile){MilitaryFixture f(profile);const auto& native=militaryGrowthExpected[profile];Random random({7,f.seed,9}),expected(random.State());
        const auto selection=SelectMilitaryGrowth(*f.state);const auto mode=f.state->availability.specialAreaState;CHECK(bool(selection)==(mode>=2&&mode<=4));
        if(native.primary&&mode!=5)CHECK(selection->primary==native.primary);if(native.fallback)CHECK(selection->fallback&&*selection->fallback==native.fallback);
        const auto rules=OriginalSpecialZoneTables();const auto markers=OriginalCornerMarkers();SpecialZoneResources resources{rules?rules:injected,markers?markers:corners,&f.tiles,&f.entities,&f.metrics};
        const auto alt=f.city->altm;const auto terrain=f.city->xter;const auto text=f.city->xtxt;TileDirtyEffects effects;std::string error;
        CHECK(UpdateMilitaryGrowthTile(*f.city,*f.state,random,f.runtime,f.input.x,f.input.y,f.environment,resources,effects,error)&&error.empty());CHECK(Snapshot(f,random.State().crt,effects)==native.hash);
        for(unsigned i=0;i<native.draws;++i)expected.Crt();CHECK(random.State().crt==expected.State().crt&&random.State().game==7&&random.State().feedback==9);CHECK(effects.activeInvalidations==0);
        CHECK(f.city->altm==alt&&f.city->xter==terrain&&f.city->xtxt==text);
    }
    {const unsigned profile=825;Fixture f(1184);f.state->availability.specialAreaState=5;f.city->xzon[16*128+28]=8;
        Random random({7,3,9});TileDirtyEffects effects{123};const auto saved=Snapshot(f,random.State().crt,effects);SpecialZoneResources resources;std::string error;
        CHECK(!UpdateMilitaryGrowthTile(*f.city,*f.state,random,f.runtime,17,29,f.environment,resources,effects,error));CHECK(!error.empty()&&Snapshot(f,random.State().crt,effects)==saved&&random.State().game==7&&random.State().feedback==9);
    }
    for(unsigned profile=826;profile<830;++profile){Fixture f(1184);const int x=profile==826?-1:profile==827?128:17,y=profile==828?-1:profile==829?128:29;f.state->availability.specialAreaState=2;
        Random random({7,3,9});TileDirtyEffects effects{123};const auto saved=Snapshot(f,random.State().crt,effects);SpecialZoneResources resources;std::string error;
        CHECK(!UpdateMilitaryGrowthTile(*f.city,*f.state,random,f.runtime,static_cast<std::int16_t>(x),static_cast<std::int16_t>(y),f.environment,resources,effects,error));CHECK(!error.empty()&&Snapshot(f,random.State().crt,effects)==saved&&random.State().game==7&&random.State().feedback==9);
    }
    return 0;
}
