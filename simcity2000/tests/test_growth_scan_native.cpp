#include "sim/GrowthScan.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "growth_scan_expected.h"
#include <cstdio>
#include <memory>
#include <utility>
#include <vector>
using namespace sc2k::sim;
struct ScanHash{unsigned value=2166136261u;void Add(unsigned n,unsigned bytes){for(unsigned i=0;i<bytes;++i)value=(value^((n>>(8*i))&255))*16777619u;}};
struct ScanFixture {
    std::unique_ptr<CityModel> city=std::make_unique<CityModel>();std::unique_ptr<SimulationState> state=std::make_unique<SimulationState>();
    Random random;EntityCreationRuntime vehicles;DirtyRedrawRuntime runtime;std::vector<GrowthScanInput> starts;
    explicit ScanFixture(unsigned p){
        const int extra[][2]={{4,9},{17,29},{124,127},{127,124},{128,0},{0,128},{255,255},{32767,127}};
        if(p<48)starts.push_back({static_cast<std::int16_t>(p%16/4),static_cast<std::int16_t>(p%4)});
        else if(p<56)starts.push_back({static_cast<std::int16_t>(extra[p-48][0]),static_cast<std::int16_t>(extra[p-48][1])});
        else if(p==56)for(unsigned i=0;i<16;++i)starts.push_back({static_cast<std::int16_t>(i/4),static_cast<std::int16_t>(i%4)});
        else if(p<67)starts.push_back({128,0});else if(p<83)starts.push_back({static_cast<std::int16_t>((p-67)/4),static_cast<std::int16_t>((p-67)%4)});else starts.push_back({0,0});
        const unsigned seeds[]={0,20057,30091,0xdeadbeef},feedback[]={64,2,0x8000,0x1234},counts[]={0,1,65535,32767,32768},population[]={0,2499,2500,2501,0xffffffff};
        random=Random({7,p>=83?0:seeds[p%4],static_cast<std::uint16_t>(p>=83?64:feedback[p%4])});state->controls.rotation=p%4;state->census.population=population[p%5];
        city->xund.emplace();const unsigned ids[]={0,5,0x1d,0x2c,0x49,0x51,0x6a,0xff,0x3f,0x4d,0x6c,0x60};
        for(unsigned x=0;x<128;++x)for(unsigned y=0;y<128;++y){const unsigned i=x*128+y,k=(x*13+y*7+p)%12;city->xbld[i]=static_cast<std::uint8_t>(p>=16?ids[k]:(x+y+p)%29);city->xbit[i]=static_cast<std::uint8_t>(i*19+p*41);city->xzon[i]=static_cast<std::uint8_t>(((x+y+p)%16)<<4);if(p>=16&&(x*3+y+p)%7==0){city->xzon[i]|=static_cast<std::uint8_t>(10+(x+y)%6);(*city->xund)[i]=static_cast<std::uint8_t>(1+(x*7+y)%15);}}
        for(unsigned i=0;i<256;++i)state->buildingTileCounts[i]=static_cast<std::int16_t>(i==0?0x8000:i==5?0x7fff:i==6?0xffff:(0x7ff0+i*257)&65535);state->buildingTileCounts[0xf7]=static_cast<std::int16_t>(counts[p%5]);for(unsigned i=0;i<16;++i)state->census.sectorCounts[i]=static_cast<std::uint16_t>(0xffff+i);
        const unsigned gates[][2]={{0,0},{1,2499},{1,2500},{1,2501},{65535,0xffffffff},{32767,81917500},{32768,0xffffffff},{65535,0xfffff63c},{65535,0x80000000},{65535,0xfffff63d}};
        if(p>=57&&p<67){state->buildingTileCounts[0xf7]=static_cast<std::int16_t>(gates[p-57][0]);state->census.population=gates[p-57][1];}
        for(unsigned a=0;a<16;++a)state->accounts[a].rate=a==12||p<32?100:0;
        if(p>=67&&p<83){const int account[]={10,11,13,14},rates[][4]={{0,100,37,80},{100,0,80,37},{37,80,0,100},{80,37,100,0}};for(unsigned i=0;i<4;++i)state->accounts[account[i]].rate=rates[i][(p-67)%4];}
        if(p>=83){city->xbld.fill(0);city->xzon.fill(0);city->xund->fill(0);const unsigned ids2[]={0x1d,0x2c,0x49,0},account[]={10,13,11,14};city->xbld[0]=static_cast<std::uint8_t>(ids2[p-83]);city->xzon[0]=p==86?10:0;(*city->xund)[0]=1;for(unsigned a=0;a<16;++a)state->accounts[a].rate=a==account[p-83]?0:100;}
        state->weather.supportB=255;runtime.dirty={11,22,33,44};
    }
};
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL native scan:%d profile%u: %s (%s)\n",__LINE__,profile,#c,error.c_str());return 1;}}while(0)
int GrowthScanNative(){
    static_assert(std::size(growthScanExpected)==87);
    for(unsigned profile=0;profile<87;++profile){ScanFixture f(profile);std::string error;std::vector<std::array<unsigned,3>> contexts;std::vector<std::array<unsigned,4>> visits;
        for(const auto input:f.starts){auto op=GrowthScanOperation::Begin(*f.city,*f.state,f.random,f.vehicles,f.runtime,input,{0x2002000,false},std::array<std::uint16_t,4>{0x10,0x20,0x40,0x80},error);CHECK(op);const auto context=op->Context();contexts.push_back({context.cornerMask,context.f7Gate,context.receiver.receiverToken});const auto initial=f.city->xbld;const auto seed=f.random.State();unsigned count=0;
            while(op->Stage()!=GrowthScanStage::Complete){CHECK(count<1024&&op->Stage()==GrowthScanStage::Ready);const auto p=*op->Current();const auto& city=std::as_const(*op).City();const auto i=p[0]*128+p[1];visits.push_back({static_cast<unsigned>(p[0]),static_cast<unsigned>(p[1]),city.xbld[i],city.xzon[i]});GrowthScanTileEffects effects;CHECK(op->Advance({}, {},effects,error));CHECK(!effects.military&&!effects.port);CHECK(f.city->xbld==initial&&f.random.State().crt==seed.crt&&f.random.State().feedback==seed.feedback);++count;}
            CHECK(op->Summary().tiles==count&&op->Commit(*f.city,*f.state,f.random,f.vehicles,f.runtime,error));CHECK(f.random.State().game==7&&f.runtime.dirty.top==-1000);
        }
        ScanHash h;for(const auto* plane:{&f.city->xbld,&f.city->xbit,&f.city->xzon,&*f.city->xund})for(auto n:*plane)h.Add(n,1);for(auto n:f.state->buildingTileCounts)h.Add(static_cast<std::uint16_t>(n),2);for(auto n:f.state->census.sectorCounts)h.Add(n,2);h.Add(f.state->support.native004B301C,2);for(auto n:{f.runtime.dirty.left,f.runtime.dirty.top,f.runtime.dirty.right,f.runtime.dirty.bottom})h.Add(n,4);h.Add(f.random.State().crt,4);h.Add(f.random.State().feedback,4);h.Add(static_cast<unsigned>(contexts.size()),4);for(const auto& c:contexts){h.Add(c[0],2);h.Add(c[1],4);h.Add(c[2],4);}h.Add(static_cast<unsigned>(visits.size()),4);for(const auto& v:visits){h.Add(v[0],2);h.Add(v[1],2);h.Add(v[2],1);h.Add(v[3],1);}
        if(h.value!=growthScanExpected[profile]){std::fprintf(stderr,"native scan%u expected%08X actual%08X\n",profile,growthScanExpected[profile],h.value);return 1;}
    }return 0;
}
