#include "sim/GrowthMetadata.h"
#include "sim/CityModel.h"
#include "sim/Random.h"
#include "growth_metadata_expected.h"
#include <memory>
#include <cstdio>
using namespace sc2k::sim;
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL growth metadata:%d profile%u: %s\n",__LINE__,profile,#c);return 1;}}while(0)
struct Fixture
{
    std::unique_ptr<CityModel> city=std::make_unique<CityModel>();std::int16_t x,y;std::uint16_t seed;unsigned marker,kind,bits,zone,building,v,c,p;
    explicit Fixture(unsigned profile){const unsigned q=profile/4;const int coords[][2]={{0,0},{1,1},{2,3},{17,29},{126,127},{127,126},{64,65},{63,62}};x=static_cast<std::int16_t>(coords[q%8][0]);y=static_cast<std::int16_t>(coords[q%8][1]);
        const unsigned service[]={0,0x10,0x40,0x50},seeds[]={1,64,0x8000,0xffff};seed=static_cast<std::uint16_t>(seeds[profile%4]);building=0xfb+q%4;zone=0x80;marker=51+profile*37%150;kind=0xfb+profile/7%4;bits=service[profile%4]|(q%2?0xaf:4);
        v=q/64%8*32+(profile*13&31);c=q/8%8*32+((profile*7+11)&31);p=q%8*32+((profile*19+3)&31);
        if(profile>=2048&&profile<2304)kind=profile-2048;
        else if(profile>=2304&&profile<2560)marker=profile-2304;
        else if(profile>=2560&&profile<2624)zone=(profile-2560)/4*16;
        else if(profile>=2624&&profile<2880){bits=profile-2624;v=255;c=31;p=0;}
        else if(profile>=2880){x=127;y=126;building=0xfe;kind=0xfb;marker=profile%8<4?51:200;bits=service[profile%4]|0xaf;v=255;c=31;p=0;}
        city->xtxt.emplace();city->xmic.emplace();city->xval.emplace();city->xcrm.emplace();city->xplt.emplace();
        for(unsigned i=0;i<16384;++i){city->xbit[i]=static_cast<std::uint8_t>(i*19+profile*41);(*city->xtxt)[i]=static_cast<std::uint8_t>((i*7+profile)%51);}
        for(unsigned i=0;i<1200;++i)(*city->xmic)[i]=static_cast<std::uint8_t>(i*29+profile*17);
        for(unsigned i=0;i<4096;++i){(*city->xval)[i]=static_cast<std::uint8_t>(i*31+profile*3);(*city->xcrm)[i]=static_cast<std::uint8_t>(i*17+profile*7);(*city->xplt)[i]=static_cast<std::uint8_t>(i*43+profile*13);}
        const auto index=x*128+y,coarse=(x/2)*64+y/2;city->xbld[index]=static_cast<std::uint8_t>(building);city->xbit[index]=static_cast<std::uint8_t>(bits);city->xzon[index]=static_cast<std::uint8_t>(zone);(*city->xtxt)[index]=static_cast<std::uint8_t>(marker);
        (*city->xval)[coarse]=static_cast<std::uint8_t>(v);(*city->xcrm)[coarse]=static_cast<std::uint8_t>(c);(*city->xplt)[coarse]=static_cast<std::uint8_t>(p);
        if(marker>=51&&marker<=200){(*city->xmic)[(marker-51)*8]=static_cast<std::uint8_t>(kind);if(profile>=2880){const unsigned values[]={4,9,9,12};(*city->xmic)[(marker-51)*8+1]=static_cast<std::uint8_t>(values[profile%4]);}}
    }
    unsigned Snapshot(const Random& random)const{unsigned h=2166136261u;for(auto b:*city->xmic)h=(h^b)*16777619u;const auto feedback=random.State().feedback;h=(h^(feedback&255))*16777619u;return (h^(feedback>>8))*16777619u;}
};
int main()
{
    static_assert(sizeof(growthMetadataExpected)/sizeof(growthMetadataExpected[0])==2896);
    for(unsigned profile=0;profile<2896;++profile){Fixture f(profile);Random random({7,9,f.seed}),next(random.State());next.Feedback(128);std::string error="stale";
        const auto build=f.city->xbld,flags=f.city->xbit,zones=f.city->xzon;const auto text=f.city->xtxt;const auto value=f.city->xval,crime=f.city->xcrm,pollution=f.city->xplt;
        CHECK(UpdateGrowthMetadataTile(*f.city,random,f.x,f.y,error));CHECK(error.empty());CHECK(f.Snapshot(random)==growthMetadataExpected[profile]);
        CHECK(random.State().game==7&&random.State().crt==9&&random.State().feedback==next.State().feedback);
        CHECK(f.city->xbld==build&&f.city->xbit==flags&&f.city->xzon==zones&&f.city->xtxt==text&&f.city->xval==value&&f.city->xcrm==crime&&f.city->xplt==pollution);
    }
    for(unsigned profile=0;profile<5;++profile){Fixture f(0);Random random({7,9,f.seed});const auto before=f.Snapshot(random);const auto text=f.city->xtxt;const auto micro=f.city->xmic;const auto value=f.city->xval,crime=f.city->xcrm,pollution=f.city->xplt;
        if(profile==0)f.city->xtxt.reset();if(profile==1)f.city->xmic.reset();if(profile==2)f.city->xval.reset();if(profile==3)f.city->xcrm.reset();if(profile==4)f.city->xplt.reset();
        std::string error;CHECK(!UpdateGrowthMetadataTile(*f.city,random,f.x,f.y,error));CHECK(!error.empty());
        CHECK(profile==0?!f.city->xtxt:f.city->xtxt==text);CHECK(profile==1?!f.city->xmic:f.city->xmic==micro);
        CHECK(profile==2?!f.city->xval:f.city->xval==value);CHECK(profile==3?!f.city->xcrm:f.city->xcrm==crime);CHECK(profile==4?!f.city->xplt:f.city->xplt==pollution);
        f.city->xtxt=text;f.city->xmic=micro;f.city->xval=value;f.city->xcrm=crime;f.city->xplt=pollution;CHECK(f.Snapshot(random)==before&&random.State().game==7&&random.State().crt==9);
    }
    for(unsigned profile=0;profile<5;++profile){Fixture f(0);Random random({7,9,f.seed}),next(random.State());next.Feedback(128);std::string error="stale";
        f.city->xval.reset();f.city->xcrm.reset();f.city->xplt.reset();
        if(profile==0){f.city->xzon[0]=0x90;f.city->xtxt.reset();f.city->xmic.reset();}
        else if(profile<=2){(*f.city->xtxt)[0]=profile==1?50:201;f.city->xmic.reset();}
        else (*f.city->xmic)[0]=profile==3?0xfa:0xff;
        const auto micro=f.city->xmic;CHECK(UpdateGrowthMetadataTile(*f.city,random,0,0,error));CHECK(error.empty());CHECK(f.city->xmic==micro);
        CHECK(random.State().feedback==next.State().feedback&&random.State().game==7&&random.State().crt==9);
    }
    for(unsigned profile=0;profile<15;++profile){Fixture f(0);f.city->xzon[0]=static_cast<std::uint8_t>(0x80|profile+1);f.city->xtxt.reset();f.city->xmic.reset();f.city->xval.reset();f.city->xcrm.reset();f.city->xplt.reset();
        Random random({7,9,f.seed});std::string error;CHECK(UpdateGrowthMetadataTile(*f.city,random,0,0,error));CHECK(error.empty()&&random.State().feedback==f.seed);}
    const int ids[]={0,0x1c,0x1d,0xed,0xf8,0xfa,0xff};
    for(unsigned profile=0;profile<7;++profile){Fixture f(0);f.city->xbld[0]=static_cast<std::uint8_t>(ids[profile]);Random random({7,9,f.seed});std::string error;const auto before=f.Snapshot(random);
        const bool ok=UpdateGrowthMetadataTile(*f.city,random,0,0,error);CHECK(ok==(profile<2));CHECK(ok?error.empty():!error.empty());CHECK(f.Snapshot(random)==before);}
    for(unsigned profile=0;profile<4;++profile){Fixture f(0);Random random({7,9,f.seed});const auto before=f.Snapshot(random);std::string error;
        CHECK(!UpdateGrowthMetadataTile(*f.city,random,profile==0?-1:profile==1?128:0,profile==2?-1:profile==3?128:0,error));CHECK(!error.empty()&&f.Snapshot(random)==before);}
    {const unsigned profile=2896;Fixture f(0);f.city->name=std::string(512,'M');const auto* name=f.city->name.data();const auto* micro=f.city->xmic->data();Random random({7,9,f.seed});std::string error;
        CHECK(UpdateGrowthMetadataTile(*f.city,random,0,0,error));CHECK(f.city->name.data()==name&&f.city->xmic->data()==micro&&f.city->name==std::string(512,'M'));}
    std::puts("Growth metadata: native eligibility, occupancy and service buckets pass");
}
