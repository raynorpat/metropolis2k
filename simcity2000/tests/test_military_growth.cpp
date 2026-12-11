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
std::array<std::uint16_t,16> SectorFixture(unsigned k)
{
    std::array<int,16> c{};
    if(k>=1&&k<=9){c[1]=c[2]=25;c[10]=10;c[11]=k>=2?5:0;c[5]=k>=3?5:0;c[12]=k>=4?10:0;c[7]=k>=5?20:0;c[8]=k>=6?20:0;c[14]=k>=7?40:0;if(k>=8)c[3]=k==8?40:44;}
    else if(k>=10&&k<=16){c[1]=c[2]=-25;c[3]=-44;c[11]=k==10?-6:-5;c[5]=k==11?-6:-5;c[12]=k==12?-11:-10;c[7]=k==13?-23:-21;c[8]=k==14?-23:-21;c[14]=k==15?-47:-43;}
    else if(k==17){c[1]=c[2]=32767;c[11]=32767;}
    else if(k==18)c[1]=c[2]=c[3]=-32768;
    else if(k==19){c[1]=-32768;c[2]=32767;c[3]=-1;}
    else if(k==20||k==21){c[3]=48;c[13]=k==20?143:144;}
    else if(k==22||k==23){c[3]=-41;c[13]=k==22?-131:-144;}
    else if(k>=24&&k<=27){c[10]=10;c[4]=k==24?40:36;c[9]=k==25?36:40;c[6]=k==26?27:30;}
    else if(k>=28&&k<=31){c[10]=-10;c[4]=k==28?-43:-47;c[9]=k==29?-47:-43;c[6]=k==30?-35:-32;}
    std::array<std::uint16_t,16> raw{};for(unsigned i=0;i<16;++i)raw[i]=static_cast<std::uint16_t>(c[i]);return raw;
}
struct MilitaryFixture:Fixture
{
    unsigned seed,shape;
    explicit MilitaryFixture(unsigned profile):Fixture(1184+profile%32){unsigned mode,k;
        if(profile<768){mode=2+profile/256;k=profile/8%32;shape=profile/2%4;seed=profile%2?0:3;}
        else if(profile<772){mode=5;k=0;shape=profile-768;seed=7;}
        else if(profile<788){const unsigned modes[]={0,1,6,255};mode=modes[(profile-772)/4];k=0;shape=(profile-772)%4;seed=15;}
        else{const unsigned j=profile-788,seeds[]={20057,2,4};mode=2+j/12;k=25;shape=j/3%4;seed=seeds[j%3];}
        input.x=shape==2?16:17;input.y=shape==2?28:29;state->availability.specialAreaState=static_cast<std::uint8_t>(mode);state->census.sectorCounts=SectorFixture(k);
        if(shape==1)city->xbld[16*128+28]=0xff;
        else if(shape==2){for(int x=17;x<=21;++x)city->xbit[x*128+28]=4;city->altm[21*128+28]=5|(7<<5);}
        else if(shape==3)city->xbld[17*128+29]=0xf9;
        if(profile==256){state->census.sectorCounts[1]=static_cast<std::uint16_t>(-11);state->census.sectorCounts[2]=7;state->census.sectorCounts[3]=static_cast<std::uint16_t>(-4);city->xzon[17*128+29]=0xa7;}
    }
};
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
