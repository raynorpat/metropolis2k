#include "sim/Growth.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "rci_growth_expected.h"
#include <cstdio>
#include <memory>
using namespace sc2k::sim;
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL RCI tile:%d profile%u: %s\n",__LINE__,profile,#c);return 1;}}while(0)
struct RciFixture
{
    std::unique_ptr<CityModel> city=std::make_unique<CityModel>();
    std::unique_ptr<SimulationState> state=std::make_unique<SimulationState>();
    unsigned zone,rotation,seed,root,population=1,tiles=1;int count=4,demand;
    void Tile(int x,int y,int b=0,int z=-1){const auto i=x*128+y;city->xbld[i]=static_cast<std::uint8_t>(b);city->xzon[i]=static_cast<std::uint8_t>(z<0?zone:z);city->altm[i]=0x8005;}
    void Block(int y,int b,int cls,const CornerMarkers& corners){const int h=cls/2;
        for(int dx=0;dx<=h;++dx)for(int dy=0;dy<=h;++dy)Tile(17+dx,y-dy,b);
        const int offsets[][2]={{0,-h},{h,-h},{h,0},{0,0}};
        for(unsigned j=0;j<4;++j)city->xzon[(17+offsets[j][0])*128+y+offsets[j][1]]=static_cast<std::uint8_t>(zone|(corners[rotation*4+j]&255));
        if(cls==1)city->xzon[17*128+y]=static_cast<std::uint8_t>(zone|0xf0);
    }
    RciFixture(unsigned profile,const CornerMarkers& corners):zone(profile/12%6+1),rotation(profile%4),root(profile%12==11?0xa5:0){
        const auto originalProfile=profile;if(profile>=916){profile=306;zone=2;rotation=2;root=originalProfile==917?0xa5:0;}
        const unsigned variant=profile%12,seeds[]={0,30091,20057,15040};const int demands[]={-2000,0,2000,32767,-32768,-2001};seed=seeds[variant%4];demand=demands[(variant<4?0:variant-4)%6];
        const int roles[]={0x70,0x8c,0x90,0xae,0x88,0xa6,0xa8,0xc2,0x8a,0xaa,0xac,0xc4};
        city->xbld.fill(0xff);city->altm.fill(0xe01f);city->xtxt.emplace();city->xund.emplace();city->xtrf.emplace();city->xval.emplace();state->utilities.emplace();
        for(unsigned i=0;i<16384;++i)city->xbit[i]=static_cast<std::uint8_t>((i*19+profile*41)&0xbf);
        for(unsigned i=0;i<4096;++i){(*city->xtrf)[i]=static_cast<std::uint8_t>(i*13+profile);(*city->xval)[i]=static_cast<std::uint8_t>((i*7+profile)%32);}
        for(unsigned i=0;i<256;++i){const unsigned raw=i==0?0x8000u:i==5?0x7fffu:i==6?0xffffu:(0x7ff0u+i*257)&65535u;state->buildingTileCounts[i]=static_cast<std::int16_t>(raw<32768?int(raw):int(raw)-65536);}
        for(unsigned i=0;i<16;++i)state->census.sectorCounts[i]=static_cast<std::uint16_t>(0xffffu+i);
        state->census.scanTotals.fill(0xfffffffe);state->census.scanTotals[0]=0x12345678;
        for(int x=16;x<20;++x)for(int y=27;y<31;++y)Tile(x,y);
        if(profile>=900){const auto j=profile-900;const int counts[]={0,1,1,-1,-1,32767,-32768,4};const unsigned populations[]={1,2500,2501,1,0xffffffff,0xffffffff,1,10000};zone=2;seed=15;count=counts[j/2];population=populations[j/2];tiles=2;
            for(auto& z:city->xzon)if(z&15)z=static_cast<std::uint8_t>((z&0xf0)|zone);
            Block(29,roles[5+j%2],2+j%2,corners);Block(33,roles[5+j%2],2+j%2,corners);
        }else if(profile<864)Block(29,roles[profile/72],profile/72%4+1,corners);
        else{const unsigned j=profile-864;
            if(j<12){Tile(17,29);seed=0;}
            else if(j<20){const int cls=(j-12)%4+1;Block(29,roles[4+cls-1],cls,corners);seed=0;count=0;population=1;
                if(j>=16){tiles=2;seed=15;Block(33,roles[4+cls-1],cls,corners);}zone=j%2?1:2;
                for(auto& z:city->xzon)if(z&15)z=static_cast<std::uint8_t>((z&0xf0)|zone);
            }else if(j<28){zone=2;for(auto& z:city->xzon)if(z&15)z=static_cast<std::uint8_t>((z&0xf0)|zone);
                const int cls=(j-20)%4+1;Block(29,roles[cls-1],cls,corners);seed=0;demand=2000;
                const int values[]={32,96,192,255};(*city->xval)[(17/2)*64+29/2]=static_cast<std::uint8_t>(values[cls-1]-(j>=24?1:0));
            }else{Tile(17,29,j<32?0x1d:0xc6,j<34?zone:zone|0x80);if(j>=34)city->xzon[17*128+29]=static_cast<std::uint8_t>(zone);}
        }
        if(profile<864){const unsigned values[]={31,32,95,96,191,192,0,255};(*city->xval)[(17/2)*64+29/2]=static_cast<std::uint8_t>(values[variant%8]);}
        if(profile==870)seed=1;
        if(profile==384)count=0;
        if(profile==306||profile==378||profile==450){seed=0;const unsigned values[]={32,96,192};(*city->xval)[(17/2)*64+29/2]=static_cast<std::uint8_t>(values[(profile-306)/72]);}
        if(profile==898)Tile(17,29,0x70,zone|0x80);
        const bool boundary=profile>=884&&profile<892;
        if((variant>=2||boundary)&&!(profile>=876&&profile<884)&&profile<900)city->xbit[16*128+29]|=0x40;
        if((variant>=3||profile>=864)&&profile<900){const int kinds[]={0xec,0xed,0xe9};const int kind=boundary?0x1d:variant==10?kinds[profile/72%3]:variant==11?0xe9:0x1d;const int rx=profile==450||profile==886||profile==890?16:18;Tile(rx,29,kind,0);const int dest=zone<3?3:1;
            if(variant!=3||boundary){if(kind==0xed||kind==0xe9){Tile(18,30,kind==0xed?0x2c:0,0);(*city->xund)[18*128+30]=1;Tile(18,31,kind,0);Tile(18,32,0x70,dest);}else Tile(rx,30,rx==16?0x23:0x70,dest);}
        }
        if(originalProfile>=916)city->xbld[18*128+28]=0x1d;
        state->buildingTileCounts[0xf7]=static_cast<std::int16_t>(count);state->census.population=population;state->controls.rotation=static_cast<std::uint16_t>(rotation);
        state->census.demand={-1000,1100,-1200};state->census.demand[(zone-1)/2]=static_cast<std::int16_t>(demand);
        state->utilities->native004B11A0=0xfffffffe;state->utilities->native004B11A4=0x12345;state->utilities->native004B1200=0xffffffff;
    }
};
unsigned Snapshot(const RciFixture& f,const Random& random){unsigned hash=2166136261u;const auto add=[&](unsigned v,unsigned n){for(unsigned i=0;i<n;++i)hash=(hash^((v>>(8*i))&255))*16777619u;};
    for(const auto* field:{&f.city->xbld,&f.city->xbit,&f.city->xzon})for(auto v:*field)add(v,1);for(auto v:*f.city->xtrf)add(v,1);
    for(auto v:f.state->buildingTileCounts)add(static_cast<std::uint16_t>(v),2);for(auto v:f.state->census.sectorCounts)add(v,2);for(auto v:f.state->census.scanTotals)add(v,4);
    add(f.state->utilities->native004B11A0,4);add(f.state->utilities->native004B11A4,4);add(f.state->utilities->native004B1200,4);add(random.State().crt,4);return hash;
}
int main()
{
    for(unsigned profile=0;profile<8;++profile){
        auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();
        const unsigned index=17*128+29;city->xbld[index]=0x70;city->xzon[index]=0x82;
        GrowthRciResources resources;resources.zones=ZoneBuildingTables{};resources.zones->growthClasses.fill(1);resources.zones->scanWeights.fill(1);
        GrowthRciContext context(0x80,false,0);Random random({7,profile==4?15040u:profile==3?30091u:20057u,9}),expected(random.State());std::string error;
        if(profile==0){city->xzon[index]=0;resources.zones.reset();}
        else if(profile==1){city->xzon[index]=2;resources.zones.reset();}
        else if(profile==2){resources.zones->states[0]=2;state->census.scanTotals[7]=0xffffffffu;expected.Crt();}
        else if(profile==3){state->census.scanTotals[2]=0xffffffffu;city->xval.emplace();city->xval->fill(31);expected.Crt();}
        else if(profile==4){resources.zones->states[0]=1;city->xval.emplace();city->xval->fill(32);expected.Crt();expected.Crt();}
        else if(profile==5){resources.zones->states[0]=1;}
        else if(profile==6){}
        else if(profile==7){resources.zones->growthClasses[0]=2;resources.zones->states[0]=1;context.cachedF7Gate=true;
            state->buildingTileCounts[0xf7]=4;state->census.population=1;resources.corners=CornerMarkers{};expected.Crt();}
        const bool success=UpdateRciGrowthTile(*city,*state,random,17,29,context,resources,error);
        const bool shouldSucceed=profile<5||profile==7;CHECK(success==shouldSucceed);CHECK(success?error.empty():!error.empty());
        CHECK(random.State().crt==expected.State().crt&&random.State().game==7&&random.State().feedback==9);
        if(profile==2)CHECK(state->census.scanTotals[7]==0);
        else if(profile==3)CHECK(state->census.scanTotals[2]==0);
        else if(profile==7)CHECK(city->xbld[index]==0xf7&&state->buildingTileCounts[0xf7]==8);
        else CHECK(state->census.scanTotals[2]==0&&city->xbld[index]==0x70);
    }
    // A real route mutates traffic before recovery; a missing child resource
    // must roll all of that back, including the abandoned scan increment.
    for(unsigned profile=900;profile<902;++profile){
        auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();
        city->xbld[17*128+29]=0x70;city->xzon[17*128+29]=0x82;city->xbit[16*128+29]=0x40;
        city->xbld[18*128+29]=0x1d;city->xbld[18*128+30]=0x70;city->xzon[18*128+30]=3;
        city->xtrf.emplace();city->xtxt.emplace();city->xund.emplace();city->xval.emplace();state->utilities.emplace();
        state->census.demand={2000,-2000,-2000};state->census.scanTotals[7]=0xffffffff;
        GrowthRciResources rules;rules.zones=ZoneBuildingTables{};rules.zones->growthClasses.fill(1);rules.zones->states.fill(2);rules.zones->scanWeights.fill(1);
        rules.transport=GrowthTransportTables{};rules.transport->dx={0,1,0,-1};rules.transport->dy={1,0,-1,0};rules.transport->zoneMasks[2]=1u<<3;rules.transport->continuationMasks.fill(15);
        if(profile==900){rules.buildings=GrowthBuildingTables{};rules.buildings->bases.fill(0x78);rules.buildings->variants.fill(1);}
        Random random({7,0,9}),expected(random.State());std::string error;
        const bool ok=UpdateRciGrowthTile(*city,*state,random,17,29,{0x80,false,0},rules,error);
        CHECK(ok==(profile==900));
        if(ok){for(unsigned i=0;i<4;++i)expected.Crt();CHECK(city->xbld[17*128+29]==0x78+(expected.State().crt>>16&3));CHECK((*city->xtrf)[9*64+14]==1);CHECK(state->census.scanTotals[7]==0);CHECK(error.empty());}
        else{CHECK(city->xbld[17*128+29]==0x70);CHECK((*city->xtrf)[9*64+14]==0);CHECK(state->census.scanTotals[7]==0xffffffff);CHECK(!error.empty());}
        CHECK(random.State().crt==expected.State().crt&&random.State().game==7&&random.State().feedback==9);
    }
    for(unsigned profile=902;profile<908;++profile){auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();
        int x=17,y=29;city->xbld[17*128+29]=profile==904?0xc6:0x70;city->xzon[17*128+29]=0x82;
        GrowthRciResources rules;rules.zones=ZoneBuildingTables{};rules.zones->growthClasses.fill(1);
        if(profile==902)x=-1;else if(profile==903)y=128;else if(profile==905)rules.zones->growthClasses[0]=5;else if(profile==906)rules.zones->growthClasses[0]=-1;else if(profile==907)rules.zones.reset();
        const auto saved=city->xbld;Random random({7,0,9});std::string error;
        CHECK(!UpdateRciGrowthTile(*city,*state,random,static_cast<std::int16_t>(x),static_cast<std::int16_t>(y),{0x80,false,0},rules,error));
        CHECK(!error.empty()&&city->xbld==saved&&state->census.scanTotals[2]==0&&random.State().crt==0&&random.State().game==7&&random.State().feedback==9);
    }
    {unsigned profile=908;CHECK(bool(OriginalZoneBuildingTables())==bool(SC2K_EXPECT_BUILDING_TABLES));CHECK(bool(OriginalGrowthTransportTables())==bool(SC2K_EXPECT_BUILDING_TABLES));CHECK(bool(OriginalGrowthBuildingTables())==bool(SC2K_EXPECT_BUILDING_TABLES));CHECK(bool(OriginalCornerMarkers())==bool(SC2K_EXPECT_BUILDING_TABLES));CHECK(bool(OriginalTileDirtyTables())==bool(SC2K_EXPECT_BUILDING_TABLES));}
    if(!SC2K_EXPECT_BUILDING_TABLES)return 0;
    static_assert(sizeof(rciGrowthExpected)/sizeof(rciGrowthExpected[0])==918);
    const GrowthRciResources resources{OriginalZoneBuildingTables(),OriginalGrowthTransportTables(),OriginalGrowthBuildingTables(),OriginalCornerMarkers()};
    for(unsigned profile=0;profile<918;++profile){RciFixture f(profile,*resources.corners);Random random({7,f.seed,9}),expected(random.State());std::string error;
        GrowthRciContext context(OriginalTileDirtyTables()->corners[f.rotation],static_cast<std::uint32_t>(f.count*2500)<f.population,static_cast<std::uint8_t>(profile>=916?f.root^0xa5:f.root));unsigned scratchBindings=0;
        if(profile>=916)context.transportRootCostSource=[&]()->std::optional<std::uint8_t>{++scratchBindings;return static_cast<std::uint8_t>(f.root);};
        const auto alt=f.city->altm;const auto text=f.city->xtxt,under=f.city->xund;const auto value=f.city->xval;
        for(unsigned i=0;i<f.tiles;++i)CHECK(UpdateRciGrowthTile(*f.city,*f.state,random,17,static_cast<std::int16_t>(29+i*4),context,resources,error)&&error.empty());
        CHECK(scratchBindings==(profile>=916?f.tiles:0));
        CHECK(Snapshot(f,random)==rciGrowthExpected[profile].hash);for(unsigned i=0;i<rciGrowthExpected[profile].draws;++i)expected.Crt();CHECK(random.State().crt==expected.State().crt&&random.State().game==7&&random.State().feedback==9);
        CHECK(f.city->altm==alt&&f.city->xtxt==text&&f.city->xund==under&&f.city->xval==value);
    }
    return 0;
}
