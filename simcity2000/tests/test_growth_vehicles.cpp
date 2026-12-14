#include "sim/GrowthVehicles.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "growth_vehicles_expected.h"
#include "entity_transport_rules.h"
#include <memory>
#include <cstdio>
using namespace sc2k::sim;
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL growth vehicles:%d profile%u: %s\n",__LINE__,profile,#c);return 1;}}while(0)
struct Fixture
{
    std::unique_ptr<CityModel> city=std::make_unique<CityModel>();std::unique_ptr<SimulationState> state=std::make_unique<SimulationState>();
    EntityCreationRuntime vehicles;unsigned kind,variant;std::uint32_t game;std::uint16_t feedback;std::uint8_t building;std::int16_t x=32,y=48;
    static unsigned Core(unsigned p){return p<1024?p%512:(p-1024)%8<4?17:353;}
    void Tile(int x,int y,int b=0,int marker=0,int bits=0){if(x>=0&&x<128&&y>=0&&y<128){const auto i=x*128+y;city->xbld[i]=static_cast<std::uint8_t>(b);(*city->xtxt)[i]=static_cast<std::uint8_t>(marker);city->xbit[i]=static_cast<std::uint8_t>(bits);}}
    Fixture(unsigned profile,const EntityTransportTables& rules):kind(Core(profile)/256),variant(Core(profile)%8),building(kind==0?0xed:0xf8)
    {
        const int pairs[][2]={{0,0},{3,0},{4,0},{7,1},{8,1},{9,0},{10,1},{19,2},{20,4},{23,5},{24,5},{35,3},{36,3},{44,4},{45,4},{32767,6},{32767,5},{32767,32767},{-1,-1},{-3,-1},{-4,-1},{-5,-2},{-8,-2},{-9,-2},{-10,-2},{-11,-2},{-35,-4},{-36,-4},{-32768,-32768},{32767,-1},{4,0},{36,3}};
        const unsigned k=Core(profile)/8%32;const std::uint16_t seeds[]={1,1,2,0x4000,0x8000,0xc000,64,0x2000};const unsigned games[]={0,1,2,0xffffffffu};game=games[profile%4];feedback=seeds[variant];
        if(profile>=1024){x=profile%2==0?17:2;y=profile%2==0?29:124;}
        city->xtxt.emplace();city->xund.emplace();city->xthg.emplace();city->xzon.fill(variant==7?0xa0:0);
        if(kind==0){for(unsigned d=0;d<4;++d){const int a=x+rules.trainDx[d],b=y+rules.trainDy[d];
            if(variant!=6)for(unsigned r=0;r<4;++r)Tile(a+rules.routeDx[r],b+rules.routeDy[r],0x2c);Tile(a,b,0x2c,variant==7?201:0);}}
        else for(unsigned d=0;d<4;++d)Tile(x+rules.ferryDx[d],y+rules.ferryDy[d],0,variant==7?201:0,4);
        const unsigned powers[]={0x04,0xbf,0x44,0xff};Tile(x,y,building,0,profile>=1024?powers[profile%4]:variant==0?0:0x40);
        for(unsigned i=0;i<480;++i)(*city->xthg)[i]=static_cast<std::uint8_t>(i*37+profile*11);for(unsigned i=0;i<40;++i)(*city->xthg)[i*12]=1;
        const unsigned holes[]={3,3,0,2,1,39,3,39};const unsigned free=profile<1024?holes[variant]:kind==1?39:3;for(unsigned i=1;i<=free;++i)(*city->xthg)[i*12]=0;
        for(unsigned i=0;i<256;++i){const unsigned raw=(i*257+profile*3)&65535;state->buildingTileCounts[i]=static_cast<std::int16_t>(raw<32768?int(raw):int(raw)-65536);}
        state->buildingTileCounts[building]=static_cast<std::int16_t>(pairs[k][0]);state->buildingTileCounts[kind==0?0xf8:0xed]=-12345;
        vehicles.ferries=kind==1?static_cast<std::uint16_t>(pairs[k][1]):0x5678;vehicles.trains=kind==0?static_cast<std::uint16_t>(pairs[k][1]):0x6789;
    }
    unsigned Snapshot(const Random& random)const
    {
        unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n){for(unsigned i=0;i<n;++i)h=(h^((v>>(i*8))&255))*16777619u;};
        for(auto v:*city->xthg)add(v,1);for(auto v:*city->xtxt)add(v,1);add(random.State().game,4);add(random.State().feedback,2);add(vehicles.ferries,2);add(vehicles.trains,2);return h;
    }
};
int main()
{
    static_assert(sizeof(growthVehiclesExpected)/sizeof(growthVehiclesExpected[0])==1040);
    const auto original=OriginalEntityTransportTables();const auto synthetic=SyntheticRules();unsigned cases=0;
    {const unsigned profile=1024;CHECK(bool(original)==bool(SC2K_EXPECT_ENTITY_TRANSPORT_TABLES));}
    for(unsigned profile=0;profile<1040;++profile){const bool useSynthetic=(profile>=512&&profile<1024)||profile>=1032;if(!useSynthetic&&!original)continue;const auto& rules=useSynthetic?synthetic:*original;Fixture f(profile,rules);const auto& native=growthVehiclesExpected[profile];++cases;
        const auto quota=GrowthVehicleQuota(*f.state,f.building);CHECK(quota);
        if(native.quota!=32768)CHECK(*quota==native.quota);
        if(native.gate==0){const auto raw=f.kind==0?f.vehicles.trains:f.vehicles.ferries;const int count=raw<32768?int(raw):int(raw)-65536;CHECK((count<*quota)==(native.child!=0));}
        Random random({f.game,9,f.feedback}),next(random.State());std::string error="stale";const auto build=f.city->xbld,flags=f.city->xbit,zones=f.city->xzon;const auto counts=f.state->buildingTileCounts;const auto pipes=f.city->xund;
        CHECK(UpdateGrowthVehicleTile(*f.city,*f.state,f.vehicles,random,f.x,f.y,&rules,error));CHECK(error.empty());CHECK(f.Snapshot(random)==native.hash);
        for(unsigned i=0;i<native.first;++i)next.Feedback(128);for(unsigned i=0;i<native.second;++i)next.Feedback(4);for(unsigned i=0;i<native.feedback;++i)next.Feedback(4);for(unsigned i=0;i<native.game;++i)next.Game(2);
        CHECK(random.State().game==next.State().game&&random.State().feedback==next.State().feedback&&random.State().crt==9);
        CHECK(f.city->xbld==build&&f.city->xbit==flags&&f.city->xzon==zones&&f.city->xund==pipes&&f.state->buildingTileCounts==counts);
    }
    {const unsigned profile=1025;CHECK(cases==(original?1040u:520u));}
    const unsigned failures[]={529,529,529,809,809,809,593,529};
    for(unsigned profile=0;profile<8;++profile){Fixture f(failures[profile],synthetic);Random random({f.game,9,f.feedback});
        const auto things=f.city->xthg;const auto text=f.city->xtxt;const auto before=f.Snapshot(random);const EntityTransportTables* tables=&synthetic;std::string error;
        if(profile==0||profile==3||profile==7)f.city->xthg.reset();if(profile==1||profile==4)f.city->xtxt.reset();if(profile==2||profile==5||profile==6)tables=nullptr;
        if(profile==7){f.city->xbld.fill(0);const int a=32+synthetic.trainDx[1],b=48+synthetic.trainDy[1];
            f.Tile(32+synthetic.trainDx[0],48+synthetic.trainDy[0],0x2c);f.Tile(a,b,0x2c);f.Tile(a+synthetic.routeDx[0],b+synthetic.routeDy[0],0x2c);f.Tile(32,48,0xed,0,0x40);}
        const auto build=f.city->xbld,flags=f.city->xbit;const auto counts=f.state->buildingTileCounts;
        CHECK(!UpdateGrowthVehicleTile(*f.city,*f.state,f.vehicles,random,32,48,tables,error));CHECK(!error.empty());
        if(profile==0||profile==3||profile==7)CHECK(!f.city->xthg);else CHECK(f.city->xthg==things);
        if(profile==1||profile==4)CHECK(!f.city->xtxt);else CHECK(f.city->xtxt==text);
        CHECK(f.city->xbld==build&&f.city->xbit==flags&&f.state->buildingTileCounts==counts);
        f.city->xthg=things;f.city->xtxt=text;CHECK(f.Snapshot(random)==before&&random.State().crt==9);
    }
    const unsigned skips[]={881,593,521,857,744,747};const unsigned draws[]={2,2,2,2,1,2};
    for(unsigned profile=0;profile<6;++profile){Fixture f(skips[profile],synthetic);f.city->xthg.reset();f.city->xtxt.reset();
        if(profile==4)f.city->xbit[31*128+48]|=0x40;
        Random random({f.game,9,f.feedback}),next(random.State());for(unsigned i=0;i<draws[profile];++i)next.Feedback(i==0?128:4);std::string error="stale";
        CHECK(UpdateGrowthVehicleTile(*f.city,*f.state,f.vehicles,random,32,48,profile==1?&synthetic:nullptr,error));CHECK(error.empty());
        CHECK(random.State().game==next.State().game&&random.State().feedback==next.State().feedback&&random.State().crt==9);
    }
    for(unsigned profile=0;profile<7;++profile){Fixture f(529,synthetic);Random random({f.game,9,f.feedback});std::string error;
        if(profile<2)f.city->xzon[32*128+48]=profile==0?1:7;
        else if(profile<5)f.city->xbld[32*128+48]=profile==2?0x1c:profile==3?0x1d:0xfb;
        const auto before=f.Snapshot(random);const bool ok=UpdateGrowthVehicleTile(*f.city,*f.state,f.vehicles,random,profile==5?-1:profile==6?128:32,48,nullptr,error);
        CHECK(ok==(profile<3));CHECK(ok?error.empty():!error.empty());CHECK(f.Snapshot(random)==before&&random.State().crt==9);
    }
    {const unsigned profile=1026;Fixture f(529,synthetic);for(unsigned id=0;id<256;++id)if(id!=0xed&&id!=0xf8)CHECK(!GrowthVehicleQuota(*f.state,static_cast<std::uint8_t>(id)));}
    std::puts("Growth vehicles: original ED/F8 parent admission and children pass");
}
