#include "sim/PortGrowth.h"
#include "sim/Random.h"
#include "special_zone_fixture.h"
#include "port_growth_expected.h"
#include <cstdio>
using namespace sc2k::sim;
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL port growth:%d profile%u: %s\n",__LINE__,profile,#c);return 1;}}while(0)
#include "port_growth_fixture.h"
int main()
{
    static_assert(sizeof(portGrowthExpected)/sizeof(portGrowthExpected[0])==786);
    SpecialZoneTables injected{};injected.pierDx={0,1,0,-1};injected.pierDy={1,0,-1,0};CornerMarkers corners{};
    for(unsigned r=0;r<4;++r)for(unsigned j=0;j<4;++j)corners[r*4+j]=static_cast<std::uint16_t>(0x10u<<((r+j)%4));
    for(unsigned profile=0;profile<786;++profile){PortFixture f(profile);const auto& native=portGrowthExpected[profile];
        const auto rules=OriginalSpecialZoneTables();const auto markers=OriginalCornerMarkers();
        SpecialZoneResources resources{rules?rules:injected,markers?markers:corners,&f.tiles,&f.entities,&f.metrics};
        const auto selection=SelectPortGrowth(*f.state,static_cast<std::uint16_t>(f.zone));CHECK(selection);
        CHECK(f.zone==8?!selection->fallback:selection->fallback&&*selection->fallback==0xe3);
        if(native.primary)CHECK(selection->primary==native.primary);if(native.fallback)CHECK(selection->fallback&&*selection->fallback==native.fallback);
        Random random({7,f.seed,9}),next(random.State());EntityCreationEffects effects;std::string error="stale";const auto alt=f.city->altm;const auto terrain=f.city->xter;
        CHECK(UpdatePortGrowthTile(*f.city,*f.state,f.vehicles,random,f.runtime,f.input.x,f.input.y,f.environment,resources,effects,error));CHECK(error.empty());
        CHECK(f.Output(random,effects)==native.hash);for(unsigned i=0;i<native.draws;++i)next.Crt();CHECK(random.State().crt==next.State().crt&&random.State().game==7&&random.State().feedback==9);
        CHECK(effects.activeInvalidations==native.invalidations&&unsigned(effects.shipSound)==native.sounds);CHECK(f.city->altm==alt&&f.city->xter==terrain);
    }
    // Roll back the parent draws as well as child prefix work on reached-owner
    // failures, including successful fallback construction before dirty failure.
    const unsigned failedProfiles[]={4,4,128,257,258,513,513,257};
    for(unsigned profile=0;profile<8;++profile){PortFixture f(failedProfiles[profile]);
        const auto rules=OriginalSpecialZoneTables();const auto markers=OriginalCornerMarkers();SpecialZoneResources resources{rules?rules:injected,markers?markers:corners,&f.tiles,&f.entities,&f.metrics};
        Random random({7,f.seed,9});EntityCreationEffects effects{123,true};std::string error;const auto before=f.Output(random,effects);
        const auto things=f.city->xthg;const auto text=f.city->xtxt;
        if(profile==0)resources.rules.reset();if(profile==1||profile==2)resources.tiles=nullptr;
        if(profile==3||profile==4)resources.entities=nullptr;if(profile==5)f.city->xthg.reset();if(profile==6||profile==7)f.city->xtxt.reset();
        CHECK(!UpdatePortGrowthTile(*f.city,*f.state,f.vehicles,random,f.runtime,f.input.x,f.input.y,f.environment,resources,effects,error));CHECK(!error.empty());
        if(profile==5){CHECK(!f.city->xthg);f.city->xthg=things;}if(profile==6||profile==7){CHECK(!f.city->xtxt);f.city->xtxt=text;}
        CHECK(f.Output(random,effects)==before);
    }
    const unsigned skippedProfiles[]={336,321,401,673,641,7};const unsigned skippedDraws[]={1,2,3,3,2,1};
    for(unsigned profile=0;profile<6;++profile){PortFixture f(skippedProfiles[profile]);
        f.city->xthg.reset();if(profile!=2)f.city->xtxt.reset();
        Random random({7,f.seed,9}),next(random.State());for(unsigned i=0;i<skippedDraws[profile];++i)next.Crt();
        EntityCreationEffects effects{123,true};std::string error="stale";
        CHECK(UpdatePortGrowthTile(*f.city,*f.state,f.vehicles,random,f.runtime,f.input.x,f.input.y,f.environment,{},effects,error));CHECK(error.empty());
        CHECK(random.State().crt==next.State().crt&&random.State().game==7&&random.State().feedback==9);CHECK(!effects.shipSound&&effects.activeInvalidations==0);
    }
    for(unsigned profile=0;profile<4;++profile){PortFixture f(0);Random random({7,3,9});EntityCreationEffects effects{123,true};std::string error;
        f.city->xzon[17*128+29]=static_cast<std::uint8_t>(profile==0?0:profile==1?7:8);const auto before=f.Output(random,effects);
        if(profile>=2)f.input.x=profile==2?-1:128;
        const bool ok=UpdatePortGrowthTile(*f.city,*f.state,f.vehicles,random,f.runtime,f.input.x,f.input.y,f.environment,{},effects,error);
        CHECK(ok==(profile<2));CHECK(random.State().crt==3);if(ok)CHECK(!effects.shipSound&&effects.activeInvalidations==0);else CHECK(f.Output(random,effects)==before&&!error.empty());
        CHECK(!SelectPortGrowth(*f.state,profile==0?0:profile==1?7:profile==2?0xa8:0xffff));
    }
    std::puts("Port growth: composed native parent cases pass");
}
