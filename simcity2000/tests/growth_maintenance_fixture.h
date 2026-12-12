#pragma once
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "sim/GrowthMaintenance.h"
#include <memory>
using namespace sc2k::sim;
struct GrowthMaintenanceCase {
    int x=0,y=0;unsigned building=0x51,zone=0,under=1,feedback=0,seed=0,weather=0,count=0;int rate=0;bool highway=false;
    explicit GrowthMaintenanceCase(unsigned c){
        const unsigned v=c%24;const int xy[][2]={{16,28},{17,29},{0,0},{127,127},{126,127},{127,126},{0,127},{127,0}},rates[]={0,100,0,0x10064,65535,32767,32768,-32769,-100,0,1,38,39,49,50,255,256,304,305,0,0,0,0,100};
        const unsigned waters[]={0,1,49,50,99,100,254,255},counts[]={0,1,65535,32768},eligible[]={1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,31,32,34,35};
        x=xy[v%8][0];y=xy[v%8][1];rate=rates[v];weather=waters[v%8];count=counts[c%4];feedback=v==1||v==3||v==20||v==23?64:v==2||v==19?2:v==21?0x8000:0;seed=v==9||v==10?20057:v==11||v==12?30091:0;
        if(c<336){const auto i=c/24;building=i<12?0x51+i:0x6a+i-12;zone=(v%16)<<4;}
        else if(c<592){building=c*17%256;zone=0xba;under=c-336;rate=0;feedback=seed=0;}
        else if(c<1048){building=c*29%256;zone=((v%16)<<4)|(10+v%6);under=eligible[(c-592)/24];}
        else if(c<1560){const auto q=c-1048;weather=q/2;building=q%2?0x51:0x6b;zone=0xf0;rate=int(weather+38+q%2);feedback=seed=0;}
        else if(c<1608){const auto q=c-1560;const unsigned kinds[]={0,255,0x51,0xc9,0x3f,0xe3,0x70,0},pipes[]={0,1,15,16,31,33,35,255};building=kinds[q%8];zone=((q%16)<<4)|(10+q/8);under=pipes[q%8];rate=0;feedback=seed=0;}
        else if(c<2120){const auto q=c-1608;weather=q/2;building=q%2?0x6a:0x58;zone=0xa0;rate=int(weather+17+q%2);feedback=0;seed=30091;}
        else{const auto q=c-2120,k=q%4;const int rates2[]={67,68,39,0};building=c*13%256;zone=((v%16)<<4)|(10+v%6);under=eligible[q/4];rate=rates2[k];weather=0;feedback=k==3?64:0;seed=k<2?30091:0;}
        highway=c<336||(c>=1048&&c<1560)||(c>=1608&&c<2120);
    }
};
struct GrowthMaintenanceFixture {
    GrowthMaintenanceCase f;std::unique_ptr<CityModel> city=std::make_unique<CityModel>();std::unique_ptr<SimulationState> state=std::make_unique<SimulationState>();Random random;DirtyRedrawRuntime runtime;
    explicit GrowthMaintenanceFixture(unsigned c):f(c),random({7,f.seed,static_cast<std::uint16_t>(f.feedback)}){
        city->xbit.fill(0xa5);city->xzon.fill(0xf7);city->xund.emplace();city->xund->fill(0xd3);const auto root=f.x*128+f.y;city->xbld[root]=static_cast<std::uint8_t>(f.building);city->xzon[root]=static_cast<std::uint8_t>(f.zone);(*city->xund)[root]=static_cast<std::uint8_t>(f.under);
        state->support.native004B301C=static_cast<std::uint16_t>(f.count);state->weather.supportB=static_cast<std::uint8_t>(f.weather);
        for(auto& a:state->accounts)a.rate=(f.rate&65535)==100?0:100;state->accounts[f.highway?12:14].rate=f.rate;state->buildingTileCounts[0xf7]=1;runtime.dirty={11,22,33,44};runtime.shadowMode=0xdeadbeef;
    }
};
struct GrowthMaintenanceHash {unsigned value=2166136261u;void Add(unsigned n,unsigned bytes){for(unsigned i=0;i<bytes;++i)value=(value^((n>>(8*i))&255))*16777619u;}};
