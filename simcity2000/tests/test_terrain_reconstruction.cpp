#include "sim/TerrainReconstruction.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/OriginalTables.h"
#include "terrain_reconstruction_expected.h"
#include "terrain_reconstruction_resume_expected.h"
#include <cstdio>
#include <memory>
#include <type_traits>
#include <utility>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL terrain reconstruction:%d profile%u: %s\n",__LINE__,profile,#c);return 1;}}while(0)
using namespace sc2k::sim;
struct Hash{unsigned value=2166136261u;void Add(unsigned v,unsigned n=4){for(unsigned i=0;i<n;++i)value=(value^((v>>(i*8))&255))*16777619u;}};
struct Fixture
{
    std::int16_t x=17,y=29;TerrainReconstructionEnvironment env;TerrainReconstructionTables tables;
    unsigned old=0,altitude=0,zone=0,pipe=0,terrain=0,flags=0,count=0;std::array<std::uint16_t,8> neighbours{};
};
Fixture MakeFixture(unsigned profile)
{
    Fixture f;unsigned ground=profile<256?8:15;f.old=profile%13;
    const int waters[]={0,static_cast<int>(ground+1),static_cast<int>(ground+3),-1};const unsigned modes[]={0,1,0x8000,65535};
    f.env.waterLevel=static_cast<std::int16_t>(waters[profile%4]);f.env.appMode=static_cast<std::uint16_t>(modes[profile%4]);f.env.activeViewToken=0x2002000;
    for(unsigned i=0;i<256;++i)f.tables.shapes[i]=static_cast<std::uint8_t>(profile<256?i:50);
    if(profile>=512&&profile<576){const auto j=profile-512;const int edges[]={-32768,-1,0,1,126,127,128,32767},levels[]={-32768,-1,0,1,31,32,32767,15};const unsigned grounds[]={0,30,31,15},shapes[]={0,1,14,50},buildings[]={0,5,12};
        f.x=static_cast<std::int16_t>(edges[j%8]);f.y=static_cast<std::int16_t>(edges[j/8]);ground=grounds[j%4];f.tables.shapes.fill(static_cast<std::uint8_t>(shapes[j%4]));f.env.waterLevel=static_cast<std::int16_t>(levels[j%8]);f.old=buildings[j%3];}
    if(profile>=576){f.old=profile-576;f.env.waterLevel=9;ground=8;f.tables.shapes.fill(1);}
    f.altitude=ground|(((profile*7)&31)<<5)|((profile*0x1400)&0xfc00);
    const unsigned zones[]={0xa7,0xf0,0x17,0xa6},pipes[]={0,1,16,31,35,255},counts[]={0,65535,32768,7};f.zone=zones[profile%4];f.pipe=pipes[profile%6];f.terrain=(profile*13)&255;f.flags=(profile*17)&255;f.count=counts[profile%4];
    f.tables.dx={-1,0,1,1,1,0,-1,-1};f.tables.dy={-1,-1,-1,0,1,1,1,0};
    for(unsigned i=0;i<8;++i){f.tables.bits[i]=static_cast<std::uint8_t>(1u<<i);const unsigned height=((profile%256)&(1u<<i))&&ground<31?ground+1:ground>0?ground-1:0;f.neighbours[i]=static_cast<std::uint16_t>(height|((i*0x421)&0xffe0));}
    return f;
}
unsigned Index(const Fixture& f){return f.x>=0&&f.x<128&&f.y>=0&&f.y<128?static_cast<unsigned>(f.x*128+f.y):17*128+29;}
void Neighbours(CityModel& city,const Fixture& f,const std::array<std::uint16_t,8>& values)
{
    if(f.x<0||f.x>=128||f.y<0||f.y>=128)return;
    for(unsigned i=0;i<8;++i){const int x=f.x+f.tables.dx[i],y=f.y+f.tables.dy[i];if(x>=0&&x<128&&y>=0&&y<128)city.altm[x*128+y]=values[i];}
}
void Prepare(CityModel& city,SimulationState& state,const Fixture& f)
{
    const auto index=Index(f);city.xund.emplace();city.altm[index]=static_cast<std::uint16_t>(f.altitude);city.xbld[index]=static_cast<std::uint8_t>(f.old);city.xzon[index]=static_cast<std::uint8_t>(f.zone);(*city.xund)[index]=static_cast<std::uint8_t>(f.pipe);city.xter[index]=static_cast<std::uint8_t>(f.terrain);city.xbit[index]=static_cast<std::uint8_t>(f.flags);Neighbours(city,f,f.neighbours);
    for(unsigned i=0;i<256;++i){const auto raw=i==0?0x8000u:i==5?0x7fffu:i==6?0xffffu:(0x7ff0u+i*257u)&65535u;state.buildingTileCounts[i]=static_cast<std::int16_t>(raw<32768?int(raw):int(raw)-65536);}
    for(unsigned i=0;i<16;++i)state.census.sectorCounts[i]=static_cast<std::uint16_t>(65535u+i);state.support.native004B301C=static_cast<std::uint16_t>(f.count);
}
Hash Input(const Fixture& f,const SimulationState& state)
{
    Hash h;h.Add(f.x,2);h.Add(f.y,2);h.Add(f.env.appMode,2);h.Add(f.env.waterLevel,2);h.Add(f.old,1);h.Add(f.altitude,2);h.Add(f.zone,1);h.Add(f.pipe,1);h.Add(f.terrain,1);h.Add(f.flags,1);h.Add(f.count,2);h.Add(f.env.activeViewToken);
    for(auto v:f.neighbours)h.Add(v,2);for(const auto* field:{&f.tables.dx,&f.tables.dy})for(auto v:*field)h.Add(v,2);for(auto v:f.tables.bits)h.Add(v,1);for(auto v:f.tables.shapes)h.Add(v,1);
    for(auto v:state.buildingTileCounts)h.Add(v,2);for(auto v:state.census.sectorCounts)h.Add(v,2);return h;
}
unsigned Output(const CityModel& city,const SimulationState& state,unsigned index,bool boundary)
{
    Hash h;h.Add(boundary,1);h.Add(city.altm[index],2);h.Add(city.xbld[index],1);h.Add(city.xzon[index],1);h.Add((*city.xund)[index],1);h.Add(city.xter[index],1);h.Add(city.xbit[index],1);h.Add(state.support.native004B301C,2);
    for(auto v:state.buildingTileCounts)h.Add(v,2);for(auto v:state.census.sectorCounts)h.Add(v,2);return h.value;
}
struct PostChild
{
    unsigned old,altitude,zone,pipe,terrain=0xde,flags=0xa0;std::uint16_t mode;std::int16_t water;std::array<std::uint16_t,8> neighbours;
};
std::pair<Fixture,PostChild> ResumeFixture(unsigned profile)
{
    Fixture f=MakeFixture(589);f.env.appMode=0;f.env.waterLevel=0;
    const int shapes[]={-1,-1,-1,50,50,128,0,14};if(shapes[profile]<0){for(unsigned i=0;i<256;++i)f.tables.shapes[i]=static_cast<std::uint8_t>(i);}else f.tables.shapes.fill(static_cast<std::uint8_t>(shapes[profile]));
    const unsigned buildings[]={5,5,5,12,0,5,6,5},alts[]={8,8,8,31,31,65535,0,0},zones[]={0,0,7,7,7,0xf6,0xa0,0xf7},pipes[]={31,31,31,1,35,255,31,255},modes[]={0,1,1,0,65535,0,1,0};const int levels[]={9,9,9,-1,32767,32767,-32768,1};
    PostChild p;p.old=buildings[profile];p.altitude=alts[profile];p.zone=zones[profile];p.pipe=pipes[profile];p.mode=static_cast<std::uint16_t>(modes[profile]);p.water=static_cast<std::int16_t>(levels[profile]);const unsigned ground=p.altitude&31;
    for(unsigned i=0;i<8;++i)p.neighbours[i]=static_cast<std::uint16_t>((0xa5&(1u<<i))&&ground<31?ground+1:ground>0?ground-1:0);
    return {f,p};
}
void Apply(CityModel& city,const Fixture& f,const PostChild& p,TerrainReconstructionEnvironment& env)
{
    const auto index=Index(f);city.altm[index]=static_cast<std::uint16_t>(p.altitude);city.xbld[index]=static_cast<std::uint8_t>(p.old);city.xzon[index]=static_cast<std::uint8_t>(p.zone);(*city.xund)[index]=static_cast<std::uint8_t>(p.pipe);city.xter[index]=static_cast<std::uint8_t>(p.terrain);city.xbit[index]=static_cast<std::uint8_t>(p.flags);Neighbours(city,f,p.neighbours);env.appMode=p.mode;env.waterLevel=p.water;
}
int main()
{
    {
        const unsigned profile=0;const auto original=OriginalTerrainReconstructionTables();
#ifdef SC2K_DEMO_DIR
        CHECK(original);Hash provider;
        for(const auto* field:{&original->dx,&original->dy})for(auto value:*field)provider.Add(value,2);
        for(auto value:original->bits)provider.Add(value,1);for(auto value:original->shapes)provider.Add(value,1);
        CHECK(provider.value==0xA404E217u);
#else
        CHECK(!original);
#endif
    }
    static_assert(!std::is_copy_constructible_v<TerrainReconstructionContinuation>);
    std::string error;
    for(unsigned profile=0;profile<832;++profile){
        auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();const auto f=MakeFixture(profile);Prepare(*city,*state,f);
        CHECK(Input(f,*state).value==terrainReconstructionExpected[profile][0]);
        auto result=BeginTerrainReconstruction(*city,*state,f.x,f.y,f.env,f.tables,error);const bool boundary=f.x>=0&&f.x<128&&f.y>=0&&f.y<128&&f.old>12;
        CHECK(result.status==(boundary?TerrainReconstructionStatus::NeedsRemoval:TerrainReconstructionStatus::Complete)&&error.empty());
        CHECK(Output(*city,*state,Index(f),boundary)==terrainReconstructionExpected[profile][1]);
        CHECK(result.removal.has_value()==boundary);
        if(boundary){CHECK(result.removal->Pending()&&result.removal->X()==f.x&&result.removal->Y()==f.y&&result.removal->OriginalBuilding()==f.old&&result.removal->ViewToken()==f.env.activeViewToken);}
    }
    for(unsigned profile=0;profile<8;++profile){
        auto [f,post]=ResumeFixture(profile);auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();Prepare(*city,*state,f);auto input=Input(f,*state);
        input.Add(post.old,1);input.Add(post.altitude,2);input.Add(post.zone,1);input.Add(post.pipe,1);input.Add(post.terrain,1);input.Add(post.flags,1);input.Add(post.mode,2);input.Add(post.water,2);for(auto v:post.neighbours)input.Add(v,2);
        CHECK(input.value==terrainReconstructionResumeExpected[profile][0]);
        auto result=BeginTerrainReconstruction(*city,*state,f.x,f.y,f.env,f.tables,error);CHECK(result.status==TerrainReconstructionStatus::NeedsRemoval&&result.removal);
        auto token=std::move(*result.removal);CHECK(token.Pending()&&!result.removal->Pending());
        // The child may replace owners; the token must contain no borrowed data.
        city=std::make_unique<CityModel>(*city);state=std::make_unique<SimulationState>(*state);auto env=f.env;Apply(*city,f,post,env);env.activeViewToken=0xdeadbeef;
        CHECK(ContinueTerrainReconstruction(*city,*state,token,env,f.tables,error));CHECK(!token.Pending()&&token.ViewToken()==f.env.activeViewToken);
        CHECK(Output(*city,*state,Index(f),false)==terrainReconstructionResumeExpected[profile][1]);
        const auto hash=Output(*city,*state,Index(f),false);CHECK(!ContinueTerrainReconstruction(*city,*state,token,env,f.tables,error));CHECK(Output(*city,*state,Index(f),false)==hash);
    }
    unsigned profile=832;auto [f,post]=ResumeFixture(1);auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();Prepare(*city,*state,f);
    auto request=BeginTerrainReconstruction(*city,*state,f.x,f.y,f.env,f.tables,error);CHECK(request.removal);auto moved=std::move(*request.removal);CHECK(!request.removal->Pending());
    auto replacement=BeginTerrainReconstruction(*city,*state,f.x,f.y,f.env,f.tables,error);CHECK(replacement.removal);*replacement.removal=std::move(moved);CHECK(!moved.Pending()&&replacement.removal->Pending());
    auto env=f.env;Apply(*city,f,post,env);city->xund.reset();const auto building=city->xbld;const auto counts=state->buildingTileCounts;const auto sectors=state->census.sectorCounts;const auto support=state->support.native004B301C;const auto altm=city->altm;const auto zones=city->xzon;
    CHECK(!ContinueTerrainReconstruction(*city,*state,*replacement.removal,env,f.tables,error));CHECK(replacement.removal->Pending());
    CHECK(city->xbld==building&&city->altm==altm&&city->xzon==zones&&!city->xund&&state->buildingTileCounts==counts&&state->census.sectorCounts==sectors&&state->support.native004B301C==support);
    city->xund.emplace();(*city->xund)[Index(f)]=static_cast<std::uint8_t>(post.pipe);
    CHECK(ContinueTerrainReconstruction(*city,*state,*replacement.removal,env,f.tables,error));CHECK(!replacement.removal->Pending());CHECK(Output(*city,*state,Index(f),false)==terrainReconstructionResumeExpected[1][1]);
    // Nonrecursive tail failure is atomic too; out-of-map calls precede owners.
    auto normal=MakeFixture(1);Prepare(*city,*state,normal);city->xund.reset();const auto old=city->xbld;const auto oldCounts=state->buildingTileCounts;
    auto failed=BeginTerrainReconstruction(*city,*state,normal.x,normal.y,normal.env,normal.tables,error);CHECK(failed.status==TerrainReconstructionStatus::Failed&&!failed.removal&&city->xbld==old&&state->buildingTileCounts==oldCounts);
    auto outside=BeginTerrainReconstruction(*city,*state,-1,0,normal.env,normal.tables,error);CHECK(outside.status==TerrainReconstructionStatus::Complete&&!outside.removal&&error.empty());
    return 0;
}
