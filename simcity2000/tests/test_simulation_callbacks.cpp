#include "sim/SimulationCallbacks.h"
#include "sim/Random.h"
#include <cstdio>

#define CHECK(c) do {if(!(c)){std::fprintf(stderr,"FAIL simulation callbacks:%d: %s\n",__LINE__,#c);return 1;}}while(0)
int main()
{
    using namespace sc2k::sim;
    const int speeds[]={-32768,-1,0,1,2,3,4,5,32767};
    const unsigned states[]={0,1,0xffffffff};
    const unsigned seeds[]={0,1,0xffffffff,0x80000000,12345,0xf01bf641,
        14785,10199,2634,341,13374,10111,7132,253,11522,21468,1664,694,
        10640,7661,4398,2105,11081,9866,1223};
    unsigned hash=2166136261u,count=0;
    const auto word=[&](unsigned value){for(unsigned i=0;i<4;++i){hash=(hash^(value&255u))*16777619u;value>>=8;}};
    for(int speed:speeds)for(unsigned status:states)for(unsigned seed:seeds){
        Random r({0x12345678,seed,0x4567});
        const auto returned=Phase21MusicCallback(r,static_cast<std::int16_t>(speed),status);
        word(r.State().crt);word(status);word(returned);++count;
        // Independent streams must remain untouched by music selection.
        CHECK(r.State().game==0x12345678);CHECK(r.State().feedback==0x4567);
    }
    CHECK(count==675);CHECK(hash==0x019b06c6u); //8,100 original numeric output bytes.
    std::printf("simulation callback tests passed\n");return 0;
}
