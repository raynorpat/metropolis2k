#include "sim/ViewportTraversal.h"
#include "sim/CityModel.h"
#include <array>
#include <cstdio>
#include <memory>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL surface tile:%d: %s\n",__LINE__,#c);return 1;}}while(0)
using namespace sc2k::sim;
unsigned Fingerprint(const SurfaceTilePrefix& prefix)
{
    unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n){for(unsigned i=0;i<n;++i)h=(h^((v>>(i*8))&255))*16777619u;};
    add(prefix.reachedBody,1);add(static_cast<unsigned>(prefix.baseY),2);add(static_cast<unsigned>(prefix.walls.size()),4);
    for(const auto& w:prefix.walls){add(w.sprite,2);add(static_cast<unsigned>(w.x),2);add(static_cast<unsigned>(w.y),2);}return h;
}
int main()
{
    // Original native input rows: x,y,sx,sy,altm,terrain,building,flags,wallHeight,top,bottom.
    const int fixtures[32][11]={
        {3,4,12,80,262,15,0,0,9,-100,200},
        {3,4,12,80,262,16,0,0,9,-100,200},
        {127,4,12,80,262,16,0,4,9,-100,200},
        {4,127,12,80,262,16,112,4,9,-100,200},
        {127,127,32767,-32768,65535,15,255,4,65535,-32768,32767},
        {127,127,-32768,32767,1023,16,111,4,65535,-32768,32767},
        {127,4,0,0,0,0,0,4,65535,0,0},
        {127,4,0,-32768,1,0,112,0,1,32767,-32768},
        {4,127,0,32767,992,16,112,4,0,-32768,32767},
        {127,4,0,0,33,15,112,4,0,0,0},
        {127,4,0,0,31,16,112,4,0,-1000,1000},
        {127,4,0,0,992,16,112,0,0,-1000,1000},
        {3,4,0,100,5,15,111,0,0,84,84},
        {3,4,0,100,5,15,111,0,0,85,85},
        {3,4,0,100,5,15,111,0,0,86,86},
        {3,4,0,100,5,15,112,0,0,84,84},
        {3,4,0,100,5,15,112,0,0,85,85},
        {3,4,0,100,5,15,112,0,0,86,86},
        {3,4,0,100,5,15,111,0,0,69,69},
        {3,4,0,100,5,15,111,0,0,70,70},
        {3,4,0,100,5,15,111,0,0,71,71},
        {3,4,0,100,5,15,112,0,0,69,69},
        {3,4,0,100,5,15,112,0,0,70,70},
        {3,4,0,100,5,15,112,0,0,71,71},
        {3,4,0,100,5,15,111,0,0,39,39},
        {3,4,0,100,5,15,111,0,0,40,40},
        {3,4,0,100,5,15,111,0,0,41,41},
        {3,4,0,100,5,15,112,0,0,39,39},
        {3,4,0,100,5,15,112,0,0,40,40},
        {3,4,0,100,5,15,112,0,0,41,41},
        {127,4,0,100,4,15,112,0,0,94,100},
        {4,127,0,100,4,15,112,0,0,80,98},
    };
    const unsigned expected[3][32]={
        {0x8697EE22u,0x7F43DE14u,0x09DCE040u,0x09DCE040u,0x59B14AF5u,0x70CA5B1Du,0x11D51F2Cu,0xDC5F10D4u,0x3813A0F4u,0x88BB2F54u,0xF7E3570Eu,0x2096AD86u,0xF7B0B511u,0xF7B0B511u,0x462A7C27u,0xF7B0B511u,0xF7B0B511u,0xF7B0B511u,0xF7B0B511u,0xF7B0B511u,0xF7B0B511u,0xF7B0B511u,0xF7B0B511u,0xF7B0B511u,0xF7B0B511u,0xF7B0B511u,0xF7B0B511u,0xF7B0B511u,0xF7B0B511u,0xF7B0B511u,0x8C14EFFAu,0x843960B1u},
        {0xC88C7EA0u,0x9C941E4Cu,0x37C14CB4u,0x37C14CB4u,0xC850F521u,0xE371FE95u,0x11D51F2Cu,0x012D68F7u,0x07FF6194u,0xAD898777u,0xF903BDA5u,0x5B5541C3u,0x462A7C27u,0x462A7C27u,0x462A7C27u,0x2EA72D7Au,0x2EA72D7Au,0x2EA72D7Au,0x2EA72D7Au,0x2EA72D7Au,0x462A7C27u,0x2EA72D7Au,0x2EA72D7Au,0x2EA72D7Au,0x2EA72D7Au,0x2EA72D7Au,0x2EA72D7Au,0x2EA72D7Au,0x2EA72D7Au,0x2EA72D7Au,0x5FD76B6Cu,0x55FE8E0Bu},
        {0x2F255F64u,0xF920F3A1u,0x46EAC3BDu,0x46EAC3BDu,0x78F1ABC4u,0xF2FC8D80u,0x11D51F2Cu,0x00300B05u,0x6710BCD4u,0xAC8C2985u,0x838E2051u,0x2CCAB67Au,0x462A7C27u,0x462A7C27u,0x462A7C27u,0xB9E45E84u,0xB9E45E84u,0xB9E45E84u,0x462A7C27u,0x462A7C27u,0x462A7C27u,0xB9E45E84u,0xB9E45E84u,0xB9E45E84u,0xB9E45E84u,0xB9E45E84u,0x462A7C27u,0xB9E45E84u,0xB9E45E84u,0xB9E45E84u,0x462A7C27u,0x9D5F763Fu},
    };
    auto city=std::make_unique<CityModel>();SurfaceTilePrefix output;std::string error;
    for(unsigned z=0;z<3;++z)for(unsigned c=0;c<32;++c){const auto& f=fixtures[c];const auto index=f[0]*128+f[1];
        city->altm[index]=static_cast<std::uint16_t>(f[4]);city->xter[index]=static_cast<std::uint8_t>(f[5]);city->xbld[index]=static_cast<std::uint8_t>(f[6]);city->xbit[index]=static_cast<std::uint8_t>(f[7]);
        const SurfaceTileVisit visit{static_cast<std::int16_t>(f[2]),static_cast<std::int16_t>(f[3]),static_cast<std::uint8_t>(f[0]),static_cast<std::uint8_t>(f[1])};
        std::vector<MarkerSpriteMetrics> metrics(1500,MarkerSpriteMetrics{0,0,false});metrics[269+z*500]={static_cast<std::uint16_t>(f[8]),0,true};
        CHECK(EvaluateSurfaceTilePrefix(*city,z,visit,{0,f[9],0,f[10]},metrics,output,error));CHECK(error.empty());CHECK(Fingerprint(output)==expected[z][c]);for(const auto& wall:output.walls)CHECK(!wall.flip);
    }
    const SurfaceTileVisit interior{0,0,1,1},edge{0,0,127,1};
    std::vector<MarkerSpriteMetrics> missing;
    CHECK(EvaluateSurfaceTilePrefix(*city,0,interior,{},missing,output,error));
    const auto before=Fingerprint(output);
    CHECK(!EvaluateSurfaceTilePrefix(*city,0,edge,{},missing,output,error));CHECK(!error.empty()&&Fingerprint(output)==before);
    missing.resize(270,MarkerSpriteMetrics{12,24,false});
    CHECK(!EvaluateSurfaceTilePrefix(*city,0,edge,{},missing,output,error));CHECK(Fingerprint(output)==before);
    CHECK(!EvaluateSurfaceTilePrefix(*city,3,interior,{},missing,output,error));CHECK(Fingerprint(output)==before);
    auto invalid=interior;invalid.x=128;
    CHECK(!EvaluateSurfaceTilePrefix(*city,0,invalid,{},missing,output,error));CHECK(Fingerprint(output)==before);
    return 0;
}
