#include "sim/UndergroundEdits.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "underground_writer_expected.h"
#include <cstdio>
#include <memory>
#include <initializer_list>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL underground writer:%d profile%u: %s\n",__LINE__,profile,#c);return 1;}}while(0)
using namespace sc2k::sim;
struct Hash{unsigned value=2166136261u;void Add(unsigned v,unsigned n=4){for(unsigned i=0;i<n;++i)value=(value^((v>>(i*8))&255))*16777619u;}};
int main()
{
    auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();city->xund.emplace();std::string error;
    const int special[]={-32768,-32767,-257,-256,-255,-1,0,1,15,16,30,31,32,33,34,35,36,255,256,257,271,272,287,288,289,290,291,32735,32736,32765,32766,32767};
    for(unsigned profile=0;profile<1088;++profile){
        unsigned old,zone,count;int replacement;
        if(profile<1024){const auto variant=profile/256;old=profile%256;replacement=static_cast<int>(old)-(variant%2?256:0);zone=variant>=2?0xa7:0xf6;count=old%2?0:65535;}
        else{const auto j=profile-1024;const unsigned olds[]={0,1,15,16,31,32,33,34,35,255},counts[]={0,65535,32768,7};old=olds[j%10];replacement=special[j%32];zone=j/32?0xf7:0xa0;count=counts[j%4];}
        const int coordinates[][2]={{0,0},{127,127},{17,29},{42,15}};const auto x=coordinates[profile%4][0],y=coordinates[profile%4][1],index=x*128+y;
        (*city->xund)[index]=static_cast<std::uint8_t>(old);city->xzon[index]=static_cast<std::uint8_t>(zone);state->support.native004B301C=static_cast<std::uint16_t>(count);
        Hash input;input.Add(x,2);input.Add(y,2);input.Add(replacement,2);input.Add(old,1);input.Add(zone,1);input.Add(count,2);
        CHECK(input.value==undergroundWriterExpected[profile][0]);
        CHECK(ReplaceUndergroundTile(*city,*state,static_cast<std::int16_t>(x),static_cast<std::int16_t>(y),static_cast<std::int16_t>(replacement),error));
        Hash output;output.Add((*city->xund)[index],1);output.Add(state->support.native004B301C,2);CHECK(output.value==undergroundWriterExpected[profile][1]);
        CHECK(city->xzon[index]==zone&&error.empty());
    }
    unsigned profile=1088;city->xzon[0]=0;(*city->xund)[0]=0;state->support.native004B301C=65535;
    CHECK(ReplaceUndergroundTile(*city,*state,0,0,1,error));CHECK((*city->xund)[0]==1&&state->support.native004B301C==0);
    CHECK(ReplaceUndergroundTile(*city,*state,0,0,-255,error));CHECK((*city->xund)[0]==1&&state->support.native004B301C==65535);
    // Missing owners or unowned native coordinates fail before either write.
    const auto count=state->support.native004B301C;const auto before=*city->xund;
    for(int coordinate:{-32768,-1,128,32767}){
        CHECK(!ReplaceUndergroundTile(*city,*state,static_cast<std::int16_t>(coordinate),0,0,error));
        CHECK(!ReplaceUndergroundTile(*city,*state,0,static_cast<std::int16_t>(coordinate),0,error));
        CHECK(*city->xund==before&&state->support.native004B301C==count);
    }
    city->xund.reset();CHECK(!ReplaceUndergroundTile(*city,*state,0,0,0,error));CHECK(!city->xund&&state->support.native004B301C==count);
    return 0;
}
