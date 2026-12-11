#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Water.h"

#include <cstdio>
#include <memory>
#include <string>

#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr,"FAIL water:%d: %s\n",__LINE__,#condition); return 1; } } while (0)

namespace {
using namespace sc2k::sim;

void Fixture(CityModel& city, SimulationState& state, const std::string& name)
{
    city.xbit.fill(0x9b);
    city.xund.emplace();
    state.waterLevel = 4; state.weather.supportC = 15;
    const auto tile = [&](int x,int y,int id=0x70,int bits=0xba) {
        const auto i=x*128+y;
        city.xbld[i]=static_cast<std::uint8_t>(id);
        city.xbit[i]=static_cast<std::uint8_t>(bits);
        (*city.xund)[i]=(bits&0x20) ? 0x10 : 0;
    };
    const auto sample = [&](int x,int y,int kind) {
        auto& flags=city.xbit[x*128+y]; flags=static_cast<std::uint8_t>((flags&0xfa)|kind);
    };
    if (name=="no-source") { tile(64,64); return; }
    if (name=="no-source-tank") { tile(64,64,0xeb,0xfa); tile(64,65); return; }
    if (name.substr(0,9)=="rotation-" || name=="invalid-rotation") {
        for (int x=40;x<=60;++x) { tile(x,30);tile(x,70); }
        for (int y=30;y<=70;++y) { tile(40,y);tile(60,y); }
        tile(40,30,0xdc,0xfa);tile(40,70,0xdc,0xfa);
        tile(60,30,0xdc,0xfa);tile(60,70,0xdc,0xfa);
        state.waterLevel=0;state.weather.supportC=2;
        state.controls.rotation=name=="invalid-rotation" ? 0xffff : name.back()-'0'; return;
    }
    if (name=="tank-stored" || name=="tank-unpowered") {
        for(int y=10;y<=121;++y) tile(64,y);
        tile(64,64,0xdc,0xfa);tile(64,65,0xeb,name=="tank-stored" ? 0xfa : 0xba);
        state.waterLevel=0;state.weather.supportC=0;return;
    }
    if (name.substr(0,7)=="refill-") {
        tile(64,64,0xdc,0xfa);tile(64,65,0xeb,name=="refill-unpowered" ? 0xaa : 0xea);
        state.waterLevel=0;state.weather.supportC=name=="refill-49" ? 98 : 100;return;
    }
    if (name=="multi-tank") {
        tile(64,64,0xdc,0xfa);tile(64,65,0xeb,0xea);tile(65,64,0xeb,0xea);tile(64,66,0xeb,0xfa);
        state.weather.supportC=255;return;
    }
    if (name=="multi-source") {
        for(int y=20;y<=100;++y) tile(50,y);
        tile(50,20,0xdc,0xfa);tile(50,100,0xdc,0xfa);
        state.waterLevel=0;state.weather.supportC=2;return;
    }
    if (name=="loop") {
        for(int x=64;x<=68;++x) {tile(x,64);tile(x,68);}
        for(int y=64;y<=68;++y) {tile(64,y);tile(68,y);}
        tile(64,64,0xdc,0xfa);tile(66,66);return;
    }
    if (name=="edges") {
        for(int n=0;n<16;++n) {tile(0,n);tile(n,0);}
        tile(0,0,0xdc,0xfa);tile(0,127);tile(127,0);return;
    }
    if (name=="negative-cancel") {
        for(int y=30;y<=50;++y) tile(30,y);
        for(int y=90;y<=100;++y) tile(90,y);
        tile(30,30,0xdc,0xfa);tile(90,90,0xfa,0xfa);sample(89,89,5);
        state.waterLevel=-1;state.weather.supportC=0;return;
    }
    if (name=="dense-ring" || name=="sparse-wall-ring") {
        for(int x=0;x<128;++x) for(int y=0;y<128;++y)
            tile(x,y,0x70,name=="sparse-wall-ring" && (x+2*y)%7==0 ? 0x9a : 0xba);
        tile(64,64,0xdc,0xfa);return;
    }
    if (name=="pipe-only" || name=="pipe-tail") {
        for(int y=64;y<=74;++y) tile(64,y,0);
        tile(64,64,0xdc,0xfa);if(name=="pipe-tail") tile(64,67);return;
    }
    for(int y=54;y<=74;++y) tile(64,y);
    tile(64,64,0xdc,0xfa);
    if(name=="dry-pump") {state.waterLevel=0;state.weather.supportC=0;}
    else if(name=="unpowered-pump") city.xbit[64*128+64]&=0xbf;
    else if(name=="no-pipe-source") city.xbit[64*128+64]&=0xdf;
    else if(name=="unpowered-member-pump" || name=="unpowered-member-desal") {
        tile(64,65,name=="unpowered-member-pump" ? 0xdc : 0xfa,0xba);
        if(name=="unpowered-member-desal") for(int y=64;y<=66;++y) sample(63,y,5);
    }
    else if(name=="no-pipe-member") {tile(64,65,0xdc,0xda);(*city.xund)[64*128+65]=0x10;}
    else if(name=="shortfall") {state.waterLevel=0;state.weather.supportC=4;}
    else if(name=="fresh-source" || name=="salt-pump" || name=="desal-salt" || name=="desal-fresh") {
        state.waterLevel=0;state.weather.supportC=0;
        if(name.substr(0,6)=="desal-") tile(64,64,0xfa,0xfa);
        for(int y=63;y<=65;++y) sample(63,y,name=="salt-pump" || name=="desal-salt" ? 5 : 4);
    }
    else if(name=="desal-dry") {tile(64,64,0xfa,0xfa);state.waterLevel=31;state.weather.supportC=255;}
    else if(name=="disconnected") city.xbit[64*128+67]&=0xdf;
    else if(name=="xbit-only") city.xund->fill(0);
    else if(name=="xund-only") for(auto& flags:city.xbit) flags&=0xdf;
    else if(name=="water-not-power") for(auto& flags:city.xbit) flags&=0x7f;
    else if(name=="tank-isolated") tile(80,80,0xeb,0xda);
    else if(name=="f4-powered" || name=="f4-unpowered") {
        state.waterLevel=0;state.weather.supportC=0;state.buildingTileCounts[0xf4]=4;
        for(int x=64;x<=65;++x) for(int y=65;y<=66;++y) tile(x,y,0xf4,name=="f4-powered" ? 0xfa : 0xba);
    }
    else if(name.substr(0,9)=="count-f4-") {
        const auto suffix=name.substr(9);
        state.buildingTileCounts[0xf4]=suffix=="3" ? 3 : suffix=="4" ? 4 : suffix=="minus3" ? -3 : suffix=="minus4" ? -4 : -32768;
    }
    else if(name=="level-negative" || name=="level-minimum") {
        state.waterLevel=name=="level-negative" ? -1 : -32768;state.weather.supportC=0;
    }
}

std::uint32_t Hash(const WaterResult& result,const CityModel& city)
{
    std::uint32_t hash=2166136261u;
    const auto byte=[&](unsigned value) {hash=(hash^(value&255u))*16777619u;};
    for(auto value:{result.rawSupply,result.nativeMetric}) for(int n=0;n<4;++n) {byte(value);value>>=8;}
    byte(result.capacityPredicate);byte(result.capacityPredicate>>8);
    for(auto flags:city.xbit) byte(flags);
    return hash;
}
}

int main()
{
    struct Reference {const char* name;std::uint32_t hash;};
    // Literal original-executable observations; no original assets needed at test time.
    const Reference references[] = {
        {"no-source",0x62cc7c21u},
        {"no-source-tank",0x2f7383aeu},
        {"dry-pump",0x120bb3cdu},
        {"unpowered-pump",0xebdb617du},
        {"no-pipe-source",0xd6c6379du},
        {"sufficient",0x7a004141u},
        {"shortfall",0xe57ae67eu},
        {"fresh-source",0xc661a6b5u},
        {"salt-pump",0xb3338c41u},
        {"desal-salt",0x39dd8629u},
        {"desal-fresh",0xa181b8d4u},
        {"desal-dry",0x120bb3cdu},
        {"disconnected",0x6af0aae7u},
        {"xbit-only",0x7a004141u},
        {"xund-only",0xd7930c1du},
        {"water-not-power",0x17368141u},
        {"pipe-only",0x98798220u},
        {"pipe-tail",0xbb62c46eu},
        {"rotation-0",0x52e24bcdu},
        {"rotation-1",0x53a86d8du},
        {"rotation-2",0x596ec6cdu},
        {"rotation-3",0x1b070b8du},
        {"invalid-rotation",0xe7d895a0u},
        {"tank-stored",0x85129f6du},
        {"tank-unpowered",0x2316c02du},
        {"tank-isolated",0xe9b83750u},
        {"refill-49",0x75666517u},
        {"refill-50",0x1b70a93cu},
        {"refill-unpowered",0x068b622cu},
        {"multi-tank",0x794bf58du},
        {"multi-source",0x6da43fc2u},
        {"loop",0xff055b00u},
        {"edges",0xfd7c920du},
        {"f4-powered",0xe0a75563u},
        {"f4-unpowered",0xcc67a5e3u},
        {"count-f4-3",0x7a004141u},
        {"count-f4-4",0xf1f954c8u},
        {"count-f4-minus3",0x7a004141u},
        {"count-f4-minus4",0xf1f954c8u},
        {"count-f4-min",0xf1f954c8u},
        {"level-negative",0x28874e70u},
        {"level-minimum",0xd3d60420u},
        {"negative-cancel",0x59cff81cu},
        {"dense-ring",0x4b60c96au},
        {"sparse-wall-ring",0xfd5c110au},
        {"unpowered-member-pump",0x4c61ee35u},
        {"unpowered-member-desal",0x8cd13529u},
        {"no-pipe-member",0x19208ea6u},
    };    for(const auto& reference:references) {
        auto city=std::make_unique<CityModel>();SimulationState state;
        Fixture(*city,state,reference.name);
        const auto before=std::make_unique<CityModel>(*city);
        const auto result=RebuildWater(*city,state);
        if(Hash(result,*city)!=reference.hash) {std::fprintf(stderr,"case %s hash %08X\n",reference.name,Hash(result,*city));return 1;}
        CHECK(city->xbld==before->xbld && city->altm==before->altm && city->xund==before->xund && city->misc==before->misc);
        for(std::size_t n=0;n<city->xbit.size();++n) CHECK(((city->xbit[n]^before->xbit[n])&0xe7)==0);
    }
    std::printf("water native reference tests passed\n");return 0;
}
