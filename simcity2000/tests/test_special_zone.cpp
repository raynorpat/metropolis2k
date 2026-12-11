#include "sim/SpecialZonePlacement.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/DirtyRedraw.h"
#include "special_zone_expected.h"
#include <cstdio>
#include <memory>
using namespace sc2k::sim;
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL special zone:%d profile%u: %s\n",__LINE__,profile,#c);return 1;}}while(0)
#include "special_zone_fixture.h"
int main()
{
    for(unsigned profile=0;profile<5;++profile){auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();
        const auto index=17*128+29;city->xbld[index]=profile==2?5:0;city->xzon[index]=7;city->xbit[index]=0xff;
        DirtyRedrawRuntime runtime;TileDirtyEnvironment environment;SpecialZoneResources resources;TileDirtyEffects effects;bool accepted=false;std::string error;
        const auto building=profile==0?0xe9:profile==1?0xe1:profile==2?0xe1:profile==3?0xef:0xf9;
        if(profile==3){city->xbld[16*128+28]=0xc6;for(int x=16;x<18;++x)for(int y=28;y<30;++y)city->xzon[x*128+y]=7;}
        const bool ok=PlaceSpecialZoneBuilding(*city,*state,runtime,{17,29,static_cast<std::int16_t>(building),7},environment,resources,accepted,effects,error);
        CHECK(ok==(profile<4));CHECK(ok?error.empty():!error.empty());
        if(profile<3)CHECK(accepted&&city->xbld[index]==(profile==2?5:0));
        if(profile==2)CHECK(city->xbit[index]==15);
        if(profile==3)CHECK(accepted&&city->xbld[16*128+28]==0&&city->xzon[index]==7&&city->xbit[index]==15);
        if(profile==4)CHECK(!accepted&&city->xbld[index]==0&&city->xbit[index]==0xff);
    }
    const auto original=OriginalSpecialZoneTables();const auto originalCorners=OriginalCornerMarkers();
    {const unsigned profile=1472;CHECK(bool(original)==bool(SC2K_EXPECT_SPECIAL_TABLES));CHECK(bool(originalCorners)==bool(SC2K_EXPECT_SPECIAL_TABLES));}
    SpecialZoneTables injected{};injected.pierDx={0,1,0,-1};injected.pierDy={1,0,-1,0};CornerMarkers corners{};for(unsigned r=0;r<4;++r)for(unsigned j=0;j<4;++j)corners[r*4+j]=static_cast<std::uint16_t>(0x10u<<((r+j)%4));
    static_assert(sizeof(specialZoneExpected)/sizeof(specialZoneExpected[0])==1472);
    for(unsigned profile=0;profile<1472;++profile){Fixture f(profile);SpecialZoneResources resources{original?original:injected,originalCorners?originalCorners:corners,&f.tiles,&f.entities,&f.metrics};
        const auto alt=f.city->altm;const auto terrain=f.city->xter;const auto text=f.city->xtxt;bool accepted=false;TileDirtyEffects effects;std::string error;
        CHECK(PlaceSpecialZoneBuilding(*f.city,*f.state,f.runtime,f.input,f.environment,resources,accepted,effects,error)&&error.empty());CHECK(Snapshot(f,accepted,effects)==specialZoneExpected[profile]);CHECK(f.city->altm==alt&&f.city->xter==terrain&&f.city->xtxt==text);
    }
    {const unsigned profile=1480;Fixture f(520);(*f.city->xtxt)[17*128+29]=0;f.city->xthg.reset();SpecialZoneResources resources{injected,corners,&f.tiles,nullptr,&f.metrics};bool accepted=false;TileDirtyEffects effects;std::string error;
        CHECK(PlaceSpecialZoneBuilding(*f.city,*f.state,f.runtime,f.input,f.environment,resources,accepted,effects,error)&&error.empty());CHECK(accepted&&f.city->xbld[17*128+29]==0xe1);
    }
    for(unsigned profile=1481;profile<1485;++profile){Fixture f(520);const auto index=17*128+29;(*f.city->xtxt)[index]=201;
        if(profile!=1484){f.city->xthg.emplace();(*f.city->xthg)[0]=profile==1481?0:1;(*f.city->xthg)[3]=17;(*f.city->xthg)[4]=29;}else f.city->xthg.reset();
        if(profile==1483)f.environment.view.clip={-100000,-100000,-90000,-90000};
        SpecialZoneResources resources{injected,corners,&f.tiles,nullptr,&f.metrics};bool accepted=true;TileDirtyEffects effects{123};std::string error;const auto saved=Snapshot(f,accepted,effects);
        const bool ok=PlaceSpecialZoneBuilding(*f.city,*f.state,f.runtime,f.input,f.environment,resources,accepted,effects,error);CHECK(ok==(profile==1481||profile==1483));
        if(ok)CHECK(error.empty()&&accepted&&f.city->xbld[index]==0xe1);else CHECK(!error.empty()&&Snapshot(f,accepted,effects)==saved);
    }
    for(unsigned profile=1485;profile<1487;++profile){auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();city->xund.emplace();city->xzon[128+29]=7;if(profile==1486)city->xzon[29]=7;
        DirtyRedrawRuntime runtime;TileDirtyEnvironment env;SpecialZoneResources resources;resources.corners=corners;bool accepted=true;TileDirtyEffects effects{123};std::string error;
        const bool ok=PlaceSpecialZoneBuilding(*city,*state,runtime,{1,29,0xf9,7},env,resources,accepted,effects,error);CHECK(ok==(profile==1485));
        if(ok)CHECK(accepted&&error.empty()&&city->xbld[128+29]==0xf9&&(*city->xund)[128+29]==0x22);
        else CHECK(accepted&&effects.activeInvalidations==123&&!error.empty()&&city->xbld[128+29]==0&&(*city->xund)[128+29]==0);
    }
    for(unsigned profile=1487;profile<1489;++profile){auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();
        if(profile==1488)for(int x=0;x<5;++x){city->xbit[x*128+28]=4;city->altm[x*128+28]=5|(7<<5);}
        DirtyRedrawRuntime runtime;TileDirtyEnvironment env;SpecialZoneResources resources;resources.rules=injected;bool accepted=true;TileDirtyEffects effects{123};std::string error;
        const bool ok=PlaceSpecialZoneBuilding(*city,*state,runtime,{-1,28,0xe0,7},env,resources,accepted,effects,error);CHECK(ok==(profile==1487));
        if(ok)CHECK(!accepted&&effects.activeInvalidations==0&&error.empty());else CHECK(accepted&&effects.activeInvalidations==123&&!error.empty());
    }
    for(unsigned profile=1490;profile<1493;++profile){Fixture f(520);bool accepted=true;TileDirtyEffects effects{123};SpecialZoneResources resources{injected,corners,&f.tiles,&f.entities,&f.metrics};
        if(profile==1490)f.input={127,125,0xf9,7};else if(profile==1491){f.input={17,29,0xf9,7};resources.corners.reset();}else resources.rules->metadataKinds[0xe1-0xc6]=1;
        const auto saved=Snapshot(f,accepted,effects);std::string error;CHECK(!PlaceSpecialZoneBuilding(*f.city,*f.state,f.runtime,f.input,f.environment,resources,accepted,effects,error));CHECK(!error.empty()&&Snapshot(f,accepted,effects)==saved);
    }
    return 0;
}
