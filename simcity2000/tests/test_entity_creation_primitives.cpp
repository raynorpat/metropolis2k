#include "sim/EntityCreation.h"
#include "entity_primitives_expected.h"
#include <cstdio>
using namespace sc2k::sim;
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL entity primitives:%d: %s\n",__LINE__,#c);return 1;}}while(0)
int main()
{
    for(unsigned test=0;test<42;++test){
        std::array<std::uint8_t,kXthgSize> records{};
        for(unsigned i=0;i<records.size();++i)records[i]=static_cast<std::uint8_t>(i*37+test*11);
        if(test==40)records.fill(0);
        const std::uint8_t kinds[]={1,0x7f,0x80,0xfe,0xff};
        for(unsigned i=0;i<40;++i)records[i*12]=kinds[(i+test)%5];
        if(test<40)records[test*12]=0;
        if(test==41)records[0]=records[12]=records[22*12]=records[39*12]=0;
        const auto before=records;
        CHECK(FindFreeEntitySlot(records)==entitySlotReferences[test]);
        CHECK(records==before);
    }
    for(const auto& reference:entityHeadingReferences){
        unsigned hash=2166136261u;
        for(const auto dx:entityDeltas)for(const auto dy:entityDeltas){
            const auto word=[](int value){const auto raw=static_cast<std::uint16_t>(value);return static_cast<std::int16_t>(raw<32768?int(raw):int(raw)-65536);};
            const auto heading=EntityHeading(reference.x,reference.y,word(int(reference.x)+dx),word(int(reference.y)+dy));
            CHECK(heading<8);hash=(hash^heading)*16777619u;
        }
        CHECK(hash==reference.hash);
    }
    CHECK(EntityHeading(17,29,17,29)==3);
    CHECK(EntityHeading(0,0,1,0)==2);
    CHECK(EntityHeading(0,0,1,1)==3);
    CHECK(EntityHeading(0,0,1,2)==3);
    CHECK(EntityHeading(0,0,1,3)==4);
    CHECK(EntityHeading(0,0,-32768,0)==4);
    CHECK(EntityHeading(0,0,0,-32768)==2);
    CHECK(EntityHeading(0,0,-32768,-32768)==0);
    std::puts("Entity creation primitives: native allocation and heading cases pass");
}
