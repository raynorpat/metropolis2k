#include "sim/Growth.h"
#include "sim/CityModel.h"
#include "growth_access_expected.h"
#include <cstdio>
#include <memory>
using namespace sc2k::sim;
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL growth access:%d: %s\n",__LINE__,#c);return 1;}}while(0)
int main()
{
    auto city=std::make_unique<CityModel>();unsigned profile=0;
    for(auto x:growthAccessCoordinates)for(auto y:growthAccessCoordinates){
        unsigned hash=2166136261u;
        for(unsigned fill:{0u,0xbfu})for(unsigned position=0;position<26;++position){
            city->xbit.fill(static_cast<std::uint8_t>(fill));
            if(position<25){
                const int px=x+int(position/5)-2,py=y+int(position%5)-2;
                if(px>=0&&px<128&&py>=0&&py<128)city->xbit[px*128+py]|=0x40;
            }
            hash=(hash^unsigned(HasGrowthPowerAccess(*city,x,y)))*16777619u;
        }
        if(hash!=growthAccessHashes[profile]){std::fprintf(stderr,"native mismatch at%d,%d\n",int(x),int(y));return 1;}
        ++profile;
    }
    CHECK(profile==169);
    // Native negative-direction gates deliberately exclude x/y1 -> neighbour0.
    // Positive directions can enter the map from a signed center of-1.
    city->xbit.fill(0);city->xbit[0*128+63]=0x40;
    CHECK(!HasGrowthPowerAccess(*city,1,63));CHECK(HasGrowthPowerAccess(*city,-1,63));
    city->xbit.fill(0);city->xbit[63*128+0]=0x40;
    CHECK(!HasGrowthPowerAccess(*city,63,1));CHECK(HasGrowthPowerAccess(*city,63,-1));
    for(const auto& row:growthTransportReferences){
        unsigned hash=2166136261u;
        for(unsigned position=0;position<50;++position){
            city->xbld.fill(0);
            if(position<49){
                const auto word=[](int value){const unsigned raw=static_cast<unsigned>(value)&65535u;return raw<32768u?int(raw):int(raw)-65536;};
                const int px=word(row.x+int(position/7)-3),py=word(row.y+int(position%7)-3);
                if(px>=0&&px<128&&py>=0&&py<128)city->xbld[px*128+py]=static_cast<std::uint8_t>(row.tile);
            }
            hash=(hash^unsigned(HasNearbyGrowthTransport(*city,row.x,row.y)))*16777619u;
        }
        if(hash!=row.hash){std::fprintf(stderr,"transport native mismatch at%d,%d tile%u\n",int(row.x),int(row.y),row.tile);return 1;}
    }
    std::puts("growth access matches8788 power and38150 transport original cases");return 0;
}
