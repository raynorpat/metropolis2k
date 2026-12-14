#include "sim/BuildingEdits.h"
#include "sim/TerrainEvolution.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <array>
#include <cstdio>
#include <memory>
#include <string>

#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL tile-evolution:%d: %s\n",__LINE__,#c);return 1;}}while(0)
namespace {
using namespace sc2k::sim;
std::int16_t InputWord(unsigned value){value&=65535u;return static_cast<std::int16_t>(value<32768u?int(value):int(value)-65536);}
void Counters(SimulationState& s)
{
    for(unsigned i=0;i<256;++i)s.buildingTileCounts[i]=InputWord(0x7ff0+i*257);
    s.buildingTileCounts[0]=-32768;s.buildingTileCounts[5]=32767;s.buildingTileCounts[6]=-1;
    for(unsigned i=0;i<16;++i)s.census.sectorCounts[i]=static_cast<std::uint16_t>(0xffff+i);
    s.treasury=-99;s.census.population=12345;
}
unsigned Byte(unsigned h,unsigned value){return (h^(value&255u))*16777619u;}
unsigned Word(unsigned h,unsigned value,unsigned bytes){while(bytes--){h=Byte(h,value);value>>=8;}return h;}
unsigned CountsHash(unsigned h,const SimulationState& s)
{
    for(auto v:s.buildingTileCounts)h=Word(h,v,2);for(auto v:s.census.sectorCounts)h=Word(h,v,2);return h;
}
struct WriteInput {int x=17,y=29,old=5,replacement=6,zone=0;};
WriteInput WriterFixture(unsigned c)
{
    WriteInput f;
    if(c<256)f.old=c;
    else if(c<512)f.replacement=c-256;
    else if(c<768){f.old=c-512;f.zone=7;}
    else if(c<1024){f.replacement=c-768;f.zone=7;}
    else {const WriteInput raw[]={
        {17,29,5,0x1dd,7},{17,29,0xdd,-35,7},{17,29,0xdd,-1,7},{17,29,5,32767,7},{17,29,0xdd,-32768,7},
        {17,29,0xdd,0xde,0xf7},{17,29,0xde,0xdd,0x17},{17,29,0xdd,0xdd,7},{17,29,5,5,0},
        {-1,29,5,-32768,0},{128,29,5,256,0},{17,-1,5,32767,0},{17,128,5,-1,0},{-32768,32767,5,-32768,0},
        {0,0,255,0,0},{127,127,255,0xdd,7}};f=raw[c-1024];}
    return f;
}
int WriterCases()
{
    // Original545-byte outputs concatenated over four byte sweeps and raw cases.
    const unsigned expected[]={0x2ec0903e,0x81b2332d,0xecf27b57,0x1fa59d57,0xae0d1a15};
    std::array<unsigned,5> hashes;hashes.fill(2166136261u);
    for(unsigned c=0;c<1040;++c){auto city=std::make_unique<CityModel>();auto s=std::make_unique<SimulationState>();Counters(*s);const auto f=WriterFixture(c);
        const bool valid=f.x>=0&&f.x<128&&f.y>=0&&f.y<128;const auto tile=valid?f.x*128+f.y:17*128+29;
        city->xbld[tile]=static_cast<std::uint8_t>(f.old);city->xzon[tile]=static_cast<std::uint8_t>(f.zone);city->xbit.fill(0xab);city->xter.fill(0x55);
        const auto zones=city->xzon;std::string error;
        CHECK(ReplaceBuildingTile(*city,*s,static_cast<std::int16_t>(f.x),static_cast<std::int16_t>(f.y),static_cast<std::int16_t>(f.replacement),error));CHECK(error.empty());
        auto& hash=hashes[c<1024?c/256:4];hash=CountsHash(Byte(hash,city->xbld[tile]),*s);
        CHECK(city->xzon==zones);for(auto v:city->xbit)CHECK(v==0xab);for(auto v:city->xter)CHECK(v==0x55);
        for(unsigned i=0;i<16384;++i)if(i!=static_cast<unsigned>(tile))CHECK(city->xbld[i]==0);
        CHECK(s->treasury==-99);CHECK(s->census.population==12345);
    }
    for(unsigned i=0;i<5;++i)CHECK(hashes[i]==expected[i]);return 0;
}
struct TerrainInput {unsigned seed=0,old=6,neighbour=0,sourceFlags=0,neighbourFlags=0,zone=0;};
TerrainInput TerrainFixture(unsigned c)
{
    TerrainInput f;const unsigned seeds[]={0,4,10,16,11,13,15,23484},edges[]={968,694,118,474};
    if(c<2048){f.seed=seeds[c%8];f.old=c/8;}
    else if(c<2304){f.seed=11;f.neighbour=c-2048;}
    else if(c<2368){const auto j=c-2304;const unsigned ids[]={6,10,11,12};f.seed=edges[j%4];f.old=ids[(j/4)%4];const auto group=j/16;
        if(group==1)f.sourceFlags=4;else if(group==2){f.seed=11;f.neighbourFlags=4;}else if(group==3)f.zone=7;}
    else if(c<2384){const auto j=c-2368;const unsigned ids[]={0,5,6,11,12,13,255,0};f.seed=23484;f.old=5;f.neighbour=ids[j%8];f.sourceFlags=j>=8?4:0;}
    else if(c==2384){f.seed=63056;f.zone=0xf7;}
    else {f.seed=11;f.sourceFlags=f.neighbourFlags=128;f.zone=0x17;}
    return f;
}
unsigned FixtureTile(unsigned seed)
{
    // Literal initial coordinates observed at native00458DB1, not calls into
    // the implementation's random generator to construct expected positions.
    const unsigned positions[][3]={{0,38,39},{4,51,25},{10,71,3},{16,90,110},{11,74,0},{13,81,120},{15,87,113},{23484,55,127},
        {968,127,16},{694,0,105},{118,39,127},{474,50,0},{63056,0,0}};
    for(const auto& p:positions)if(p[0]==seed)return p[1]*128+p[2];return 16384;
}
int TerrainCases()
{
    // Original16932-byte outputs: four source sweeps, target sweep, edge cases.
    const unsigned expected[]={0xce4a3756,0x25c13cc5,0x16d260c5,0x7aacfdc5,0x951583ba,0x8208c587};
    std::array<unsigned,6> hashes;hashes.fill(2166136261u);
    for(unsigned c=0;c<2386;++c){const auto f=TerrainFixture(c);const auto tile=FixtureTile(f.seed);CHECK(tile<16384);
        auto city=std::make_unique<CityModel>();auto s=std::make_unique<SimulationState>();Counters(*s);
        city->xbld.fill(static_cast<std::uint8_t>(f.neighbour));city->xbld[tile]=static_cast<std::uint8_t>(f.old);
        city->xbit.fill(static_cast<std::uint8_t>(f.neighbourFlags));city->xbit[tile]=static_cast<std::uint8_t>(f.sourceFlags);city->xzon.fill(static_cast<std::uint8_t>(f.zone));
        city->xter.fill(0x55);city->altm.fill(0x1234);city->misc.fill(0xab);const auto flags=city->xbit;const auto zones=city->xzon;
        Random r({0x12345678,f.seed,0x4567});std::string error;
        CHECK(UpdateTerrainTiles(*city,*s,r,error));CHECK(error.empty());
        auto& hash=hashes[c<2048?c/512:c<2304?4:5];for(auto v:city->xbld)hash=Byte(hash,v);hash=CountsHash(hash,*s);hash=Word(hash,r.State().crt,4);
        CHECK(city->xbit==flags);CHECK(city->xzon==zones);for(auto v:city->xter)CHECK(v==0x55);for(auto v:city->altm)CHECK(v==0x1234);for(auto v:city->misc)CHECK(v==0xab);
        CHECK(s->treasury==-99);CHECK(s->census.population==12345);CHECK(r.State().game==0x12345678);CHECK(r.State().feedback==0x4567);
    }
    for(unsigned i=0;i<6;++i)CHECK(hashes[i]==expected[i]);return 0;
}
int RejectedOrdinaryIndices()
{
    auto city=std::make_unique<CityModel>();auto s=std::make_unique<SimulationState>();Counters(*s);city->xbld[17*128+29]=5;
    for(int id:{-1,256,32767}){const auto before=CountsHash(Byte(2166136261u,city->xbld[17*128+29]),*s);std::string error;
        CHECK(!ReplaceBuildingTile(*city,*s,17,29,static_cast<std::int16_t>(id),error));CHECK(!error.empty());CHECK(CountsHash(Byte(2166136261u,city->xbld[17*128+29]),*s)==before);
    }return 0;
}
}
int main(){return WriterCases()||TerrainCases()||RejectedOrdinaryIndices();}
