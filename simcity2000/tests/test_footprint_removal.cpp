#include "sim/BuildingRemoval.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "footprint_removal_expected.h"
#include <cstdio>
#include <memory>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL footprint:%d profile%u: %s\n",__LINE__,profile,#c);return 1;}}while(0)
using namespace sc2k::sim;
struct Hash
{
    unsigned value=2166136261u;
    void Add(unsigned v,unsigned size=4){for(unsigned i=0;i<size;++i)value=(value^((v>>(i*8))&255))*16777619u;}
    template<class T>void Bytes(const T& a){for(auto v:a)Add(v,1);}
    void Owners(const CityModel& c,const SimulationState& s){Bytes(c.xbld);Bytes(c.xbit);Bytes(c.xzon);Bytes(*c.xtxt);
        for(auto v:s.buildingTileCounts)Add(v,2);for(auto v:s.census.sectorCounts)Add(v,2);Bytes(*c.xmic);Bytes(*c.xthg);for(const auto& label:s.labels)Bytes(label);}
};
FootprintRemovalInput Fixture(unsigned profile,CityModel& c,SimulationState& s)
{
    FootprintRemovalInput in{17,29,1,0xc9};
    if(profile>=256)in.originalBuilding=static_cast<std::uint8_t>(profile-256);
    if(profile>=512&&profile<528)in.size=static_cast<std::uint8_t>((profile-512)%5);
    if(profile>=528){const int edge[]={-32768,-1,0,1,126,127,128,32767};const auto j=profile-528;in.x=static_cast<std::int16_t>(edge[j%8]);in.y=static_cast<std::int16_t>(edge[j/8]);in.size=4;}
    c.xtxt.emplace();c.xmic.emplace();c.xmic->fill(0xa5);c.xthg.emplace();c.xthg->fill(0x5a);s.utilities.emplace();
    for(unsigned i=0;i<16384;++i){c.xbld[i]=static_cast<std::uint8_t>(i*13+profile);c.xbit[i]=0xff;c.xzon[i]=profile&1?0xa7:0xf1;}
    for(unsigned i=0;i<256;++i){const auto bits=(0x7ff0+i*257)&65535;s.buildingTileCounts[i]=static_cast<std::int16_t>(bits<32768?int(bits):int(bits)-65536);}
    s.buildingTileCounts[0]=-32768;s.buildingTileCounts[5]=32767;s.buildingTileCounts[6]=-1;
    for(unsigned i=0;i<16;++i)s.census.sectorCounts[i]=static_cast<std::uint16_t>(0xffff+i);
    for(unsigned i=0;i<6400;++i)s.labels[i/25][i%25]=static_cast<std::uint8_t>(i*17+3);
    s.native004B2FF0=profile&1?0:65535;s.utilities->markedTransportTiles=profile&1?65535:0;
    for(int dx=0;dx<in.size;++dx)for(int dy=0;dy<in.size;++dy){const int x=in.x+dx,y=in.y-dy;
        if(x<0||x>=128||y<0||y>=128)continue;const auto i=x*128+y;
        (*c.xtxt)[i]=static_cast<std::uint8_t>(profile<256?profile:profile<512?250:(profile+dx*17+dy*31));
        c.xter[i]=(profile+dx+dy)%3?0:1;
    }
    return in;
}
unsigned Output(const CityModel& c,const SimulationState& s,RandomState random,const FootprintRemovalEffects& effects)
{
    Hash h;h.Owners(c,s);h.Add(random.crt);h.Add(effects.crtDraws);h.Add(effects.tiles);h.Add(s.native004B2FF0,2);h.Add(s.utilities->markedTransportTiles,2);return h.value;
}
int main()
{
    for(unsigned profile=0;profile<592;++profile){
        auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();const auto input=Fixture(profile,*city,*state);
        Hash h;for(auto v:{int(input.x),int(input.y),int(input.size),int(input.originalBuilding)})h.Add(v,2);
        h.Add(profile+1);h.Add(state->native004B2FF0,2);h.Add(state->utilities->markedTransportTiles,2);h.Owners(*city,*state);h.Bytes(city->xter);
        CHECK(h.value==footprintRemovalExpected[profile][0]);
        Random random({7,profile+1,9});FootprintRemovalEffects effects;std::string error;
        CHECK(RemoveFootprintTiles(*city,*state,random,input,effects,error));
        CHECK(Output(*city,*state,random.State(),effects)==footprintRemovalExpected[profile][1]);
        CHECK(random.State().game==7&&random.State().feedback==9);
    }
    unsigned profile=512;auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();auto input=Fixture(profile,*city,*state);
    Random random({7,11,9});FootprintRemovalEffects effects{999,888};std::string error;input.size=5;
    const auto old=Output(*city,*state,random.State(),effects);
    CHECK(!RemoveFootprintTiles(*city,*state,random,input,effects,error));CHECK(Output(*city,*state,random.State(),effects)==old);
    // Third-tile failure follows both count channels, labels/XMIC and an FA counter.
    for(unsigned root:{0xc9u,0x1du}){
        city=std::make_unique<CityModel>();state=std::make_unique<SimulationState>();Fixture(profile,*city,*state);
        input={17,29,2,static_cast<std::uint8_t>(root)};city->xzon[17*128+29]=7;
        (*city->xtxt)[17*128+29]=61;(*city->xtxt)[17*128+28]=250;(*city->xtxt)[18*128+29]=201;city->xthg.reset();
        const auto before=std::make_unique<CityModel>(*city);const auto counts=state->buildingTileCounts;
        const auto labels=state->labels;const auto sectors=state->census.sectorCounts;
        const auto connections=state->native004B2FF0,marked=state->utilities->markedTransportTiles;
        CHECK(!RemoveFootprintTiles(*city,*state,random,input,effects,error));
        CHECK(city->xbld==before->xbld&&city->xbit==before->xbit&&city->xzon==before->xzon&&city->xtxt==before->xtxt);
        CHECK(city->xmic==before->xmic&&city->xthg==before->xthg&&state->labels==labels);
        CHECK(state->buildingTileCounts==counts&&state->census.sectorCounts==sectors);
        CHECK(state->native004B2FF0==connections&&state->utilities&&state->utilities->markedTransportTiles==marked);
        CHECK(random.State().crt==11&&random.State().game==7&&random.State().feedback==9&&effects.crtDraws==999&&effects.tiles==888);
    }
    // A wholly clipped footprint needs none of the optional metadata owners.
    city->xtxt.reset();city->xmic.reset();state->utilities.reset();input={-32768,32767,4,0xc9};
    CHECK(RemoveFootprintTiles(*city,*state,random,input,effects,error));CHECK(effects.tiles==0&&effects.crtDraws==0&&random.State().crt==11);
    return 0;
}
